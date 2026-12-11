/* MPL-2.0. Firefox-owned OpenXR bridge. Only validated generated files are written. */
import { parseSelection, parseAddress } from "resource:///actors/chrome_controls.mjs";
export class SpatialXR {
  constructor(){this.process=null;this.dir=null;this.closed=false;this.queue=Promise.resolve();this.tokens=new Map();this.activeToken=null;this.lastAddressId=null;this.lastSelectionId=null;this.requested=false;this.retryAt=0;}
  validFrame(token,index){return !this.closed&&typeof token==='string'&&/^[a-f0-9]{32}$/.test(token)&&Number.isInteger(index)&&index>=0&&index<16;}
  handle(name,data){const job=this.queue.then(()=>this.run(name,data));this.queue=job.catch(()=>{});return job.catch(e=>({ok:false,status:`VR bridge error: ${String(e).slice(0,180)}`}));}
  async run(name,data){
    if(this.closed)return {status:'VR view closed'};
    if(Services.appinfo.OS!=='WINNT')return {status:'Windows OpenXR presenter not available on this OS'};
    if(!Services.prefs.getBoolPref('browser.spatial.xr.enabled',true))return {status:'OpenXR disabled by preference'};
    if(!this.dir){this.dir=PathUtils.join(PathUtils.tempDir,'hyperspace-'+Services.uuid.generateUUID().toString().replace(/[{}]/g,''));await IOUtils.makeDirectory(this.dir,{permissions:0o700});}
    const scene=PathUtils.join(this.dir,'scene.txt'), status=PathUtils.join(this.dir,'status.txt');
    if(name==='Spatial:XRFrame'){
      const {token,index,bytes}=data||{};if(!this.validFrame(token,index)||!(bytes instanceof Uint8Array)||bytes.length!==54+880*1200*4)throw Error('Invalid texture');
      if(!this.tokens.has(token)){if(this.tokens.size>=4)await this.prune(token);this.tokens.set(token,new Set());}
      const path=PathUtils.join(this.dir,`texture-${token}-${index}.bmp`);await IOUtils.write(path,bytes,{tmpPath:path+'.tmp'});this.tokens.get(token).add(index);return {ok:true};
    }
    if(name==='Spatial:XRScene'){
      const {token,pages,textured,columns,identity}=data||{};
      if(!this.validFrame(token,0)||!Array.isArray(pages)||!pages.length||pages.length>80||!Number.isInteger(textured)||textured<0||textured>16||!Number.isInteger(columns)||columns<0||columns>4||typeof identity!=='string'||!/^[a-f0-9]{32}$/.test(identity))throw Error('Invalid scene');
      const done=this.tokens.get(token)||new Set();for(let i=0;i<textured;i++)if(!done.has(i))throw Error('Missing texture');
      const clean=(s,n)=>String(s).replace(/[\x00-\x1f\x7f]+/g,' ').slice(0,n);
      const lines=pages.map(p=>{if(typeof p.title!=='string'||!Array.isArray(p.lines)||p.lines.some(x=>typeof x!=='string'))throw Error('Invalid page');return [clean(p.title,150),...p.lines.slice(0,30).map(x=>clean(x,1600))].join('\t');});
      const manifest=`#HS5 ${token} ${textured} ${columns} ${identity}\n`+lines.join('\n');if(manifest.length>1000000)throw Error('Scene too large');
      await IOUtils.writeUTF8(scene,manifest,{tmpPath:scene+'.tmp'});const prev=this.activeToken;this.activeToken=token;await this.prune(token,prev);return {ok:true,status:`Spatial document ready · ${textured}/${pages.length} Gecko textures`};
    }
    if(name==='Spatial:XRStop'){
      this.requested=false;try{if(this.process?.isRunning)this.process.kill();}catch(e){console.error(e);}return {status:'VR disconnected · Connect VR to resume'};
    }
    if(name==='Spatial:XRStart'){
      this.requested=true;this.retryAt=Date.now()+15000;
      if(this.process?.isRunning)return {status:'OpenXR presenter running'};
      const exe=Services.dirsvc.get('GreD',Ci.nsIFile);exe.append('hyperspace-xr.exe');if(!exe.exists())return {status:'OpenXR presenter not installed (build native/openxr)'};
      if(!(await IOUtils.exists(scene)))return {status:'No scene available'};
      if(await IOUtils.exists(status))await IOUtils.remove(status);
      await IOUtils.remove(PathUtils.join(this.dir,'selection.txt'),{ignoreAbsent:true});
      await IOUtils.remove(PathUtils.join(this.dir,'address.txt'),{ignoreAbsent:true});
      if(this.closed)return {status:'VR view closed'};
      this.process=Cc['@mozilla.org/process/util;1'].createInstance(Ci.nsIProcess);this.process.init(exe);this.process.runwAsync([this.dir],1,null,false);return {status:'Connecting to active OpenXR runtime…'};
    }
    if(name==='Spatial:XRStatus'){
      if(!this.requested)return {status:'VR disconnected · Connect VR to resume'};
      if(!this.process?.isRunning&&Date.now()>=this.retryAt){
        let previous='';try{previous=await IOUtils.readUTF8(status);}catch{}
        if(previous.includes('session exited')){this.requested=false;return {status:'VR session exited · Connect VR to resume'};}
        return this.run('Spatial:XRStart',{});
      }
      let selection=null,address=null;
      try{const file=PathUtils.join(this.dir,'address.txt');if(await IOUtils.exists(file)){address=parseAddress(await IOUtils.readUTF8(file),this.activeToken);if(address){if(address.id===this.lastAddressId)address=null;else this.lastAddressId=address.id;}}}catch{}
      try{const file=PathUtils.join(this.dir,'selection.txt');if(await IOUtils.exists(file)){const raw=await IOUtils.readUTF8(file);selection=parseSelection(raw,this.activeToken);if(selection){if(selection.id===this.lastSelectionId)selection=null;else this.lastSelectionId=selection.id;}}}catch{}

      if(await IOUtils.exists(status)){const text=(await IOUtils.readUTF8(status)).slice(0,250);return {status:this.process?.isRunning?text:'Presenter stopped · '+text,selection:this.process?.isRunning?selection:null,address:this.process?.isRunning?address:null};}
      return {status:this.process?.isRunning?'Waiting for OpenXR runtime…':'OpenXR presenter not running'};
    }
    return {status:'Unknown XR request'};
  }
  async prune(keep,previous=this.activeToken){for(const [token,indices] of this.tokens){if(token===keep||token===previous)continue;for(const i of indices)await IOUtils.remove(PathUtils.join(this.dir,`texture-${token}-${i}.bmp`),{ignoreAbsent:true}).catch(()=>{});this.tokens.delete(token);}}
  close(){this.closed=true;this.requested=false;try{if(this.process?.isRunning)this.process.kill();}catch(e){console.error(e);}this.queue.finally(()=>{if(this.dir)IOUtils.remove(this.dir,{recursive:true}).catch(console.error);});}
}
