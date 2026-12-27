# IPCam SDK Change Log

All notable changes to this project will be documented in this file.

Changes should be grouped to describe their impact on the project.
The group labels are listed as follows:

- **Feature**: for new features.
- **Changed**: for changes in existing functionality.
- **Deprecated**: for once-stable features removed in upcoming releases.
- **Removed**: for deprecated features removed in this release.
- **Fixed**: for any bug fixes.
- **Refactor**: refactor some fucntions
- **Security**: to invite users to upgrade in case of vulnerabilities.


## 3.1.1 - 2019-01-21

### Fixed
- uboot: fix partition information error
- turnkey: fix timezone judge cause all osd chars update
- uboot: fix setenv ethaddr not work

### Feature
- rtstream: cancel mv data swap to parse directly
- rtstream: predict bitrate by maximum value of mv info
- rtstream: add change fps interface
- rtstream: h265 adjust super_p_period based on fps
- rtstream: use intra inform to calculate bitrate

### Changed
- driver(video): 3dnr bufsize calculation support old fw
- rtstream: use intra inform to calculate bitrate

## 3.1 - 2018-12-26

### Feature
- rtstream: add vpu units for rts3913
- driver(video): support vpu codec for rts3913
- rtstream: add change fps interface
- driver: add rtl8192fu wifi driver

## 2.3.10 - 2018-12-13

### Fixed
- turnkey: try mount mmcblk0 if partition not exist

### Feature
- rtstream: support switch h264 gop_mode/smart dynamically
- rtstream: use h265 gop mode in rtstream
- rtstream: support 11025 SampleRate for rtstream audio
- h1encoder: split h264 reference buf to two parts
- h1encoder: add gop mode in h1_encoder
- driver(video): support alloc dma buffer from back
- driver(video): add cleanup all unused memory api

## 2.3.9 - 2018-11-22

### Fixed
- turnkey: fix bug of timeout judgement for rtspd
- turnkey: not close rtsp connection when client‘s request data overflow
- uboot: fix saveenv fail when nand boot

## 2.3.8 - 2018-11-06

### Fixed
- turnkey: reserved IP port 43794 for rtspd
- rtstream: fix encode pcm ability error

### Changed
- kernel: modify the function EEE

### Feature
- rtscore: add librtscrypto
- h1encoder: add br_level to cvbr mode
- h1encoder: fix I frame uniform
- driver: add rtl8192fu wifi driver
- uboot: add support EN25QH128A and XM25QH256B
- kernel: add support EN25QH128A and XM25QH256B
- uboot: add support BH25Q64 and BH25Q128
- kernel: add support BH25Q64 and BH25Q128

## 2.3.7 - 2018-08-27

### Fixed
- rtstream: change default init qp
- h1-encoder: starot first frame qp and transform8x8mode
- kernel: fix access rts driver hang
- kernel: fix spinlock check
- uboot: fix erase size when encounter bad block
- turnkey: recreat h264 channel when profile is changed

### Changed
- rtstream: change the aec process
- rtstream: add the threshhold for aec out data
- turnkey: update ddr profile

### Feature
- rtstream: supply h264 crop api
- rtstream: amplify output buffer of aec channel
- rtstream: add interface of dump aec input
- rtstream: add threshold for mixer output

## 2.3.6 - 2018-06-28

### Fixed
- rtstream: fix I frame may not 32 bytes aligned
- rtstream: fix h264 fps may wrong
- uboot: fix crypto update linux.bin fail

### Changed
- rtstream: apply period_frames attr for aec channel
- rtstream: modify raw snr_fmt to raw12 when after blc
- sdhc: add SDHC_NO_SDIO to skip SDIO card init
- kernel: add MMC_CAP2_NO_SDIO

### Feature
- uboot: add support EN25QH64A
- rtstream: add api of get daynight mode

## 2.3.5 - 2018-05-21

### Fixed
- rtstream: fix the issue about obtaining capture volume

### Changed
- restream: do nothing when there's no change in set profile
- restream: Revert "add switch to crop libs"

## 2.3.4 - 2018-05-07

### Fixed
- sdhc:  disable sd ldo when init driver
- kernel: set eth mac addr passed from uboot
- openssl: the length of buffer need be 32 bytes aligned
- rtstream: apply the period frames attr
- rtsnm: send SIGHUP to reload hostapd config

### Feature
- kernel: add BY25Q64AS support
- restream: add switch to crop libs

## 2.3.3 - 2018-04-13

### Fixed
- kernel: fix rescue mode can not write flash
- kernel: add force-reset for OHCI
- kernel: fix data corruption on NFS
- kernel: fix a subtle race condition in I_DIRTY clearing
- openssl: alloc 32 bytes aligned buffer to fix bus error
- rtstream: fix invalid h264 shared-outbuf size

### Feature
- uboot: add support BY25Q64AS
- kernel: add ADC interface in kernel

## 2.3.2 - 2018-03-29

### Fixed
- kernel: fix SDR25 card recognition error
- kernel: modify buffer size for tpnr yuv down
- kernel: fix hwclock first set failed
- rtstream: update gop_coef when chang h264 ctrl
- turnkey: link mod statically for lighttpd

### Feature
- uboot: add support BY25Q128AS
- kernel: add support BY25Q128AS
- kernel: add rtl88x2bu wifi driver
- rtstream: raw data after blc 12bit

## 2.3.1 - 2018-03-05

### Fixed
- kernel: fix a bug about watchpoint in watch.c
- kernel: set single block write timeout to 10s
- bsp: ethernet led work fail
- rtstream: invalid osd2 config may cause segment fault
- rtstream: check outbuf after pop from queue

### Feature
- uboot: add RTS3903 MCM ddr2-1333 support
- uboot: add ddr3-1333/1600 support for QFN88 1Gbit


## 2.3 - 2018-01-30

### Fixed
- kernel(SD): optimize turning phase
- kernel: force the DMA address align with 32 bytes
- kernel: resolve the blueborne issue
- kernel: optimize usbphy parameter
- kernel: clear H264 IRQ integrallt
- kernel: reset EPHY in BSP
- rtstream: mtd count must be accessed exclusively
- rtstream: do not really release isp unit
- rtstream: decode mp3 file completely
- rtstream: set h264 encoder to NULL after close
- rtstream: increase qp of next frame when overflow


### Feature
- kernel: support ALC5679
- kernel: support RTL8761/RTL8811
- rtstream: supply default profile for audio
- rtstream: support sharing H264 output buffer

### Refactor
- rtstream: update RC algorithm
- rtstream: update schedule algorithm
- rtstream: alloc high bitrate for static complex scene
- rtstream: get FPS from ISP dynamically
- turnkey: change stream attr dynamically
- turnkey: update lighttpd to 1.4.47
- turnkey: calc the number of isp buffer dynamically
- turnkey: reduce the coupling of video and audio
- turnkey: get MD status by web socket


## 2.2.1 - 2017-12-18

### Fixed
- kernel: reset etherent PHY in BSP
- kernel: increase the value of SD CMD timeout
- rtstream: prefer origin address when alloc buffer


## 2.2 - 2017-11-22

### Feature
- SDK: support RTS3903/RTS3904 QFN88
- uboot: add options 300/400M of CPU frequency
- rtstream: add option to enable video or audio individually
- rtstream: add API to pause/resume OSD
- rtstream: add API to flick OSD
- rtstream: fix the address of OSD buffer
- rtstream: add option to enable PLL0

### Fixed
- SDK: correct the CPU frequency issue
- SDK: output BT709 format in H264 SPS
- SDK: change the name of jffs2 partition
- SDK: add .fs_stat to jffs2 partition
- SDK: correct the watch dog issue
- SDK: set bus arbiter in uboot
- SDK: correct the CBC encrypt issue
- SDK: do not reset RTC in BSP
- SDK: adjust the procedure of RX tuning phase
- SDK: correct the issue of select L/R channel of codec
- SDK: do not set PLL repeatedly
- SDK: get max cpu clock from uboot param
- kernel: support RTL8716
- uboot: modify uart1 rx pull up setting
- rtstream: clear MD status before enable MD or after disable MD


## 2.1 - 2017-10-12

### Feature
- rtstream: add white light mode for IR
- rtstream: get YCbCr conversion from firmware
- rtstream: support new WDR interface
- kernel: support Nand flash
- kernel: support ubifs
- kernel: optimize PMU power tree
- kernel: decide 3DNR buffer size by FW mode
- kernel: support fractional frequency division
- turnkey: get mjpeg from first stream
- turnkey: support resolution 160x120
- turnkey: use new API
- turnkey: select grid mode for MD

### Fixed
- SDK: set bus arbiter in u-uboot
- kernel: do memory up before force reset
- turnkey: add message PEMSG_DOMAIN_PROFILES to avoid message error
- turnkey: correct SPS/PPS


### Refactor
- rtstream: refactor API
- uboot: delete the sub-command to update firmware
- turnkey: refactor the startup script

## 2.0 - 2017-07-27

### Feature

- SDK: support RTS3903/RTS3904
- SDK: do not pack uboot by default
- SDK: add bluez-5.28
- SDK: support KH25L6406E flash
- SDK: support XMC SPI flash
- SDK: support XM25QH64A and XM25QH128A flash
- rtstream: add new API to support RTS3903 OSD
- rtstream: close H264 clock at idle status
- rtstream: close Mjpge clock at idle status for RTS3903
- rtstream: add API to set/get FOV
- kernel: support ADMA for RTS3903
- kernel: disable usb phy auto k for rts3903
- BSP: force all modules to reset state in bsp
- kernel: add 160M and 240M for dynamic CPU frequency
- uboot: disable SD and Ethernet module at startup
- uboot: add emmc boot configure cmd
- tuning_server: support update fw to rootfs


### Fixed
- rtstream: fix show 0M when setting time like 08:00:00 PM
- kernel: correct the timeout value of watchdog

### Refactor
- SDK: add more target configuration
- SDK: optimize the building time
- rtstream: remove qp range restriction

## 1.3 - 2017-04-06

### Feature
- SDK: support SBC/OPUS Codec
- SDK: support Mono mode for AAC encoder
- SDK: update image from SD card  by u-boot
- SDK: add mutex for a group ISP command
- SDK: make the rule of set library version
- SDK: support multi-sensor within one image
- SDK: enable Hardware FPU
- SDK: support valgrind
- SDK: support flahh GD25Q64C and W25Q64FVSG
- SDK: support setenv command in u-boot
- SDK: support dual channel mode for SPI flash
- SDK: enable u-boot password configuration
- SDK: enable serial gadget by default
- SDK: update openssl to 1.0.2j
- SDK: add global MTD node for SPI flash
- SDK: save IP and netmask to hconf partition
- turn-key: support overlay FS
- turn-key: include MCU Firmware and LDC table in rootfs
- turn-key: add ramdisk-based image to upgrade flash

### Fixed
- SDK: replace the 64bits mconf in uboot with 32bits mconf
- SDK: remove build warning in kernel
- turn-key: use monotonic raw clock instead of wall clock


### Refactor
- SDK: optimize the access of DMA buffer
- turn-key: distribute MD event by doorkeeper
- turn-key: caputre and playback audio in process lark
- turn-key: remove MCU and LDC table partition
- turn-key: refactor neuralyzer based global MTD node
- turn-key: improve shm operation to reduce memcpy

## 1.2.2 - 2017-03-20

### Fixed
- SDK: fix the concurrency issue in encodong H264 and Mjpeg simultaneously
- SDK: fix the exception of Wifi WPS
- SDK: queue the ISP buffer before stream on
- SDK: avoid starvation of encoding H246 stream
- SDK: set sensor FPS to the heightest FPS of user setting
- SDK: fix the issue of GPIO setting(pullup, pulldown, skew rate, driver)
- SDK: use multi-thread to process AEC
- turn-key: resolve the segmentfault when update image
- turn-key: fix stream3 date missing '/' issue
- turn-key: set framerate to snapshot profile

### Changed
- SDK: optimize the algorithm of alloc ISP buffer
- SDK: record video timestamp with raw monotonic time

## 1.2.1 - 2017-01-16

### Added
- SDK: Update AAC encoder to support sample rate 8000 and 16000
- SDK: add API to set NS level
- turn-key: Add options IR-Mode, CVBR and GOP to webpage

### Changed
- SDK: Don't match magic ID when update partition
- SDK: Keep mcu clock always on
- SDK(H264): Change the way of kbl calculation
- SDK(H264): Change i-p frame qpmin from 10 to 20 for rs cbr
- SDK(H264): Change qpmin from 20 to 10 for cvbr
- turn-key: Change ffm muxer to shm muxer

### Fixed
- SDK(OSD): Fix memory leak
- SDK(H264): Decrease heart-beat effect and false color
- SDK(H264): Add range restriction of p frame min qp and diff sum
- turn-key: Set max delay when use rtpenc muxer
- turn-key: Set MD and Mask by relative coordinates
- turn-key: update max_bitrate and min_bitrate in FFMpeg rtstream device

## 1.2 - 2016-11-23

### Added
- SDK: pass flash partition info through kernel command line
- turn-key: export new API to access configuration
- turn-key: add lark to process audio's content
- turn-key: support IR-Mode

## 1.1.2 - 2016-11-23

### Fixed

- kernel: mark warning trace for USB Wifi driver
- kernel: select amic for default
- u-boot: enable partition in bsp
- u-boot: refer partition.ini in bsp in default
- rtscore: change rc params when gop was changed
- turn-key: set resolution type in octopus_plugin

### Added

- u-boot: add DDR3 MCM option




## 1.1.1 - 2016-11-10

### Fixed
- kernel: Fix pinctrl request issue
- kernel: Fix uboot config issue
- turn-key: Fix the issue of VLC plugin refresh
- turn-key: Fix the issue of snapshot fail
- turn-key: Fix the issue of reset ISP

## 1.1 - 2016-08-10

### Fixed
- kernel: Add barrier to ensure the data consistency in SD command buffer
- kernel: call xb2flush to make sure force reset does work
- kernel: call xb2flush to make sure clock setting does work
- kernel(usbphy): negative-edge to optimize timing
- turn-key: correct the way of reading ldc table
- turn-key: correct typos to avoid deadlock in libsysconf
- turn-key: load driver before mount JFFS2

### Added
- kernel: move vendor driver out of kernel source tree
- kernel: get MAC address in user mode
- kernel: support Wifi monitor mode
- kernel: support control of ethernet LED
- turn-key: use rtstream instead of ffmpeg alsa
- turn-key: use timestamp to process aec
- turn-key: write rtp mode to rtpenc muxer's metadata

### Changed
- turn-key: refactor rts_opt_cam with rtstream
- turn-key: optimize rtpenc muxer
- audio: change the analog amic boost for rts3901C

## 1.0.2 - 2016-08-08


### Fixed
- rtscore: free object when disable OSD
- rtscore: calc sum of mbmv only in cvbr mode
- rtscore: add more rtstream sample
- turn-key: reset OSD when bitrate changed

### Added
- kernel: export SoC HW ID
- kernel: adjust CPU frequency dynamically

### Changed

## 1.0.1 - 2016-06-14

### Fixed
- MP4: adjust sps position to avoid unneeded zeroes
- MP4: donot write sps info to mdat
- turning-server: RealCam TCP sync sometimes fail
- record: monitor free memory when recording
- peacock: fix AV sync issue caused by AEC
- librtsio: fix get gpio value may get wrong value
- kernel: fix bug of can not reboot in kernel when using flash 'w25q128fv'
- kernel: refine the calculation of F clock
- kernel: change i2c sda hold time to 8
- h1encoder: update SPS/PPS to correct FPS
- kernel: correct the register definition of watchdog


### Added
- kernel(isp): adjust power sequence follow isp v1.03
- kernel(isp): support smaller resolution
- kernel(isp): support hclk and 216M source
- MP4: support g711-alaw
- SDK: add minimal default configs
- tuning_server: refine upgrade mcu fw flow for RealCam
- librtsisp: update to latest version
- librtscamkit: update to latest version
- rtstream: update to latest version
- rtstream: add awb/ae API
- rtstream: laod IQ table from flash
- rtstream: add ROI API
- rtstream: add OSD API to set bitmap
- rtstream: add rect mask API
- webpages: refactor recording scheudle
- webpages: support MD event
- webpages: sort file list and show in full path
- SDK: adjust repo layout


### Changed


## 1.0 - 2016-06-02

### Fixed
- webpages: restroe default valud for rotate when reset ISP


### Added
- SDK: update toolchain to 4.8.5
- rtstream: add API about audio control
- rtisp: update API about get/set MD/Mask coordinate
- 3rdlibrary: update shared library for 4.8.5

### Changed
- H264: update bitrate control algorithm


## 0.10 - 2016-05-24

### Fixed
- kernel(H264): adjust force reset flow of H264 as spec
- kernel(H264): synchronize the open and close operation of H264 encoder


### Added
- kernel: export MCU timeout to sysfs
- peacock: add interface to change H264 rc alg
- peacock: export API to get/set H264 profile and level

### Changed
- kernel(flash): disable auto write of SPI flash
- kernel(sd): disable OCP

## 0.9.1 - 2016-04-06

### Fixed
- peacock: set CODEC_FLAG_GLOBAL_HEADER flag
- peacock: re-recording when SPS changed
- config:  mv lighttpd user file to /etc/conf
- librtsisp: wrong gpio argument check

## 0.9 - 2016-03-10
### Fixed
- sysconf: Fix that config files may have a chance to get damaged
- kernel:mtd: Fix that kernel partition may have a chance to get damaged

### Added
- webpages: Add rotate mode
- webpages: Support plugin selection
- webpages: Add event-triggered recording
- API: Add librtsio

### Changed
- webpages: Optimize network setting

## 0.8.0 - 2015-12-24
### Fixed
- kernel:isp: Fix the bug that enabling MCU fail in some situation
- networkmanager: Fix that ipcam cannot join hidden wifi network
- octopus_cam: Fix that peacock.json would be corrupted in some situation
- webpages: Fix that update image fail in Web UI

### Added
- webpages: Support LDC
- webpages: Add Factory Reset


## 0.7.1 - 2015-12-09
### Fixed
- audio: Fix low volume level of AMIC

### Added
- webpages: Add reset button in ISP setting page

### Changed
- kernel:h264: Use USB pll in Rev. A


## 0.7.0 - 2015-11-27
### Added
- webpages: Integrate new webpage UI
- webpages: Support DDNS
- webpages: Support PPPoE
- webpages: Support SoftAP
- webpages: Support 3DNR
- webpages: Support dehaze
- kernel:wifi: Support rtl8821au and rtl8188ftv
- kernel:wifi: Enhance signal strength of rtl8188eus
- kernel:misc: Support SRAM device
- Support SquashFS
- peacock: Support RTSP over HTTP
- peacock: Support RTP over TCP
- peacock: Support Mjpeg
- octopus: Support OSD stroke
- octopus: Support dehaze and temporal denoise

### Changed
- kernel: Refactor camera driver


## 0.6.0 - 2015-10-16
### Fixed
- nm_cfg: Fix wps_pin save bug
- gaia: Fix OSD time drifting

### Added
- nm_cfg: Support WEP hexadecimal format key
- nm_cfg: Support auto-generating WPS pin code
- nm_cfg: Support PPPoE
- nm_cfg: Support the function of turning on/off wifi module
- kernel:pmu: long press the power key to power off instead of reset
- libsysconf: Add new API to save and store configurations
- gaia: Initialize ISP
- webpages: Show firmware version
- webpages: Support WPS
- webpages: Add switch to turn on/off wifi module
- webpages: Refactor webpages with bootstrap framework
- octopus_plugin: Support grid mode of private mask and motion detect
- octopus_plugin: Add API to get/set H264 encoder attribute
- octopus_plugin: Add API to create wifi station WPS pin code
- octopus_plugin: Add API for PPPoE function
- octopus_plugin: Add API to turn on/off wifi module
- octopus: Map alsa device to domain cam
- onvif: Support SetSynchronizationPoint


## 0.5.1 - 2015-08-31
### Fixed
- nm_cfg: Fix that writing wrong ipaddr to hw config partition in some situation

### Added
- nm_cfg: Save netmask and gateway to hw config partition

## 0.5.0 - 2015-08-18
### Added
- SDK version number will be kept in config/VERSION file
