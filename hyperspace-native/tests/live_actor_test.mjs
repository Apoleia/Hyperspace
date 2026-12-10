// Exercise the actual parent actor logic with mock browser and source actor objects.
import assert from 'node:assert/strict';
import fs from 'node:fs';
let code=fs.readFileSync(new URL('../../browser/components/spatial/actors/SpatialViewParent.sys.mjs',import.meta.url),'utf8').replace(/^import .*;\n/gm,'');
globalThis.JSWindowActorParent=class{};globalThis.SpatialXR=class{close(){}};globalThis.PrivateBrowsingUtils={isWindowPrivate:()=>false};
const {SpatialViewParent}=await import('data:text/javascript;base64,'+Buffer.from(code).toString('base64'));
const url='https://example.org/';let revision=1,quiet=false,captures=0,stops=0;
const wgp={getActor:()=>({sendQuery:async name=>{if(name==='Spatial:WatchStop'){stops++;return {ok:true};}return {revision,quiet,url};}})};
const tab={linkedBrowser:{currentURI:{spec:url},browsingContext:{currentWindowGlobal:wgp,id:5}}};const chrome={currentURI:{spec:'about:spatial'},ownerGlobal:{gBrowser:{tabs:[tab]}}};
const p=new SpatialViewParent();const origin={embedderElement:chrome};origin.top=origin;p.browsingContext=origin;p.sourceTab=tab;
p.takeSnapshot=async()=>{captures++;return {snapshot:{url},tabId:5};};
const poll=()=>p.receiveMessage({name:'Spatial:WatchPoll',data:{url,layout:false}});
assert((await poll()).unchanged);assert.equal(captures,0);quiet=true;assert((await poll()).snapshot);assert.equal(captures,1);assert((await poll()).unchanged);revision++;assert((await poll()).unchanged);p.watched.last-=11000;assert((await poll()).snapshot);assert.equal(captures,2);tab.linkedBrowser.currentURI.spec='https://other.test/';assert((await poll()).paused);assert.equal(stops,1);assert.equal(p.watched,null);tab.linkedBrowser.currentURI.spec=url;await poll();tab.linkedBrowser.browsingContext.currentWindowGlobal={};assert((await poll()).paused);assert.equal(stops,2);console.log('PASS: live actor quiet period, change detection, throttle, URL and document change pause (mock browser)');
const q=new SpatialViewParent();const snap={url,sections:[]};let sourceReply=snap;
const wg={getActor:()=>({sendQuery:async()=>sourceReply})};const source={linkedBrowser:{currentURI:{spec:url},browsingContext:{id:6,currentWindowGlobal:wg}}};
assert.deepEqual(await q.takeSnapshot(source,{},false),{snapshot:snap,tabId:6});sourceReply={url:'https://different.test/',sections:[]};assert((await q.takeSnapshot(source,{},false)).error);console.log('PASS: capture transaction validates document URL and returns source tab ID (mock browser)');
