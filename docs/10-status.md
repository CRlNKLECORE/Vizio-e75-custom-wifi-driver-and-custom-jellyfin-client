# 10. What's left

The basic goal is done. I have a native Jellyfin application that launches from SmartCast and survived a cold boot. It's not a product release yet.

The codec issue is real, and offline conversion is the path I'm choosing instead of replacing the entire operating system. LibreELEC, CoreELEC, Android TV and webOS would all need real support for the Sigma video pipeline, panel and other hardware. Root access doesn't magically give another distribution drivers. That would be a monumental task for the small problem I'm trying to fix.

Things I still need to deal with:

- Full source import and an independently reproducible clean build. This reconstruction has selected original code, not all the local changes.
- Network reconnect, suspend and factory default-route timing. A later boot showed the Realtek path could fail when the factory route wasn't ready.
- All playback controls, subtitle selection, audio track selection, EOF handling and cleanup. The native MPVCore shim only implements a subset of upstream mpv behavior.
- Real codec capability negotiation. An unrestricted direct-play profile proved the TV's limitations; it isn't the final supported profile.
- More testing of HDR metadata, actual multichannel output, seek accuracy, remote event leakage and long sessions.
- Review of TLS and credential handling, including media URL tokens, before publishing anything intended for other networks.
- SmartCast ad blocking. I investigated hosts-file binding/resolver behavior later on; ads were still present in the last recovered report. I am not claiming an ad-free factory home screen.

A new OS, a new kernel, custom demuxing and reverse engineering every private API aren't prerequisites for what already works. If something is already implemented in the factory media service, I'm going to use it.
