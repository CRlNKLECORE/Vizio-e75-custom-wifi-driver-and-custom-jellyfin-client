# 01. Getting root

The first problem was that the TV wasn't really a computer I could administer, despite the fact that it is very much a Linux computer. I wanted a proper shell, not another REST API experiment.

I started with an E75-E1 running firmware `11.0.120.1-1`, API `2.3.0-2125.0003`, and Conjure `SX7A-4.6.419.12`. The official update archive I examined was [MG215 firmware](https://cdn.vizio.com/misc/FW/MG215/11.0.120.1-1MG215.zip). It contained a UTV file and update logic. The extraction work identified 182 records and MG215 identifiers `0x199D` / `0x0215`. The available `unixtract` support wasn't sufficient to decrypt the payload. I wasn't going to spend forever on the update container if I could obtain evidence from the running TV instead.

Root access was eventually obtained through the USB CGI route on my own TV. By November 5, key-only Dropbear SSH on port 2225 was working with `uid=0`, including a reboot with the USB device removed. The initial root transcript and exact bootstrap source are not in this reconstruction. I am documenting the result rather than inventing a supposedly working exploit or distributing a payload I haven't recovered.

The lasting architecture was a boot hook in the existing console initialization chain: `console_onoff` from init, `/system/bin/run_console_onoff.sh`, and a persistent local startup script under `/data/vizio-ssh/`. That arrangement became useful again when I added Realtek Wi-Fi and then Jellyfin. The factory system partition was left alone during those later modifications.

## What I learned about the platform

- Linux `3.10.0` with a vendor Sigma kernel, little-endian ARMv7.
- Ordinary application binaries target ARM hard-float glibc; the kernel module toolchain is a different problem.
- `/data` is ext4 persistent storage; `/tmp` is a small tmpfs. A bind mount is not persistent merely because its backing file is.
- The vendor shell/tools are missing features I would normally take for granted. A tool existing does not mean it behaves like GNU coreutils. Some stock executables needed the firmware library path.

For routine read-only diagnostics on an already rooted TV, I used a command shaped like this (set the host and key locally):

```sh
ssh -T -o BatchMode=yes -o IdentitiesOnly=yes -p 2225 \
    -i "$TV_SSH_KEY" "root@$TV_HOST" '
export LD_LIBRARY_PATH=/system/lib:/system/vendor/lib:/vendor/lib:/lib:/usr/lib
uname -a
id
cat /proc/mounts
'
```

I kept access on the factory network when working on the new Wi-Fi interface. Having a second path to a machine you're messing with is rather important.

The exact original rooting procedure and source remain a gap in this archive. The firmware/container and root milestones come from the recovered November 4–5 conversation history; the later handoffs independently establish the rooted environment and boot chain. No firmware binary or credentials are included.
