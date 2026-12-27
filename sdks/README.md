# RTS3903 SDKs / GPL bundles (collected)

Original vendor GPL/SDK bundles are published as GitHub Release assets (to avoid bloating git history with giant tarballs). This directory contains curated extracted parts that are small and immediately useful for bring-up.

## Sources

| Bundle | SoC | Kernel | RSDK/Build | Origin | Release asset |
|---|---|---:|---|---|---|
| D-Link DCS-6100LH v1.x GPL (`rts3903_sdk_v3.1.1`) | RTS3903/RTS3903N/RTS3904 | 4.9.51 (per issue) | Buildroot 2018.02, RSDK 4.8.5/6.4.1 toolchains | https://dlink-gpl.s3.amazonaws.com/GPL2000202/DCS-6100LH_v1.x_GPLCode.tar.gz | `DCS-6100LH_v1.x_GPLCode.tar.gz` |
| TP-Link Tapo C200 v1 GPL (`camera_slp_realtek_c200`) | RTS3903 | 3.10.27 | Realtek RSDK-4.8.5p1 (Build 2521) | https://static.tp-link.com/resources/gpl/camera_slp_realtek_c200.tar.bz2 | `camera_slp_realtek_c200.tar.bz2` |

## What is extracted here

- `dlink-dcs-6100lh/` — curated from `rts3903_sdk_v3.1.1/platform/`: configs, board files, patches, scripts, `source/rtscore` (rtstream samples + rtscamkit sample code), changelog/version.
- Full source (including kernel/bootloader/drivers/app/lib trees) remains in the original release asset tarball.

## Notes

- Tapo C200 (RTS3903) bring-up facts (from drmnsamoliu.github.io / OpenIPC firmware#1092): U-Boot 2014.01-v1.2, `slp` stops autoboot, UART 57600 `ttyS1`, bootargs `console=ttyS1,57600 root=/dev/mtdblock6 rts-quadspi.channels=dual`, bootcmd `sf probe;sf read 0x82000000 0x60000 0x300000;bootm 0x82000000`; MTD map for 8MB XM25QH64A: `factory_boot@0x0`, `factory_info@0x1d800`, `art@0x20000`, `config@0x40000`, `boot@0x50000`, `kernel@0x60000`, `rootfs@0x1c6400`, `rootfs_data@0x730000`.
- D-Link DCS-6100LH SDK includes rtstream sample path: `platform/source/rtscore/rts_sample/rtstream/` (video/audio samples, h264/mjpeg/isp examples).
