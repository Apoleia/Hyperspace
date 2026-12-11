import assert from 'node:assert/strict';
import {chromeAction,parseSelection,parseAddress,CHROME_INDEX} from '../../browser/components/spatial/chrome_controls.mjs';
assert.equal(CHROME_INDEX,80);
assert.deepEqual([.1,.3,.6,.9].flatMap(x=>[chromeAction(x,.1),chromeAction(x,.9)]),['back','reset','forward','layout-mode','refresh','live',null,'xr-stop']);
assert.equal(chromeAction(1,1),'xr-stop');assert.equal(chromeAction(-.1,.5),null);assert.equal(chromeAction(NaN,.5),null);
const token='a'.repeat(32);
assert.deepEqual(parseSelection(token+' 12 80 0.5 0.9',token),{token,id:'12',index:80,u:.5,v:.9});
assert.equal(parseSelection(token+' 12 16 0.5 0.9',token),null);
assert.equal(parseSelection(token+' 12 80 0.5 0.9 injected',token),null);
assert.equal(parseSelection(token+' 12 80 0.5 2',token),null);
assert.equal(parseSelection('b'.repeat(32)+' 12 80 0.5 0.9',token),null);
console.log('PASS: six chrome cells, reserved index, bounds, stale token and malformed event rejection');

assert.equal(parseAddress(token+' 13 example.org/path',token).url,'https://example.org/path');
assert.equal(parseAddress(token+' 13 http://example.org/',token).url,'http://example.org/');
assert.equal(parseAddress(token+' 13 file:///etc',token),null);
assert.equal(parseAddress(token+' 13 example.org extra',token),null);
assert.equal(parseAddress('b'.repeat(32)+' 13 example.org',token),null);
console.log('PASS: address normalization, protocol restrictions and scene validation');
