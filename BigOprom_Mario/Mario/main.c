/**
 * @file
 * @brief UEFI entry point and game loop for Enhanced Super Mario Bros.
 *
 * 3x integer scaling with centered output.  Key hold state is preserved
 * across frames so that slow UEFI key-repeat doesn't cause dropped input.
 * Renders a title overlay using an embedded 8x8 font.
 *
 * Hacks (all via RAM patching, no smb_code.c changes needed):
 *   - 99 lives on game start (SMB shows crown icon for 10+, this is normal)
 *   - Mario starts as Big Fire Mario
 *   - World select (B key) + Level select (Up/Down) on title screen
 *   - Hard mode disabled (enemies stay normal)
 *   - Jump height ~1.7x original
 */
#include <Uefi.h>
#include <Protocol/GraphicsOutput.h>
#include <Library/UefiLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/BaseMemoryLib.h>

#include "constants.h"
#include "smb_engine.h"
#include "chr_data.h"

#define SCALE        3
#define HOLD_FRAMES  3
#define FONT_SCALE   2
#define GLYPH_W      8
#define GLYPH_H      8

#define RAM(A)  mEngine.ram[(A) & 0x7ff]

#define ADDR_OPERMODE            0x0770
#define ADDR_OPERMODE_TASK       0x0772
#define ADDR_NUMBEROFLIVES       0x075a
#define ADDR_OFFSCR_NUMBEROFLIVES 0x07fe
#define ADDR_PLAYERSTATUS        0x0756
#define ADDR_PLAYERSIZE          0x0754
#define ADDR_PRIMARYHARDMODE     0x076a
#define ADDR_SECONDARYHARDMODE   0x06cc
#define ADDR_WORLDSELECTFLAG     0x07fc
#define ADDR_WORLDSELECTNUM      0x076b
#define ADDR_WORLDNUMBER         0x075f
#define ADDR_AREANUMBER          0x0760
#define ADDR_DEMOTIMER           0x07a2

/*----------------------------------------------------------------------------
 * 8x8 bitmap font — uppercase A-Z + space + digits + dash
 *----------------------------------------------------------------------------*/
static const UINT8  Font8x8[38][GLYPH_H] = {
  { 0x18,0x3C,0x66,0x7E,0x66,0x66,0x66,0x00 }, /* A 0 */
  { 0x7C,0x66,0x66,0x7C,0x66,0x66,0x7C,0x00 }, /* B 1 */
  { 0x3C,0x66,0x60,0x60,0x60,0x66,0x3C,0x00 }, /* C 2 */
  { 0x78,0x6C,0x66,0x66,0x66,0x6C,0x78,0x00 }, /* D 3 */
  { 0x7E,0x60,0x60,0x78,0x60,0x60,0x7E,0x00 }, /* E 4 */
  { 0x7E,0x60,0x60,0x78,0x60,0x60,0x60,0x00 }, /* F 5 */
  { 0x3C,0x66,0x60,0x6E,0x66,0x66,0x3C,0x00 }, /* G 6 */
  { 0x66,0x66,0x66,0x7E,0x66,0x66,0x66,0x00 }, /* H 7 */
  { 0x7E,0x18,0x18,0x18,0x18,0x18,0x7E,0x00 }, /* I 8 */
  { 0x1E,0x0C,0x0C,0x0C,0x0C,0x6C,0x38,0x00 }, /* J 9 */
  { 0x66,0x6C,0x78,0x70,0x78,0x6C,0x66,0x00 }, /* K 10 */
  { 0x60,0x60,0x60,0x60,0x60,0x60,0x7E,0x00 }, /* L 11 */
  { 0x63,0x77,0x7F,0x6B,0x63,0x63,0x63,0x00 }, /* M 12 */
  { 0x66,0x76,0x7E,0x7E,0x6E,0x66,0x66,0x00 }, /* N 13 */
  { 0x3C,0x66,0x66,0x66,0x66,0x66,0x3C,0x00 }, /* O 14 */
  { 0x7C,0x66,0x66,0x7C,0x60,0x60,0x60,0x00 }, /* P 15 */
  { 0x3C,0x66,0x66,0x66,0x66,0x3C,0x0E,0x00 }, /* Q 16 */
  { 0x7C,0x66,0x66,0x7C,0x78,0x6C,0x66,0x00 }, /* R 17 */
  { 0x3C,0x66,0x60,0x3C,0x06,0x66,0x3C,0x00 }, /* S 18 */
  { 0x7E,0x18,0x18,0x18,0x18,0x18,0x18,0x00 }, /* T 19 */
  { 0x66,0x66,0x66,0x66,0x66,0x66,0x3C,0x00 }, /* U 20 */
  { 0x66,0x66,0x66,0x66,0x66,0x3C,0x18,0x00 }, /* V 21 */
  { 0x63,0x63,0x63,0x6B,0x7F,0x77,0x63,0x00 }, /* W 22 */
  { 0x66,0x66,0x3C,0x18,0x3C,0x66,0x66,0x00 }, /* X 23 */
  { 0x66,0x66,0x66,0x3C,0x18,0x18,0x18,0x00 }, /* Y 24 */
  { 0x7E,0x06,0x0C,0x18,0x30,0x60,0x7E,0x00 }, /* Z 25 */
  { 0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00 }, /* space 26 */
  { 0x3C,0x66,0x6E,0x76,0x66,0x66,0x3C,0x00 }, /* 0 27 */
  { 0x18,0x38,0x18,0x18,0x18,0x18,0x7E,0x00 }, /* 1 28 */
  { 0x3C,0x66,0x06,0x0C,0x30,0x60,0x7E,0x00 }, /* 2 29 */
  { 0x3C,0x66,0x06,0x1C,0x06,0x66,0x3C,0x00 }, /* 3 30 */
  { 0x0C,0x1C,0x2C,0x4C,0x7E,0x0C,0x0C,0x00 }, /* 4 31 */
  { 0x7E,0x60,0x7C,0x06,0x06,0x66,0x3C,0x00 }, /* 5 32 */
  { 0x3C,0x66,0x60,0x7C,0x66,0x66,0x3C,0x00 }, /* 6 33 */
  { 0x7E,0x06,0x0C,0x18,0x30,0x30,0x30,0x00 }, /* 7 34 */
  { 0x3C,0x66,0x66,0x3C,0x66,0x66,0x3C,0x00 }, /* 8 35 */
  { 0x3C,0x66,0x66,0x3E,0x06,0x66,0x3C,0x00 }, /* 9 36 */
  { 0x00,0x00,0x00,0x7E,0x00,0x00,0x00,0x00 }, /* - 37 */
};

static const UINT8 *
GetGlyph (CHAR16 Ch)
{
  if (Ch >= L'A' && Ch <= L'Z') return Font8x8[Ch - L'A'];
  if (Ch >= L'a' && Ch <= L'z') return Font8x8[Ch - L'a'];
  if (Ch >= L'0' && Ch <= L'9') return Font8x8[27 + (Ch - L'0')];
  if (Ch == L'-') return Font8x8[37];
  return Font8x8[26];
}

static UINTN
TextWidth (CONST CHAR16 *Str)
{
  UINTN W = 0;
  while (*Str) { W += GLYPH_W * FONT_SCALE; Str++; }
  return W;
}

/*----------------------------------------------------------------------------
 * Globals
 *----------------------------------------------------------------------------*/
static EFI_GRAPHICS_OUTPUT_PROTOCOL  *mGop          = NULL;
static UINT32                        *mRenderBuffer = NULL;
static UINT32                        *mBackBuffer   = NULL;
static SMBEngine                      mEngine;
static UINT32                         mScreenW, mScreenH;
static UINT32                         mGameW, mGameH;
static INT32                          mOffsetX, mOffsetY;
static UINTN                          mButtonHold[8];
static UINTN                          mJumpMode = 2; /* 0=normal,1=1.5x,2=2x */
static const UINT8                    mJumpTable[3][5] = {
  { 0xFC, 0xFC, 0xFC, 0xFB, 0xFB }, /* normal */
  { 0xFA, 0xFA, 0xFA, 0xF8, 0xF8 }, /* 1.5x   */
  { 0xF7, 0xF7, 0xF7, 0xF5, 0xF5 }, /* 2x     */
};

static EFI_STATUS
InitGop (VOID)
{
  EFI_STATUS                           Status;
  UINTN                                SizeOfInfo;
  EFI_GRAPHICS_OUTPUT_MODE_INFORMATION *ModeInfo;
  UINT32                               ModeNum, Index;

  Status = gBS->LocateProtocol (&gEfiGraphicsOutputProtocolGuid, NULL, (VOID **)&mGop);
  if (EFI_ERROR (Status)) return Status;

  ModeNum = mGop->Mode->Mode;
  for (Index = 0; Index < mGop->Mode->MaxMode; Index++) {
    Status = mGop->QueryMode (mGop, Index, &SizeOfInfo, &ModeInfo);
    if (!EFI_ERROR (Status)) {
      if (ModeInfo->HorizontalResolution >= 1024 &&
          ModeInfo->VerticalResolution   >= 768) {
        ModeNum = Index;
        break;
      }
      if (ModeInfo->HorizontalResolution == 800 &&
          ModeInfo->VerticalResolution   == 600) {
        ModeNum = Index;
      }
    }
  }
  mGop->SetMode (mGop, ModeNum);

  mScreenW = mGop->Mode->Info->HorizontalResolution;
  mScreenH = mGop->Mode->Info->VerticalResolution;
  mGameW   = RENDER_WIDTH  * SCALE;
  mGameH   = RENDER_HEIGHT * SCALE;
  mOffsetX = (INT32)((mScreenW - mGameW) / 2);
  mOffsetY = (INT32)((mScreenH - mGameH) / 2);
  if (mOffsetX < 0) mOffsetX = 0;
  if (mOffsetY < 0) mOffsetY = 0;

  Print (L"GOP: %dx%d  Game: %dx%d @ (%d,%d)\n",
         mScreenW, mScreenH, mGameW, mGameH, mOffsetX, mOffsetY);
  return EFI_SUCCESS;
}

static EFI_STATUS
InitBuffers (VOID)
{
  UINTN Size;

  Size = RENDER_WIDTH * RENDER_HEIGHT * sizeof (UINT32);
  mRenderBuffer = AllocatePool (Size);
  if (mRenderBuffer == NULL) return EFI_OUT_OF_RESOURCES;
  ZeroMem (mRenderBuffer, Size);

  Size = mScreenW * mScreenH * sizeof (UINT32);
  mBackBuffer = AllocatePool (Size);
  if (mBackBuffer == NULL) return EFI_OUT_OF_RESOURCES;

  return EFI_SUCCESS;
}

static VOID
Scale3x (VOID)
{
  UINT32 X, Y, Row, Col, Pixel, DstX, DstY, Stride;

  ZeroMem (mBackBuffer, mScreenW * mScreenH * sizeof (UINT32));
  Stride = mScreenW;

  for (Y = 0; Y < RENDER_HEIGHT; Y++) {
    DstY = mOffsetY + Y * SCALE;
    for (X = 0; X < RENDER_WIDTH; X++) {
      Pixel = mRenderBuffer[Y * RENDER_WIDTH + X];
      DstX  = mOffsetX + X * SCALE;
      for (Row = 0; Row < SCALE; Row++) {
        for (Col = 0; Col < SCALE; Col++) {
          mBackBuffer[(DstY + Row) * Stride + DstX + Col] = Pixel;
        }
      }
    }
  }
}

static VOID
DrawGlyph (INT32 BaseX, INT32 BaseY, CONST UINT8 *Glyph)
{
  INT32 Row, Col, R, C, Px, Py;

  for (Row = 0; Row < GLYPH_H; Row++) {
    for (Col = 0; Col < GLYPH_W; Col++) {
      if (!(Glyph[Row] & (1 << (7 - Col)))) continue;
      for (R = 0; R < FONT_SCALE; R++) {
        for (C = 0; C < FONT_SCALE; C++) {
          Px = BaseX + Col * FONT_SCALE + C;
          Py = BaseY + Row * FONT_SCALE + R;
          if (Px + 1 < (INT32)mScreenW && Py + 1 < (INT32)mScreenH)
            mBackBuffer[(Py + 1) * mScreenW + (Px + 1)] = 0xFF000000;
          if (Px >= 0 && Px < (INT32)mScreenW && Py >= 0 && Py < (INT32)mScreenH)
            mBackBuffer[Py * mScreenW + Px] = 0xFFEEEEEE;
        }
      }
    }
  }
}

static VOID
DrawText (CONST CHAR16 *Str)
{
  UINTN Tw = TextWidth (Str);
  INT32 X  = (INT32)((mScreenW - Tw) / 2);
  INT32 Y;

  if (mOffsetY >= (INT32)(GLYPH_H * FONT_SCALE + 4))
    Y = (INT32)(mOffsetY - GLYPH_H * FONT_SCALE - 4);
  else
    Y = mOffsetY + 4;

  while (*Str) {
    DrawGlyph (X, Y, GetGlyph (*Str));
    X += (INT32)(GLYPH_W * FONT_SCALE);
    Str++;
  }
}

static VOID
BlitToScreen (VOID)
{
  if (mGop == NULL || mBackBuffer == NULL) return;
  mGop->Blt (mGop, (EFI_GRAPHICS_OUTPUT_BLT_PIXEL *)mBackBuffer,
             EfiBltBufferToVideo, 0, 0, 0, 0,
             mScreenW, mScreenH, mScreenW * sizeof (UINT32));
}

static VOID
SetButton (UINT8 Button, BOOLEAN State, Controller *Ctrl)
{
  ControllerSetButtonState (Ctrl, Button, State);
  mButtonHold[Button] = State ? HOLD_FRAMES : 0;
}

static VOID
UpdateButtonHolds (Controller *Ctrl)
{
  UINTN i;
  for (i = 0; i < 8; i++) {
    if (mButtonHold[i] > 0) {
      mButtonHold[i]--;
      ControllerSetButtonState (Ctrl, (UINT8)i, (mButtonHold[i] > 0));
    } else {
      ControllerSetButtonState (Ctrl, (UINT8)i, FALSE);
    }
  }
}

/*
 * Poll keyboard. On title screen, Up/Down are used for level select
 * instead of gamepad.  Left/Right/WASD are suppressed on title screen
 * so they don't interfere with the B-button exact-equality check in the
 * game's world-select logic.
 */
static BOOLEAN
PollKeyboard (Controller *Ctrl, BOOLEAN bTitleScreen, INT8 *OutLevelDelta)
{
  EFI_STATUS    Status;
  EFI_INPUT_KEY Key;
  BOOLEAN       Exit = FALSE;

  if (OutLevelDelta) *OutLevelDelta = 0;

  while (TRUE) {
    Status = gST->ConIn->ReadKeyStroke (gST->ConIn, &Key);
    if (EFI_ERROR (Status)) break;

    switch (Key.ScanCode) {
    case SCAN_UP:
      if (bTitleScreen) { if (OutLevelDelta) *OutLevelDelta = 1; }
      else              { SetButton (BUTTON_UP,    TRUE, Ctrl); }
      break;
    case SCAN_DOWN:
      if (bTitleScreen) { if (OutLevelDelta) *OutLevelDelta = -1; }
      else              { SetButton (BUTTON_DOWN,  TRUE, Ctrl); }
      break;
    case SCAN_LEFT:
      if (!bTitleScreen) SetButton (BUTTON_LEFT,  TRUE, Ctrl);
      break;
    case SCAN_RIGHT:
      if (!bTitleScreen) SetButton (BUTTON_RIGHT, TRUE, Ctrl);
      break;
    case SCAN_ESC:
      Exit = TRUE;
      break;
    default:
      break;
    }
    switch (Key.UnicodeChar) {
    case L'x': case L'X': SetButton (BUTTON_A, TRUE, Ctrl); break;
    case L'z': case L'Z': SetButton (BUTTON_B, TRUE, Ctrl); break;
    case L'1':            SetButton (BUTTON_B, TRUE, Ctrl); break;
    case L'2':
      if (bTitleScreen) { if (OutLevelDelta) *OutLevelDelta = 2; }
      if (!bTitleScreen) SetButton (BUTTON_A, TRUE, Ctrl);
      break;
    case L'3':
      if (!bTitleScreen) {
        /* Cycle: 2 → 1 → 0 → 1 → 2 ... */
        static const UINTN Cycle[4] = {2, 1, 0, 1};
        static UINTN       Idx = 0;
        Idx = (Idx + 1) & 3;
        mJumpMode = Cycle[Idx];
      }
      break;
    case CHAR_CARRIAGE_RETURN: SetButton (BUTTON_START,  TRUE, Ctrl); break;
    case CHAR_BACKSPACE:       SetButton (BUTTON_SELECT, TRUE, Ctrl); break;
    case L'b': case L'B':
      SetButton (BUTTON_B, TRUE, Ctrl);
      break;
    case L'w': case L'W':
      if (bTitleScreen) { if (OutLevelDelta) *OutLevelDelta = 1; }
      else              { SetButton (BUTTON_UP,    TRUE, Ctrl); }
      break;
    case L's': case L'S':
      if (bTitleScreen) { if (OutLevelDelta) *OutLevelDelta = -1; }
      else              { SetButton (BUTTON_DOWN,  TRUE, Ctrl); }
      break;
    case L'a': case L'A':
      if (!bTitleScreen) SetButton (BUTTON_LEFT,  TRUE, Ctrl);
      break;
    case L'd': case L'D':
      if (!bTitleScreen) SetButton (BUTTON_RIGHT, TRUE, Ctrl);
      break;
    case L'r': case L'R':
      SmbEngineReset (&mEngine);
      {
        UINT8 *J = &mEngine.data_storage[0x98B7 - 0x8000];
        UINTN  i;
        for (i = 0; i < 5; i++) J[i] = mJumpTable[mJumpMode][i];
      }
      RAM(ADDR_WORLDSELECTFLAG) = 1;
      RAM(ADDR_DEMOTIMER)       = 0x18;
      break;
    default:
      break;
    }
  }
  return Exit;
}

EFI_STATUS
EFIAPI
UefiMain (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  EFI_STATUS  Status;
  BOOLEAN     mGamePatched;
  UINT8       OperMode;
  INT8        LevelDelta;

  Print (L"\n=== Enhanced Super Mario Bros. - UEFI ===\n");

  Status = InitGop ();
  if (EFI_ERROR (Status)) return Status;

  Status = InitBuffers ();
  if (EFI_ERROR (Status)) return Status;

  SmbEngineInit (&mEngine, (UINT8 *)ChrData);
  SmbEngineReset (&mEngine);

  /* One-time init: world select enabled + DemoTimer so B works before demo */
  RAM(ADDR_WORLDSELECTFLAG) = 1;
  RAM(ADDR_DEMOTIMER)       = 0x18;

  /* Apply initial jump table */
  {
    UINT8 *J = &mEngine.data_storage[0x98B7 - 0x8000];
    UINTN  i;
    for (i = 0; i < 5; i++) J[i] = mJumpTable[mJumpMode][i];
  }

  Print (L"Enhanced SMB ready.  B=World  Up/Down=Level  Enter=Start  R=Reset  ESC=Exit\n");

  mGamePatched = FALSE;

  while (TRUE) {
    BOOLEAN Exit;

    OperMode   = RAM(ADDR_OPERMODE);
    LevelDelta = 0;

    Exit = PollKeyboard (&mEngine.controller1,
                         (OperMode == 0),
                         &LevelDelta);
    if (Exit) break;

    /*
     * Level select on title screen.  Cycle AreaNumber 0..4 (5 slots:
     * normal levels + bonus areas).  Also set LevelNumber so the
     * in-game "WORLD X-Y" display shows the correct level number.
     */
    #define MAX_AREA 4
    if (LevelDelta == 2 || LevelDelta == 1) {
      UINT8 A = RAM(ADDR_AREANUMBER) + 1;
      if (A > MAX_AREA) A = 0;
      RAM(ADDR_AREANUMBER)  = A;
      /*
       * Map AreaNumber → LevelNumber for correct in-game display
       * and game logic (Bowser, etc.).  Area index 2 is bonus room.
       * Mapping: 0→0, 1→1, 2→1, 3→2, 4→3
       */
      { UINT8 LN = A; if (LN >= 2) LN--; RAM(0x075c) = LN; }
    } else if (LevelDelta == -1) {
      UINT8 A = RAM(ADDR_AREANUMBER);
      if (A == 0) A = MAX_AREA + 1;
      A--;
      RAM(ADDR_AREANUMBER)  = A;
      { UINT8 LN = A; if (LN >= 2) LN--; RAM(0x075c) = LN; }
    }

    UpdateButtonHolds (&mEngine.controller1);

    /*
     * PlayerSize MUST be set BEFORE SmbEngineUpdate.  The NMI handler
     * reads PlayerSize inside GetGfxOffsetAdder() to choose between
     * small/big sprite tables.  If we set it afterwards, the frame has
     * already been rendered with the wrong sprites.
     */
    if (OperMode == 1) {
      RAM(ADDR_PLAYERSIZE) = 0x01; /* Big — before NMI reads it */
    }
    SmbEngineUpdate (&mEngine);

    if (OperMode == 1) {
      UINTN i;

      RAM(ADDR_PRIMARYHARDMODE)   = 0;
      RAM(ADDR_SECONDARYHARDMODE) = 0;
      RAM(ADDR_PLAYERSIZE)   = 0x01; /* Big — every frame */
      RAM(ADDR_PLAYERSTATUS) = 0x02; /* Fire — every frame (survives death) */

      /* Keep offscreen world/area synced so death respawns correctly */
      RAM(0x0766) = RAM(ADDR_WORLDNUMBER);
      RAM(0x0767) = RAM(ADDR_AREANUMBER);

      /* Re-apply jump table (belt-and-suspenders) */
      {
        UINT8 *J = &mEngine.data_storage[0x98B7 - 0x8000];
        for (i = 0; i < 5; i++) J[i] = mJumpTable[mJumpMode][i];
      }

      if (!mGamePatched) {
        RAM(ADDR_NUMBEROFLIVES)       = 0x62; /* 99 lives */
        RAM(ADDR_OFFSCR_NUMBEROFLIVES)= 0x62;
        mGamePatched = TRUE;
      }
    } else {
      mGamePatched = FALSE;
    }

    SmbEngineRender (&mEngine, mRenderBuffer);
    Scale3x ();

    /* Overlay with world/level info on title screen */
    {
      CHAR16 TitleStr[32];
      if (OperMode == 0 && RAM(ADDR_WORLDSELECTFLAG)) {
        UINTN W = (RAM(ADDR_WORLDSELECTNUM) & 7) + 1;
        UINTN L = (RAM(ADDR_AREANUMBER) & 7) + 1;
        TitleStr[0]=L'E'; TitleStr[1]=L'n'; TitleStr[2]=L'h';
        TitleStr[3]=L'a'; TitleStr[4]=L'n'; TitleStr[5]=L'c';
        TitleStr[6]=L'e'; TitleStr[7]=L'd'; TitleStr[8]=L' ';
        TitleStr[9]=L'S'; TitleStr[10]=L'M'; TitleStr[11]=L' ';
        TitleStr[12]=L'W'; TitleStr[13]=L'0'+W;
        TitleStr[14]=L'-'; TitleStr[15]=L'0'+L;
        TitleStr[16]=0;
      } else {
        TitleStr[0]=L'E'; TitleStr[1]=L'n'; TitleStr[2]=L'h';
        TitleStr[3]=L'a'; TitleStr[4]=L'n'; TitleStr[5]=L'c';
        TitleStr[6]=L'e'; TitleStr[7]=L'd'; TitleStr[8]=L' ';
        TitleStr[9]=L'S'; TitleStr[10]=L'M'; TitleStr[11]=0;
      }
      DrawText (TitleStr);
    }
    BlitToScreen ();
    gBS->Stall (US_PER_FRAME);
  }

  FreePool (mRenderBuffer);
  FreePool (mBackBuffer);
  return EFI_SUCCESS;
}
