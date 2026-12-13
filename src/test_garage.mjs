import {readFile} from 'node:fs/promises';
const [wasmPath,fixturePath]=process.argv.slice(2);
if(!wasmPath||!fixturePath)throw new Error('Usage: node test_garage.mjs tests.wasm capacity-original.bin');
const fixture=await readFile(fixturePath);
if(fixture.length!==227)throw new Error('Expected the locally extracted 227-byte capacity function');
const {instance}=await WebAssembly.instantiate(await readFile(wasmPath),{});
new Uint8Array(instance.exports.memory.buffer,instance.exports.fixture_address(),227).set(fixture);
for(let i=0;i<20;i++){
  const result=instance.exports.run_test(i);
  if(result)throw new Error(`Test ${i} failed at C line ${result}`);
}
console.log('20 garage capacity tests passed: discovery, validation, enable/restore, stale pointers and write rollback.');
