import {readFile} from 'node:fs/promises';import {createHash} from 'node:crypto';
const {instance:{exports:e}}=await WebAssembly.instantiate(await readFile(process.argv[2]),{});
for(let i=0;i<16;i++){const r=e.run_autosave_test(i);if(r)throw Error(`Autosave observer test ${i} failed at line ${r}`);}
e.run_autosave_test(0);const b=Buffer.alloc(4096);for(let i=0;i<b.length;i++)b[i]=(i*13+7)&255;
if(Buffer.from(e.memory.buffer,e.autosave_digest(),32).toString('hex')!==createHash('sha256').update(b).digest('hex'))throw Error('Autosave SHA mismatch');
console.log('16 autosave wrapper checks and independent buffer digest comparison passed.');
for(let i=0;i<14;i++){const r=e.run_autosave_install_test(i);if(r)throw Error(`Autosave installation test ${i} failed at line ${r}`);}
console.log('14 autosave installation, rollback, event decoding and save-isolation checks passed.');
