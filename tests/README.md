# Tests

The original tests were performed on a physical E75-E1. See the timeline and codec matrix for observed results. No TV access is provided by this repository. The recovered source fragments are not a complete portable build.

For local syntax checks (no TV access):

```sh
python3 -m py_compile tools/collect-workspace.py src/recovered/probes/step220-fixture-server.py
sh -n src/recovered/boot/start-jellyfin-243a.sh
cc -std=gnu11 -Wall -Wextra -Werror -fsyntax-only src/recovered/transport/native-tmp-222.c
```

For a real release, verify the exact final source files and recorded hashes, rebuild with the pinned toolchain, inspect ELF dependencies/relocations, then run controlled playback and cold-boot tests on the matching owned hardware. Do not treat a successful syntax check as a tested ARM build or device deployment.

Reconstruction checks performed: the three syntax checks above passed; a disposable collector fixture correctly copied ordinary C source, quarantined a hardcoded private IPv4 address, skipped a symlink, and reported absent workspace files. The port itself was not rebuilt in this environment.
