# RTS3903 OpenSource SDK (WIP)

Minimal open-source oriented SDK for Realtek RTS3903 (RLX4181/Taroko, MIPS32r1 LE) bring-up.

Goal: build and test OpenIPC-style components for RTS3903 without vendor IDEs:
- RSDK/uClibc toolchain (matches stock ABI)
- small userspace build (ipctool / busybox-style static tests)
- kernel bring-up (Linux 3.10.27 WIP, stock-kernel-compatible ABI)
- qemu-bench boot testing (no real camera flashing)

## Layout

- `scripts/env-rsdk-4.8.5.sh` — toolchain env (RSDK 4.8.5, uClibc 0.9.33, linux 3.10 headers)
- `scripts/build-ipctool.sh` — build OpenIPC ipctool for RTS3903
- `configs/` — kernel/board config notes
- `docs/` — hardware/boot notes from dumps and GPL bundles
- `overlay/` — minimal rootfs overlay (WIP)

## Quick start

```sh
source opensource-sdk/scripts/env-rsdk-4.8.5.sh
./opensource-sdk/scripts/build-ipctool.sh /path/to/OpenIPC-ipctool build-ipctool-rts3903
file build-ipctool-rts3903/ipctool
```

## Notes

- RTS3903 is MIPS32r1 (RLX4181). Avoid MIPS32r2-only binaries (`ipctool-mips32` SIGILL on RTS3903).
- Stock userspace ABI: uClibc 0.9.33, Linux 3.10.27.
- Real camera flashing is out of scope for automated tests; use qemu-bench first.
