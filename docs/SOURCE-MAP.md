# Source map and reproducibility status

There are two different things here: source recovered directly from historical commands, and source still on the original workstation. Do not treat an earlier experimental source file as the last deployed release.

## Included source

| File under `src/recovered/` | What it is |
|---|---|
| `transport/native-tmp-222.h` / `.c` | Original Step 222 native C player transport, extracted verbatim from the recorded build command |
| `switchfin/native-player-202.cpp` | Original Step 223 worker implementation (the filename was retained from Step 202); not the final Step 230 variant |
| `probes/step215-media-probe.c` | Historical managed media probe; not the final player |
| `probes/step219-overlay-test.c` | Historical transparent overlay experiment |
| `probes/step220-fixture-server.py` | Historical synthetic range HTTP server from the failed reverse-tunnel experiment |
| `probes/step220a-fixture-http.c` | Historical local range HTTP test server |
| `probes/step231-input-probe.c` | Historical remote input diagnostic |
| `boot/start-jellyfin-243a.sh` | Reconstructed final worker using the original Step 242 source and recorded 242c/d and 243a edits; matches recorded 3677-byte length, actual device checksum not independently recovered here |

The probe files are historical source artifacts, not a recommended set of executables to run. Some require other headers or factory services. The worker assumes a provisioned TV. Nothing in this repository automatically installs or runs code on a television.

## Exact local source to import

The existing workspaces are authoritative. The source collector copies a review candidate under `local-import/`, records source paths, sizes, hashes, missing entries, and content requiring review. It does not access the TV or network, copy binaries or raw logs, change originals, commit, or publish. It rejects symlinks and known secret/config filenames. It is a conservative filter, **not** a complete secret scanner or license checker.

### `~/vizio-jellyfin`

| Source path | Role |
|---|---|
| `src/platform/vizio/managed-host-verified.c` | Known-good graphics/admission host, Step 199 |
| `src/platform/vizio/managed-video-verified.cpp` | Known-good EGL implementation, Step 199 |
| `src/platform/vizio/managed-ui-223.h` | Host/UI interface v4, media admission |
| `src/platform/vizio/native-tmp-222.{c,h}` | Native playback transport |
| `src/platform/vizio/managed-platform-207.cpp` | Managed platform / IME |
| `src/managed-sdk-callbacks-164.cpp`, `src/managed-sdk-callbacks-205.cpp` | Vendor C++ ABI callback bridge |
| `src/remote-listener-125.c`, `src/platform/vizio/interactive-native-window.c` | DirectFB remote event research |
| `src/native-media-probe.c`, `src/native-media-schemes.c`, `src/decoder-lifecycle.c`, `src/first-playback.c`, `src/vsmedia-loader.c`, `src/vsmedia-symbols.inc`, `src/display-probe.c` | Media discovery and diagnostics |
| `ports/vizio/bin/arm-cc`, `arm-cxx`, `ports/vizio/toolchain.cmake` | ARM userspace toolchain wrappers |
| `ports/vizio/borealis/` | Patched Borealis upstream fork (pinned revision; export reviewed diff) |
| `build/switchfin-port-src-201/` | Patched Switchfin sources, CMake and native entry/port files |
| `build/native-player-230/` | Actual player/profile/server-add/application/managed video/host release variants |
| `build/native-player-233/` | Final host, platform and main variants; do not confuse restored working sources with the release variants |
| `analysis/launcher-233.sh` | Exact known-good Apple TV slot launcher |
| `build/persistence-242/start-jellyfin-243a.sh` | Final verified boot worker |
| `analysis/native-player-233.sha256` | Private original build manifest (paths may identify the machine; review before publishing) |

Original `build/native-player-230` variant names: `native-player-230.cpp`, `player-view-230.cpp`, `server-add-230.cpp`, `main-230.cpp`, `application-230.cpp`, `managed-video-230.cpp`, `managed-host-230.c`. Step 233 changed `managed-host-233.c`, `managed-platform-233.cpp`, `main-233.cpp`; other pieces should be taken from the Step 230 release and the verified Step 222 transport. The temporary source swaps were restored after compiling, so the working tree may contain stale stubs. Collect release variants separately.

Do not publish factory launcher copies or the merged live SSH startup script without reviewing them. They may include factory environment values, key locations or other device-specific material. A clean patch that adds the reviewed boot task is preferable to a dump of the full startup script.

### `~/vizio-wifi`

| Source path | Role |
|---|---|
| `linux-vanilla/.config` | Reconstructed external module config, not a bootable board kernel |
| `linux-vanilla/` | Six patched headers; export actual Git diff |
| `realtek/` | Driver source and any local changes; export actual Git diff |
| `abi-probe/abi_probe.c`, `abi-probe/Makefile` | Structure layout probe |
| `realtek-route-test.c`, `realtek-route-jellyfin.c` | Native host-route helpers (local network values need parameters) |
| Original stock CRC tables and module metadata | Retain privately; document how generated. Do not publish vendor memory/address dumps or firmware binaries |
| Installed `/data/vizio-wifi/start-wifi.sh`, DHCP hook | Obtain the reviewed exact source from the original local script or owned TV; no credential-bearing WPA files |

The exact original USB root source/steps are missing from this reconstruction. The original startup logic should be reviewed and documented separately rather than guessed.

## How to import

```sh
python3 tools/collect-workspace.py
```

Use `--jellyfin` and `--wifi` for different workspace locations. Output is ignored by Git. Read `local-import/REPORT.md` and inspect `local-import/candidates/` before copying selected, reviewed files into tracked source directories. Fix hardcoded addresses, credential handling and release/build paths without silently changing the known-good source. Retain a provenance record for patches. Use `git status`, `git diff --cached` and a real secret scanner before the first push.

A clean rebuild needs pinned upstream source and licenses, vendor libraries/headers obtained from the matching owned firmware, the actual wrapper/toolchain settings, dependencies, graphics adapter, callback adapter, platform, application sources and release variant assembly. This repository does not claim to build the whole port until those pieces are recovered and tested.

The `patches/` directory also contains the two distinct recovered Step 195 geometry patches, with the duplicate upload omitted. These are historical alternatives, not a tested sequential patch set.
