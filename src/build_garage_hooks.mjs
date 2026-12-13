/* Regenerate only authored native observer code. No game binary is required. */
import fs from 'node:fs';
import path from 'node:path';
import {fileURLToPath} from 'node:url';
import {execFileSync} from 'node:child_process';
const src=path.dirname(fileURLToPath(import.meta.url));
const llvm=process.argv[2]??process.env.LLVM_BIN??'';
const build=path.resolve(process.argv[3]??path.join(src,'../build/garage-hooks'));
fs.mkdirSync(build,{recursive:true});
const tool=name=>path.join(llvm,name+(process.platform==='win32'?'.exe':''));
const run=(name,args)=>execFileSync(tool(name),args,{stdio:'inherit'});
function sections(file){
 const b=fs.readFileSync(file),at=Number(b.readBigUInt64LE(40)),size=b.readUInt16LE(58),count=b.readUInt16LE(60),names=at+b.readUInt16LE(62)*size,strings=Number(b.readBigUInt64LE(names+24)),out=[];
 for(let i=0;i<count;i++){const h=at+i*size,start=strings+b.readUInt32LE(h),name=b.subarray(start,b.indexOf(0,start)).toString(),offset=Number(b.readBigUInt64LE(h+24)),length=Number(b.readBigUInt64LE(h+32));out.push({name,type:b.readUInt32LE(h+4),rva:Number(b.readBigUInt64LE(h+16)),bytes:b.subarray(offset,offset+length)});}
 return out;
}
function checkRelocations(file){for(const s of sections(file))if(s.type===4)for(let i=0;i<s.bytes.length;i+=24){const type=s.bytes.readUInt32LE(i+8);if(type!==2&&type!==4)throw Error(`Non-PC-relative relocation ${type} in ${file}`);}}
function array(name,b){return 'static const uint8_t '+name+'[]={\n'+Array.from({length:Math.ceil(b.length/16)},(_,i)=>' '+Array.from(b.subarray(i*16,i*16+16),x=>'0x'+x.toString(16).padStart(2,'0')).join(',')).join(',\n')+'\n};\n';}
const loadObj=path.join(build,'garage-load.o'),loadElf=path.join(build,'garage-load.elf');
run('clang',['-target','x86_64-unknown-elf','-c',path.join(src,'garage_load_hook.S'),'-o',loadObj]);checkRelocations(loadObj);
run('ld.lld',['-T',path.join(src,'garage_load_hook.ld'),'--entry=_start',loadObj,'-o',loadElf]);
const load=sections(loadElf).find(s=>s.name==='.text');if(!load||load.rva!==0x8f6b3c0||load.bytes.length>128)throw Error('Invalid load hook layout');
fs.writeFileSync(path.join(src,'garage_load_hook_bytes.h'),'#ifndef VIP_GARAGE_LOAD_BYTES_H\n#define VIP_GARAGE_LOAD_BYTES_H\n'+array('gl_hook_code',load.bytes)+'#endif\n');
const autoObj=path.join(build,'garage-autosave.o'),autoElf=path.join(build,'garage-autosave.elf');
run('clang',['-target','x86_64-unknown-elf','-ffreestanding','-fno-builtin','-fno-stack-protector','-fpie','-ffunction-sections','-mno-red-zone','-O2','-Wall','-Wextra','-Werror','-c',path.join(src,'garage_autosave_hook.c'),'-o',autoObj]);checkRelocations(autoObj);
run('ld.lld',['-T',path.join(src,'garage_autosave_hook.ld'),'--entry=am_get',autoObj,'-o',autoElf]);
const names=['.get','.set','.observe','.update','.final','.block','.constants'];
const parts=sections(autoElf).filter(s=>names.includes(s.name));if(parts.length!==7)throw Error('Missing autosave observer section');
const reservations=[];
for(const line of fs.readFileSync(path.join(src,'caves.map'),'utf8').split(/\r?\n/)){
 if(!line.trim()||line.startsWith('#'))continue;
 const [zone,start,end,owner,excl]=line.split('|').map(s=>s.trim());reservations.push({zone,start:Number(start),end:Number(end),owner,excl});
}
for(let i=0;i<reservations.length;i++)for(let j=i+1;j<reservations.length;j++){
 const a=reservations[i],b=reservations[j];if(a.zone!==b.zone||a.excl==='ext'||b.excl==='ext'||(a.excl&&a.excl===b.excl))continue;
 if(a.start<b.end&&b.start<a.end)throw Error(`Overlapping reservations: ${a.owner}, ${b.owner}`);
}
for(const p of [...parts,load])if(!reservations.some(r=>r.owner==='Garage registration'&&p.rva>=r.start&&p.rva+p.bytes.length<=r.end))throw Error(`Unreserved observer section ${p.name}`);
let header='#ifndef VIP_GARAGE_AUTOSAVE_BYTES_H\n#define VIP_GARAGE_AUTOSAVE_BYTES_H\n';parts.forEach((p,i)=>header+=array('am_bytes_'+i,p.bytes));
header+='struct am_fragment {uint32_t rva;size_t size;const uint8_t *bytes;};\nstatic const struct am_fragment am_fragments[]={\n'+parts.map((p,i)=>` {0x${p.rva.toString(16)}u,sizeof am_bytes_${i},am_bytes_${i}}`).join(',\n')+'\n};\n#endif\n';
fs.writeFileSync(path.join(src,'garage_autosave_hook_bytes.h'),header);
console.log('Observer headers regenerated; PC-relative relocations, linker bounds and cave reservations verified.');
