# 06. Building an actual Jellyfin client

At this point I had enough of the native platform working that there was no reason to keep building mock UIs. I ported Switchfin itself.

## Pinned build inputs

| Component | Recorded revision |
|---|---|
| Switchfin | `f2f43e0094fdaf33820d3629721fd92ec8054a84` |
| Borealis fork | `82327fea7aa3c8fdadb50174f50747272ab9bbfe`, branch switchfin |
| LunaSVG | `2970a88f0823618ba6ce75226da2de1389509054` |
| DirectFB reference headers | 1.4.2 |
| Zig | 0.15.2 |
| OpenSSL | 3.5.9 (recorded build) |
| curl | 8.23.0 (recorded build) |

The stock curl 7.50.3 was useful for local probes but didn't provide the modern WebSocket APIs needed by the upstream client. I built the newer dependencies statically and kept TLS peer/host checking enabled. The dependency test proved HTTP and the relevant protocol support; it wasn't a comprehensive TLS/WebSocket integration test.

The target is `arm-linux.3.10.0-gnueabihf.2.27`, `-mcpu=cortex_a9`. The Zig wrappers are `ports/vizio/bin/arm-cc` and `arm-cxx`. The application is compiled with C++17, PIC, `PLATFORM_VIZIO`, GLES2 and a private C++ runtime. The shared UI module exports only `vizio_managed_ui_run`. The host and vendor SDK callback adapter are separate from it.

The first full build ran into C11 `threads.h` assumptions in PlutoVG on glibc 2.27. A recursive pthread mutex and corrected CMake detection solved that. I also had to remove an unsupported linker flag and explicitly verify no TEXTREL or unexpected RPATH/RUNPATH. The first link needed native replacements for the old mpv and video-profile contracts, and a desktop-only helper. This is not a build of upstream Switchfin with one `#define` changed.

```sh
# In my original workspace, after the pinned dependencies and patches exist:
cmake --build build/switchfin-arm-201 --target switchfin-managed-202 -j4
```

This is the historical build invocation, not a standalone build command for this partial repo. See [source map](SOURCE-MAP.md) to recover the actual source and wrappers.

The application package kept the original Borealis and Switchfin resources, including the fonts, XML, translations and icons. The UI module runs from the bundle directory; resources are relative to it. The config path is `/data/vizio-jellyfin-dev/config`. I removed telemetry and raw input logs, including anything that might expose credentials when using the on-screen keyboard.

Step 209 physically verified the full UI, directional navigation, OK and IME. Step 211 moved toward an unlimited runtime. Step 210 identified the factory package format (4096-byte header, squashfs payload), and subsequent investigation showed that rebuilding a package was not the same thing as having a supported installer accept it. I did not need to change the factory package or bypass its validation for the final solution.

Step 217 was the first actual login/library success in the integrated application. It still had a playback stub at that stage. The next job was the media backend.
