# 02. Making the Wi-Fi not suck

The internal Wi-Fi was getting about 40–56 Mbps in the tests I ran. That's fine until you try to play a high-bitrate 4K remux. I already had a Techkey-6B06 USB adapter, so naturally I wanted to make it work instead of buying another device.

The USB device enumerated as `0bda:b812`, RTL8822BU family. It showed up at USB high-speed (480 Mbps signaling), but nothing bound to it. The TV's actual factory radio was Broadcom `bcmdhd` despite the somewhat misleading `mlan0` interface name.

## Rebuilding the ABI, not the kernel

I couldn't find the exact vendor source. The kernel is `3.10.0`, SMP, module unloading and modversions enabled. I used upstream Linux v3.10 (`8bb495e3`) as an external-module build tree, Android 3.10 trees as reference, and [RinCat's RTL88x2BU driver](https://github.com/RinCat/RTL88x2BU-Linux-Driver) at observed commit prefix `465ae7c`.

The stock Broadcom module still had DWARF, which was a massive help. I recovered the boot/kernel data and compared structure layouts, then extracted the actual symbol-version CRC tables from the kernel. The cross-check against 338 known stock module imports had zero CRC mismatches. In total I recovered 5,783 core CRCs and 177 wireless-module export pairs. That doesn't mean the replacement kernel tree is suitable for booting; it means I had evidence for building an external module.

I used `pahole`, `genksyms`, GNU binutils, Python and an external probe module to compare actual layouts. Initial independent CRC comparison was 40/269. After two missing fields it was 83/269, with all 38 sampled USB CRCs matching and none of the 50 sampled skb CRCs matching. So much for simply throwing a stock header tree at it.

The missing config options included the actual five cgroup controllers, mesh networking, IPv6 privacy/router options and multiple routing tables. The final ABI-only header changes were seven members across six files:

| Header | Change |
|---|---|
| `include/linux/cred.h` | `cap_ambient` after `cap_bset` |
| `include/linux/mm_types.h` | `anon_name` in the VMA shared union |
| `include/linux/cgroup.h` | `allow_attach` before `can_attach` |
| `include/linux/ipv6.h` | `accept_ra_rt_table` before `proxy_ndp` |
| `include/net/netns/ipv4.h` | `sysctl_fwmark_reflect`, `sysctl_tcp_fwmark_accept` |
| `include/net/netns/ipv6.h` | `fwmark_reflect` in the sysctl struct |

22 primary structure layouts matched at an intermediate stage. Examples: `net_device` 1280 bytes, `sk_buff` 192, `wiphy` 608, `module` 336, `usb_device` 744. I still had to check the driver's actual imports rather than treating the layout sample as proof of everything.

| Representative symbol | Independently matched CRC |
|---|---|
| `module_layout` | `0e7f33e8` |
| `__alloc_skb` | `06217064` |
| `register_netdev` | `f8451e9a` |
| `wiphy_register` | `0ff87683` |
| `usb_submit_urb` | `6bc08edb` |

## Compiling the module

Modern GCC tripped over old compiler headers and dtc's `yylloc`. I used Android GCC 4.9 from tag `android-7.1.2_r39` (compiler date 20150123, matching the stock Broadcom module). `HOSTCFLAGS=-fcommon` fixed the host-side modern compiler issue. The first Realtek build produced GOT relocations; the old kernel loader wasn't built for those. Explicitly disabling PIC/PIE reduced undefined imports from 171 to 170.

This was the successful offline inspection build (Step 55), not the entire final build procedure. The exact reconstructed `.config`, header diff and stock-version table from the later successful build are needed; see the source map.

```sh
cd ~/vizio-wifi/realtek
make -C ~/vizio-wifi/linux-vanilla M="$PWD" ARCH=arm \
  CROSS_COMPILE="$HOME/vizio-wifi/toolchains/arm-gcc49/bin/arm-linux-androideabi-" \
  HOSTCFLAGS="-O2 -fcommon" KCFLAGS="-fno-pic -fno-pie" \
  CFLAGS_MODULE="-fno-pic -fno-pie" LOCALVERSION= \
  CONFIG_RTL8822BU=m CONFIG_RTL8822B=y CONFIG_USB_HCI=y \
  CONFIG_PLATFORM_I386_PC=y CONFIG_MP_INCLUDED=n CONFIG_BT_COEXIST=n \
  CONFIG_BR_EXT=n CONFIG_WIFI_MONITOR=n CONFIG_PROC_DEBUG=n \
  -j"$(nproc)" modules
```

The resulting `8812bu.ko` had the expected `3.10.0 SMP mod_unload modversions ARMv7 p2v8` vermagic, ARM EABI5 and no GOT relocations. The generic driver platform flag above is not the actual target architecture; Kbuild sets ARM. Stock CRC extraction and independent header verification are two different checks. Don't copy a CRC table and call that ABI verification.

## Getting it on the network

The later validated module was loaded, and the interface bound as `wlan0`. I kept the factory default route on `mlan0`, and gave Jellyfin a dedicated host route over the Realtek adapter. That way I could still SSH in without depending on my own driver.

The final architecture used `/data/vizio-wifi/` for the module, WPA configuration, DHCP hook, a small native host-route utility, startup script and boot log. Stock DHCP clients were observed on both interfaces. I did not replace the whole network manager. The initial boot hook failed because the vendor shell didn't understand symbolic `HUP`; numeric signal `1` worked. After the correction, the adapter initialized from a cold boot, and a native HTTP probe to Jellyfin confirmed the Realtek source address and HTTP 200.

| Measurement | Result |
|---|---:|
| Stock 5 GHz TCP | ~40–56 Mbps |
| Realtek TCP sustained (earlier manual test) | ~171 Mbps |
| Realtek TCP peak (earlier manual test) | ~192 Mbps |
| Negotiated Realtek PHY | 867 Mbps |

867 Mbps is a link rate, not what I measured transferring data. Lease renewal, reconnection, and unplug recovery weren't fully tested. A later cold boot during the Jellyfin installation logged `Factory default route missing`, so the Wi-Fi startup isn't something I'd call universally reliable yet.

Source inputs and boot scripts: see [source map](SOURCE-MAP.md). No WPA config or stock module binaries are included here.
