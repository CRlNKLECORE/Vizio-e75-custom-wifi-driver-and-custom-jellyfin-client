# I put Jellyfin on a Vizio that had absolutely no business running it

This started because the Wi-Fi on my Vizio E75-E1 was pretty terrible and there wasn't a Jellyfin app for the thing. I could have just bought a streaming box. That would have been the reasonable thing to do. Instead I ended up rooting the TV, rebuilding enough of its ancient Linux kernel ABI to make a USB Wi-Fi driver work, reverse engineering its native graphics and media interfaces, and porting Switchfin to it.

The funny part is that this thing already has a perfectly usable hardware video decoder and GPU. Getting access to those without fighting the entire operating system was the actual problem.

As of November 28, 2026, I can open the Apple TV tile with the regular remote and it launches my native Jellyfin client. It can log in, browse my library, play supported media through the TV's own decoder, and survive a cold boot. No external streaming box. No browser pretending to be a native application. No video encoding on the TV's CPU.

## What actually works

- Root SSH, including after unplugging and rebooting the TV.
- A Realtek RTL8822BU-family USB Wi-Fi adapter on a kernel from 2010s hell. The factory Wi-Fi remains available for management.
- A native ARMv7 C++ build of Switchfin using Borealis, EGL, GLES2 and the Mali GPU.
- Full-screen UI, navigation with the regular remote, on-screen keyboard, login and library browsing.
- Native hardware playback using the factory TMP media player. Play, pause, resume, seek, stop and reopen were tested.
- A persistent, reversible replacement for the Apple TV launcher. I confirmed this works after a cold reboot.

The media capabilities aren't unlimited. 4K H.264 gave me a black screen with working audio, and TrueHD gave me working video with no audio. 1080p H.264, AAC and AC3 worked in controlled tests, and I got a 4K HEVC HDR remux to display. The solution to unsupported formats is to normalize those files ahead of time, not to try to make an old Cortex-A9 encode 4K video.

## The hardware

| Item | What I have |
|---|---|
| TV | Vizio E75-E1, firmware 11.0.120.1-1 |
| SoC | Sigma Designs SX7 / TRIX-SX7 |
| CPU | ARMv7 Cortex-A9, four cores |
| Kernel | Linux 3.10.0 (vendor build) |
| Userspace | glibc 2.27, ARM hard-float |
| GPU / graphics | Mali-400, DirectFB 1.4.2, EGL/GLES2 |
| Display | 3840x2160 panel, 1920x1080 preferred graphics plane |
| USB Wi-Fi | Techkey-6B06, USB ID `0bda:b812`, `8812bu.ko` |

This is a record of work on one specific firmware and one TV I own. It is not a universal Vizio installer, and I haven't tested it on other models. The binary interfaces are firmware-specific. Don't flash the reconstructed kernel. It was reconstructed for building a module, not for running a television.

## The journey

| Part | What happened |
|---|---|
| [01: Root and firmware](docs/01-root.md) | Getting a real shell and making SSH survive a reboot |
| [02: Wi-Fi](docs/02-wifi.md) | Reconstructing the module ABI, fixing PIC, loading a Realtek driver |
| [03: Media research](docs/03-media-research.md) | Why decoding a frame and seeing it on the TV are two different things |
| [04: Graphics and remote](docs/04-graphics-input.md) | DirectFB, Borealis, EGL, and the issue of controlling SmartCast underneath my UI |
| [05: Native application admission](docs/05-app-lifecycle.md) | Why the Apple TV slot was the answer, and the actual renderer lifecycle |
| [06: Switchfin build](docs/06-switchfin.md) | The toolchain, dependencies, native port and source layout |
| [07: Playback](docs/07-playback.md) | TMP, HTTP, Switchfin integration, and the Back button |
| [08: Codec compatibility](docs/08-codecs.md) | What the TV actually played and what it didn't |
| [09: Persistence](docs/09-persistence.md) | A surprising amount of pain for a bind mount |
| [10: Remaining work](docs/10-status.md) | Things that still aren't fixed, and what I decided not to do |
| [Source map](docs/SOURCE-MAP.md) | Where the actual files and build inputs live |
| [Timeline](docs/TIMELINE.md) | The milestones and all the important failures in order |

## How the client works

```mermaid
flowchart TD
    A[SmartCast Apple TV tile] --> B[Registered launcher]
    B --> C[Managed ARM host]
    C --> D[Factory SDK application and display lifecycle]
    C --> E[Switchfin / Borealis UI module]
    D --> F[Mali EGL graphics plane]
    E --> G[Serialized playback worker]
    G --> H[Native TMP C transport]
    H --> I[Factory media services / Sigma decoder]
    E --> J[Jellyfin API]
    I --> K[Panel and audio]
    F --> K
```

I'm deliberately leaving the TV's kernel, panel management, video pipeline and normal application manager in charge of the actual hardware. This is a native client port, not an entire replacement OS. A small boot task reapplies the launcher mount once the original application manager is ready.

## Source and reproducibility

This repository reconstruction includes original source fragments recovered from my build commands, not a pretend implementation of the whole port. See `src/recovered/` for those files and their provenance. The final release source, upstream patches, driver configuration and build wrappers live in my original WSL workspaces. `tools/collect-workspace.py` collects the exact files from those workspaces into a **local review directory** without changing the originals. The source map says what is still missing here. Until those files have been imported and reviewed, this isn't a standalone buildable release.

I am not including private SSH material, Wi-Fi credentials, Jellyfin tokens, full runtime logs, proprietary firmware images or extracted vendor executables. The driver and client rely on upstream code and the installed firmware; preserve all relevant upstream license notices when importing their changes. See [third-party notes](THIRD_PARTY.md).

If you're trying to reproduce this on a different set, start with the hardware and ABI research, not the boot scripts. A failed experiment is a lot less annoying than a bricked television.
