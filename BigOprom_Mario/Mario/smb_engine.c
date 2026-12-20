/**
 * @file
 * @brief SMB Engine implementation (C port of SMBEngine.cpp + MemoryAccess.cpp).
 *
 * Provides all CPU emulation, memory access with flag management,
 * and subsystem orchestration. APU has been removed.
 */
#include <Uefi.h>
#include <Library/BaseMemoryLib.h>
#include "smb_engine.h"

#define DATA_STORAGE_OFFSET  0x8000

/*--------------------------------------------------------------------
 * Engine lifecycle
 *--------------------------------------------------------------------*/

VOID
SmbEngineInit (
  OUT SMBEngine  *Engine,
  IN  UINT8      *ChrData
  )
{
  Engine->c                     = FALSE;
  Engine->z                     = FALSE;
  Engine->n                     = FALSE;
  Engine->registerA             = 0;
  Engine->registerX             = 0;
  Engine->registerY             = 0;
  Engine->registerS             = 0;
  Engine->return_index_stack_top = 0;
  Engine->chr                    = ChrData;

  /* Initialize subsystems */
  PpuInit (&Engine->ppu, Engine);
  ControllerInit (&Engine->controller1);
  ControllerInit (&Engine->controller2);

  /* Initialize data pointers */
  SmbDataPointersInit (&Engine->data_pointers);
}

VOID
SmbEngineReset (
  IN OUT SMBEngine  *Engine
  )
{
  /* Run the decompiled initialization code (mode 0) */
  SmbCode (Engine, 0);
}

VOID
SmbEngineUpdate (
  IN OUT SMBEngine  *Engine
  )
{
  /* Run the decompiled NMI handler (mode 1) */
  SmbCode (Engine, 1);
}

VOID
SmbEngineRender (
  IN OUT SMBEngine  *Engine,
  OUT    UINT32     *Buffer
  )
{
  PpuRender (&Engine->ppu, Buffer);
}

/*--------------------------------------------------------------------
 * NES Address space read/write (with PPU/IO side effects)
 *--------------------------------------------------------------------*/

UINT8
SmbReadByte (
  IN OUT SMBEngine  *Engine,
  IN     UINT16      Address
  )
{
  /* Constant data */
  if (Address >= DATA_STORAGE_OFFSET) {
    return Engine->data_storage[Address - DATA_STORAGE_OFFSET];
  }
  /* RAM and mirrors */
  else if (Address < 0x2000) {
    return Engine->ram[Address & 0x7ff];
  }
  /* PPU registers and mirrors */
  else if (Address < 0x4000) {
    return PpuReadRegister (&Engine->ppu, 0x2000 + (Address & 0x7));
  }
  /* IO registers */
  else if (Address < 0x4020) {
    switch (Address) {
    case 0x4016:
      return ControllerReadByte (&Engine->controller1);
    case 0x4017:
      return ControllerReadByte (&Engine->controller2);
    default:
      break;
    }
  }
  return 0;
}

VOID
SmbWriteByteRaw (
  IN OUT SMBEngine  *Engine,
  IN     UINT16      Address,
  IN     UINT8       Value
  )
{
  /* RAM and mirrors */
  if (Address < 0x2000) {
    Engine->ram[Address & 0x7ff] = Value;
  }
  /* PPU registers and mirrors */
  else if (Address < 0x4000) {
    PpuWriteRegister (&Engine->ppu, 0x2000 + (Address & 0x7), Value);
  }
  /* IO registers */
  else if (Address < 0x4020) {
    switch (Address) {
    case 0x4014:
      PpuWriteDma (&Engine->ppu, Value);
      break;
    case 0x4016:
      ControllerWriteByte (&Engine->controller1, Value);
      ControllerWriteByte (&Engine->controller2, Value);
      break;
    default:
      /* APU registers - ignored (no audio) */
      break;
    }
  }
}

UINT16
SmbReadWord (
  IN OUT SMBEngine  *Engine,
  IN     UINT8       Address
  )
{
  return (UINT16)SmbReadByte (Engine, Address) +
         ((UINT16)SmbReadByte (Engine, (UINT8)(Address + 1)) << 8);
}

VOID
SmbWriteBlock (
  IN OUT SMBEngine     *Engine,
  IN     UINT16         Address,
  IN     const UINT8   *Data,
  IN     UINTN          Length
  )
{
  Address -= DATA_STORAGE_OFFSET;
  CopyMem (Engine->data_storage + Address, Data, Length);
}

/*--------------------------------------------------------------------
 * Flag helper
 *--------------------------------------------------------------------*/

VOID
SmbSetZN (
  IN OUT SMBEngine  *Engine,
  IN     UINT8       Value
  )
{
  Engine->z = (Value == 0);
  Engine->n = ((Value & 0x80) != 0);
}

/*--------------------------------------------------------------------
 * Memory access with flag management
 *--------------------------------------------------------------------*/

UINT8
SmbPeek (
  IN OUT SMBEngine  *Engine,
  IN     UINT16      Address
  )
{
  return SmbReadByte (Engine, Address);
}

VOID
SmbPoke (
  IN OUT SMBEngine  *Engine,
  IN     UINT16      Address,
  IN     UINT8       Value
  )
{
  SmbWriteByteRaw (Engine, Address, Value);
  SmbSetZN (Engine, Value);
}

VOID
SmbAdcMem (
  IN OUT SMBEngine  *Engine,
  IN     UINT16      Address,
  IN     UINT8       Value
  )
{
  UINT8  OldVal = SmbPeek (Engine, Address);
  UINT16 Temp   = (UINT16)OldVal + (UINT16)Value + (Engine->c ? 1 : 0);
  Engine->c     = (Temp > 0xff);
  SmbPoke (Engine, Address, (UINT8)(Temp & 0xff));
  /* Z/N flags already set by SmbPoke */
}

VOID
SmbSbcMem (
  IN OUT SMBEngine  *Engine,
  IN     UINT16      Address,
  IN     UINT8       Value
  )
{
  UINT8  OldVal = SmbPeek (Engine, Address);
  INT32  Temp   = (INT32)OldVal - (INT32)Value - (Engine->c ? 0 : 1);
  Engine->c     = (Temp >= 0);
  SmbPoke (Engine, Address, (UINT8)(Temp & 0xff));
}

VOID
SmbAndMem (
  IN OUT SMBEngine  *Engine,
  IN     UINT16      Address,
  IN     UINT8       Value
  )
{
  UINT8 Result = SmbPeek (Engine, Address) & Value;
  SmbPoke (Engine, Address, Result);
}

VOID
SmbOraMem (
  IN OUT SMBEngine  *Engine,
  IN     UINT16      Address,
  IN     UINT8       Value
  )
{
  UINT8 Result = SmbPeek (Engine, Address) | Value;
  SmbPoke (Engine, Address, Result);
}

VOID
SmbEorMem (
  IN OUT SMBEngine  *Engine,
  IN     UINT16      Address,
  IN     UINT8       Value
  )
{
  UINT8 Result = SmbPeek (Engine, Address) ^ Value;
  SmbPoke (Engine, Address, Result);
}

VOID
SmbIncMem (
  IN OUT SMBEngine  *Engine,
  IN     UINT16      Address
  )
{
  UINT8 Val = SmbPeek (Engine, Address) + 1;
  SmbPoke (Engine, Address, Val);
}

VOID
SmbDecMem (
  IN OUT SMBEngine  *Engine,
  IN     UINT16      Address
  )
{
  UINT8 Val = SmbPeek (Engine, Address) - 1;
  SmbPoke (Engine, Address, Val);
}

VOID
SmbShlMem (
  IN OUT SMBEngine  *Engine,
  IN     UINT16      Address,
  IN     INT32       Shift
  )
{
  UINT8 Val = SmbPeek (Engine, Address);
  while (Shift-- > 0) {
    Engine->c = (Val & 0x80) != 0;
    Val = (Val << 1) & 0xfe;
  }
  SmbPoke (Engine, Address, Val);
}

VOID
SmbShrMem (
  IN OUT SMBEngine  *Engine,
  IN     UINT16      Address,
  IN     INT32       Shift
  )
{
  UINT8 Val = SmbPeek (Engine, Address);
  while (Shift-- > 0) {
    Engine->c = (Val & 0x01) != 0;
    Val = (Val >> 1) & 0x7f;
  }
  SmbPoke (Engine, Address, Val);
}

VOID
SmbRolMem (
  IN OUT SMBEngine  *Engine,
  IN     UINT16      Address
  )
{
  UINT8  Val = SmbPeek (Engine, Address);
  BOOLEAN CarryIn = Engine->c;
  Engine->c = (Val & 0x80) != 0;
  Val = (UINT8)(Val << 1);
  if (CarryIn) {
    Val |= 0x01;
  }
  SmbPoke (Engine, Address, Val);
}

VOID
SmbRorMem (
  IN OUT SMBEngine  *Engine,
  IN     UINT16      Address
  )
{
  UINT8  Val = SmbPeek (Engine, Address);
  BOOLEAN CarryIn = Engine->c;
  Engine->c = (Val & 0x01) != 0;
  Val = (UINT8)(Val >> 1);
  if (CarryIn) {
    Val |= 0x80;
  }
  SmbPoke (Engine, Address, Val);
}

/*--------------------------------------------------------------------
 * Register A access
 *--------------------------------------------------------------------*/

UINT8
SmbGetA (IN SMBEngine *Engine)
{
  return Engine->registerA;
}

VOID
SmbSetA (
  IN OUT SMBEngine  *Engine,
  IN     UINT8       Value
  )
{
  Engine->registerA = Value;
  SmbSetZN (Engine, Value);
}

VOID
SmbAdcA (
  IN OUT SMBEngine  *Engine,
  IN     UINT8       Value
  )
{
  UINT16 Temp = (UINT16)Engine->registerA + (UINT16)Value +
                (Engine->c ? 1 : 0);
  Engine->c = (Temp > 0xff);
  SmbSetA (Engine, (UINT8)(Temp & 0xff));
}

VOID
SmbSbcA (
  IN OUT SMBEngine  *Engine,
  IN     UINT8       Value
  )
{
  INT32 Temp = (INT32)Engine->registerA - (INT32)Value -
               (Engine->c ? 0 : 1);
  Engine->c = (Temp >= 0);
  SmbSetA (Engine, (UINT8)(Temp & 0xff));
}

VOID
SmbAndA (
  IN OUT SMBEngine  *Engine,
  IN     UINT8       Value
  )
{
  SmbSetA (Engine, Engine->registerA & Value);
}

VOID
SmbOraA (
  IN OUT SMBEngine  *Engine,
  IN     UINT8       Value
  )
{
  SmbSetA (Engine, Engine->registerA | Value);
}

VOID
SmbEorA (
  IN OUT SMBEngine  *Engine,
  IN     UINT8       Value
  )
{
  SmbSetA (Engine, Engine->registerA ^ Value);
}

VOID
SmbIncA (IN OUT SMBEngine *Engine)
{
  SmbSetA (Engine, Engine->registerA + 1);
}

VOID
SmbDecA (IN OUT SMBEngine *Engine)
{
  SmbSetA (Engine, Engine->registerA - 1);
}

VOID
SmbRolA (IN OUT SMBEngine *Engine)
{
  UINT8   Val     = Engine->registerA;
  BOOLEAN CarryIn = Engine->c;
  Engine->c       = (Val & 0x80) != 0;
  Val             = (UINT8)(Val << 1);
  if (CarryIn) {
    Val |= 0x01;
  }
  SmbSetA (Engine, Val);
}

VOID
SmbRorA (IN OUT SMBEngine *Engine)
{
  UINT8   Val     = Engine->registerA;
  BOOLEAN CarryIn = Engine->c;
  Engine->c       = (Val & 0x01) != 0;
  Val             = (UINT8)(Val >> 1);
  if (CarryIn) {
    Val |= 0x80;
  }
  SmbSetA (Engine, Val);
}

VOID
SmbShlA (
  IN OUT SMBEngine  *Engine,
  IN     INT32       Shift
  )
{
  UINT8 Val = Engine->registerA;
  while (Shift-- > 0) {
    Engine->c = (Val & 0x80) != 0;
    Val = (Val << 1) & 0xfe;
  }
  SmbSetA (Engine, Val);
}

VOID
SmbShrA (
  IN OUT SMBEngine  *Engine,
  IN     INT32       Shift
  )
{
  UINT8 Val = Engine->registerA;
  while (Shift-- > 0) {
    Engine->c = (Val & 0x01) != 0;
    Val = (Val >> 1) & 0x7f;
  }
  SmbSetA (Engine, Val);
}

/*--------------------------------------------------------------------
 * Register X access
 *--------------------------------------------------------------------*/

UINT8
SmbGetX (IN SMBEngine *Engine)
{
  return Engine->registerX;
}

VOID
SmbSetX (
  IN OUT SMBEngine  *Engine,
  IN     UINT8       Value
  )
{
  Engine->registerX = Value;
  SmbSetZN (Engine, Value);
}

/*--------------------------------------------------------------------
 * Register Y access
 *--------------------------------------------------------------------*/

UINT8
SmbGetY (IN SMBEngine *Engine)
{
  return Engine->registerY;
}

VOID
SmbSetY (
  IN OUT SMBEngine  *Engine,
  IN     UINT8       Value
  )
{
  Engine->registerY = Value;
  SmbSetZN (Engine, Value);
}

/*--------------------------------------------------------------------
 * Register S (stack pointer) access
 *--------------------------------------------------------------------*/

UINT8
SmbGetS (IN SMBEngine *Engine)
{
  return Engine->registerS;
}

VOID
SmbSetS (
  IN OUT SMBEngine  *Engine,
  IN     UINT8       Value
  )
{
  Engine->registerS = Value;
}

/*--------------------------------------------------------------------
 * CPU operations
 *--------------------------------------------------------------------*/

VOID
SmbCompare (
  IN OUT SMBEngine  *Engine,
  IN     UINT8       Value1,
  IN     UINT8       Value2
  )
{
  UINT8 Result = Value1 - Value2;
  Engine->c    = (Value1 >= Value2);
  SmbSetZN (Engine, Result);
}

VOID
SmbBit (
  IN OUT SMBEngine  *Engine,
  IN     UINT8       Value
  )
{
  Engine->n = ((Value & 0x80) != 0);
  Engine->z = ((Engine->registerA & Value) == 0);
}

VOID
SmbPha (IN OUT SMBEngine *Engine)
{
  SmbWriteByteRaw (Engine,
                   (UINT16)(0x100 | (UINT16)Engine->registerS),
                   Engine->registerA);
  Engine->registerS--;
}

VOID
SmbPla (IN OUT SMBEngine *Engine)
{
  Engine->registerS++;
  SmbSetA (Engine,
           SmbReadByte (Engine,
                        (UINT16)(0x100 | (UINT16)Engine->registerS)));
}

/*--------------------------------------------------------------------
 * JSR return stack
 *--------------------------------------------------------------------*/

VOID
SmbPushReturnIndex (
  IN OUT SMBEngine  *Engine,
  IN     INT32       Index
  )
{
  Engine->return_index_stack[++Engine->return_index_stack_top] = Index;
}

INT32
SmbPopReturnIndex (
  IN OUT SMBEngine  *Engine
  )
{
  return Engine->return_index_stack[Engine->return_index_stack_top--];
}
