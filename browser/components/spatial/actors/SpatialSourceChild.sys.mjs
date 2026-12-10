/* MPL-2.0 */
import { snapshot } from "resource:///actors/extract.mjs";
import { collectLayout } from "resource:///actors/layout.mjs";
export class SpatialSourceChild extends JSWindowActorChild {
  revision = 0;
  changedAt = 0;
  observer = null;
  resizeObserver = null;
  didDestroy(){this.observer?.disconnect();this.resizeObserver?.disconnect();}
  watch(){
    if(this.observer)return;
    const doc=this.document, win=this.contentWindow;
    const dirty=()=>{this.revision++;this.changedAt=Date.now();};
    this.observer=new win.MutationObserver(dirty);
    this.observer.observe(doc.documentElement,{subtree:true,childList:true,characterData:true,attributes:true});
    this.resizeObserver=new win.ResizeObserver(dirty);
    this.resizeObserver.observe(doc.documentElement);
    dirty();
  }
  receiveMessage(message) {
    const doc = this.document;
    if (!doc || !["http:", "https:"].includes(doc.location.protocol)) return null;
    if(message.name==='Spatial:WatchStop'){this.didDestroy();this.observer=null;this.resizeObserver=null;return {ok:true};}
    if(message.name==='Spatial:Revision'){this.watch();return {revision:this.revision,quiet:Date.now()-this.changedAt>=750,url:doc.location.href};}
    if(message.name === 'Spatial:Layout') return collectLayout(doc,this.contentWindow);
    if(message.name !== 'Spatial:Snapshot') return null;
    return snapshot(doc, doc.location.href, this.contentWindow);
  }
}
