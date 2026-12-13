import {readFile} from 'node:fs/promises';
import {createHash} from 'node:crypto';
const {instance:{exports:e}}=await WebAssembly.instantiate(await readFile(process.argv[2]),{});
const fixture=await readFile(process.argv[3]);if(fixture.length!==512)throw Error('Expected 512-byte native load fixture');
new Uint8Array(e.memory.buffer,e.load_fixture(),512).set(fixture);
for(let i=0;i<31;i++){const r=e.run_activation_test(i);if(r)throw Error(`Activation/load/receipt test ${i} failed at line ${r}`);}
let hashes=0;
for(const n of [0,1,3,55,56,63,64,65,119,120,127,128,129,1000,1048576]){
 const b=Buffer.alloc(n);for(let j=0;j<n;j++)b[j]=(j*13+7)&255;
 new Uint8Array(e.memory.buffer,e.hash_buffer(),n).set(b);
 for(const chunk of [1,7,64,65536]){
  e.hash_run(n,chunk);const actual=Buffer.from(e.memory.buffer,e.hash_result(),32).toString('hex');
  if(actual!==createHash('sha256').update(b).digest('hex'))throw Error(`SHA mismatch n=${n}, chunk=${chunk}`);hashes++;
 }
}
console.log(`31 activation/load/receipt checks and ${hashes} SHA-256 reference comparisons passed.`);
