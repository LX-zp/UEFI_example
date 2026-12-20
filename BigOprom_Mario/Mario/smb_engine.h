/**
 * @file
 * @brief SMB Engine - central struct and all helper functions for the C port.
 *
 * Combines the original SMBEngine.hpp (CPU emulation, memory access, flags)
 * and MemoryAccess.hpp/cpp (operator overloading converted to explicit functions).
 * APU has been removed (no audio in UEFI port).
 */
#ifndef SMB_ENGINE_H
#define SMB_ENGINE_H

#include <Uefi.h>
#include "smb_data_pointers.h"
#include "controller.h"
#include "ppu.h"

/*
 * SMBEngine - Central engine struct aggregating all NES subsystems.
 */
typedef struct SMBEngine {
  /*
   * CPU flags (6502: C=carry, Z=zero, N=negative)
   */
  BOOLEAN c;
  BOOLEAN z;
  BOOLEAN n;

  /*
   * CPU registers (raw values). The original MemoryAccess wrappers
   * (a, x, y, s) are replaced by get/set functions that manage flags.
   */
  UINT8  registerA;
  UINT8  registerX;
  UINT8  registerY;
  UINT8  registerS;

  /*
   * Memory
   */
  UINT8  data_storage[0x8000];  /* 32KB constant data storage */
  UINT8  ram[0x800];            /* 2KB NES RAM */
  UINT8 *chr;                   /* Pointer to CHR data from ROM */

  /*
   * Subsystems
   */
  PPU         ppu;
  Controller  controller1;
  Controller  controller2;

  /*
   * JSR return stack (to replace pushReturnIndex/popReturnIndex)
   */
  INT32 return_index_stack[100];
  INT32 return_index_stack_top;

  /*
   * Data pointers to ROM constant data
   */
  SMBDataPointers data_pointers;

} SMBEngine;

/*--------------------------------------------------------------------
 * Engine lifecycle
 *--------------------------------------------------------------------*/

VOID
SmbEngineInit (
  OUT SMBEngine  *Engine,
  IN  UINT8      *ChrData
  );

VOID
SmbEngineReset (
  IN OUT SMBEngine  *Engine
  );

VOID
SmbEngineUpdate (
  IN OUT SMBEngine  *Engine
  );

VOID
SmbEngineRender (
  IN OUT SMBEngine  *Engine,
  OUT    UINT32     *Buffer
  );

/*--------------------------------------------------------------------
 * Memory read/write (access NES address space)
 *--------------------------------------------------------------------*/

/**
 * Read a byte from the NES address space (with PPU/IO side effects).
 */
UINT8
SmbReadByte (
  IN OUT SMBEngine  *Engine,
  IN     UINT16      Address
  );

/**
 * Write a byte to the NES address space (with PPU/IO side effects).
 * Does NOT set Z/N flags.
 */
VOID
SmbWriteByteRaw (
  IN OUT SMBEngine  *Engine,
  IN     UINT16      Address,
  IN     UINT8       Value
  );

/**
 * Read a 16-bit little-endian word from the NES address space.
 */
UINT16
SmbReadWord (
  IN OUT SMBEngine  *Engine,
  IN     UINT8       Address
  );

/**
 * Write a block of constant data into the data storage area.
 */
VOID
SmbWriteBlock (
  IN OUT SMBEngine     *Engine,
  IN     UINT16         Address,
  IN     const UINT8   *Data,
  IN     UINTN          Length
  );

/*--------------------------------------------------------------------
 * Memory access with flag management (replaces MemoryAccess operators)
 *
 * smb_peek:  read byte from address, NO flag side effects
 * smb_poke:  write byte to address, sets Z/N flags on the written value
 * smb_adc_*: add with carry (ADC), sets C/Z/N
 * smb_sbc_*: subtract with carry (SBC), sets C/Z/N
 * smb_rol_*: rotate left through carry
 * smb_ror_*: rotate right through carry
 *--------------------------------------------------------------------*/

UINT8 SmbPeek (IN OUT SMBEngine *Engine, IN UINT16 Address);
VOID  SmbPoke (IN OUT SMBEngine *Engine, IN UINT16 Address, IN UINT8 Value);

/* ADC / SBC for memory locations */
VOID SmbAdcMem (IN OUT SMBEngine *Engine, IN UINT16 Address, IN UINT8 Value);
VOID SmbSbcMem (IN OUT SMBEngine *Engine, IN UINT16 Address, IN UINT8 Value);

/* Logical ops for memory locations */
VOID SmbAndMem (IN OUT SMBEngine *Engine, IN UINT16 Address, IN UINT8 Value);
VOID SmbOraMem (IN OUT SMBEngine *Engine, IN UINT16 Address, IN UINT8 Value);
VOID SmbEorMem (IN OUT SMBEngine *Engine, IN UINT16 Address, IN UINT8 Value);

/* Increment/decrement for memory locations */
VOID SmbIncMem (IN OUT SMBEngine *Engine, IN UINT16 Address);
VOID SmbDecMem (IN OUT SMBEngine *Engine, IN UINT16 Address);

/* Shift for memory locations */
VOID SmbShlMem (IN OUT SMBEngine *Engine, IN UINT16 Address, IN INT32 Shift);
VOID SmbShrMem (IN OUT SMBEngine *Engine, IN UINT16 Address, IN INT32 Shift);

/* Rotate for memory locations */
VOID SmbRolMem (IN OUT SMBEngine *Engine, IN UINT16 Address);
VOID SmbRorMem (IN OUT SMBEngine *Engine, IN UINT16 Address);

/*--------------------------------------------------------------------
 * Register access (get/set with flag management)
 *--------------------------------------------------------------------*/

/* Register A */
UINT8 SmbGetA (IN SMBEngine *Engine);
VOID  SmbSetA (IN OUT SMBEngine *Engine, IN UINT8 Value);
VOID  SmbAdcA (IN OUT SMBEngine *Engine, IN UINT8 Value);
VOID  SmbSbcA (IN OUT SMBEngine *Engine, IN UINT8 Value);
VOID  SmbAndA (IN OUT SMBEngine *Engine, IN UINT8 Value);
VOID  SmbOraA (IN OUT SMBEngine *Engine, IN UINT8 Value);
VOID  SmbEorA (IN OUT SMBEngine *Engine, IN UINT8 Value);
VOID  SmbIncA (IN OUT SMBEngine *Engine);
VOID  SmbDecA (IN OUT SMBEngine *Engine);
VOID  SmbRolA (IN OUT SMBEngine *Engine);
VOID  SmbRorA (IN OUT SMBEngine *Engine);
VOID  SmbShlA (IN OUT SMBEngine *Engine, IN INT32 Shift);
VOID  SmbShrA (IN OUT SMBEngine *Engine, IN INT32 Shift);

/* Register X */
UINT8 SmbGetX (IN SMBEngine *Engine);
VOID  SmbSetX (IN OUT SMBEngine *Engine, IN UINT8 Value);

/* Register Y */
UINT8 SmbGetY (IN SMBEngine *Engine);
VOID  SmbSetY (IN OUT SMBEngine *Engine, IN UINT8 Value);

/* Register S (stack pointer) */
UINT8 SmbGetS (IN SMBEngine *Engine);
VOID  SmbSetS (IN OUT SMBEngine *Engine, IN UINT8 Value);

/*--------------------------------------------------------------------
 * CPU operations
 *--------------------------------------------------------------------*/

VOID SmbSetZN  (IN OUT SMBEngine *Engine, IN UINT8 Value);
VOID SmbCompare (IN OUT SMBEngine *Engine, IN UINT8 Value1, IN UINT8 Value2);
VOID SmbBit     (IN OUT SMBEngine *Engine, IN UINT8 Value);
VOID SmbPha     (IN OUT SMBEngine *Engine);
VOID SmbPla     (IN OUT SMBEngine *Engine);

/*--------------------------------------------------------------------
 * JSR return stack
 *--------------------------------------------------------------------*/

VOID  SmbPushReturnIndex (IN OUT SMBEngine *Engine, IN INT32 Index);
INT32 SmbPopReturnIndex  (IN OUT SMBEngine *Engine);

/*--------------------------------------------------------------------
 * Game code entry (the big function, smb_code.c)
 *--------------------------------------------------------------------*/

VOID
SmbCode (
  IN OUT SMBEngine  *Engine,
  IN     INT32       Mode
  );

/*--------------------------------------------------------------------
 * Data loading (smb_data.c)
 *--------------------------------------------------------------------*/

VOID
SmbLoadConstantData (
  IN OUT SMBEngine  *Engine
  );

/*--------------------------------------------------------------------
 * Data pointer init (smb_data_pointers.c)
 *--------------------------------------------------------------------*/

VOID
SmbDataPointersInit (
  OUT SMBDataPointers  *Ptrs
  );

/*--------------------------------------------------------------------
 * PPU interface (ppu.h)
 *--------------------------------------------------------------------*/

VOID
PpuInit (
  OUT PPU        *Ppu,
  IN  SMBEngine  *Engine
  );

UINT8
PpuReadRegister (
  IN OUT PPU      *Ppu,
  IN     UINT16    Address
  );

VOID
PpuRender (
  IN OUT PPU      *Ppu,
  OUT    UINT32   *Buffer
  );

VOID
PpuWriteDma (
  IN OUT PPU    *Ppu,
  IN     UINT8   Page
  );

VOID
PpuWriteRegister (
  IN OUT PPU     *Ppu,
  IN     UINT16   Address,
  IN     UINT8    Value
  );

/*--------------------------------------------------------------------
 * Controller interface (controller.h)
 *--------------------------------------------------------------------*/

VOID
ControllerInit (
  OUT Controller  *Ctrl
  );

UINT8
ControllerReadByte (
  IN Controller  *Ctrl
  );

VOID
ControllerSetButtonState (
  IN OUT Controller  *Ctrl,
  IN     UINT8        Button,
  IN     BOOLEAN      State
  );

VOID
ControllerWriteByte (
  IN OUT Controller  *Ctrl,
  IN     UINT8        Value
  );

#endif /* SMB_ENGINE_H */
