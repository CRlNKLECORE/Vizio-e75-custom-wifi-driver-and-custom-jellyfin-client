# Third-party code and licensing

This project integrates existing open-source software and relies on proprietary interfaces provided by the TV's installed firmware.

- Switchfin: https://github.com/dragonflylee/switchfin (recorded revision in the build notes).
- Linux kernel: https://git.kernel.org/pub/scm/linux/kernel/git/torvalds/linux.git (v3.10 reference).
- Realtek driver: https://github.com/RinCat/RTL88x2BU-Linux-Driver (recorded revision in Wi-Fi notes).
- DirectFB 1.4.2, Borealis, LunaSVG, PlutoVG, curl, OpenSSL and Zig: preserve notices and the exact license terms of the versions actually used.

No blanket license has been assigned to this reconstruction. Before public release, recover the actual upstream LICENSE/NOTICE files, confirm the ownership/license of the recovered integration files and include corresponding source and build scripts where required. In particular, a modified Linux kernel/driver or Switchfin distribution may carry copyleft obligations. Do not attach a permissive license to third-party code without checking its original license.

Firmware dumps, extracted proprietary shared libraries, stock app executables and private configuration are not bundled. Document hashes and interfaces instead, and obtain required firmware through lawful channels for the device being worked on.
