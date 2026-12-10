import assert from 'node:assert/strict';
import {encodeBGRA} from '../../browser/components/spatial/actors/SpatialRaster.sys.mjs';
const b=encodeBGRA({width:2,height:1,data:new Uint8ClampedArray([255,0,0,128,0,255,0,255])});
const d=new DataView(b.buffer);
assert.equal(d.getUint16(0,true),0x4d42);assert.equal(d.getUint32(2,true),62);assert.equal(d.getUint32(10,true),54);assert.equal(d.getInt32(18,true),2);assert.equal(d.getInt32(22,true),-1);assert.deepEqual([...b.slice(54)],[0,0,255,255,0,255,0,255]);
assert.throws(()=>encodeBGRA({width:2049,height:1,data:[]}));assert.throws(()=>encodeBGRA({width:1,height:1,data:[]}));
const full=encodeBGRA({width:880,height:1200,data:new Uint8ClampedArray(880*1200*4)});assert.equal(full.length,4224054);assert.equal(full[57],255);console.log('PASS: BMP header, top-down row order, BGRA color channels, opacity, bounds, full texture size');
