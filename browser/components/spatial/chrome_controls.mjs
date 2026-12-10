/* MPL-2.0. Native chrome cells have fixed normalized geometry; no page-controlled command strings. */
export const CHROME_INDEX=80;
export function chromeAction(u,v){
 if(!Number.isFinite(u)||!Number.isFinite(v)||u<0||u>1||v<0||v>1)return null;
 const col=Math.min(2,Math.floor(u*3)),row=Math.min(1,Math.floor(v*2));
 return ["back","forward","refresh","reset","layout-mode","live"][row*3+col];
}
export function parseSelection(raw,activeToken){
 if(typeof raw!=="string"||raw.length>250||typeof activeToken!=="string")return null;
 const fields=raw.trim().split(/\s+/);
 if(fields.length!==5)return null;
 const [token,id,index,u,v]=fields;
 if(token!==activeToken||!/^\d{1,20}$/.test(id)||!/^\d{1,2}$/.test(index))return null;
 const i=Number(index),x=Number(u),y=Number(v);
 if(!((i>=0&&i<16)||i===CHROME_INDEX)||!Number.isFinite(x)||!Number.isFinite(y)||x<0||x>1||y<0||y>1)return null;
 return {token,id,index:i,u:x,v:y};
}
