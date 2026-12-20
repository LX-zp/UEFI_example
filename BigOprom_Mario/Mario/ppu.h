/**
 * @file
 * @brief NES Picture Processing Unit emulation (C port).
 *
 * Renders to a 256x240 UINT32 buffer.
 * Palette is stored in BGR format for UEFI GOP Blt() output.
 */
#ifndef PPU_H
#define PPU_H

#include <Uefi.h>

typedef struct SMBEngine SMBEngine;

typedef struct {
  SMBEngine  *Engine;
  UINT8       PpuCtrl;
  UINT8       PpuMask;
  UINT8       PpuStatus;
  UINT8       OamAddress;
  UINT8       PpuScrollX;
  UINT8       PpuScrollY;
  UINT8       Palette[32];
  UINT8       Nametable[2048];
  UINT8       Oam[256];
  UINT16      CurrentAddress;
  BOOLEAN     WriteToggle;
  UINT8       VramBuffer;
} PPU;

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

/*
 * Palette in 0xFFRRGGBB format for GOP output.
 * Indexed by NES color index (0-63).
 */
extern const UINT32  PpuPalette[64];

#endif /* PPU_H */
