# 07. Actual media playback

The whole point of this was to play movies. I had already spent a ridiculous amount of time making pixels appear on a TV. Fortunately the factory URL player turned out to do what I needed once the app had the correct video resource.

## The TMP interface

`/system/lib/libtplftmplayerClient.so` was the high-level player. The observed firmware SHA-256 was `707ddb682e0b7c3988a1cc369f1cc5f8198aa93b25c84c81c37eb7c36527def4`.

| Export | Observed argument contract |
|---|---|
| `Tplf_TMP_Init` | `(int argc, char **argv)` |
| `Tplf_TMP_Exit` | `(void)` |
| `Tplf_TMP_Open` | `(uint32_t context, const char *uri)` |
| `Tplf_TMP_Play`, `Stop`, `Close`, `Pause` | `(uint32_t context)` |
| `Tplf_TMP_GetCurPosMS` | `(uint32_t context, uint64_t *out)` |
| `Tplf_TMP_GetDuration` | `(uint32_t context, uint32_t *out)` (seconds) |
| `Tplf_TMP_Seek` | `(uint32_t context, uint32_t seconds)` |

These are from the tested firmware, not a portable public API. I used context 0. `GetDuration` returned seconds while position returned milliseconds, because apparently consistency would have been too easy. `SeekMS` wasn't validated.

Step 218 finally played a known H.264/AAC local fixture with visible picture and audible sound in the managed host. Step 219 got a transparent graphics overlay over the video. Step 220 tried an SSH reverse tunnel for HTTP and failed; Step 220a used a small local HTTP range server and playback worked. Step 221 got pause/resume/seek working, although forward seek wasn't exact.

The Step 222 transport (`src/recovered/transport/`) wraps the verified exports through a C ABI. It validates admission, serializes lifecycle at the caller, tracks idle/opening/playing/paused/failed states, guards returned values and refuses to treat a failed cleanup as an ordinary reusable state. No URLs or credentials are logged by the transport. The Step 223 Switchfin worker (`src/recovered/switchfin/`) owns that transport on one thread and queues commands, tracks playback generations and pumps notices back to the UI. It isn't a replacement for every libmpv feature.

Step 224 integrated the actual Switchfin player view. It initially treated a uniform transparent frame as an error. A transparent overlay can be exactly what the video player needs. Steps 224a/225 corrected this and two consecutive playback sessions worked, including stop/reopen. Step 226 restored the factory launcher after testing.

## HTTP authentication was annoying

The TMP API has functions to append and remove HTTP headers. They returned success, but the synthetic test server still got unauthenticated requests and returned 401. Changing the installation order in Steps 227/228 did not fix that. The working local Jellyfin client used an authenticated media URL instead. This is a trade-off: query credentials must never be printed or committed, and HTTP is suitable only for a trusted isolated network. The app's static URL path and library negotiation need a proper review before calling the client production-ready.

Step 229 used a narrow direct-play profile and failed on real media. Step 230 widened the profile and played original streams, exposing the actual codec limits of the TV rather than automatically asking my slow server to transcode everything. That was diagnostic, not proof that every codec is supported.

## The Back button

Step 230 physically worked except for Back. The SDK key events didn't deliver Back the same way as directions/OK. Step 231 inspected the real remote through DirectFB, and Step 233 added a narrowly scoped fallback for symbol `0x00100024`, mapping press/release to Borealis `BUTTON_B` (bit 5). The user-facing result was a working Back button. The final release uses the normal managed app, not the earlier uncontrolled overlay.

The known-good release is Step 233 (`build/native-player-233/` on my workstation). The runtime bundle includes `vizio-managed-host-181`, `libvizio-managed-ui-181.so` and `libmanaged-sdk-callbacks-164.so` plus resources and dependencies. The filenames are historical; the release is not Step 181. See the source map for the exact files needed to reproduce it.
