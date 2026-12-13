import {readFile,writeFile} from 'node:fs/promises';
const {instance}=await WebAssembly.instantiate(await readFile(process.argv[2]),{});
const fixture=await readFile(process.argv[3]);
if(fixture.length!==184)throw Error('Expected the original 184-byte native row-state function.');
new Uint8Array(instance.exports.memory.buffer,instance.exports.menu_fixture(),184).set(fixture);
for(let i=0;i<34;i++){const r=instance.exports.run_menu_test(i);if(r)throw Error(`Menu/count test ${i} failed at line ${r}`);}
if(process.argv[4])await writeFile(process.argv[4],new Uint8Array(instance.exports.memory.buffer,instance.exports.menu_stub(),46));
console.log('34 menu/count tests passed: publication, rollback, count exclusions, owned-row locking, existing hidden-settings patch and native UI cache preservation.');
