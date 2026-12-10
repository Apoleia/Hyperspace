// MPL-2.0; shared, data-only document compiler.
export function snapshot(doc, url, view = null) {
  const clean = s => String(s || '').replace(/\s+/g, ' ').trim();
  const safeURL = raw => { try { const u=new URL(raw,url); return ['http:','https:'].includes(u.protocol)&&!u.username&&!u.password ? u.href : ''; } catch {return '';} };
  const visible = e => !e.closest('script,style,template,noscript,form,input,textarea,select,[contenteditable],[hidden],[aria-hidden="true"]') && (!view || (view.getComputedStyle(e).display !== 'none' && view.getComputedStyle(e).visibility !== 'hidden' && e.getClientRects().length));
  const text = e => clean(view ? e.innerText : e.textContent).slice(0,1800);
  const links = e => [...e.querySelectorAll('a[href]')].filter(visible).slice(0,35).map(a=>({text:text(a),url:safeURL(a.getAttribute('href'))})).filter(a=>a.text&&a.url);
  const root = doc.querySelector('.mw-parser-output') || doc.querySelector('main,article,[role="main"]') || doc.body;
  const title=clean(doc.querySelector('h1')?.textContent || doc.title || 'Untitled').slice(0,150);
  const sections=[{title,kind:'lead',blocks:[]}]; let current=sections[0]; let count=0;
  const box= root?.querySelector('table.infobox, aside');
  function geometry(e){if(!view)return null;const r=e.getBoundingClientRect(),c=view.getComputedStyle(e);return {x:r.x+view.scrollX,y:r.y+view.scrollY,width:r.width,height:r.height,display:c.display,position:c.position,fontSize:c.fontSize,fontWeight:c.fontWeight,color:c.color,background:c.backgroundColor,objectFit:c.objectFit};}
  function block(e){ const tag=e.localName; if(tag==='img')return {type:'image',alt:clean(e.alt||'Image from source document').slice(0,160),geometry:geometry(e)}; if(tag==='table')return {type:'table',rows:[...e.rows].slice(0,15).map(r=>[...r.cells].slice(0,5).map(c=>text(c).slice(0,180)))}; if(tag==='ul'||tag==='ol')return {type:'list',items:[...e.children].filter(x=>x.localName==='li'&&visible(x)).slice(0,22).map(x=>({text:text(x).slice(0,350),url:links(x)[0]?.url||''}))}; return {type:'p',text:text(e),links:links(e)}; }
  if(root)for(const e of root.querySelectorAll('h1,h2,h3,p,ul,ol,table,img,pre,blockquote')){
    if(count>=160||sections.length>=40)break; if(!visible(e)||box?.contains(e)||e.closest('nav,[role="navigation"]'))continue;
    if(e.parentElement?.closest('p,ul,ol,table,pre,blockquote'))continue;
    if(/^h[123]$/.test(e.localName)){const t=text(e);if(!t||t===title)continue;current={title:t.slice(0,120),kind:'section',blocks:[]};sections.push(current);continue;}
    const b=block(e);if(view)b.geometry=geometry(e);if(b.text||b.items?.length||b.rows?.length||b.alt){current.blocks.push(b);count++;}
  }
  let aside=null;if(box&&visible(box)){aside={title,blocks:[]};const im=box.querySelector('img');if(im)aside.blocks.push(block(im));if(box.localName==='table')aside.blocks.push(block(box));else aside.blocks.push({type:'p',text:text(box),links:links(box)});}
  const s=view&&root?view.getComputedStyle(root):null;const bs=view&&doc.body?view.getComputedStyle(doc.body):null;
  const rgb=v=>/^rgba?\([\d\s,.]+\)$/.test(v||'')?v:null;
  return {title,url:safeURL(url)||'Local HTML',layoutViewport:view?{width:view.innerWidth,height:view.innerHeight,devicePixelRatio:view.devicePixelRatio}:null,source:view?'Firefox DOM + computed geometry':'Imported HTML · semantic structure',background:rgb(s?.backgroundColor)!=='rgba(0, 0, 0, 0)'&&rgb(s?.backgroundColor)||rgb(bs?.backgroundColor)||'#fff',color:rgb(s?.color)||'#202122',link:rgb(view&&root?.querySelector('a')?view.getComputedStyle(root.querySelector('a')).color:'')||'#0645ad',sections:sections.filter((v,i)=>i===0||v.blocks.length),aside};
}
