# HyperSpace — native Firefox derivative development branch (0.6)

This branch imports the cumulative 0.5 browser component and Windows OpenXR composition-layer presenter directly into the Firefox source tree. No extension is required. The upstream main branch is preserved.

- Firefox base: 931381b1133c7a436c9a9c63fb8d6fd100f65b51
- OpenXR SDK: 24a1f2b92d212501a2b1b8d30ffd53abf55fcfa8
- Browser entry: about:spatial, automatically opened in the first nonprivate window unless disabled.
- The initial scene is a labeled, abbreviated offline Wikipedia demonstration, not a live page.
- Read-only semantic capture, bounded source-layout capture, link navigation and opt-in same-document mutation refresh.
- World-space OpenXR quad layers, D3D11 textures, basic controller ray hit selection, active runtime discovery. The presenter is a browser-owned native process, not an in-process WebXR backend.
- OpenXR session behavior, Gecko integration and Windows compilation remain unverified. Never use this experimental browser for passwords or sensitive content; capture files can remain after crashes.
- Source mode refuses forms, editable content, frames, canvas and video. Live mode is throttled, not continuous streaming. Full CSS-derived 3D geometry is pending.

## Windows x64 build

In MozillaBuild, install Firefox build dependencies according to https://source.firefox.dev/docs/contributing/contribution_quickref.html and copy mozconfig.hyperspace to mozconfig. Run ./mach bootstrap and ./mach build. Use a dedicated disposable profile. The custom branding replaces text in the unofficial branding directory; icons and installer branding require review.

Clone KhronosGroup/OpenXR-SDK beside the Firefox repository, check out the locked revision, then run hyperspace-native/build_windows.ps1 from a Visual Studio developer PowerShell with -Workspace pointing to the parent directory containing both repositories. The script installs the native presenter and runtime loader into obj-hyperspace/dist/bin. Use the system-selected OpenXR runtime (Meta Link, SteamVR or other compatible PCVR runtime). Launch with ./mach run -- -P. Disable startup and VR with browser.spatial.startup.enabled and browser.spatial.xr.enabled.

## Verification

Run the portable C++ ray/grid tests in hyperspace-native/tests and Node .mjs tests in that directory. Actual Firefox mochitest: ./mach mochitest browser/components/spatial/tests/browser_spatial_capture.js. These tests have passed in the earlier 0.5 local harness; this GitHub branch must be tested independently.

## License

HyperSpace source changes are MPL-2.0. Respect the upstream Firefox and Khronos SDK licenses. The demonstration fixture is paraphrased and attributed to Wikipedia contributors, CC BY-SA 4.0: https://en.wikipedia.org/wiki/Cheeseburger .

## Native stabilization update

- Windows SDK font macro collision repaired. The initial Windows SDK build succeeded; the application build is being revalidated.
- Left thumbstick/trackpad provides discrete directional movement with a neutral-zone hysteresis. Reading mode moves horizontally; source layout navigates rows and columns without wrapping. Actual bindings must still be tested with hardware.
- CI runs the native executable with --self-test after copying the loader. This is a process and geometry smoke test, not headset validation.
- Full Firefox build can be requested by the [build-gecko] marker in a development commit. The job may fail on hosted runner capacity; the source build uses the MozillaBuild toolchain.

## 0.7 headset browser chrome

A dedicated foreground OpenXR quad presents six browser-owned controls: Back, Forward, Refresh, Recenter, Layout and Live toggle. A reserved hit index 80 distinguishes the control surface from document links. A layer is reserved when the runtime supports multiple layers, and the renderer retains the existing one-layer fallback. This is source code and requires native/hardware verification. No virtual keyboard yet.

## 0.8 address entry

Native OpenXR address keyboard with bounded edit buffer, controller hit testing, submit/cancel, HTTP(S)-only URL normalization and token-bound navigation. This is a URL-only keyboard; arbitrary webpage forms, full tab management, physical headset tests, and mesh rendering are not implemented. The latest native source requires CI revalidation.

### Geometry and event hardening

The address and selection event streams are deduplicated independently. A portable CSS box mesh compiler emits 24 vertices and 36 indices per bounded extruded box, with UVs and nesting-based depth. It is a standalone geometry foundation, not yet linked to a D3D11 projection-layer renderer. The existing composition-layer presenter is unchanged in this respect.
