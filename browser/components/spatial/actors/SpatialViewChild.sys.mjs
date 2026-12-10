/* MPL-2.0 */
export class SpatialViewChild extends JSWindowActorChild {
  async handleEvent(event) {
    if (event.target !== this.document) return;
    let result, id;
    const rpc = ["Spatial:XRFrame", "Spatial:XRScene", "Spatial:Capture", "Spatial:OpenURL", "Spatial:Refresh", "Spatial:WatchPoll", "Spatial:WatchStop"].includes(event.type);
    try {
      let data = {};
      if (rpc) {
        if (typeof event.detail !== "string" || event.detail.length > 1200000) return;
        const envelope = JSON.parse(event.detail);
        id = envelope.id;
        data = envelope.payload;
      } else if (["Spatial:Capture","Spatial:OpenURL","Spatial:Refresh"].includes(event.type)) {
        if(typeof event.detail!=="string"||event.detail.length>10000)return;
        data=JSON.parse(event.detail);
      }
      result = await this.sendQuery(event.type,data);
    } catch (e) { result = {error:"Firefox request failed.",status:"Firefox request failed."}; }
    const response = rpc ? "Spatial:RPCResponse" : event.type.startsWith("Spatial:XR") ? "Spatial:XRResponse" : "Spatial:Response";
    this.document.dispatchEvent(new this.contentWindow.CustomEvent(response,{detail:JSON.stringify(rpc?{id,result}:result)}));
  }
}
