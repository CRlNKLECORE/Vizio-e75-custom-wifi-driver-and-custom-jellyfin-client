# Timeline / notebook index

This is the reconstructed milestone history, not a claim that every numbered experiment succeeded. Step numbers come from the actual working notes and terminal output. Gaps mean I don't have the exact transcript in this archive.

| Date / step | Result |
|---|---|
| Nov 4–5 | Firmware container investigation; USB root; persistent SSH verified after reboot |
| Nov 27, Wi-Fi 1–55 | USB enumeration, kernel evidence, ABI reconstruction, driver build, PIC correction |
| 56 onward | Driver import/version validation, actual module loading and network bring-up in later history; exact intervening transcripts incomplete |
| Media 1–14 | Legacy TMP and modern Cobalt/TDP investigation |
| ~15–48 | VSMedia lifecycle, clear H.264 decoding, display counters; no standalone picture proved; factory app discovery |
| 58–78 | Native media glue, resource ownership and registration research; no new registry entry deployed |
| 88d–88m | Realtek persistent files, numeric-trap fix, cold boot, cooperative DHCP/host route |
| 89–91 | Native TCP/curl HTTP 200 over Realtek; modern `setsockopt` ABI issue fixed for probe |
| 92–98 | DirectFB splash, text, public Jellyfin server info |
| 99–112 | Switchfin/Borealis pivot, C++17, Mali EGL, NanoVG, visible demo |
| 113–129 | Full-screen work, DirectFB remote, directional navigation mapping |
| 130–143 | Focus/overlay/remote launch investigation; controlling SmartCast underneath remained a problem |
| 144–145 | Factory Apple TV launch witness, mount/restore |
| 150–153 | Partner-only SDK probes failed resource admission |
| 154–156 | Registered outer launch path, successful managed admission, restoration |
| 157–199 | Managed callback bridge, EGL geometry/context ordering, full-screen Borealis verification and baseline preservation |
| 200–202 | LunaSVG/PlutoVG, OpenSSL, curl, Switchfin compile and UI module link |
| 205–209 | Managed SDK key events, keyboard, full native UI |
| 210–213 | Package layout research, unlimited runtime and local staging; factory package not replaced |
| 214–217 | Video resource callback work, actual app login and library UI |
| 218–221 | Visible local playback, transparent overlay, range HTTP, transport controls |
| 222–226 | Native C transport, C++ worker, actual player view integration, repeat playback and restoration |
| 227–228 | Synthetic auth HTTP header experiments; headers returned success but were not sent |
| 229–230 | Profile experiments, actual original media playback, working UI except Back |
| 231–233 | Back input discovery/fix; known-good release |
| 235–239 | Codec disassembly, controlled test matrix and diagnostics |
| 241 | Manual restoration of working release |
| 242–242d | Failed persistence attempts, zero-length files, broken vendor cmp, verified startup install |
| 243–244 | Boot readiness correction, cold-boot verification success |
| Nov 28 | Offline GPU media sweep planned, not yet implemented |

The earlier handoffs were written before their respective next step ran. Their pending items aren't automatically facts. Later terminal results and physical observations take precedence.
