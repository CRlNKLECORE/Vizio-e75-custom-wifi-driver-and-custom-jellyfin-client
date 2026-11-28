# Where this reconstruction came from

The documentation was reconstructed from the project conversations, supplied terminal logs and the following recovered handoff documents. Each handoff is a snapshot at its indicated step; pending experiments are not automatically successes.

| Original evidence | Used for |
|---|---|
| November 4–5 root conversation (retrieved milestones) | Firmware, USB root and SSH persistence; original full transcript not recovered |
| `vizio-e75-e1-realtek-wifi-handoff.md` | Kernel ABI reconstruction and Step 55 build |
| `vizio-jellyfin-handoff.md` | Initial media research through Step 14 |
| `vizio-jellyfin-handoff-step88m.md` | Driver and boot state, media and application research |
| `vizio-jellyfin-handoff-step113.md` | Realtek verification, graphics and networking |
| `vizio-jellyfin-handoff-step157.md` | Remote input and registered launch path |
| `vizio-jellyfin-handoff-step211.md` | SDK/graphics integration, dependencies, full UI and package research |
| `vizio-jellyfin(1).zip` | Earlier research archive, 95 entries including directory; reports, not the final source tree |
| `native-media-research-212.tar.gz` | Media research report archive, not a dependency bundle |
| Nov 28 pasted build commands 05:31:35, 05:57:49, 05:59:20, 06:00:56, 06:07:19, 06:09:39, 06:44:49 (UTC filenames) | Actual heredoc source recovery for the media, overlay, range HTTP, transport, worker and input experiments |
| Codec fixture and diagnostic reports, Step 238a/239 conversation | Observed test matrix and limits |
| Step 241–244 terminal output and confirmation | Final persistence, failures and verified cold-boot result |

Original reports are not automatically published: many contain private network details, commands and/or raw logs. The archive is curated rather than a dump of every terminal session. Exact original code still on the workstation must be imported for completeness. The README and engineering notes are first-person narrative, not literal quotations from the user or a fabricated continuous transcript.
