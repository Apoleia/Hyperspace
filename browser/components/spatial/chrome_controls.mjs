/* MPL-2.0. Native chrome cells have fixed normalized geometry; no page-controlled command strings. */
export const CHROME_INDEX=80;
export function chromeAction(u,v){
 if(!Number.isFinite(u)||!Number.isFinite(v)||u<0||u>1||v<0||v>1)return null;
 const col=Math.min(3,Math.floor(u*4)),row=Math.min(1,Math.floor(v*2));
 return ["back","forward","refresh",null,"reset","layout-mode","live","xr-stop"][row*4+col];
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

export function parseAddress(raw,activeToken){
 if(typeof raw!=="string"||raw.length>600||typeof activeToken!=="string")return null;
 const m=/^([a-f0-9]{32}) (\d{1,20}) ([a-z0-9./:_?&=%#+-]{1,512})$/.exec(raw.trim());
 if(!m||m[1]!==activeToken)return null;
 try{
  const input=m[3];if(/^[a-z][a-z0-9+.-]*:\/\//i.test(input)&&!/^https?:\/\//i.test(input))return null;
  const u=new URL(/^https?:\/\//i.test(input)?input:"https://"+input);
  if(!["http:","https:"].includes(u.protocol)||u.username||u.password||!u.hostname)return null;
  return {token:m[1],id:m[2],url:u.href};
 }catch{return null;}
}
