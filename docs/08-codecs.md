# 08. Turns out the TV has limitations

Some of my library played beautifully and some of it didn't. Instead of guessing whether it was Jellyfin, the network, the demuxer or the decoder, I generated small controlled fixtures and played them directly on the TV.

The Step 237 fixtures were eight seconds, 24 fps, generated H.264 video, with AAC stereo, AC3 5.1 or TrueHD 5.1. The 4K MP4 and MKV had the same video/audio streams; the latter was a remux. `ffprobe` reported Constrained Baseline despite requesting High with the ultrafast preset. That's important for interpreting the test.

| Video | Audio | Container | Physical result |
|---|---|---|---|
| 1080p H.264 | AAC stereo | MP4 | Video and audio |
| 2160p H.264 | AAC stereo | MP4 | Black screen, audio |
| 2160p H.264 | AAC stereo | MKV | Black screen, audio |
| 1080p H.264 | AC3 5.1 | MKV | Video and audio |
| 1080p H.264 | TrueHD 5.1 | MKV | Video, no audio |

Every transport operation returned success and playback position advanced in all five tests. That didn't mean the picture and sound were there. The physical results mattered. The full matrix succeeded, but restoration of the normal launcher at the end did not complete until the later manual restore.

Real media agreed: a 4K H.264 episode with AC3 had black video, and a 4K HEVC Main10 HDR remux with TrueHD had visible video but no sound. The H.264 fixtures also differed in bitrate and level between 1080p and 4K, so I haven't proved the exact silicon limit in isolation. Factory capability-check disassembly contains a relevant H.264 level check; that isn't by itself a universal limit for every product and path.

## What I'm doing about it

The current plan is to leave compatible video alone, add AC3 compatibility tracks without deleting original audio, and convert incompatible 4K H.264 to HEVC offline on my desktop GPU. A mathematically lossless encode might be huge or unsupported. I want to compare samples before doing mass video encoding. Remuxing and copying streams are lossless; lossy re-encoding isn't, even if I can't see the difference.

The TV uses conventional ARC, not eARC. AC3 5.1 is a useful target. Audible AC3 doesn't by itself prove every channel reaches the receiver, and HDR/Dolby Vision preservation wasn't comprehensively validated. I also haven't verified all HEVC profiles, DTS variants or subtitles.

The proposed on-demand media sweep is separate from this port and wasn't implemented in the recovered history. It should be initiated by the workstation, preserve torrent hardlinks and original files, and avoid making the media server connect to the management plane. No need to deploy an entire permanent encoding cluster for this.
