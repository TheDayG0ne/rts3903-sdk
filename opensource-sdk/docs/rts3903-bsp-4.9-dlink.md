# RTS3903 BSP facts (D-Link DCS-6100LH, Linux 4.9)

Source: `DCS-6100LH_v1.x_GPLCode.tar.gz` (release asset), `rts3903_sdk_v3.1.1/platform/source/kernel/linux-4.9/`.

## Platform
- `arch/mips/realtek/` (Sheipa/Formosa), DTS `arch/mips/boot/dts/realtek/rts3903*.dts*`
- Defconfig: `arch/mips/configs/realtek_rts3903_defconfig` (`CONFIG_DTB_RTS3903_EVB=y`)
- CPU DTS compatible: `realtek,rlx5281`; machine compatible: `realtek,rts3903`
- Stock 3.10.27 camera kernel reports PRId `0x0000cd01` (RLX4181/Taroko)

## UART (DW APB 8250)
- uart0: `0x18810000`, shift 2, io-width 4, 24MHz, 57600
- uart1: `0x18810100`, shift 2, io-width 4, 24MHz, 57600 (DTS `current-speed=57600`), `no-loopback-test`
- uart2: `0x18810200`
- IRQ: cpuintc `BSP_IRQ_OTHERS=6`
- Early printk uses UART1 `0xb8810100` (57600). Prom fallback appends `console=ttyS0,57600` if missing.

## IRQ / timer
- cpuintc: MIPS CPU interrupt controller (`mti,cpu-interrupt-controller`)
- vecintc/LOPI: `realtek,vec-interrupt-controller`, 8 IRQs from `MIPS_VEC_IRQ_BASE`
  - VEC offsets: ENCPY=0 SD=1 ETHERNET=2 USBHOST=3 H264=4 MCU8051=5 I2S=6 COMPARE=7
- CP0 compare timer (R4K-style), IRQ via vecintc `BSP_IRQ_COMPARE=7`

## Memory / map
- SYSBASE `0x18860000` (VA `0xb8860000`), XB2 `0x18870000` (VA `0xb8870000`)
- DDR/IO resources in setup: `0x14000000-0x1fffffff`
- Boot load-y: `0x80010000` (Linux 4.9); stock 3.10.27 uImage observed load/entry `0x804bfc10`
- Reserved-memory (EVB DTS): videomem `0x1500000`, audiomem `0x80000`

## Relevance to PST-G90B (RTS3903, 3.10.27 stock)
- Confirmed by MMIO trace: UART1 at `0x18810100` (LSR polled at `0x18810114`).
- Stock console is `ttyS1,115200` on our camera (different baud than D-Link DTS).
