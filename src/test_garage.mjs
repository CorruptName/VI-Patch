import {readFile} from 'node:fs/promises';
const [wasmPath,fixturePath,badgePath,listPath]=process.argv.slice(2);
if(!wasmPath||!fixturePath)throw new Error('Usage: node test_garage.mjs tests.wasm capacity-original.bin');
const fixture=await readFile(fixturePath);
if(fixture.length!==227)throw new Error('Expected the locally extracted 227-byte capacity function');
const {instance}=await WebAssembly.instantiate(await readFile(wasmPath),{});
new Uint8Array(instance.exports.memory.buffer,instance.exports.fixture_address(),227).set(fixture);
let count=20;
if(badgePath||listPath){
  if(!badgePath||!listPath)throw new Error('Supply both local phone function fixtures');
  const badge=await readFile(badgePath),list=await readFile(listPath);
  if(badge.length!==848||list.length!==1307)throw new Error('Phone fixtures must be 848 and 1307 bytes');
  new Uint8Array(instance.exports.memory.buffer,instance.exports.phone_fixture_address(),2155).set(Buffer.concat([badge,list]));
  count=41;
}
for(let i=0;i<count;i++){
  const result=instance.exports.run_test(i);
  if(result)throw new Error(`Test ${i} failed at C line ${result}`);
}
console.log(`${count} garage/phone tests passed: validation, enable/restore, partial writes and bundle rollback.`);
