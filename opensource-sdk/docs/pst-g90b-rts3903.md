# PS-Link PST-G90B / P03RT2H1N-V1.1 (RTS3903) notes

## Hardware (confirmed)
- SoC: Realtek RTS3903 (Lexra/Taroko RLX4181, PRId 0x0000cd01), MIPS32r1 LE
- RAM: 64 MB
- SPI NOR: 8 MB (XM25QH64C / XMC)
- Sensor: SC1245
- Wi-Fi: RTL8188FU (USB)
- UART: ttyS1, 115200 (stock)
- U-Boot: 2014.01-v1.2
- Linux: 3.10.27 PREEMPT (RSDK-4.8.5p1, uClibc 0.9.33)

## Stock flash layout (8MB, from /proc/mtd)
- mtd0 0x00040000 boot
- mtd1 0x00010000 conf
- mtd2 0x001b0000 kernel
- mtd3 0x00100000 rom
- mtd4 0x00200000 rootfs (squashfs, ro)
- mtd5 0x00304000 ipc
- mtd6 0x00010000 conf.bak
- mtd7 0x00800000 all

## Boot args (stock)
`console=ttyS1,115200 init=/init vram=21M rts-quadspi.channels=dual mtdparts=m25p80:256k(boot),64k(conf),1728k(kernel),1M(rom),2M(rootfs),3088k(ipc),64k(conf.bak),-(all) root=/dev/mtdblock4 rootfstype=squashfs ro`

## qemu-bench bring-up (WIP)
- Machine: `-M rts3903` (OpenIPC/qemu-bench WIP)
- Stock kernel payload: load/entry 0x804bfc10 (uImage)
- UART1 MMIO observed: 0x18810100 (8250, regshift=2) — stock kernel polls LSR at 0x18810114
- Boot progressed past percpu after QEMU CLS (SPECIAL3 funct 0x0e) implementation.
