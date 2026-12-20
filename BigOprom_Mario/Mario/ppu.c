/**
 * @file
 * @brief PPU emulation (C port of PPU.cpp).
 *
 * Renders NES frames to a 256x240 UINT32 buffer.
 * Palette stored in BGR format for direct UEFI GOP Blt() output.
 */
#include "smb_engine.h"
#include "ppu.h"

/*
 * Nametable mirroring lookup. Mode 1 = horizontal mirroring (SMB default).
 */
static const UINT8 NametableMirrorLookup[2][4] = {
  {0, 0, 1, 1},  /* Vertical */
  {0, 1, 0, 1}   /* Horizontal */
};

/*
 * Default NES palette converted to BGR format for GOP output.
 * Original RGB values are byte-swapped: 0xRRGGBB -> 0xBBGGRR.
 * Alpha channel set to 0xFF (opaque).
 */
/*
 * NES palette in 0xFFRRGGBB format.
 * On little-endian x64, UINT32=0xFFRRGGBB stores as bytes [BB,GG,RR,FF].
 * GOP Blt reads struct {Blue,Green,Red,Reserved} = {BB,GG,RR,FF} = correct.
 */
const UINT32 PpuPalette[64] = {
  0xFF7C7C7C, 0xFF0000FC, 0xFF0000BC, 0xFF4428BC,
  0xFF940084, 0xFFA80020, 0xFFA81000, 0xFF881400,
  0xFF503000, 0xFF007800, 0xFF006800, 0xFF005800,
  0xFF584000, 0xFF000000, 0xFF000000, 0xFF000000,
  0xFFBCBCBC, 0xFF0078F8, 0xFF0058F8, 0xFF6844FC,
  0xFFD800CC, 0xFFE40058, 0xFFF83800, 0xFFE45C10,
  0xFFAC7C00, 0xFF00B800, 0xFF00A800, 0xFF44A800,
  0xFF008888, 0xFF000000, 0xFF000000, 0xFF000000,
  0xFFF8F8F8, 0xFF3CBCFC, 0xFF6888FC, 0xFF9878F8,
  0xFFF878F8, 0xFFF85898, 0xFFF87858, 0xFFFCA044,
  0xFFF8B800, 0xFFB8F818, 0xFF58D854, 0xFF58F898,
  0xFF00E8D8, 0xFF787878, 0xFF000000, 0xFF000000,
  0xFFFCFCFC, 0xFFA4E4FC, 0xFFB8B8F8, 0xFFD8B8F8,
  0xFFF8B8F8, 0xFFF8A4C0, 0xFFF0D0B0, 0xFFFCE0A8,
  0xFFF8D878, 0xFFD8F878, 0xFFB8F8B8, 0xFFB8F8D8,
  0xFF00FCFC, 0xFFF8D8F8, 0xFF000000, 0xFF000000
};

/*--------------------------------------------------------------------
 * Internal helpers
 *--------------------------------------------------------------------*/

static UINT16
GetNametableIndex (
  IN UINT16  Address
  )
{
  INT32 Table, Offset, Mode = 1;  /* SMB uses horizontal mirroring */
  Address = (Address - 0x2000) % 0x1000;
  Table   = Address / 0x400;
  Offset  = Address % 0x400;
  return (UINT16)((NametableMirrorLookup[Mode][Table] * 0x400 + Offset) % 2048);
}

static UINT8
GetAttributeTableValue (
  IN PPU     *Ppu,
  IN UINT16   NametableAddress
  )
{
  INT32 Row, Col, Shift, Offset;
  NametableAddress = GetNametableIndex (NametableAddress);
  Row   = ((NametableAddress & 0x3e0) >> 5) / 4;
  Col   = (NametableAddress & 0x1f) / 4;
  Shift = ((NametableAddress & (1 << 6)) ? 4 : 0) +
          ((NametableAddress & (1 << 1)) ? 2 : 0);
  Offset = (NametableAddress & 0xc00) + 0x400 - 64 + (Row * 8 + Col);
  return (Ppu->Nametable[Offset] & (0x3 << Shift)) >> Shift;
}

static UINT8
ReadPpuByte (
  IN PPU     *Ppu,
  IN UINT16   Address
  )
{
  Address &= 0x3fff;
  if (Address < 0x2000) {
    /* CHR ROM data */
    return Ppu->Engine->chr[Address];
  } else if (Address < 0x3f00) {
    /* Nametable */
    return Ppu->Nametable[GetNametableIndex (Address)];
  }
  return 0;
}

static UINT8
ReadChr (
  IN PPU    *Ppu,
  IN INT32   Index
  )
{
  if (Index < 0x2000) {
    return Ppu->Engine->chr[Index];
  }
  return 0;
}

static UINT8
ReadDataRegister (
  IN OUT PPU  *Ppu
  )
{
  UINT8 Value = Ppu->VramBuffer;
  Ppu->VramBuffer = ReadPpuByte (Ppu, Ppu->CurrentAddress);
  if (!(Ppu->PpuCtrl & 0x04)) {
    Ppu->CurrentAddress++;
  } else {
    Ppu->CurrentAddress += 32;
  }
  return Value;
}

static VOID
WriteAddressRegister (
  IN OUT PPU   *Ppu,
  IN     UINT8  Value
  )
{
  if (!Ppu->WriteToggle) {
    /* Upper byte */
    Ppu->CurrentAddress = (Ppu->CurrentAddress & 0xff) |
                          (((UINT16)Value << 8) & 0xff00);
  } else {
    /* Lower byte */
    Ppu->CurrentAddress = (Ppu->CurrentAddress & 0xff00) | (UINT16)Value;
  }
  Ppu->WriteToggle = !Ppu->WriteToggle;
}

static VOID
WritePpuByte (
  IN OUT PPU    *Ppu,
  IN     UINT16  Address,
  IN     UINT8   Value
  )
{
  Address &= 0x3fff;
  if (Address < 0x2000) {
    /* CHR ROM - read only, ignore writes */
  } else if (Address < 0x3f00) {
    /* Nametable */
    Ppu->Nametable[GetNametableIndex (Address)] = Value;
  } else if (Address < 0x3f20) {
    /* Palette */
    Ppu->Palette[Address - 0x3f00] = Value;
    /* Mirroring */
    if (Address == 0x3f10 || Address == 0x3f14 ||
        Address == 0x3f18 || Address == 0x3f1c) {
      Ppu->Palette[Address - 0x3f10] = Value;
    }
  }
}

static VOID
WriteDataRegister (
  IN OUT PPU    *Ppu,
  IN     UINT8   Value
  )
{
  WritePpuByte (Ppu, Ppu->CurrentAddress, Value);
  if (!(Ppu->PpuCtrl & 0x04)) {
    Ppu->CurrentAddress++;
  } else {
    Ppu->CurrentAddress += 32;
  }
}

static VOID
RenderTile (
  IN PPU     *Ppu,
  OUT UINT32 *Buffer,
  IN  INT32   Index,
  IN  INT32   XOffset,
  IN  INT32   YOffset
  )
{
  UINT16  Tile;
  UINT8   Attribute;
  INT32   Row, Column;

  Tile = ReadPpuByte (Ppu, Index) +
         ((Ppu->PpuCtrl & 0x10) ? 256 : 0);
  Attribute = GetAttributeTableValue (Ppu, Index);

  for (Row = 0; Row < 8; Row++) {
    UINT8 Plane1 = ReadChr (Ppu, Tile * 16 + Row);
    UINT8 Plane2 = ReadChr (Ppu, Tile * 16 + Row + 8);
    for (Column = 0; Column < 8; Column++) {
      UINT8 PaletteIndex;
      UINT8 ColorIndex;
      UINT32 Pixel;
      INT32  X, Y;

      PaletteIndex = ((Plane1 & (1 << Column)) ? 1 : 0) +
                     ((Plane2 & (1 << Column)) ? 2 : 0);
      if (PaletteIndex == 0) {
        continue;
      }
      ColorIndex = Ppu->Palette[Attribute * 4 + PaletteIndex];
      Pixel = PpuPalette[ColorIndex];

      X = XOffset + (7 - Column);
      Y = YOffset + Row;
      if (X < 0 || X >= 256 || Y < 0 || Y >= 240) {
        continue;
      }
      Buffer[Y * 256 + X] = Pixel;
    }
  }
}

/*--------------------------------------------------------------------
 * Public interface
 *--------------------------------------------------------------------*/

VOID
PpuInit (
  OUT PPU        *Ppu,
  IN  SMBEngine  *Engine
  )
{
  Ppu->Engine         = Engine;
  Ppu->CurrentAddress = 0;
  Ppu->WriteToggle    = FALSE;
}

UINT8
PpuReadRegister (
  IN OUT PPU     *Ppu,
  IN     UINT16   Address
  )
{
  static INT32 Cycle = 0;

  switch (Address) {
  case 0x2002:  /* PPUSTATUS */
    Ppu->WriteToggle = FALSE;
    return (UINT8)((Cycle++ % 2 == 0) ? 0xC0 : 0x00);

  case 0x2004:  /* OAMDATA */
    return Ppu->Oam[Ppu->OamAddress];

  case 0x2007:  /* PPUDATA */
    return ReadDataRegister (Ppu);

  default:
    break;
  }
  return 0;
}

VOID
PpuRender (
  IN OUT PPU      *Ppu,
  OUT    UINT32   *Buffer
  )
{
  INT32 Index, X, Y, J, I;

  /* Clear buffer with background color (palette[0]) */
  for (Index = 0; Index < 256 * 240; Index++) {
    Buffer[Index] = PpuPalette[Ppu->Palette[0]];
  }

  /* Draw sprites behind background */
  if (Ppu->PpuMask & 0x10) {
    for (I = 63; I >= 0; I--) {
      UINT8 YPos, TileIdx, Attrib, XPos;
      UINT16 Tile;
      BOOLEAN FlipX, FlipY;
      INT32 Row, Column;

      YPos    = Ppu->Oam[I * 4];
      TileIdx = Ppu->Oam[I * 4 + 1];
      Attrib  = Ppu->Oam[I * 4 + 2];
      XPos    = Ppu->Oam[I * 4 + 3];

      if (!(Attrib & 0x20)) {
        continue;
      }
      if (YPos >= 0xef || XPos >= 0xf9) {
        continue;
      }
      YPos++;  /* Sprite data delayed by one scanline */

      Tile  = (UINT16)TileIdx + ((Ppu->PpuCtrl & 0x08) ? 256 : 0);
      FlipX = (Attrib & 0x40) != 0;
      FlipY = (Attrib & 0x80) != 0;

      for (Row = 0; Row < 8; Row++) {
        UINT8 Plane1 = ReadChr (Ppu, Tile * 16 + Row);
        UINT8 Plane2 = ReadChr (Ppu, Tile * 16 + Row + 8);
        for (Column = 0; Column < 8; Column++) {
          UINT8 PaletteIndex, ColorIndex;
          UINT32 Pixel;
          INT32 XOff, YOff, XPixel, YPixel;

          PaletteIndex = ((Plane1 & (1 << Column)) ? 1 : 0) +
                         ((Plane2 & (1 << Column)) ? 2 : 0);
          if (PaletteIndex == 0) {
            continue;
          }
          ColorIndex = Ppu->Palette[0x10 + (Attrib & 0x03) * 4 + PaletteIndex];
          Pixel = PpuPalette[ColorIndex];

          XOff = FlipX ? Column : (7 - Column);
          YOff = FlipY ? (7 - Row) : Row;
          XPixel = (INT32)XPos + XOff;
          YPixel = (INT32)YPos + YOff;
          if (XPixel < 0 || XPixel >= 256 || YPixel < 0 || YPixel >= 240) {
            continue;
          }
          Buffer[YPixel * 256 + XPixel] = Pixel;
        }
      }
    }
  }

  /* Draw background (nametable) */
  if (Ppu->PpuMask & 0x08) {
    INT32 ScrollX = (INT32)Ppu->PpuScrollX +
                    ((Ppu->PpuCtrl & 0x01) ? 256 : 0);
    INT32 XMin = ScrollX / 8;
    INT32 XMax = (ScrollX + 256) / 8;

    /* Status bar (rows 0-3) - no scroll */
    for (X = 0; X < 32; X++) {
      for (Y = 0; Y < 4; Y++) {
        RenderTile (Ppu, Buffer, 0x2000 + 32 * Y + X, X * 8, Y * 8);
      }
    }

    /* Scrolling area (rows 4-29) */
    for (X = XMin; X <= XMax; X++) {
      for (Y = 4; Y < 30; Y++) {
        INT32 TileIndex;
        if (X < 32) {
          TileIndex = 0x2000 + 32 * Y + X;
        } else if (X < 64) {
          TileIndex = 0x2400 + 32 * Y + (X - 32);
        } else {
          TileIndex = 0x2800 + 32 * Y + (X - 64);
        }
        RenderTile (Ppu, Buffer, TileIndex,
                    X * 8 - ScrollX, Y * 8);
      }
    }
  }

  /* Draw sprites in front of background */
  if (Ppu->PpuMask & 0x10) {
    for (J = 64; J > 0; J--) {
      UINT8 YPos, TileIdx, Attrib, XPos;
      UINT16 Tile;
      BOOLEAN FlipX, FlipY;
      INT32 Row, Column;

      I = J % 64;  /* Process sprite 0 first, then 63, 62, ..., 1 */

      YPos    = Ppu->Oam[I * 4];
      TileIdx = Ppu->Oam[I * 4 + 1];
      Attrib  = Ppu->Oam[I * 4 + 2];
      XPos    = Ppu->Oam[I * 4 + 3];

      /* Skip behind-background sprites, except sprite 0 with tile 0xFF */
      if ((Attrib & 0x20) && !(I == 0 && TileIdx == 0xff)) {
        continue;
      }
      if (YPos >= 0xef || XPos >= 0xf9) {
        continue;
      }
      YPos++;

      Tile  = (UINT16)TileIdx + ((Ppu->PpuCtrl & 0x08) ? 256 : 0);
      FlipX = (Attrib & 0x40) != 0;
      FlipY = (Attrib & 0x80) != 0;

      for (Row = 0; Row < 8; Row++) {
        UINT8 Plane1 = ReadChr (Ppu, Tile * 16 + Row);
        UINT8 Plane2 = ReadChr (Ppu, Tile * 16 + Row + 8);
        for (Column = 0; Column < 8; Column++) {
          UINT8 PaletteIndex, ColorIndex;
          UINT32 Pixel;
          INT32 XOff, YOff, XPixel, YPixel;

          PaletteIndex = ((Plane1 & (1 << Column)) ? 1 : 0) +
                         ((Plane2 & (1 << Column)) ? 2 : 0);
          if (PaletteIndex == 0) {
            continue;
          }
          ColorIndex = Ppu->Palette[0x10 + (Attrib & 0x03) * 4 + PaletteIndex];
          Pixel = PpuPalette[ColorIndex];

          XOff = FlipX ? Column : (7 - Column);
          YOff = FlipY ? (7 - Row) : Row;
          XPixel = (INT32)XPos + XOff;
          YPixel = (INT32)YPos + YOff;
          if (XPixel < 0 || XPixel >= 256 || YPixel < 0 || YPixel >= 240) {
            continue;
          }

          /* Special case: sprite 0 tile 0xFF in SMB (coin indicator) */
          if (I == 0 && TileIdx == 0xff &&
              Row == 5 && Column > 3 && Column < 6) {
            continue;
          }
          Buffer[YPixel * 256 + XPixel] = Pixel;
        }
      }
    }
  }
}

VOID
PpuWriteDma (
  IN OUT PPU    *Ppu,
  IN     UINT8   Page
  )
{
  UINT16 Address = (UINT16)Page << 8;
  INT32  I;
  for (I = 0; I < 256; I++) {
    Ppu->Oam[Ppu->OamAddress] = SmbReadByte (Ppu->Engine, Address);
    Address++;
    Ppu->OamAddress++;
  }
}

VOID
PpuWriteRegister (
  IN OUT PPU     *Ppu,
  IN     UINT16   Address,
  IN     UINT8    Value
  )
{
  switch (Address) {
  case 0x2000:  /* PPUCTRL */
    Ppu->PpuCtrl = Value;
    break;

  case 0x2001:  /* PPUMASK */
    Ppu->PpuMask = Value;
    break;

  case 0x2003:  /* OAMADDR */
    Ppu->OamAddress = Value;
    break;

  case 0x2004:  /* OAMDATA */
    Ppu->Oam[Ppu->OamAddress] = Value;
    Ppu->OamAddress++;
    break;

  case 0x2005:  /* PPUSCROLL */
    if (!Ppu->WriteToggle) {
      Ppu->PpuScrollX = Value;
    } else {
      Ppu->PpuScrollY = Value;
    }
    Ppu->WriteToggle = !Ppu->WriteToggle;
    break;

  case 0x2006:  /* PPUADDR */
    WriteAddressRegister (Ppu, Value);
    break;

  case 0x2007:  /* PPUDATA */
    WriteDataRegister (Ppu, Value);
    break;

  default:
    break;
  }
}
