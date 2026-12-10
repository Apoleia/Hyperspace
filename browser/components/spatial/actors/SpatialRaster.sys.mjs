/* MPL-2.0. Privileged Gecko snapshot conversion; no page-controlled filesystem paths. */
export function encodeBGRA(imageData) {
  const {width:w,height:h,data:rgba}=imageData;
  if (!Number.isInteger(w)||!Number.isInteger(h)||w<1||h<1||w>2048||h>2048||rgba.length!==w*h*4) throw Error('Invalid raster size');
  const bytes=new Uint8Array(54+w*h*4), d=new DataView(bytes.buffer);
  d.setUint16(0,0x4d42,true); d.setUint32(2,bytes.length,true);d.setUint32(10,54,true);d.setUint32(14,40,true);d.setInt32(18,w,true);d.setInt32(22,-h,true);d.setUint16(26,1,true);d.setUint16(28,32,true);d.setUint32(34,w*h*4,true);
  for(let i=0;i<rgba.length;i+=4){const j=54+i;bytes[j]=rgba[i+2];bytes[j+1]=rgba[i+1];bytes[j+2]=rgba[i];bytes[j+3]=255;}
  return bytes;
}
export async function capture(windowGlobal, chromeWindow, rect, scale=1, view=false) {
  const r=new chromeWindow.DOMRect(rect.x,rect.y,rect.width,rect.height);
  const bitmap=await windowGlobal.drawSnapshot(r,scale,'rgb(255,255,255)',{drawView:view});
  try {
    if(bitmap.width<1||bitmap.height<1||bitmap.width>2048||bitmap.height>2048)throw Error('Unexpected Gecko raster dimensions');
    const canvas=chromeWindow.document.createElementNS('http://www.w3.org/1999/xhtml','canvas');
    canvas.width=bitmap.width;canvas.height=bitmap.height;const ctx=canvas.getContext('2d',{willReadFrequently:true});ctx.drawImage(bitmap,0,0);
    return canvas;
  } finally {bitmap.close();}
}
