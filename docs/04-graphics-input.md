# 04. I have pixels, now how do I make them useful?

Early graphics research used DirectFB directly. I could put a native Jellyfin splash on the display, render text and get actual server information over HTTP. That established a lot more than a successful `eglSwapBuffers` return value.

I initially considered recreating the Android TV interface in C. That sounded like a horrible way to spend my time once I found Switchfin, an existing C++ Jellyfin client using Borealis.

Steps 99–112 got a modern C++ runtime cross-compiled, Mali EGL/GLES2 working, NanoVG fonts and textures rendering, the Vizio native window adapter working and an original Borealis demo physically visible. Step 112 was a small 640x360 window. Full-screen rendering followed later. On this TV, 1920x1080 graphics allocation and 3840x2160 physical placement are not interchangeable.

## Remote input

The usual `/dev/input` path wasn't useful. The DirectFB global event buffer was. Step 125 proved a passive listener could read key press/release events. The class-1 event was 72 bytes in the observed ABI; word 1 was event type, word 3 contained repeat flags and word 8 the symbol. Some values:

| Key | Symbol |
|---|---|
| Up | `0x00100007` |
| Down | `0x00100006` |
| Left | `0x00100008` |
| Right | `0x00100009` |
| OK | `0x0010000b` |
| Back | `0x00100024` |
| Home | `0x00100028` |

Step 127 got OK/Back working, but directions didn't move focus. Borealis has both physical button directions and `BUTTON_NAV_*` directions. Mapping both in Step 129 fixed navigation.

There was a slightly larger issue: I was still controlling SmartCast underneath the overlay. Hitting OK could launch Disney Plus or Netflix. Asking the overlay for focus didn't fix that. A window that displays on top isn't necessarily the application's real foreground window.

That was the point where I stopped trying to make an overlay behave like an app and went after the normal app launch path. See [application lifecycle](05-app-lifecycle.md). The final input implementation uses the managed SDK for directions and OK and a narrowly scoped DirectFB Back fallback. Home remains under the system manager.
