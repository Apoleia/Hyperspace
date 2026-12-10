/* MPL-2.0. Bounded spatial navigation state shared by the chrome page and tests. */
export class SpatialHistory {
  constructor(limit=40){this.limit=limit;this.items=[];this.index=-1;}
  get current(){return this.items[this.index]||null;}
  get canBack(){return this.index>0;}
  get canForward(){return this.index+1<this.items.length;}
  peek(delta){return this.items[this.index+delta]||null;}
  push(entry){if(!entry||typeof entry.url!=='string')throw Error('Invalid history entry');
    if(this.current?.url===entry.url&&this.current?.tabId===entry.tabId){this.items[this.index]=entry;return;}
    this.items.splice(this.index+1);this.items.push(entry);if(this.items.length>this.limit)this.items.shift();this.index=this.items.length-1;
  }
  move(delta,entry){const target=this.peek(delta);if(!target||target.url!==entry.url||target.tabId!==entry.tabId)return false;this.index+=delta;this.items[this.index]=entry;return true;}
}
export function tilePosition(tile,w=440,h=600){return {x:tile.col*w,y:tile.row*h,z:-280};}
