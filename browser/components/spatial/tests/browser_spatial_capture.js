/* MPL-2.0. Run with mach mochitest browser/components/spatial/tests/browser_spatial_capture.js. */
add_task(async function test_spatial_actor_capture() {
  await SpecialPowers.pushPrefEnv({set: [["browser.spatial.xr.enabled", false]]});
  const testURL = "https://example.com/browser/browser/components/spatial/tests/source.html";
  const source = await BrowserTestUtils.openNewForegroundTab(gBrowser, testURL);
  const view = await BrowserTestUtils.openNewForegroundTab(gBrowser, "about:spatial");
  try {
    const bc = source.linkedBrowser.browsingContext;
    const actor = bc.currentWindowGlobal.getActor("SpatialSource");
    const snap = await actor.sendQuery("Spatial:Snapshot");
    is(snap.title, "Spatial test page", "Gecko semantic extraction from a real tab");
    const layout = await actor.sendQuery("Spatial:Layout");
    ok(layout.width > 0 && layout.height > 0, "Computed Gecko layout bounds");
    ok(layout.links.some(l => l.url === "https://example.org/"), "Link coordinates retained");
    const revision = await actor.sendQuery("Spatial:Revision");
    await SpecialPowers.spawn(source.linkedBrowser, [], () => {
      content.document.getElementById("content").textContent = "Updated article.";
    });
    let observed = await actor.sendQuery("Spatial:Revision");
    for (let i = 0; i < 20 && observed.revision <= revision.revision; i++) {
      await new Promise(resolve => setTimeout(resolve, 50));
      observed = await actor.sendQuery("Spatial:Revision");
    }
    ok(observed.revision > revision.revision, "Mutation observer detects an actual DOM update");
    const updated = await actor.sendQuery("Spatial:Snapshot");
    ok(JSON.stringify(updated).includes("Updated article."), "Updated content is extracted");
    await actor.sendQuery("Spatial:WatchStop");
    const result = await SpecialPowers.spawn(view.linkedBrowser, [bc.id], async id => {
      const doc = content.document;
      return new Promise((resolve, reject) => {
        const key = "browser-chrome-test";
        const timeout = content.setTimeout(() => reject(new Error("Spatial actor response timeout")), 15000);
        function response(event) {
          const data = JSON.parse(event.detail);
          if (data.id !== key) return;
          doc.removeEventListener("Spatial:RPCResponse", response);
          content.clearTimeout(timeout);
          resolve(data.result);
        }
        doc.addEventListener("Spatial:RPCResponse", response);
        doc.dispatchEvent(new content.CustomEvent("Spatial:Capture", {detail: JSON.stringify({id:key,payload:{id,layout:false}})}));
      });
    });
    is(result.snapshot?.title, "Spatial test page", "Native about-page actor round trip");
    is(result.tabId, bc.id, "Capture is associated with the correct source tab");
  } finally {
    BrowserTestUtils.removeTab(view);
    BrowserTestUtils.removeTab(source);
    await SpecialPowers.popPrefEnv();
  }
});
