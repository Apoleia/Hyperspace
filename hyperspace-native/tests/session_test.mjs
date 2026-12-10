import assert from 'node:assert/strict';
import {SpatialHistory,tilePosition} from '../../browser/components/spatial/session.mjs';
const h=new SpatialHistory(3), a={url:'https://a.test/',tabId:1},b={url:'https://b.test/',tabId:2},c={url:'https://c.test/',tabId:3},d={url:'https://d.test/',tabId:4};
h.push(a);h.push(b);assert(h.canBack&&!h.canForward);assert(!h.move(-1,c));assert(h.move(-1,a));assert(h.canForward);h.push(c);assert(!h.canForward);h.push(d);h.push(b);assert.equal(h.items.length,3);assert.equal(h.items[0],c);h.push({...b,layout:true});assert.equal(h.items.length,3);
assert.deepEqual(tilePosition({col:2,row:3}),{x:880,y:1800,z:-280});console.log('PASS: history back/forward, stale entry rejection, branching, limit, 2D tile coordinates');
