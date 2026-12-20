#ifndef _CH366_SPI_H
#define _CH366_SPI_H

#include "Common.h"

//
// CH366(mode 2)寄存器偏移(相对 I/O BAR) —— 与实机验证过的 CH364PGM.COM / CH364PB2.COM 一致
//
#define CH366_GPOR   0xE8   // 位操作端口: bit1=SCL, bit2=SCS, bit6=SDX 方向, bit7=SDX 数据
#define CH366_SPICR  0xFD   // SPI 控制  : bit4=传输忙, bit5=时钟(0=31.3MHz/1=15.6MHz), bit7=读后启动
#define CH366_SPIDR  0xFE   // SPI 数据  : 每读一次收 1 字节并启动下一字节传输

//
// GPOR 位定义
//
#define GPOR_SCL     0x02   // bit1 SCL
#define GPOR_SCS     0x04   // bit2 SCS 片选
#define GPOR_SDX_DIR 0x40   // bit6 SDX 方向(1=输出)
#define GPOR_SDX_VAL 0x80   // bit7 SDX 输出值

//
// SPICR 位定义
//
#define SPICR_BUSY   0x10   // bit4 传输忙
#define SPICR_SLOW   0x20   // bit5 1=15.6MHz(逐字节等 busy), 0=31.3MHz(连续快读)
#define SPICR_START  0x80   // bit7 读 SPIDR 后启动下一字节传输

VOID Ch366SpiSetIoBase (UINT16 IoBase);

EFI_STATUS Ch366SpiFlashRead (
  IN  UINT32  Address,
  OUT UINT8   *Buffer,
  IN  UINT32  Length
  );

#endif
