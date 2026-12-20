/** @file
  CH366 mode 2 SPI 读 Flash。

  指令/地址/写数据走 GPOR(I/O base + 0xE8)位操作;读数据走 SPIDR 硬件快通道
  (SPICR = base + 0xFD / SPIDR = base + 0xFE)。

  寄存器与位时序逐一对照实机验证过的 CH364PGM.COM(0x6B3-0x77A)与 CH364PB2.COM:
    - 片选进入(CL=0)  : SPICR = (in & 0x20) ^ 0x80        (bit7=1 -> 读 SPIDR 后自动起下一字节)
                        GPOR  = (in & 0x39) | 0x00        (保存为位操作基值 mSpiBase)
    - 片选退出(CL=0x84): SPICR = ((in & 0x20) | 0x84) ^ 0x80
                        GPOR  = (in & 0x39) | 0x84
    - 发 1 字节(MSB 先): 每 bit 先输出数据(bit7)+基值+0x40(SDX 输出),再或上 0x02 拉高 SCL;
                        循环结束写 (最后值 & 0x3D)
    - 快通道读(0x03)  : 命令+24 位地址发完后,读一次 SPIDR(丢弃,启动传输),
                        读 SPICR: bit5=0 -> 连续读 SPIDR;bit5=1 -> 每字节先等 bit4(busy)清零
**/

#include "Ch366Spi.h"

static UINT16 mCh366IoBase = 0;
static UINT8  mSpiBase     = 0;   // 片选进入时的 GPOR 基值(原程序里的 AH)

VOID
Ch366SpiSetIoBase (
  IN UINT16 IoBase
  )
{
  mCh366IoBase = IoBase;
}

static
UINT8
GpOutRead (VOID)
{
  return IoRead8 ((UINTN)mCh366IoBase + CH366_GPOR);
}

static
VOID
GpOutWrite (
  IN UINT8 Value
  )
{
  IoWrite8 ((UINTN)mCh366IoBase + CH366_GPOR, Value);
}

/**
  片选进入:SPICR 置 bit7=1,GPOR 清 SCL/SCS/SDX 相关位并保存基值。
**/
static
VOID
SpiCsEnter (VOID)
{
  UINT8 Value;

  Value  = IoRead8 ((UINTN)mCh366IoBase + CH366_SPICR);
  Value &= SPICR_SLOW;
  Value ^= SPICR_START;
  IoWrite8 ((UINTN)mCh366IoBase + CH366_SPICR, Value);

  Value     = (UINT8)(GpOutRead () & 0x39);
  mSpiBase  = Value;
  GpOutWrite (Value);
}

/**
  片选退出:SPICR 清 bit7,GPOR 置 SCS 位(0x84)。
**/
static
VOID
SpiCsExit (VOID)
{
  UINT8 Value;

  Value  = IoRead8 ((UINTN)mCh366IoBase + CH366_SPICR);
  Value &= SPICR_SLOW;
  Value |= 0x84;
  Value ^= SPICR_START;
  IoWrite8 ((UINTN)mCh366IoBase + CH366_SPICR, Value);

  Value      = (UINT8)((GpOutRead () & 0x39) | 0x84);
  mSpiBase   = Value;
  GpOutWrite (Value);
}

/**
  位操作发送 1 字节(MSB 先),须在 SpiCsEnter 之后调用。
**/
static
VOID
SpiSendByte (
  IN UINT8 Byte
  )
{
  UINTN Index;
  UINT8 Value = 0;
  UINT8 Shift = Byte;

  for (Index = 0; Index < 8; Index++) {
    Value = (UINT8)((Shift & 0x80) | mSpiBase | GPOR_SDX_DIR);
    GpOutWrite (Value);
    GpOutWrite ((UINT8)(Value | GPOR_SCL));
    Shift = (UINT8)(Shift << 1);
  }
  GpOutWrite ((UINT8)(Value & 0x3D));
}

/**
  从 Flash 读数据:0x03 + 24 位地址,数据走 SPIDR 快通道。

  @param  Address  Flash 内 24 位字节地址
  @param  Buffer   输出缓冲
  @param  Length   读取字节数
**/
EFI_STATUS
Ch366SpiFlashRead (
  IN  UINT32  Address,
  OUT UINT8   *Buffer,
  IN  UINT32  Length
  )
{
  UINT32 Index;
  UINT8  Value;

  if (Buffer == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  SpiCsEnter ();
  SpiSendByte (0x03);
  SpiSendByte ((UINT8)(Address >> 16));
  SpiSendByte ((UINT8)(Address >> 8));
  SpiSendByte ((UINT8)Address);

  if (Length > 0) {
    (void)IoRead8 ((UINTN)mCh366IoBase + CH366_SPIDR);   // 读一次启动传输(丢弃)

    if ((IoRead8 ((UINTN)mCh366IoBase + CH366_SPICR) & SPICR_SLOW) == 0) {
      // 31.3MHz:连续快读
      for (Index = 0; Index < Length; Index++) {
        Buffer[Index] = IoRead8 ((UINTN)mCh366IoBase + CH366_SPIDR);
      }
    } else {
      // 15.6MHz:每字节先等 busy(bit4)清零
      for (Index = 0; Index < Length; Index++) {
        while ((IoRead8 ((UINTN)mCh366IoBase + CH366_SPICR) & SPICR_BUSY) != 0) {
        }
        Buffer[Index] = IoRead8 ((UINTN)mCh366IoBase + CH366_SPIDR);
      }
    }
  }

  SpiCsExit ();
  return EFI_SUCCESS;
}
