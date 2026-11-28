# 03. There is a hardware decoder in here, surely I can use it

The TV already plays movies. It has a real hardware decoder. I was not about to write a software H.265 decoder for a Cortex-A9. The question was how the factory applications actually got to that decoder.

I went through stock applications, their loaded libraries, exported symbols, disassembly, native processes, resource lifecycle and clear-content test playback. There were two particularly useful paths.

| Path | What it does | Outcome |
|---|---|---|
| `libtplftmplayerClient.so` (TMP) | Native URL playback via factory service | Eventually used by the port |
| `libVSMedia.so` / `libSigmaMediaPipeline.so` | Lower-level decoder and pipeline | Accepted H.264 samples, but standalone display was not proved |
| Chromium / Cobalt media glue | Shows how factory apps configure native pipeline | Useful evidence, not a port by itself |
| GStreamer / MediaPlayerAPI | Backend demux and decoder plumbing | Useful evidence for format handling |

Early standalone TMP initialization and shutdown returned success. The scheme query returned mask `0x46`. I don't know what every bit means, and I'm not assigning names to them just because it would look nice in a table.

The low-level H.264 experiment submitted 75 access units, observed decoder statistics and an advancing clock. A display counter went 0, 1, 24, 49, 64 in one experiment. I still didn't see anything on the TV. A decoder accepting data is not the same thing as displaying it. This distinction ended up being important for pretty much the rest of the project.

The source files `src/first-playback.c`, `src/vsmedia-loader.c`, `src/vsmedia-symbols.inc`, `src/decoder-lifecycle.c`, `src/native-media-probe.c` and `src/native-media-schemes.c` were local experiments. The actual disassembly reports were saved under `back/` and `analysis/`. I am keeping vendor binaries out of the repo; hashes and local source names are more useful than a random firmware dump.

## The eventual answer

The factory application manager is responsible for granting the app access to video and graphics resources. I needed to make a legitimate managed app work first. At that point the simple high-level TMP path worked. It handled buffering, demux and playback for me. The lower-level VSMedia work remains interesting, but there's no reason to reinvent it unless TMP can't do something we need.

All playback experiments used clear content. No DRM implementation or key extraction was required.
