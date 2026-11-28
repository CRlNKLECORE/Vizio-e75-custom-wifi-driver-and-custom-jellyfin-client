# 09. Making a bind mount persist should not have been this annoying

By this point the port worked. The Apple TV tile launched it, but only until the TV rebooted. The actual application was already under `/data/jf-media-233`, so the only thing disappearing was the mount over the launcher.

I reused the existing `/data/vizio-ssh/start-ssh.sh` boot chain. The final design keeps the original factory launcher and the verified Step 233 launcher as local references under `/data/vizio-jellyfin-boot/`. A bounded boot worker waits for the app manager to be idle, checks the original launcher and the required bundle files, then mounts the working script over the registered entry. The existing factory Apple TV squashfs and package pointers are untouched.

## This took more attempts than it should have

| Step | What happened |
|---|---|
| 241 | Verified release files and manually restored the launcher. |
| 242 | Copied persistent files but the first restoration test failed. Vendor `cmp` rejected `-s`. Hook never installed. |
| 242a/b | After an abrupt power cycle, all three new scripts existed with zero bytes. Original SSH and factory launcher still matched. |
| 242c | Repaired files with explicit `sync`, staged/renamed, checked SHA-256 from WSL. Plain vendor `cmp` returned success for different files. |
| 242d | Replaced `cmp` with nonempty text comparisons and a sentinel to preserve trailing newlines. Tested equal/different/missing files, actual restore and repeated restore. Installed hook and verified backup. |
| 243 | Hook ran at uptime 5.93 seconds. `/tmp/amapp_info` didn't exist yet; the restoration script exited 1. All files survived the reboot. |
| 243a | Explicit readiness check, shell pattern matching, retry on transient state and a longer bounded wait. Live restore succeeded. |
| 244 | Cold boot passed. I confirmed the corrected installation works. |

The zero-length files are consistent with unflushed ext4 delayed allocation after a hard power cut, but I didn't independently establish the exact cause. `sync` plus staged writes and verification fixed the observed failure. The exact failing branch in the first boot worker wasn't logged; the readiness check fixed the observed symptom. The vendor `cmp` was demonstrably unreliable, not just incompatible with one GNU flag.

The boot worker exits after a successful mount. It's not a permanent polling daemon. It checks the disable sentinel `/data/vizio-jellyfin-boot/disabled` to skip future boot activation. That sentinel doesn't remove an active bind mount; a reboot is required for the original factory behavior. The prior startup script was preserved as `start-ssh.sh.pre-jellyfin`. Don't replace or overwrite someone's startup script based on a reference from a different set.

The final restored launcher hash is `b2d7dabb239ee28e627f9e574911591dbaddae79ee1b3fed61b368e200ba8f75`. The factory launcher hash is `3039853a70531bcf58b62d6c254c0df21e514c2627b8a311ef42597e6ad70aa3`. The exact 3677-byte Step 243a worker is reconstructed from the original script and recorded patches in `src/recovered/boot/start-jellyfin-243a.sh`. The final installed launcher and exact merged startup hook still need to be imported from the workstation. I confirmed the final cold boot myself; the final terminal transcript isn't present in this reconstruction.

This is not a fresh install guide. The boot worker assumes a previously rooted, provisioned TV with the matching release and factory reference. Review it against the actual firmware, recovery access and application state before using it.
