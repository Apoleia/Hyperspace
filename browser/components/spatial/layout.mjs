/* MPL-2.0. Bounded layout compiler shared by Gecko and the desktop test harness. */
export const TILE_W=440, TILE_H=600, MAX_TILES=16;
export function intersect(a,b){const x=Math.max(a.x,b.x),y=Math.max(a.y,b.y),r=Math.min(a.x+a.width,b.x+b.width),d=Math.min(a.y+a.height,b.y+b.height);return r>x&&d>y?{x,y,width:r-x,height:d-y}:null;}
export function compileTiles(layout){
 const {width,height,links=[],redactions=[]}=layout||{};
 if(!Number.isFinite(width)||!Number.isFinite(height)||width<1||height<1)return [];
 // Uniform 440x600 CSS pixel cells, arranged in source-document reading order.
 const cols=Math.min(4,Math.ceil(width/TILE_W)),rows=Math.min(Math.ceil(height/TILE_H),Math.ceil(MAX_TILES/cols));
 const result=[];
 for(let row=0;row<rows;row++)for(let col=0;col<cols&&result.length<MAX_TILES;col++){
  const rect={x:col*TILE_W,y:row*TILE_H,width:TILE_W,height:TILE_H};
  const local=r=>{let v=intersect(rect,r);return v&&{x:v.x-rect.x,y:v.y-rect.y,width:v.width,height:v.height};};
  const masks=redactions.map(local).filter(Boolean);
  const hotspots=links.flatMap(l=>{const b=local(l);return b&&!masks.some(m=>intersect(m,b))?[{...b,url:l.url,text:l.text}]:[];});
  result.push({rect,row,col,cols,hotspots,masks});
 }
 return result;
}
export function collectLayout(doc,view){
 if(!view||!doc.documentElement)return null;
 const root=doc.documentElement, body=doc.body;
 const box=r=>({x:r.left+view.scrollX,y:r.top+view.scrollY,width:r.width,height:r.height});
 const visible=e=>{const s=view.getComputedStyle(e);return s.visibility==='visible'&&s.display!=='none'&&e.getClientRects().length;};
 // Paint capture is deliberately refused on pages with editable controls or embedded documents.
 // A rectangle mask alone cannot reliably cover transformed/fixed/overflowing sensitive UI.
 if(doc.querySelector('form,input,textarea,select,[contenteditable],iframe,frame,object,embed,video,canvas'))return {blocked:'Source-layout paint capture is disabled for pages with forms, editable controls, embedded frames, video or canvas.'};
 const links=[];
 for(const e of doc.querySelectorAll('a[href]')){if(links.length>=2000)break;if(!visible(e))continue;let u;try{u=new URL(e.getAttribute('href'),doc.location.href);if(!['http:','https:'].includes(u.protocol)||u.username||u.password)continue;}catch{continue;}
  for(const r of e.getClientRects()){if(links.length>=2000)break;if(r.width>0&&r.height>0)links.push({...box(r),url:u.href,text:(e.innerText||e.getAttribute('aria-label')||'Link').trim().slice(0,160)});}
 }
 return {width:Math.max(root.clientWidth,root.scrollWidth,body?.scrollWidth||0),height:Math.max(root.clientHeight,root.scrollHeight,body?.scrollHeight||0),links,redactions:[]};
}
