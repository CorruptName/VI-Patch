import {readFile} from 'node:fs/promises';
const {instance}=await WebAssembly.instantiate(await readFile(process.argv[2]),{});
for(let i=0;i<19;i++){const r=instance.exports.run_menu_test(i);if(r)throw Error(`Menu/count test ${i} failed at line ${r}`);}
console.log('19 menu/count tests passed: owned row layout, fail-closed publication, hook rollback, count exclusions.');
