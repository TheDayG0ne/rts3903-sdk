# Realtek RTS3903 (Taroko / RLX) SDK and toolchains

Toolchains and SDK materials for Realtek **RTS3903** IP-camera SoCs (Lexra/Taroko RLX4181, MIPS32r1, little-endian). Target boards: PS-Link PST-G90B / `P03RT2H1N-V1.1` (SC1245, 8 MB SPI NOR, 64 MB RAM) and other RTS3903N cameras.

> The tarball archives are published as [GitHub Release assets](../../releases). The unpacked toolchains and SDK are stored in this repository for browsing.

## Toolchains

| Directory | GCC | libc | Linux headers | Notes |
| --- | --- | --- | --- | --- |
| [`toolchains/rsdk-4.8.5-5281-EL-3.10-u0.9.33-m32fut-161202/`](toolchains/rsdk-4.8.5-5281-EL-3.10-u0.9.33-m32fut-161202/) | 4.8.5 (RSDK-4.8.5p1 Build 2521) | uClibc 0.9.33 | 3.10 | Matches stock RTS3903 firmware (kernel 3.10.27, uClibc 0.9.33) |
| [`toolchains/rsdk-6.4.1-5281-EL-4.9-u1.0-m32fut-180611/`](toolchains/rsdk-6.4.1-5281-EL-4.9-u1.0-m32fut-180611/) | 6.4.1 (RSDK-6.4.1 Build 3029) | uClibc-ng 1.0.x | 4.9 | Newer RSDK for the same 5281/RTS3903 target |

Both toolchains target `mips-linux-uclibc` (MIPS32r1 / RLX, `-mips32 -msoft-float`).

Release assets (SHA-256):
- `rsdk-4.8.5-5281-EL-3.10-u0.9.33-m32fut-161202.tar.gz` — `bc9dd52f341c855db3ce5fd43c22c81eb0f94069ba183de85806aa54e140929c`
- `rsdk-6.4.1-5281-EL-4.9-u1.0-m32fut-180611.tar.gz` — `fa850f4fb6e452d47be17cd00df8899d65fc525634e9e6c5b9b8d56e75158e4c`

## SDK (librtscamkit / RTS3903N)

[`sdk/rts3903n/`](sdk/rts3903n/) contains RTS3903N userspace SDK headers and prebuilt shared libraries (from the Yi-RTS3903N RTSP server project):

- `sdk/rts3903n/headers/` — `rts*.h`, `rtscamkit.h`, `rtsavapi.h`, `h264encapi.h`, etc.
- `sdk/rts3903n/lib/` — `librtscamkit.so`, `librtstream.so`, `librtsisp.so`, `libh1encoder.so`, `libaacenc.so`, etc.
- `sdk/rts3903n/CMakeLists.txt`, `sdk/rts3903n/build.sh` — example build scripts.
- `sdk/compile.sh` — Docker/build helper.

## Why this matters for RTS3903

RTS3903 is a Lexra/Taroko **MIPS32r1** core (no MIPS32r2). Official generic MIPS32r2 binaries (e.g. `ipctool-mips32`) raise `SIGILL`; musl-based static builds can also fault on unsupported `ll/sc` / `rdhwr $29` behavior on this core. The RSDK 4.8.5 uClibc toolchain produces binaries that match the stock firmware ABI and run on the camera.

## Example: build OpenIPC ipctool

```sh
TOOLCHAIN=$PWD/toolchains/rsdk-4.8.5-5281-EL-3.10-u0.9.33-m32fut-161202
export PATH="$TOOLCHAIN/bin:$PATH"
export CC=mips-linux-uclibc-gcc

# RSDK host tools are 32-bit; on x86_64 you may need i386 libz.so.1
export LD_LIBRARY_PATH=/path/to/i386-libs${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}

cmake -S ipctool -B build-ipctool \
  -DCMAKE_C_COMPILER="$CC" \
  -DCMAKE_C_FLAGS="-D_GNU_SOURCE" \
  -DCMAKE_BUILD_TYPE=Release
cmake --build build-ipctool --target ipctool ipcinfo -j
```

`-D_GNU_SOURCE` is needed with uClibc 0.9.33 for `O_CLOEXEC`.

## Collected vendor GPL/SDK bundles

See [`sdks/`](sdks/) for curated extracted parts and release-asset links (original tarballs published as release assets):

- **D-Link DCS-6100LH v1.x GPL** (`rts3903_sdk_v3.1.1`, RTS3903/3903N/3904, Linux 4.9, Buildroot) — includes `rtscore`/rtstream samples, board/configs, and (in original tarball) kernel/bootloader/drivers/app/lib source.
- **TP-Link Tapo C200 v1 GPL** (`camera_slp_realtek_c200`, RTS3903, Linux 3.10.27, RSDK-4.8.5p1) — same SoC family / kernel+toolchain line as PST-G90B.

## Provenance

- Toolchains (`rsdk-4.8.5-5281-EL-3.10-u0.9.33-m32fut-161202`, `rsdk-6.4.1-5281-EL-4.9-u1.0-m32fut-180611`): [code-explorer1234/RTS3903N-rsdk-4.8.5-5281](https://github.com/code-explorer1234/RTS3903N-rsdk-4.8.5-5281) @ `a3765defbcb167ce461c5fa415b05f41f236d24a`.
- RTS3903N SDK headers/libs and build scripts: [code-explorer1234/Yi-RTS3903N-RTSPServer](https://github.com/code-explorer1234/Yi-RTS3903N-RTSPServer) @ `ec79b746c5093e2e08a49ffb4494a82f8bfdf09f`.

Realtek RSDK components remain subject to their original vendor licences (GPL/LGPL for toolchain/kernel userspace headers as applicable). Upstream project files (`Dockerfile`, `files/`, `src/`) are kept from the original mirror.
