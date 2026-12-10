/* MPL-2.0 */
import { PrivateBrowsingUtils } from "resource://gre/modules/PrivateBrowsingUtils.sys.mjs";
import { SpatialXR } from "resource:///actors/SpatialXR.sys.mjs";
import { capture, encodeBGRA } from "resource:///actors/SpatialRaster.sys.mjs";
import { compileTiles } from "resource:///actors/layout.mjs";
const allowedURL=raw=>{try{const u=new URL(raw);return ['http:','https:'].includes(u.protocol)&&!u.username&&!u.password?u.href:null;}catch{return null;}};
export class SpatialViewParent extends JSWindowActorParent {
  xr = new SpatialXR();
  didDestroy() { this.stopWatch(); this.xr.close(); }
  watched = null;
  async stopWatch(){const old=this.watched;this.watched=null; if(old)try{await old.wgp.getActor("SpatialSource").sendQuery("Spatial:WatchStop");}catch{}}
  sourceTab = null;
  async takeSnapshot(tab, win, layoutMode=false) {
    const bc=tab.linkedBrowser.browsingContext, wgp=bc.currentWindowGlobal;
    const capturedURL=tab.linkedBrowser.currentURI.spec;
    if (!wgp || !allowedURL(capturedURL)) return {error:'Tab is not ready.'};
    const snap=await wgp.getActor('SpatialSource').sendQuery('Spatial:Snapshot');
    if (!snap || snap.url!==capturedURL || (wgp!==bc.currentWindowGlobal||tab.linkedBrowser.currentURI.spec!==capturedURL)) return {error:'Tab navigated during capture.'};
    const finish=(snapshot)=>{this.sourceTab=tab;return {snapshot,tabId:bc.id};};
    if(layoutMode){
      const layout=await wgp.getActor('SpatialSource').sendQuery('Spatial:Layout');
      if(!layout||layout.blocked)return {error:layout?.blocked||'Layout unavailable; use reading mode.'};
      const tiles=compileTiles(layout);
      if(!tiles.length)return {error:'No source geometry available.'};
      // Bounded, explicit paint capture; revalidate the document after every asynchronous draw.
      for(const t of tiles){
        if((wgp!==bc.currentWindowGlobal||tab.linkedBrowser.currentURI.spec!==capturedURL))return {error:'Source navigated during capture.'};
        const canvas=await capture(wgp,win,t.rect,1,false);
        if((wgp!==bc.currentWindowGlobal||tab.linkedBrowser.currentURI.spec!==capturedURL))return {error:'Source navigated during capture.'};
        t.raster=canvas.toDataURL('image/png');
      }
      return finish({...snap,source:'Gecko paint · source CSS layout (bounded)',tiles,layoutSize:{width:layout.width,height:layout.height}});
    }
    // Capture only explicitly selected page images, using Gecko's existing paint path.
    // No network re-fetch, and no form values or arbitrary page HTML are transferred.
    const blocks=[...(snap.aside?.blocks||[]),...snap.sections.flatMap(s=>s.blocks)];
    for(const b of blocks.filter(b=>b.type==='image').slice(0,12)){
      const r=b.geometry;
      if(!r||![r.x,r.y,r.width,r.height].every(Number.isFinite)||r.width<8||r.height<8||r.width>4096||r.height>4096||r.x<0||r.y<0||r.y>1000000)continue;
      try{const canvas=await capture(wgp,win,r,Math.min(1,480/r.width,360/r.height));b.raster=canvas.toDataURL('image/png');}catch(e){console.warn('Spatial image capture unavailable',e);}
      if((wgp!==bc.currentWindowGlobal||tab.linkedBrowser.currentURI.spec!==capturedURL))return {error:'Tab navigated during image capture.'};
    }
    return finish(snap);
  }
  async receiveMessage(message) {
    const origin=this.browsingContext, browser=origin.top.embedderElement;
    if(!browser||origin!==origin.top||browser.currentURI.spec!=='about:spatial')return {error:'Invalid source.'};
    const win=browser.ownerGlobal,gBrowser=win.gBrowser;
    if(PrivateBrowsingUtils.isWindowPrivate(win))return {error:'Spatial capture disabled in private windows',status:'Spatial capture disabled in private windows'};
    if(message.name==='Spatial:XRFrame'){
      const {token,index}=message.data||{};
      if(!this.xr.validFrame(token,index)||Services.appinfo.OS!=='WINNT'||!Services.prefs.getBoolPref('browser.spatial.xr.enabled',true))return {ok:false};
      const canvas=await capture(this.manager,win,{x:0,y:0,width:440,height:600},2,true);
      if(canvas.width!==880||canvas.height!==1200)return {ok:false};
      return this.xr.handle(message.name,{token,index,bytes:encodeBGRA(canvas.getContext('2d').getImageData(0,0,880,1200))});
    }
    if(['Spatial:XRStart','Spatial:XRStop','Spatial:XRScene','Spatial:XRStatus'].includes(message.name))return this.xr.handle(message.name,message.data);
    if(!gBrowser)return {error:'No browser window.'};
    if(message.name==='Spatial:WatchStop'){await this.stopWatch();return {ok:true};}
    if(message.name==='Spatial:WatchPoll'){
      const tab=this.sourceTab, expected=message.data?.url, layout=message.data?.layout===true;
      if(!tab||tab.closing||![...gBrowser.tabs].includes(tab)||!allowedURL(expected)||tab.linkedBrowser.currentURI.spec!==expected){await this.stopWatch();return {paused:'Source changed or closed. Capture it explicitly to resume.'};}
      const bc=tab.linkedBrowser.browsingContext,wgp=bc.currentWindowGlobal;
      if(!wgp)return {paused:'Source document unavailable.'};
      if(this.watched&&(this.watched.wgp!==wgp||this.watched.url!==expected||this.watched.layout!==layout)){await this.stopWatch();return {paused:'Source document changed. Refresh explicitly to resume.'};}
      const state=await wgp.getActor('SpatialSource').sendQuery('Spatial:Revision');
      if(!state||state.url!==expected||wgp!==bc.currentWindowGlobal){await this.stopWatch();return {paused:'Source navigated.'};}
      if(!this.watched){this.watched={wgp,url:expected,layout,revision:-1,last:0};}
      const watch=this.watched;
      if(!state.quiet||state.revision===watch.revision||Date.now()-watch.last<10000)return {unchanged:true};
      watch.last=Date.now();
      const result=await this.takeSnapshot(tab,win,layout);
      if(this.watched!==watch||wgp!==bc.currentWindowGlobal||tab.linkedBrowser.currentURI.spec!==expected||result.snapshot?.url!==expected){await this.stopWatch();return {paused:result.error||'Source changed during refresh.'};}
      watch.revision=state.revision;return result;
    }
    if(message.name==='Spatial:Refresh'){
      const tab=this.sourceTab;
      return tab&&!tab.closing&&[...gBrowser.tabs].includes(tab)?this.takeSnapshot(tab,win,message.data?.layout===true):{error:'Capture a source tab first.'};
    }
    if(message.name==='Spatial:OpenURL'){
      const url=allowedURL(message.data?.url);
      if(!url)return {error:'Invalid HTTP(S) URL.'};
      const tab=gBrowser.addTab(url,{triggeringPrincipal:Services.scriptSecurityManager.createNullPrincipal({}),inBackground:true});
      const delay=()=>new Promise(resolve=>win.setTimeout(resolve,200));
      for(let i=0;i<75;i++){
        await delay();if(tab.closing||browser.currentURI.spec!=='about:spatial')return {error:'Navigation cancelled.'};
        if(allowedURL(tab.linkedBrowser.currentURI.spec)&&!tab.linkedBrowser.webProgress.isLoadingDocument)return this.takeSnapshot(tab,win,message.data?.layout===true);
      }
      return {error:'Page is still loading; use Capture tab once ready.'};
    }
    const eligible=[...gBrowser.tabs].filter(t=>!t.closing&&t.linkedBrowser!==browser&&allowedURL(t.linkedBrowser.currentURI.spec));
    if(message.name==='Spatial:ListTabs')return {tabs:eligible.map(t=>({id:t.linkedBrowser.browsingContext.id,title:t.label.slice(0,150)}))};
    if(message.name!=='Spatial:Capture')return {error:'Unknown request.'};
    const tab=eligible.find(t=>t.linkedBrowser.browsingContext.id===message.data?.id);
    if(tab&&message.data?.expectedURL&&tab.linkedBrowser.currentURI.spec!==message.data.expectedURL)return {error:'History source changed; capture the tab again.'};
    return tab?this.takeSnapshot(tab,win,message.data?.layout===true):{error:'The source tab is no longer available.'};
  }
}
