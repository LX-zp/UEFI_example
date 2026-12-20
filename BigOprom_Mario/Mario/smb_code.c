// This is an automatically generated file.
// Do not edit directly.
//
#include "smb.h"
#include <Library/BaseMemoryLib.h>

VOID SmbCode (SMBEngine *Engine, INT32 Mode)
{
    switch (Mode)
    {
    case 0:
        SmbLoadConstantData (Engine);
        goto Start;
    case 1:
        goto NonMaskableInterrupt;
    }


Start:
    /* sei */ // pretty standard 6502 type init here
    /* cld */
    SmbSetA (Engine, 0x10); // init PPU control register 1 
    SmbWriteByteRaw (Engine, PPU_CTRL_REG1, SmbGetA (Engine));
    SmbSetX (Engine, 0xff); // reset stack pointer
    SmbSetS (Engine, SmbGetX (Engine));

VBlank1: // wait two frames
    SmbSetA (Engine, SmbPeek (Engine, PPU_STATUS));
    if (!Engine->n)
        goto VBlank1;

VBlank2:
    SmbSetA (Engine, SmbPeek (Engine, PPU_STATUS));
    if (!Engine->n)
        goto VBlank2;
    SmbSetY (Engine, ColdBootOffset); // load default cold boot pointer
    SmbSetX (Engine, 0x05); // this is where we check for a warm boot

WBootCheck: // check each score digit in the top score
    SmbSetA (Engine, SmbPeek (Engine, TopScoreDisplay + SmbGetX (Engine)));
    SmbCompare (Engine, SmbGetA (Engine), 10); // to see if we have a valid digit
    if (Engine->c)
        goto ColdBoot; // if not, give up and proceed with cold boot
    SmbSetX (Engine, SmbGetX (Engine) - 1);
    if (!Engine->n)
        goto WBootCheck;
    SmbSetA (Engine, SmbPeek (Engine, WarmBootValidation)); // second checkpoint, check to see if 
    SmbCompare (Engine, SmbGetA (Engine), 0xa5); // another location has a specific value
    if (!Engine->z)
        goto ColdBoot;
    SmbSetY (Engine, WarmBootOffset); // if passed both, load warm boot pointer

ColdBoot: // clear memory using pointer in Y
    JSR (Engine, InitializeMemory, 0);
    SmbWriteByteRaw (Engine, SND_DELTA_REG + 1, SmbGetA (Engine)); // reset delta counter load register
    SmbWriteByteRaw (Engine, OperMode, SmbGetA (Engine)); // reset primary mode of operation
    SmbSetA (Engine, 0xa5); // set warm boot flag
    SmbWriteByteRaw (Engine, WarmBootValidation, SmbGetA (Engine));
    SmbWriteByteRaw (Engine, PseudoRandomBitReg, SmbGetA (Engine)); // set seed for pseudorandom register
    SmbSetA (Engine, 0xf);
    SmbWriteByteRaw (Engine, SND_MASTERCTRL_REG, SmbGetA (Engine)); // enable all sound channels except dmc
    SmbSetA (Engine, 0x6);
    SmbWriteByteRaw (Engine, PPU_CTRL_REG2, SmbGetA (Engine)); // turn off clipping for OAM and background
    JSR (Engine, MoveAllSpritesOffscreen, 1);
    JSR (Engine, InitializeNameTables, 2); // initialize both name tables
    SmbIncMem (Engine, DisableScreenFlag); // set flag to disable screen output
    SmbSetA (Engine, SmbPeek (Engine, Mirror_PPU_CTRL_REG1));
    SmbOraA (Engine, 0x80); // enable NMIs
    JSR (Engine, WritePPUReg1, 3);

EndlessLoop: // endless loop, need I say more?
    return;

NonMaskableInterrupt:
    SmbSetA (Engine, SmbPeek (Engine, Mirror_PPU_CTRL_REG1)); // disable NMIs in mirror reg
    SmbAndA (Engine, 0x7f); // save all other bits
    SmbWriteByteRaw (Engine, Mirror_PPU_CTRL_REG1, SmbGetA (Engine));
    SmbAndA (Engine, 0x7e); // alter name table address to be $2800
    SmbWriteByteRaw (Engine, PPU_CTRL_REG1, SmbGetA (Engine)); // (essentially $2000) but save other bits
    SmbSetA (Engine, SmbPeek (Engine, Mirror_PPU_CTRL_REG2)); // disable OAM and background display by default
    SmbAndA (Engine, 0xe6);
    SmbSetY (Engine, SmbPeek (Engine, DisableScreenFlag)); // get screen disable flag
    if (!Engine->z)
        goto ScreenOff; // if set, used bits as-is
    SmbSetA (Engine, SmbPeek (Engine, Mirror_PPU_CTRL_REG2)); // otherwise reenable bits and save them
    SmbOraA (Engine, 0x1e);

ScreenOff: // save bits for later but not in register at the moment
    SmbWriteByteRaw (Engine, Mirror_PPU_CTRL_REG2, SmbGetA (Engine));
    SmbAndA (Engine, 0xe7); // disable screen for now
    SmbWriteByteRaw (Engine, PPU_CTRL_REG2, SmbGetA (Engine));
    SmbSetX (Engine, SmbPeek (Engine, PPU_STATUS)); // reset flip-flop and reset scroll registers to zero
    SmbSetA (Engine, 0x00);
    JSR (Engine, InitScroll, 4);
    SmbWriteByteRaw (Engine, PPU_SPR_ADDR, SmbGetA (Engine)); // reset spr-ram address register
    SmbSetA (Engine, 0x02); // perform spr-ram DMA access on $0200-$02ff
    SmbWriteByteRaw (Engine, SPR_DMA, SmbGetA (Engine));
    SmbSetX (Engine, SmbPeek (Engine, VRAM_Buffer_AddrCtrl)); // load control for pointer to buffer contents
    SmbSetA (Engine, SmbPeek (Engine, VRAM_AddrTable_Low + SmbGetX (Engine))); // set indirect at $00 to pointer
    SmbWriteByteRaw (Engine, 0x00, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, VRAM_AddrTable_High + SmbGetX (Engine)));
    SmbWriteByteRaw (Engine, 0x01, SmbGetA (Engine));
    JSR (Engine, UpdateScreen, 5); // update screen with buffer contents
    SmbSetY (Engine, 0x00);
    SmbSetX (Engine, SmbPeek (Engine, VRAM_Buffer_AddrCtrl)); // check for usage of $0341
    SmbCompare (Engine, SmbGetX (Engine), 0x06);
    if (!Engine->z)
        goto InitBuffer;
    SmbSetY (Engine, SmbGetY (Engine) + 1); // get offset based on usage

InitBuffer:
    SmbSetX (Engine, SmbPeek (Engine, VRAM_Buffer_Offset + SmbGetY (Engine)));
    SmbSetA (Engine, 0x00); // clear buffer header at last location
    SmbWriteByteRaw (Engine, VRAM_Buffer1_Offset + SmbGetX (Engine), SmbGetA (Engine));
    SmbWriteByteRaw (Engine, VRAM_Buffer1 + SmbGetX (Engine), SmbGetA (Engine));
    SmbWriteByteRaw (Engine, VRAM_Buffer_AddrCtrl, SmbGetA (Engine)); // reinit address control to $0301
    SmbSetA (Engine, SmbPeek (Engine, Mirror_PPU_CTRL_REG2)); // copy mirror of $2001 to register
    SmbWriteByteRaw (Engine, PPU_CTRL_REG2, SmbGetA (Engine));
    JSR (Engine, SoundEngine, 6); // play sound
    JSR (Engine, ReadJoypads, 7); // read joypads
    JSR (Engine, PauseRoutine, 8); // handle pause
    JSR (Engine, UpdateTopScore, 9);
    SmbSetA (Engine, SmbPeek (Engine, GamePauseStatus)); // check for pause status
    SmbShrA (Engine, 1);
    if (Engine->c)
        goto PauseSkip;
    SmbSetA (Engine, SmbPeek (Engine, TimerControl)); // if master timer control not set, decrement
    if (Engine->z)
        goto DecTimers; // all frame and interval timers
    SmbDecMem (Engine, TimerControl);
    if (!Engine->z)
        goto NoDecTimers;

DecTimers: // load end offset for end of frame timers
    SmbSetX (Engine, 0x14);
    SmbDecMem (Engine, IntervalTimerControl); // decrement interval timer control,
    if (!Engine->n)
        goto DecTimersLoop; // if not expired, only frame timers will decrement
    SmbSetA (Engine, 0x14);
    SmbWriteByteRaw (Engine, IntervalTimerControl, SmbGetA (Engine));
    SmbSetX (Engine, 0x23); // interval timers will decrement along with frame timers

DecTimersLoop: // check current timer
    SmbSetA (Engine, SmbPeek (Engine, Timers + SmbGetX (Engine)));
    if (Engine->z)
        goto SkipExpTimer; // if current timer expired, branch to skip,
    SmbDecMem (Engine, Timers + SmbGetX (Engine)); // otherwise decrement the current timer

SkipExpTimer: // move onto next timer
    SmbSetX (Engine, SmbGetX (Engine) - 1);
    if (!Engine->n)
        goto DecTimersLoop; // do this until all timers are dealt with

NoDecTimers: // increment frame counter
    SmbIncMem (Engine, FrameCounter);

PauseSkip:
    SmbSetX (Engine, 0x00);
    SmbSetY (Engine, 0x07);
    SmbSetA (Engine, SmbPeek (Engine, PseudoRandomBitReg)); // get first memory location of LSFR bytes
    SmbAndA (Engine, 0x2); // mask out all but d1
    SmbWriteByteRaw (Engine, 0x00, SmbGetA (Engine)); // save here
    SmbSetA (Engine, SmbPeek (Engine, PseudoRandomBitReg + 1)); // get second memory location
    SmbAndA (Engine, 0x2); // mask out all but d1
    SmbEorA (Engine, M(0x00)); // perform exclusive-OR on d1 from first and second bytes
    Engine->c = 0; // if neither or both are set, carry will be clear
    if (Engine->z)
        goto RotPRandomBit;
    Engine->c = 1; // if one or the other is set, carry will be set

RotPRandomBit: // rotate carry into d7, and rotate last bit into carry
    SmbRorMem (Engine, PseudoRandomBitReg + SmbGetX (Engine));
    SmbSetX (Engine, SmbGetX (Engine) + 1); // increment to next byte
    SmbSetY (Engine, SmbGetY (Engine) - 1); // decrement for loop
    if (!Engine->z)
        goto RotPRandomBit;
    SmbSetA (Engine, SmbPeek (Engine, Sprite0HitDetectFlag)); // check for flag here
    if (Engine->z)
        goto SkipSprite0;

Sprite0Clr: // wait for sprite 0 flag to clear, which will
    SmbSetA (Engine, SmbPeek (Engine, PPU_STATUS));
    SmbAndA (Engine, 0x40); // not happen until vblank has ended
    if (!Engine->z)
        goto Sprite0Clr;
    SmbSetA (Engine, SmbPeek (Engine, GamePauseStatus)); // if in pause mode, do not bother with sprites at all
    SmbShrA (Engine, 1);
    if (Engine->c)
        goto Sprite0Hit;
    JSR (Engine, MoveSpritesOffscreen, 10);
    JSR (Engine, SpriteShuffler, 11);

Sprite0Hit: // do sprite #0 hit detection
    SmbSetA (Engine, SmbPeek (Engine, PPU_STATUS));
    SmbAndA (Engine, 0x40);
    if (Engine->z)
        goto Sprite0Hit;
    SmbSetY (Engine, 0x14); // small delay, to wait until we hit horizontal blank time

HBlankDelay:
    SmbSetY (Engine, SmbGetY (Engine) - 1);
    if (!Engine->z)
        goto HBlankDelay;

SkipSprite0: // set scroll registers from variables
    SmbSetA (Engine, SmbPeek (Engine, HorizontalScroll));
    SmbWriteByteRaw (Engine, PPU_SCROLL_REG, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, VerticalScroll));
    SmbWriteByteRaw (Engine, PPU_SCROLL_REG, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, Mirror_PPU_CTRL_REG1)); // load saved mirror of $2000
    SmbPha (Engine);
    SmbWriteByteRaw (Engine, PPU_CTRL_REG1, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, GamePauseStatus)); // if in pause mode, do not perform operation mode stuff
    SmbShrA (Engine, 1);
    if (Engine->c)
        goto SkipMainOper;
    JSR (Engine, OperModeExecutionTree, 12); // otherwise do one of many, many possible subroutines

SkipMainOper: // reset flip-flop
    SmbSetA (Engine, SmbPeek (Engine, PPU_STATUS));
    SmbPla (Engine);
    SmbOraA (Engine, 0x80); // reactivate NMIs
    SmbWriteByteRaw (Engine, PPU_CTRL_REG1, SmbGetA (Engine));
    return; // we are done until the next frame!

PauseRoutine:
    SmbSetA (Engine, SmbPeek (Engine, OperMode)); // are we in victory mode?
    SmbCompare (Engine, SmbGetA (Engine), VictoryModeValue); // if so, go ahead
    if (Engine->z)
        goto ChkPauseTimer;
    SmbCompare (Engine, SmbGetA (Engine), GameModeValue); // are we in game mode?
    if (!Engine->z)
        goto ExitPause; // if not, leave
    SmbSetA (Engine, SmbPeek (Engine, OperMode_Task)); // if we are in game mode, are we running game engine?
    SmbCompare (Engine, SmbGetA (Engine), 0x03);
    if (!Engine->z)
        goto ExitPause; // if not, leave

ChkPauseTimer: // check if pause timer is still counting down
    SmbSetA (Engine, SmbPeek (Engine, GamePauseTimer));
    if (Engine->z)
        goto ChkStart;
    SmbDecMem (Engine, GamePauseTimer); // if so, decrement and leave
    goto Return;

//------------------------------------------------------------------------

ChkStart: // check to see if start is pressed
    SmbSetA (Engine, SmbPeek (Engine, SavedJoypad1Bits));
    SmbAndA (Engine, Start_Button); // on controller 1
    if (Engine->z)
        goto ClrPauseTimer;
    SmbSetA (Engine, SmbPeek (Engine, GamePauseStatus)); // check to see if timer flag is set
    SmbAndA (Engine, 0x80); // and if so, do not reset timer (residual,
    if (!Engine->z)
        goto ExitPause; // joypad reading routine makes this unnecessary)
    SmbSetA (Engine, 0x2b); // set pause timer
    SmbWriteByteRaw (Engine, GamePauseTimer, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, GamePauseStatus));
    SmbSetY (Engine, SmbGetA (Engine));
    SmbSetY (Engine, SmbGetY (Engine) + 1); // set pause sfx queue for next pause mode
    SmbWriteByteRaw (Engine, PauseSoundQueue, SmbGetY (Engine));
    SmbEorA (Engine, 0x1); // invert d0 and set d7
    SmbOraA (Engine, 0x80);
    if (!Engine->z)
        goto SetPause; // unconditional branch

ClrPauseTimer: // clear timer flag if timer is at zero and start button
    SmbSetA (Engine, SmbPeek (Engine, GamePauseStatus));
    SmbAndA (Engine, 0x7f); // is not pressed

SetPause:
    SmbWriteByteRaw (Engine, GamePauseStatus, SmbGetA (Engine));

ExitPause:
    goto Return;

//------------------------------------------------------------------------

SpriteShuffler:
    SmbSetY (Engine, SmbPeek (Engine, AreaType)); // load level type, likely residual code
    SmbSetA (Engine, 0x28); // load preset value which will put it at
    SmbWriteByteRaw (Engine, 0x00, SmbGetA (Engine)); // sprite #10
    SmbSetX (Engine, 0x0e); // start at the end of OAM data offsets

ShuffleLoop: // check for offset value against
    SmbSetA (Engine, SmbPeek (Engine, SprDataOffset + SmbGetX (Engine)));
    SmbCompare (Engine, SmbGetA (Engine), M(0x00)); // the preset value
    if (!Engine->c)
        goto NextSprOffset; // if less, skip this part
    SmbSetY (Engine, SmbPeek (Engine, SprShuffleAmtOffset)); // get current offset to preset value we want to add
    Engine->c = 0;
    SmbAdcA (Engine, M(SprShuffleAmt + SmbGetY (Engine))); // get shuffle amount, add to current sprite offset
    if (!Engine->c)
        goto StrSprOffset; // if not exceeded $ff, skip second add
    Engine->c = 0;
    SmbAdcA (Engine, M(0x00)); // otherwise add preset value $28 to offset

StrSprOffset: // store new offset here or old one if branched to here
    SmbWriteByteRaw (Engine, SprDataOffset + SmbGetX (Engine), SmbGetA (Engine));

NextSprOffset: // move backwards to next one
    SmbSetX (Engine, SmbGetX (Engine) - 1);
    if (!Engine->n)
        goto ShuffleLoop;
    SmbSetX (Engine, SmbPeek (Engine, SprShuffleAmtOffset)); // load offset
    SmbSetX (Engine, SmbGetX (Engine) + 1);
    SmbCompare (Engine, SmbGetX (Engine), 0x03); // check if offset + 1 goes to 3
    if (!Engine->z)
        goto SetAmtOffset; // if offset + 1 not 3, store
    SmbSetX (Engine, 0x00); // otherwise, init to 0

SetAmtOffset:
    SmbWriteByteRaw (Engine, SprShuffleAmtOffset, SmbGetX (Engine));
    SmbSetX (Engine, 0x08); // load offsets for values and storage
    SmbSetY (Engine, 0x02);

SetMiscOffset: // load one of three OAM data offsets
    SmbSetA (Engine, SmbPeek (Engine, SprDataOffset + 5 + SmbGetY (Engine)));
    SmbWriteByteRaw (Engine, Misc_SprDataOffset - 2 + SmbGetX (Engine), SmbGetA (Engine)); // store first one unmodified, but
    Engine->c = 0; // add eight to the second and eight
    SmbAdcA (Engine, 0x08); // more to the third one
    SmbWriteByteRaw (Engine, Misc_SprDataOffset - 1 + SmbGetX (Engine), SmbGetA (Engine)); // note that due to the way X is set up, Engine->c = 0; // this code loads into the misc sprite offsets
    SmbAdcA (Engine, 0x08);
    SmbWriteByteRaw (Engine, Misc_SprDataOffset + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetX (Engine, SmbGetX (Engine) - 1);
    SmbSetX (Engine, SmbGetX (Engine) - 1);
    SmbSetX (Engine, SmbGetX (Engine) - 1);
    SmbSetY (Engine, SmbGetY (Engine) - 1);
    if (!Engine->n)
        goto SetMiscOffset; // do this until all misc spr offsets are loaded
    goto Return;

//------------------------------------------------------------------------

OperModeExecutionTree:
    SmbSetA (Engine, SmbPeek (Engine, OperMode)); // this is the heart of the entire program,
    switch (SmbGetA (Engine))
    {
    case 0:
        goto TitleScreenMode;
    case 1:
        goto GameMode;
    case 2:
        goto VictoryMode;
    case 3:
        goto GameOverMode;
    } // most of what goes on starts here

MoveAllSpritesOffscreen:
    SmbSetY (Engine, 0x00); // this routine moves all sprites off the screen
    goto Skip_0;

MoveSpritesOffscreen:
    SmbSetY (Engine, 0x04); // this routine moves all but sprite 0
Skip_0:
    SmbSetA (Engine, 0xf8); // off the screen

SprInitLoop: // write 248 into OAM data's Y coordinate
    SmbWriteByteRaw (Engine, Sprite_Y_Position + SmbGetY (Engine), SmbGetA (Engine));
    SmbSetY (Engine, SmbGetY (Engine) + 1); // which will move it off the screen
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    if (!Engine->z)
        goto SprInitLoop;
    goto Return;

//------------------------------------------------------------------------

TitleScreenMode:
    SmbSetA (Engine, SmbPeek (Engine, OperMode_Task));
    switch (SmbGetA (Engine))
    {
    case 0:
        goto InitializeGame;
    case 1:
        goto ScreenRoutines;
    case 2:
        goto PrimaryGameSetup;
    case 3:
        goto GameMenuRoutine;
    }

GameMenuRoutine:
    SmbSetY (Engine, 0x00);
    SmbSetA (Engine, SmbPeek (Engine, SavedJoypad1Bits)); // check to see if either player pressed
    SmbOraA (Engine, M(SavedJoypad2Bits)); // only the start button (either joypad)
    SmbCompare (Engine, SmbGetA (Engine), Start_Button);
    if (Engine->z)
        goto StartGame;
    SmbCompare (Engine, SmbGetA (Engine), A_Button + Start_Button); // check to see if A + start was pressed
    if (!Engine->z)
        goto ChkSelect; // if not, branch to check select button

StartGame: // if either start or A + start, execute here
    goto ChkContinue;

ChkSelect: // check to see if the select button was pressed
    SmbCompare (Engine, SmbGetA (Engine), Select_Button);
    if (Engine->z)
        goto SelectBLogic; // if so, branch reset demo timer
    SmbSetX (Engine, SmbPeek (Engine, DemoTimer)); // otherwise check demo timer
    if (!Engine->z)
        goto ChkWorldSel; // if demo timer not expired, branch to check world selection
    /* B button world-select even when demo timer expired */
    SmbAndA (Engine, B_Button);
    if (!Engine->z) {
        SmbSetA (Engine, 0x18);
        SmbWriteByteRaw (Engine, DemoTimer, SmbGetA (Engine));
        SmbSetA (Engine, B_Button);
        goto ChkWorldSel;
    }
    SmbSetA (Engine, 0x00); // A was cleared by AND, set to 0 for demo
    JSR (Engine, DemoEngine, 13); // run through the demo actions
    if (Engine->c)
        goto ResetTitle; // if carry flag set, demo over, thus branch
    goto RunDemo; // otherwise, run game engine for demo

ChkWorldSel: // check to see if world selection has been enabled
    SmbSetX (Engine, SmbPeek (Engine, WorldSelectEnableFlag));
    if (Engine->z)
        goto NullJoypad;
    SmbAndA (Engine, B_Button); // check B button with bit test (not equality)
    if (Engine->z)
        goto NullJoypad;
    SmbSetY (Engine, SmbGetY (Engine) + 1); // if so, increment Y and execute same code as select

SelectBLogic: // if select or B pressed, check demo timer one last time
    SmbSetA (Engine, SmbPeek (Engine, DemoTimer));
    if (Engine->z)
        goto ResetTitle; // if demo timer expired, branch to reset title screen mode
    SmbSetA (Engine, 0x18); // otherwise reset demo timer
    SmbWriteByteRaw (Engine, DemoTimer, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, SelectTimer)); // check select/B button timer
    if (!Engine->z)
        goto NullJoypad; // if not expired, branch
    SmbSetA (Engine, 0x10); // otherwise reset select button timer
    SmbWriteByteRaw (Engine, SelectTimer, SmbGetA (Engine));
    SmbCompare (Engine, SmbGetY (Engine), 0x01); // was the B button pressed earlier?  if so, branch
    if (Engine->z)
        goto IncWorldSel; // note this will not be run if world selection is disabled
    SmbSetA (Engine, SmbPeek (Engine, NumberOfPlayers)); // if no, must have been the select button, therefore
    SmbEorA (Engine, 0x1); // change number of players and draw icon accordingly
    SmbWriteByteRaw (Engine, NumberOfPlayers, SmbGetA (Engine));
    JSR (Engine, DrawMushroomIcon, 14);
    goto NullJoypad;

IncWorldSel: // increment world select number
    SmbSetX (Engine, SmbPeek (Engine, WorldSelectNumber));
    SmbSetX (Engine, SmbGetX (Engine) + 1);
    SmbSetA (Engine, SmbGetX (Engine));
    SmbAndA (Engine, 0x7); // mask out higher bits
    SmbWriteByteRaw (Engine, WorldSelectNumber, SmbGetA (Engine)); // store as current world select number
    JSR (Engine, GoContinue, 15);

UpdateShroom: // write template for world select in vram buffer
    SmbSetA (Engine, SmbPeek (Engine, WSelectBufferTemplate + SmbGetX (Engine)));
    SmbWriteByteRaw (Engine, VRAM_Buffer1 - 1 + SmbGetX (Engine), SmbGetA (Engine)); // do this until all bytes are written
    SmbSetX (Engine, SmbGetX (Engine) + 1);
    SmbCompare (Engine, SmbGetX (Engine), 0x06);
    if (Engine->n)
        goto UpdateShroom;
    SmbSetY (Engine, SmbPeek (Engine, WorldNumber)); // get world number from variable and increment for
    SmbSetY (Engine, SmbGetY (Engine) + 1); // proper display, and put in blank byte before
    SmbWriteByteRaw (Engine, VRAM_Buffer1 + 3, SmbGetY (Engine)); // null terminator

NullJoypad: // clear joypad bits for player 1
    SmbSetA (Engine, 0x00);
    SmbWriteByteRaw (Engine, SavedJoypad1Bits, SmbGetA (Engine));

RunDemo: // run game engine
    JSR (Engine, GameCoreRoutine, 16);
    SmbSetA (Engine, SmbPeek (Engine, GameEngineSubroutine)); // check to see if we're running lose life routine
    SmbCompare (Engine, SmbGetA (Engine), 0x06);
    if (!Engine->z)
        goto ExitMenu; // if not, do not do all the resetting below

ResetTitle: // reset game modes, disable
    SmbSetA (Engine, 0x00);
    SmbWriteByteRaw (Engine, OperMode, SmbGetA (Engine)); // sprite 0 check and disable
    SmbWriteByteRaw (Engine, OperMode_Task, SmbGetA (Engine)); // screen output
    SmbWriteByteRaw (Engine, Sprite0HitDetectFlag, SmbGetA (Engine));
    SmbIncMem (Engine, DisableScreenFlag);
    goto Return;

//------------------------------------------------------------------------

ChkContinue: // if timer for demo has expired, reset modes
    SmbSetY (Engine, SmbPeek (Engine, DemoTimer));
    if (Engine->z)
        goto ResetTitle;
    SmbShlA (Engine, 1); // check to see if A button was also pushed
    if (!Engine->c)
        goto StartWorld1; // if not, don't load continue function's world number
    SmbSetA (Engine, SmbPeek (Engine, ContinueWorld)); // load previously saved world number for secret
    JSR (Engine, GoContinue, 17); // continue function when pressing A + start

StartWorld1:
    JSR (Engine, LoadAreaPointer, 18);
    SmbIncMem (Engine, Hidden1UpFlag); // set 1-up box flag for both players
    SmbIncMem (Engine, OffScr_Hidden1UpFlag);
    SmbIncMem (Engine, FetchNewGameTimerFlag); // set fetch new game timer flag
    SmbIncMem (Engine, OperMode); // set next game mode
    SmbSetA (Engine, SmbPeek (Engine, WorldSelectEnableFlag)); // if world select flag is on, then primary
    SmbWriteByteRaw (Engine, PrimaryHardMode, SmbGetA (Engine)); // hard mode must be on as well
    SmbSetA (Engine, 0x00);
    SmbWriteByteRaw (Engine, OperMode_Task, SmbGetA (Engine)); // set game mode here, and clear demo timer
    SmbWriteByteRaw (Engine, DemoTimer, SmbGetA (Engine));
    SmbSetX (Engine, 0x17);
    SmbSetA (Engine, 0x00);

InitScores: // clear player scores and coin displays
    SmbWriteByteRaw (Engine, ScoreAndCoinDisplay + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetX (Engine, SmbGetX (Engine) - 1);
    if (!Engine->n)
        goto InitScores;

ExitMenu:
    goto Return;

//------------------------------------------------------------------------

GoContinue: // start at selected world, preserve area (for level select)
    SmbWriteByteRaw (Engine, WorldNumber, SmbGetA (Engine));
    SmbWriteByteRaw (Engine, OffScr_WorldNumber, SmbGetA (Engine));
    SmbSetX (Engine, SmbPeek (Engine, AreaNumber)); // keep current area
    SmbWriteByteRaw (Engine, OffScr_AreaNumber, SmbGetX (Engine));
    goto Return;

//------------------------------------------------------------------------

DrawMushroomIcon:
    SmbSetY (Engine, 0x07); // read eight bytes to be read by transfer routine

IconDataRead: // note that the default position is set for a
    SmbSetA (Engine, SmbPeek (Engine, MushroomIconData + SmbGetY (Engine)));
    SmbWriteByteRaw (Engine, VRAM_Buffer1 - 1 + SmbGetY (Engine), SmbGetA (Engine)); // 1-player game
    SmbSetY (Engine, SmbGetY (Engine) - 1);
    if (!Engine->n)
        goto IconDataRead;
    SmbSetA (Engine, SmbPeek (Engine, NumberOfPlayers)); // check number of players
    if (Engine->z)
        goto ExitIcon; // if set to 1-player game, we're done
    SmbSetA (Engine, 0x24); // otherwise, load blank tile in 1-player position
    SmbWriteByteRaw (Engine, VRAM_Buffer1 + 3, SmbGetA (Engine));
    SmbSetA (Engine, 0xce); // then load shroom icon tile in 2-player position
    SmbWriteByteRaw (Engine, VRAM_Buffer1 + 5, SmbGetA (Engine));

ExitIcon:
    goto Return;

//------------------------------------------------------------------------

DemoEngine:
    SmbSetX (Engine, SmbPeek (Engine, DemoAction)); // load current demo action
    SmbSetA (Engine, SmbPeek (Engine, DemoActionTimer)); // load current action timer
    if (!Engine->z)
        goto DoAction; // if timer still counting down, skip
    SmbSetX (Engine, SmbGetX (Engine) + 1);
    SmbIncMem (Engine, DemoAction); // if expired, increment action, X, and
    Engine->c = 1; // set carry by default for demo over
    SmbSetA (Engine, SmbPeek (Engine, DemoTimingData - 1 + SmbGetX (Engine))); // get next timer
    SmbWriteByteRaw (Engine, DemoActionTimer, SmbGetA (Engine)); // store as current timer
    if (Engine->z)
        goto DemoOver; // if timer already at zero, skip

DoAction: // get and perform action (current or next)
    SmbSetA (Engine, SmbPeek (Engine, DemoActionData - 1 + SmbGetX (Engine)));
    SmbWriteByteRaw (Engine, SavedJoypad1Bits, SmbGetA (Engine));
    SmbDecMem (Engine, DemoActionTimer); // decrement action timer
    Engine->c = 0; // clear carry if demo still going

DemoOver:
    goto Return;

//------------------------------------------------------------------------

VictoryMode:
    JSR (Engine, VictoryModeSubroutines, 19); // run victory mode subroutines
    SmbSetA (Engine, SmbPeek (Engine, OperMode_Task)); // get current task of victory mode
    if (Engine->z)
        goto AutoPlayer; // if on bridge collapse, skip enemy processing
    SmbSetX (Engine, 0x00);
    SmbWriteByteRaw (Engine, ObjectOffset, SmbGetX (Engine)); // otherwise reset enemy object offset 
    JSR (Engine, EnemiesAndLoopsCore, 20); // and run enemy code

AutoPlayer: // get player's relative coordinates
    JSR (Engine, RelativePlayerPosition, 21);
    goto PlayerGfxHandler; // draw the player, then leave

VictoryModeSubroutines:
    SmbSetA (Engine, SmbPeek (Engine, OperMode_Task));
    switch (SmbGetA (Engine))
    {
    case 0:
        goto BridgeCollapse;
    case 1:
        goto SetupVictoryMode;
    case 2:
        goto PlayerVictoryWalk;
    case 3:
        goto PrintVictoryMessages;
    case 4:
        goto PlayerEndWorld;
    }

SetupVictoryMode:
    SmbSetX (Engine, SmbPeek (Engine, ScreenRight_PageLoc)); // get page location of right side of screen
    SmbSetX (Engine, SmbGetX (Engine) + 1); // increment to next page
    SmbWriteByteRaw (Engine, DestinationPageLoc, SmbGetX (Engine)); // store here
    SmbSetA (Engine, EndOfCastleMusic);
    SmbWriteByteRaw (Engine, EventMusicQueue, SmbGetA (Engine)); // play win castle music
    goto IncModeTask_B; // jump to set next major task in victory mode

PlayerVictoryWalk:
    SmbSetY (Engine, 0x00); // set value here to not walk player by default
    SmbWriteByteRaw (Engine, VictoryWalkControl, SmbGetY (Engine));
    SmbSetA (Engine, SmbPeek (Engine, Player_PageLoc)); // get player's page location
    SmbCompare (Engine, SmbGetA (Engine), M(DestinationPageLoc)); // compare with destination page location
    if (!Engine->z)
        goto PerformWalk; // if page locations don't match, branch
    SmbSetA (Engine, SmbPeek (Engine, Player_X_Position)); // otherwise get player's horizontal position
    SmbCompare (Engine, SmbGetA (Engine), 0x60); // compare with preset horizontal position
    if (Engine->c)
        goto DontWalk; // if still on other page, branch ahead

PerformWalk: // otherwise increment value and Y
    SmbIncMem (Engine, VictoryWalkControl);
    SmbSetY (Engine, SmbGetY (Engine) + 1); // note Y will be used to walk the player

DontWalk: // put contents of Y in A and
    SmbSetA (Engine, SmbGetY (Engine));
    JSR (Engine, AutoControlPlayer, 22); // use A to move player to the right or not
    SmbSetA (Engine, SmbPeek (Engine, ScreenLeft_PageLoc)); // check page location of left side of screen
    SmbCompare (Engine, SmbGetA (Engine), M(DestinationPageLoc)); // against set value here
    if (Engine->z)
        goto ExitVWalk; // branch if equal to change modes if necessary
    SmbSetA (Engine, SmbPeek (Engine, ScrollFractional));
    Engine->c = 0; // do fixed point math on fractional part of scroll
    SmbAdcA (Engine, 0x80);
    SmbWriteByteRaw (Engine, ScrollFractional, SmbGetA (Engine)); // save fractional movement amount
    SmbSetA (Engine, 0x01); // set 1 pixel per frame
    SmbAdcA (Engine, 0x00); // add carry from previous addition
    SmbSetY (Engine, SmbGetA (Engine)); // use as scroll amount
    JSR (Engine, ScrollScreen, 23); // do sub to scroll the screen
    JSR (Engine, UpdScrollVar, 24); // do another sub to update screen and scroll variables
    SmbIncMem (Engine, VictoryWalkControl); // increment value to stay in this routine

ExitVWalk: // load value set here
    SmbSetA (Engine, SmbPeek (Engine, VictoryWalkControl));
    if (Engine->z)
        goto IncModeTask_A; // if zero, branch to change modes
    goto Return; // otherwise leave

//------------------------------------------------------------------------

PrintVictoryMessages:
    SmbSetA (Engine, SmbPeek (Engine, SecondaryMsgCounter)); // load secondary message counter
    if (!Engine->z)
        goto IncMsgCounter; // if set, branch to increment message counters
    SmbSetA (Engine, SmbPeek (Engine, PrimaryMsgCounter)); // otherwise load primary message counter
    if (Engine->z)
        goto ThankPlayer; // if set to zero, branch to print first message
    SmbCompare (Engine, SmbGetA (Engine), 0x09); // if at 9 or above, branch elsewhere (this comparison
    if (Engine->c)
        goto IncMsgCounter; // is residual code, counter never reaches 9)
    SmbSetY (Engine, SmbPeek (Engine, WorldNumber)); // check world number
    SmbCompare (Engine, SmbGetY (Engine), World8);
    if (!Engine->z)
        goto MRetainerMsg; // if not at world 8, skip to next part
    SmbCompare (Engine, SmbGetA (Engine), 0x03); // check primary message counter again
    if (!Engine->c)
        goto IncMsgCounter; // if not at 3 yet (world 8 only), branch to increment
    SmbSbcA (Engine, 0x01); // otherwise subtract one
    goto ThankPlayer; // and skip to next part

MRetainerMsg: // check primary message counter
    SmbCompare (Engine, SmbGetA (Engine), 0x02);
    if (!Engine->c)
        goto IncMsgCounter; // if not at 2 yet (world 1-7 only), branch

ThankPlayer: // put primary message counter into Y
    SmbSetY (Engine, SmbGetA (Engine));
    if (!Engine->z)
        goto SecondPartMsg; // if counter nonzero, skip this part, do not print first message
    SmbSetA (Engine, SmbPeek (Engine, CurrentPlayer)); // otherwise get player currently on the screen
    if (Engine->z)
        goto EvalForMusic; // if mario, branch
    SmbSetY (Engine, SmbGetY (Engine) + 1); // otherwise increment Y once for luigi and
    if (!Engine->z)
        goto EvalForMusic; // do an unconditional branch to the same place

SecondPartMsg: // increment Y to do world 8's message
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbSetA (Engine, SmbPeek (Engine, WorldNumber));
    SmbCompare (Engine, SmbGetA (Engine), World8); // check world number
    if (Engine->z)
        goto EvalForMusic; // if at world 8, branch to next part
    SmbSetY (Engine, SmbGetY (Engine) - 1); // otherwise decrement Y for world 1-7's message
    SmbCompare (Engine, SmbGetY (Engine), 0x04); // if counter at 4 (world 1-7 only)
    if (Engine->c)
        goto SetEndTimer; // branch to set victory end timer
    SmbCompare (Engine, SmbGetY (Engine), 0x03); // if counter at 3 (world 1-7 only)
    if (Engine->c)
        goto IncMsgCounter; // branch to keep counting

EvalForMusic: // if counter not yet at 3 (world 8 only), branch
    SmbCompare (Engine, SmbGetY (Engine), 0x03);
    if (!Engine->z)
        goto PrintMsg; // to print message only (note world 1-7 will only
    SmbSetA (Engine, VictoryMusic); // reach this code if counter = 0, and will always branch)
    SmbWriteByteRaw (Engine, EventMusicQueue, SmbGetA (Engine)); // otherwise load victory music first (world 8 only)

PrintMsg: // put primary message counter in A
    SmbSetA (Engine, SmbGetY (Engine));
    Engine->c = 0; // add $0c or 12 to counter thus giving an appropriate value,
    SmbAdcA (Engine, 0x0c); // ($0c-$0d = first), ($0e = world 1-7's), ($0f-$12 = world 8's)
    SmbWriteByteRaw (Engine, VRAM_Buffer_AddrCtrl, SmbGetA (Engine)); // write message counter to vram address controller

IncMsgCounter:
    SmbSetA (Engine, SmbPeek (Engine, SecondaryMsgCounter));
    Engine->c = 0;
    SmbAdcA (Engine, 0x04); // add four to secondary message counter
    SmbWriteByteRaw (Engine, SecondaryMsgCounter, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, PrimaryMsgCounter));
    SmbAdcA (Engine, 0x00); // add carry to primary message counter
    SmbWriteByteRaw (Engine, PrimaryMsgCounter, SmbGetA (Engine));
    SmbCompare (Engine, SmbGetA (Engine), 0x07); // check primary counter one more time

SetEndTimer: // if not reached value yet, branch to leave
    if (!Engine->c)
        goto ExitMsgs;
    SmbSetA (Engine, 0x06);
    SmbWriteByteRaw (Engine, WorldEndTimer, SmbGetA (Engine)); // otherwise set world end timer

IncModeTask_A: // move onto next task in mode
    SmbIncMem (Engine, OperMode_Task);

ExitMsgs: // leave
    goto Return;

//------------------------------------------------------------------------

PlayerEndWorld:
    SmbSetA (Engine, SmbPeek (Engine, WorldEndTimer)); // check to see if world end timer expired
    if (!Engine->z)
        goto EndExitOne; // branch to leave if not
    SmbSetY (Engine, SmbPeek (Engine, WorldNumber)); // check world number
    SmbCompare (Engine, SmbGetY (Engine), World8); // if on world 8, player is done with game, 
    if (Engine->c)
        goto EndChkBButton; // thus branch to read controller
    SmbSetA (Engine, 0x00);
    SmbWriteByteRaw (Engine, AreaNumber, SmbGetA (Engine)); // otherwise initialize area number used as offset
    SmbWriteByteRaw (Engine, LevelNumber, SmbGetA (Engine)); // and level number control to start at area 1
    SmbWriteByteRaw (Engine, OperMode_Task, SmbGetA (Engine)); // initialize secondary mode of operation
    SmbIncMem (Engine, WorldNumber); // increment world number to move onto the next world
    JSR (Engine, LoadAreaPointer, 25); // get area address offset for the next area
    SmbIncMem (Engine, FetchNewGameTimerFlag); // set flag to load game timer from header
    SmbSetA (Engine, GameModeValue);
    SmbWriteByteRaw (Engine, OperMode, SmbGetA (Engine)); // set mode of operation to game mode

EndExitOne: // and leave
    goto Return;

//------------------------------------------------------------------------

EndChkBButton:
    SmbSetA (Engine, SmbPeek (Engine, SavedJoypad1Bits));
    SmbOraA (Engine, M(SavedJoypad2Bits)); // check to see if B button was pressed on
    SmbAndA (Engine, B_Button); // either controller
    if (Engine->z)
        goto EndExitTwo; // branch to leave if not
    SmbSetA (Engine, 0x01); // otherwise set world selection flag
    SmbWriteByteRaw (Engine, WorldSelectEnableFlag, SmbGetA (Engine));
    SmbSetA (Engine, 0xff); // remove onscreen player's lives
    SmbWriteByteRaw (Engine, NumberofLives, SmbGetA (Engine));
    JSR (Engine, TerminateGame, 26); // do sub to continue other player or end game

EndExitTwo: // leave
    goto Return;

//------------------------------------------------------------------------

FloateyNumbersRoutine:
    SmbSetA (Engine, SmbPeek (Engine, FloateyNum_Control + SmbGetX (Engine))); // load control for floatey number
    if (Engine->z)
        goto EndExitOne; // if zero, branch to leave
    SmbCompare (Engine, SmbGetA (Engine), 0x0b); // if less than $0b, branch
    if (!Engine->c)
        goto ChkNumTimer;
    SmbSetA (Engine, 0x0b); // otherwise set to $0b, thus keeping
    SmbWriteByteRaw (Engine, FloateyNum_Control + SmbGetX (Engine), SmbGetA (Engine)); // it in range

ChkNumTimer: // use as Y
    SmbSetY (Engine, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, FloateyNum_Timer + SmbGetX (Engine))); // check value here
    if (!Engine->z)
        goto DecNumTimer; // if nonzero, branch ahead
    SmbWriteByteRaw (Engine, FloateyNum_Control + SmbGetX (Engine), SmbGetA (Engine)); // initialize floatey number control and leave
    goto Return;

//------------------------------------------------------------------------

DecNumTimer: // decrement value here
    SmbDecMem (Engine, FloateyNum_Timer + SmbGetX (Engine));
    SmbCompare (Engine, SmbGetA (Engine), 0x2b); // if not reached a certain point, branch  
    if (!Engine->z)
        goto ChkTallEnemy;
    SmbCompare (Engine, SmbGetY (Engine), 0x0b); // check offset for $0b
    if (!Engine->z)
        goto LoadNumTiles; // branch ahead if not found
    SmbIncMem (Engine, NumberofLives); // give player one extra life (1-up)
    SmbSetA (Engine, Sfx_ExtraLife);
    SmbWriteByteRaw (Engine, Square2SoundQueue, SmbGetA (Engine)); // and play the 1-up sound

LoadNumTiles: // load point value here
    SmbSetA (Engine, SmbPeek (Engine, ScoreUpdateData + SmbGetY (Engine)));
    SmbShrA (Engine, 1); // move high nybble to low
    SmbShrA (Engine, 1);
    SmbShrA (Engine, 1);
    SmbShrA (Engine, 1);
    SmbSetX (Engine, SmbGetA (Engine)); // use as X offset, essentially the digit
    SmbSetA (Engine, SmbPeek (Engine, ScoreUpdateData + SmbGetY (Engine))); // load again and this time
    SmbAndA (Engine, 0xf); // mask out the high nybble
    SmbWriteByteRaw (Engine, DigitModifier + SmbGetX (Engine), SmbGetA (Engine)); // store as amount to add to the digit
    JSR (Engine, AddToScore, 27); // update the score accordingly

ChkTallEnemy: // get OAM data offset for enemy object
    SmbSetY (Engine, SmbPeek (Engine, Enemy_SprDataOffset + SmbGetX (Engine)));
    SmbSetA (Engine, SmbPeek (Engine, Enemy_ID + SmbGetX (Engine))); // get enemy object identifier
    SmbCompare (Engine, SmbGetA (Engine), Spiny);
    if (Engine->z)
        goto FloateyPart; // branch if spiny
    SmbCompare (Engine, SmbGetA (Engine), PiranhaPlant);
    if (Engine->z)
        goto FloateyPart; // branch if piranha plant
    SmbCompare (Engine, SmbGetA (Engine), HammerBro);
    if (Engine->z)
        goto GetAltOffset; // branch elsewhere if hammer bro
    SmbCompare (Engine, SmbGetA (Engine), GreyCheepCheep);
    if (Engine->z)
        goto FloateyPart; // branch if cheep-cheep of either color
    SmbCompare (Engine, SmbGetA (Engine), RedCheepCheep);
    if (Engine->z)
        goto FloateyPart;
    SmbCompare (Engine, SmbGetA (Engine), TallEnemy);
    if (Engine->c)
        goto GetAltOffset; // branch elsewhere if enemy object => $09
    SmbSetA (Engine, SmbPeek (Engine, Enemy_State + SmbGetX (Engine)));
    SmbCompare (Engine, SmbGetA (Engine), 0x02); // if enemy state defeated or otherwise
    if (Engine->c)
        goto FloateyPart; // $02 or greater, branch beyond this part

GetAltOffset: // load some kind of control bit
    SmbSetX (Engine, SmbPeek (Engine, SprDataOffset_Ctrl));
    SmbSetY (Engine, SmbPeek (Engine, Alt_SprDataOffset + SmbGetX (Engine))); // get alternate OAM data offset
    SmbSetX (Engine, SmbPeek (Engine, ObjectOffset)); // get enemy object offset again

FloateyPart: // get vertical coordinate for
    SmbSetA (Engine, SmbPeek (Engine, FloateyNum_Y_Pos + SmbGetX (Engine)));
    SmbCompare (Engine, SmbGetA (Engine), 0x18); // floatey number, if coordinate in the
    if (!Engine->c)
        goto SetupNumSpr; // status bar, branch
    SmbSbcA (Engine, 0x01);
    SmbWriteByteRaw (Engine, FloateyNum_Y_Pos + SmbGetX (Engine), SmbGetA (Engine)); // otherwise subtract one and store as new

SetupNumSpr: // get vertical coordinate
    SmbSetA (Engine, SmbPeek (Engine, FloateyNum_Y_Pos + SmbGetX (Engine)));
    SmbSbcA (Engine, 0x08); // subtract eight and dump into the
    JSR (Engine, DumpTwoSpr, 28); // left and right sprite's Y coordinates
    SmbSetA (Engine, SmbPeek (Engine, FloateyNum_X_Pos + SmbGetX (Engine))); // get horizontal coordinate
    SmbWriteByteRaw (Engine, Sprite_X_Position + SmbGetY (Engine), SmbGetA (Engine)); // store into X coordinate of left sprite
    Engine->c = 0;
    SmbAdcA (Engine, 0x08); // add eight pixels and store into X
    SmbWriteByteRaw (Engine, Sprite_X_Position + 4 + SmbGetY (Engine), SmbGetA (Engine)); // coordinate of right sprite
    SmbSetA (Engine, 0x02);
    SmbWriteByteRaw (Engine, Sprite_Attributes + SmbGetY (Engine), SmbGetA (Engine)); // set palette control in attribute bytes
    SmbWriteByteRaw (Engine, Sprite_Attributes + 4 + SmbGetY (Engine), SmbGetA (Engine)); // of left and right sprites
    SmbSetA (Engine, SmbPeek (Engine, FloateyNum_Control + SmbGetX (Engine)));
    SmbShlA (Engine, 1); // multiply our floatey number control by 2
    SmbSetX (Engine, SmbGetA (Engine)); // and use as offset for look-up table
    SmbSetA (Engine, SmbPeek (Engine, FloateyNumTileData + SmbGetX (Engine)));
    SmbWriteByteRaw (Engine, Sprite_Tilenumber + SmbGetY (Engine), SmbGetA (Engine)); // display first half of number of points
    SmbSetA (Engine, SmbPeek (Engine, FloateyNumTileData + 1 + SmbGetX (Engine)));
    SmbWriteByteRaw (Engine, Sprite_Tilenumber + 4 + SmbGetY (Engine), SmbGetA (Engine)); // display the second half
    SmbSetX (Engine, SmbPeek (Engine, ObjectOffset)); // get enemy object offset and leave
    goto Return;

//------------------------------------------------------------------------

ScreenRoutines:
    SmbSetA (Engine, SmbPeek (Engine, ScreenRoutineTask)); // run one of the following subroutines
    switch (SmbGetA (Engine))
    {
    case 0:
        goto InitScreen;
    case 1:
        goto SetupIntermediate;
    case 2:
        goto WriteTopStatusLine;
    case 3:
        goto WriteBottomStatusLine;
    case 4:
        goto DisplayTimeUp;
    case 5:
        goto ResetSpritesAndScreenTimer;
    case 6:
        goto DisplayIntermediate;
    case 7:
        goto ResetSpritesAndScreenTimer;
    case 8:
        goto AreaParserTaskControl;
    case 9:
        goto GetAreaPalette;
    case 10:
        goto GetBackgroundColor;
    case 11:
        goto GetAlternatePalette1;
    case 12:
        goto DrawTitleScreen;
    case 13:
        goto ClearBuffersDrawIcon;
    case 14:
        goto WriteTopScore;
    }

InitScreen:
    JSR (Engine, MoveAllSpritesOffscreen, 29); // initialize all sprites including sprite #0
    JSR (Engine, InitializeNameTables, 30); // and erase both name and attribute tables
    SmbSetA (Engine, SmbPeek (Engine, OperMode));
    if (Engine->z)
        goto NextSubtask; // if mode still 0, do not load
    SmbSetX (Engine, 0x03); // into buffer pointer
    goto SetVRAMAddr_A;

SetupIntermediate:
    SmbSetA (Engine, SmbPeek (Engine, BackgroundColorCtrl)); // save current background color control
    SmbPha (Engine); // and player status to stack
    SmbSetA (Engine, SmbPeek (Engine, PlayerStatus));
    SmbPha (Engine);
    SmbSetA (Engine, 0x00); // set background color to black
    SmbWriteByteRaw (Engine, PlayerStatus, SmbGetA (Engine)); // and player status to not fiery
    SmbSetA (Engine, 0x02); // this is the ONLY time background color control
    SmbWriteByteRaw (Engine, BackgroundColorCtrl, SmbGetA (Engine)); // is set to less than 4
    JSR (Engine, GetPlayerColors, 31);
    SmbPla (Engine); // we only execute this routine for
    SmbWriteByteRaw (Engine, PlayerStatus, SmbGetA (Engine)); // the intermediate lives display
    SmbPla (Engine); // and once we're done, we return bg
    SmbWriteByteRaw (Engine, BackgroundColorCtrl, SmbGetA (Engine)); // color ctrl and player status from stack
    goto IncSubtask; // then move onto the next task

GetAreaPalette:
    SmbSetY (Engine, SmbPeek (Engine, AreaType)); // select appropriate palette to load
    SmbSetX (Engine, SmbPeek (Engine, AreaPalette + SmbGetY (Engine))); // based on area type

SetVRAMAddr_A: // store offset into buffer control
    SmbWriteByteRaw (Engine, VRAM_Buffer_AddrCtrl, SmbGetX (Engine));

NextSubtask: // move onto next task
    goto IncSubtask;

GetBackgroundColor:
    SmbSetY (Engine, SmbPeek (Engine, BackgroundColorCtrl)); // check background color control
    if (Engine->z)
        goto NoBGColor; // if not set, increment task and fetch palette
    SmbSetA (Engine, SmbPeek (Engine, BGColorCtrl_Addr - 4 + SmbGetY (Engine))); // put appropriate palette into vram
    SmbWriteByteRaw (Engine, VRAM_Buffer_AddrCtrl, SmbGetA (Engine)); // note that if set to 5-7, $0301 will not be read

NoBGColor: // increment to next subtask and plod on through
    SmbIncMem (Engine, ScreenRoutineTask);

GetPlayerColors:
    SmbSetX (Engine, SmbPeek (Engine, VRAM_Buffer1_Offset)); // get current buffer offset
    SmbSetY (Engine, 0x00);
    SmbSetA (Engine, SmbPeek (Engine, CurrentPlayer)); // check which player is on the screen
    if (Engine->z)
        goto ChkFiery;
    SmbSetY (Engine, 0x04); // load offset for luigi

ChkFiery: // check player status
    SmbSetA (Engine, SmbPeek (Engine, PlayerStatus));
    SmbCompare (Engine, SmbGetA (Engine), 0x02);
    if (!Engine->z)
        goto StartClrGet; // if fiery, load alternate offset for fiery player
    SmbSetY (Engine, 0x08);

StartClrGet: // do four colors
    SmbSetA (Engine, 0x03);
    SmbWriteByteRaw (Engine, 0x00, SmbGetA (Engine));

ClrGetLoop: // fetch player colors and store them
    SmbSetA (Engine, SmbPeek (Engine, PlayerColors + SmbGetY (Engine)));
    SmbWriteByteRaw (Engine, VRAM_Buffer1 + 3 + SmbGetX (Engine), SmbGetA (Engine)); // in the buffer
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbSetX (Engine, SmbGetX (Engine) + 1);
    SmbDecMem (Engine, 0x00);
    if (!Engine->n)
        goto ClrGetLoop;
    SmbSetX (Engine, SmbPeek (Engine, VRAM_Buffer1_Offset)); // load original offset from before
    SmbSetY (Engine, SmbPeek (Engine, BackgroundColorCtrl)); // if this value is four or greater, it will be set
    if (!Engine->z)
        goto SetBGColor; // therefore use it as offset to background color
    SmbSetY (Engine, SmbPeek (Engine, AreaType)); // otherwise use area type bits from area offset as offset

SetBGColor: // to background color instead
    SmbSetA (Engine, SmbPeek (Engine, BackgroundColors + SmbGetY (Engine)));
    SmbWriteByteRaw (Engine, VRAM_Buffer1 + 3 + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetA (Engine, 0x3f); // set for sprite palette address
    SmbWriteByteRaw (Engine, VRAM_Buffer1 + SmbGetX (Engine), SmbGetA (Engine)); // save to buffer
    SmbSetA (Engine, 0x10);
    SmbWriteByteRaw (Engine, VRAM_Buffer1 + 1 + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetA (Engine, 0x04); // write length byte to buffer
    SmbWriteByteRaw (Engine, VRAM_Buffer1 + 2 + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetA (Engine, 0x00); // now the null terminator
    SmbWriteByteRaw (Engine, VRAM_Buffer1 + 7 + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetA (Engine, SmbGetX (Engine)); // move the buffer pointer ahead 7 bytes
    Engine->c = 0; // in case we want to write anything else later
    SmbAdcA (Engine, 0x07);

SetVRAMOffset: // store as new vram buffer offset
    SmbWriteByteRaw (Engine, VRAM_Buffer1_Offset, SmbGetA (Engine));
    goto Return;

//------------------------------------------------------------------------

GetAlternatePalette1:
    SmbSetA (Engine, SmbPeek (Engine, AreaStyle)); // check for mushroom level style
    SmbCompare (Engine, SmbGetA (Engine), 0x01);
    if (!Engine->z)
        goto NoAltPal;
    SmbSetA (Engine, 0x0b); // if found, load appropriate palette

SetVRAMAddr_B:
    SmbWriteByteRaw (Engine, VRAM_Buffer_AddrCtrl, SmbGetA (Engine));

NoAltPal: // now onto the next task
    goto IncSubtask;

WriteTopStatusLine:
    SmbSetA (Engine, 0x00); // select main status bar
    JSR (Engine, WriteGameText, 32); // output it
    goto IncSubtask; // onto the next task

WriteBottomStatusLine:
    JSR (Engine, GetSBNybbles, 33); // write player's score and coin tally to screen
    SmbSetX (Engine, SmbPeek (Engine, VRAM_Buffer1_Offset));
    SmbSetA (Engine, 0x20); // write address for world-area number on screen
    SmbWriteByteRaw (Engine, VRAM_Buffer1 + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetA (Engine, 0x73);
    SmbWriteByteRaw (Engine, VRAM_Buffer1 + 1 + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetA (Engine, 0x03); // write length for it
    SmbWriteByteRaw (Engine, VRAM_Buffer1 + 2 + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetY (Engine, SmbPeek (Engine, WorldNumber)); // first the world number
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbSetA (Engine, SmbGetY (Engine));
    SmbWriteByteRaw (Engine, VRAM_Buffer1 + 3 + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetA (Engine, 0x28); // next the dash
    SmbWriteByteRaw (Engine, VRAM_Buffer1 + 4 + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetY (Engine, SmbPeek (Engine, LevelNumber)); // next the level number
    SmbSetY (Engine, SmbGetY (Engine) + 1); // increment for proper number display
    SmbSetA (Engine, SmbGetY (Engine));
    SmbWriteByteRaw (Engine, VRAM_Buffer1 + 5 + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetA (Engine, 0x00); // put null terminator on
    SmbWriteByteRaw (Engine, VRAM_Buffer1 + 6 + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetA (Engine, SmbGetX (Engine)); // move the buffer offset up by 6 bytes
    Engine->c = 0;
    SmbAdcA (Engine, 0x06);
    SmbWriteByteRaw (Engine, VRAM_Buffer1_Offset, SmbGetA (Engine));
    goto IncSubtask;

DisplayTimeUp:
    SmbSetA (Engine, SmbPeek (Engine, GameTimerExpiredFlag)); // if game timer not expired, increment task
    if (Engine->z)
        goto NoTimeUp; // control 2 tasks forward, otherwise, stay here
    SmbSetA (Engine, 0x00);
    SmbWriteByteRaw (Engine, GameTimerExpiredFlag, SmbGetA (Engine)); // reset timer expiration flag
    SmbSetA (Engine, 0x02); // output time-up screen to buffer
    goto OutputInter;

NoTimeUp: // increment control task 2 tasks forward
    SmbIncMem (Engine, ScreenRoutineTask);
    goto IncSubtask;

DisplayIntermediate:
    SmbSetA (Engine, SmbPeek (Engine, OperMode)); // check primary mode of operation
    if (Engine->z)
        goto NoInter; // if in title screen mode, skip this
    SmbCompare (Engine, SmbGetA (Engine), GameOverModeValue); // are we in game over mode?
    if (Engine->z)
        goto GameOverInter; // if so, proceed to display game over screen
    SmbSetA (Engine, SmbPeek (Engine, AltEntranceControl)); // otherwise check for mode of alternate entry
    if (!Engine->z)
        goto NoInter; // and branch if found
    SmbSetY (Engine, SmbPeek (Engine, AreaType)); // check if we are on castle level
    SmbCompare (Engine, SmbGetY (Engine), 0x03); // and if so, branch (possibly residual)
    if (Engine->z)
        goto PlayerInter;
    SmbSetA (Engine, SmbPeek (Engine, DisableIntermediate)); // if this flag is set, skip intermediate lives display
    if (!Engine->z)
        goto NoInter; // and jump to specific task, otherwise

PlayerInter: // put player in appropriate place for
    JSR (Engine, DrawPlayer_Intermediate, 34);
    SmbSetA (Engine, 0x01); // lives display, then output lives display to buffer

OutputInter:
    JSR (Engine, WriteGameText, 35);
    JSR (Engine, ResetScreenTimer, 36);
    SmbSetA (Engine, 0x00);
    SmbWriteByteRaw (Engine, DisableScreenFlag, SmbGetA (Engine)); // reenable screen output
    goto Return;

//------------------------------------------------------------------------

GameOverInter: // set screen timer
    SmbSetA (Engine, 0x12);
    SmbWriteByteRaw (Engine, ScreenTimer, SmbGetA (Engine));
    SmbSetA (Engine, 0x03); // output game over screen to buffer
    JSR (Engine, WriteGameText, 37);
    goto IncModeTask_B;

NoInter: // set for specific task and leave
    SmbSetA (Engine, 0x08);
    SmbWriteByteRaw (Engine, ScreenRoutineTask, SmbGetA (Engine));
    goto Return;

//------------------------------------------------------------------------

AreaParserTaskControl:
    SmbIncMem (Engine, DisableScreenFlag); // turn off screen

TaskLoop: // render column set of current area
    JSR (Engine, AreaParserTaskHandler, 38);
    SmbSetA (Engine, SmbPeek (Engine, AreaParserTaskNum)); // check number of tasks
    if (!Engine->z)
        goto TaskLoop; // if tasks still not all done, do another one
    SmbDecMem (Engine, ColumnSets); // do we need to render more column sets?
    if (!Engine->n)
        goto OutputCol;
    SmbIncMem (Engine, ScreenRoutineTask); // if not, move on to the next task

OutputCol: // set vram buffer to output rendered column set
    SmbSetA (Engine, 0x06);
    SmbWriteByteRaw (Engine, VRAM_Buffer_AddrCtrl, SmbGetA (Engine)); // on next NMI
    goto Return;

//------------------------------------------------------------------------

DrawTitleScreen:
    SmbSetA (Engine, SmbPeek (Engine, OperMode)); // are we in title screen mode?
    if (!Engine->z)
        goto IncModeTask_B; // if not, exit
    SmbSetA (Engine, HIBYTE(TitleScreenDataOffset)); // load address $1ec0 into
    SmbWriteByteRaw (Engine, PPU_ADDRESS, SmbGetA (Engine)); // the vram address register
    SmbSetA (Engine, LOBYTE(TitleScreenDataOffset));
    SmbWriteByteRaw (Engine, PPU_ADDRESS, SmbGetA (Engine));
    SmbSetA (Engine, 0x03); // put address $0300 into
    SmbWriteByteRaw (Engine, 0x01, SmbGetA (Engine)); // the indirect at $00
    SmbSetY (Engine, 0x00);
    SmbWriteByteRaw (Engine, 0x00, SmbGetY (Engine));
    SmbSetA (Engine, SmbPeek (Engine, PPU_DATA)); // do one garbage read

OutputTScr: // get title screen from chr-rom
    SmbSetA (Engine, SmbPeek (Engine, PPU_DATA));
    SmbWriteByteRaw (Engine, W(0x00) + SmbGetY (Engine), SmbGetA (Engine)); // store 256 bytes into buffer
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    if (!Engine->z)
        goto ChkHiByte; // if not past 256 bytes, do not increment
    SmbIncMem (Engine, 0x01); // otherwise increment high byte of indirect

ChkHiByte: // check high byte?
    SmbSetA (Engine, SmbPeek (Engine, 0x01));
    SmbCompare (Engine, SmbGetA (Engine), 0x04); // at $0400?
    if (!Engine->z)
        goto OutputTScr; // if not, loop back and do another
    SmbCompare (Engine, SmbGetY (Engine), 0x3a); // check if offset points past end of data
    if (!Engine->c)
        goto OutputTScr; // if not, loop back and do another
    SmbSetA (Engine, 0x05); // set buffer transfer control to $0300,
    goto SetVRAMAddr_B; // increment task and exit

ClearBuffersDrawIcon:
    SmbSetA (Engine, SmbPeek (Engine, OperMode)); // check game mode
    if (!Engine->z)
        goto IncModeTask_B; // if not title screen mode, leave
    SmbSetX (Engine, 0x00); // otherwise, clear buffer space

TScrClear:
    SmbWriteByteRaw (Engine, VRAM_Buffer1 - 1 + SmbGetX (Engine), SmbGetA (Engine));
    SmbWriteByteRaw (Engine, VRAM_Buffer1 - 1 + 0x100 + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetX (Engine, SmbGetX (Engine) - 1);
    if (!Engine->z)
        goto TScrClear;
    JSR (Engine, DrawMushroomIcon, 39); // draw player select icon

IncSubtask: // move onto next task
    SmbIncMem (Engine, ScreenRoutineTask);
    goto Return;

//------------------------------------------------------------------------

WriteTopScore:
    SmbSetA (Engine, 0xfa); // run display routine to display top score on title
    JSR (Engine, UpdateNumber, 40);

IncModeTask_B: // move onto next mode
    SmbIncMem (Engine, OperMode_Task);
    goto Return;

//------------------------------------------------------------------------

WriteGameText:
    SmbPha (Engine); // save text number to stack
    SmbShlA (Engine, 1);
    SmbSetY (Engine, SmbGetA (Engine)); // multiply by 2 and use as offset
    SmbCompare (Engine, SmbGetY (Engine), 0x04); // if set to do top status bar or world/lives display,
    if (!Engine->c)
        goto LdGameText; // branch to use current offset as-is
    SmbCompare (Engine, SmbGetY (Engine), 0x08); // if set to do time-up or game over,
    if (!Engine->c)
        goto Chk2Players; // branch to check players
    SmbSetY (Engine, 0x08); // otherwise warp zone, therefore set offset

Chk2Players: // check for number of players
    SmbSetA (Engine, SmbPeek (Engine, NumberOfPlayers));
    if (!Engine->z)
        goto LdGameText; // if there are two, use current offset to also print name
    SmbSetY (Engine, SmbGetY (Engine) + 1); // otherwise increment offset by one to not print name

LdGameText: // get offset to message we want to print
    SmbSetX (Engine, SmbPeek (Engine, GameTextOffsets + SmbGetY (Engine)));
    SmbSetY (Engine, 0x00);

GameTextLoop: // load message data
    SmbSetA (Engine, SmbPeek (Engine, GameText + SmbGetX (Engine)));
    SmbCompare (Engine, SmbGetA (Engine), 0xff); // check for terminator
    if (Engine->z)
        goto EndGameText; // branch to end text if found
    SmbWriteByteRaw (Engine, VRAM_Buffer1 + SmbGetY (Engine), SmbGetA (Engine)); // otherwise write data to buffer
    SmbSetX (Engine, SmbGetX (Engine) + 1); // and increment increment
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    if (!Engine->z)
        goto GameTextLoop; // do this for 256 bytes if no terminator found

EndGameText: // put null terminator at end
    SmbSetA (Engine, 0x00);
    SmbWriteByteRaw (Engine, VRAM_Buffer1 + SmbGetY (Engine), SmbGetA (Engine));
    SmbPla (Engine); // pull original text number from stack
    SmbSetX (Engine, SmbGetA (Engine));
    SmbCompare (Engine, SmbGetA (Engine), 0x04); // are we printing warp zone?
    if (Engine->c)
        goto PrintWarpZoneNumbers;
    SmbSetX (Engine, SmbGetX (Engine) - 1); // are we printing the world/lives display?
    if (!Engine->z)
        goto CheckPlayerName; // if not, branch to check player's name
    SmbSetA (Engine, SmbPeek (Engine, NumberofLives)); // otherwise, check number of lives
    Engine->c = 0; // and increment by one for display
    SmbAdcA (Engine, 0x01);
    SmbCompare (Engine, SmbGetA (Engine), 10); // more than 9 lives?
    if (!Engine->c)
        goto PutLives;
    SmbSbcA (Engine, 10); // if so, subtract 10 and put a crown tile
    SmbSetY (Engine, 0x9f); // next to the difference...strange things happen if
    SmbWriteByteRaw (Engine, VRAM_Buffer1 + 7, SmbGetY (Engine)); // the number of lives exceeds 19

PutLives:
    SmbWriteByteRaw (Engine, VRAM_Buffer1 + 8, SmbGetA (Engine));
    SmbSetY (Engine, SmbPeek (Engine, WorldNumber)); // write world and level numbers (incremented for display)
    SmbSetY (Engine, SmbGetY (Engine) + 1); // to the buffer in the spaces surrounding the dash
    SmbWriteByteRaw (Engine, VRAM_Buffer1 + 19, SmbGetY (Engine));
    SmbSetY (Engine, SmbPeek (Engine, LevelNumber));
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbWriteByteRaw (Engine, VRAM_Buffer1 + 21, SmbGetY (Engine)); // we're done here
    goto Return;

//------------------------------------------------------------------------

CheckPlayerName:
    SmbSetA (Engine, SmbPeek (Engine, NumberOfPlayers)); // check number of players
    if (Engine->z)
        goto ExitChkName; // if only 1 player, leave
    SmbSetA (Engine, SmbPeek (Engine, CurrentPlayer)); // load current player
    SmbSetX (Engine, SmbGetX (Engine) - 1); // check to see if current message number is for time up
    if (!Engine->z)
        goto ChkLuigi;
    SmbSetY (Engine, SmbPeek (Engine, OperMode)); // check for game over mode
    SmbCompare (Engine, SmbGetY (Engine), GameOverModeValue);
    if (Engine->z)
        goto ChkLuigi;
    SmbEorA (Engine, 0x1); // if not, must be time up, invert d0 to do other player

ChkLuigi:
    SmbShrA (Engine, 1);
    if (!Engine->c)
        goto ExitChkName; // if mario is current player, do not change the name
    SmbSetY (Engine, 0x04);

NameLoop: // otherwise, replace "MARIO" with "LUIGI"
    SmbSetA (Engine, SmbPeek (Engine, LuigiName + SmbGetY (Engine)));
    SmbWriteByteRaw (Engine, VRAM_Buffer1 + 3 + SmbGetY (Engine), SmbGetA (Engine));
    SmbSetY (Engine, SmbGetY (Engine) - 1);
    if (!Engine->n)
        goto NameLoop; // do this until each letter is replaced

ExitChkName:
    goto Return;

//------------------------------------------------------------------------

PrintWarpZoneNumbers:
    SmbSbcA (Engine, 0x04); // subtract 4 and then shift to the left
    SmbShlA (Engine, 1); // twice to get proper warp zone number
    SmbShlA (Engine, 1); // offset
    SmbSetX (Engine, SmbGetA (Engine));
    SmbSetY (Engine, 0x00);

WarpNumLoop: // print warp zone numbers into the
    SmbSetA (Engine, SmbPeek (Engine, WarpZoneNumbers + SmbGetX (Engine)));
    SmbWriteByteRaw (Engine, VRAM_Buffer1 + 27 + SmbGetY (Engine), SmbGetA (Engine)); // placeholders from earlier
    SmbSetX (Engine, SmbGetX (Engine) + 1);
    SmbSetY (Engine, SmbGetY (Engine) + 1); // put a number in every fourth space
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbCompare (Engine, SmbGetY (Engine), 0x0c);
    if (!Engine->c)
        goto WarpNumLoop;
    SmbSetA (Engine, 0x2c); // load new buffer pointer at end of message
    goto SetVRAMOffset;

ResetSpritesAndScreenTimer:
    SmbSetA (Engine, SmbPeek (Engine, ScreenTimer)); // check if screen timer has expired
    if (!Engine->z)
        goto NoReset; // if not, branch to leave
    JSR (Engine, MoveAllSpritesOffscreen, 41); // otherwise reset sprites now

ResetScreenTimer:
    SmbSetA (Engine, 0x07); // reset timer again
    SmbWriteByteRaw (Engine, ScreenTimer, SmbGetA (Engine));
    SmbIncMem (Engine, ScreenRoutineTask); // move onto next task

NoReset:
    goto Return;

//------------------------------------------------------------------------

RenderAreaGraphics:
    SmbSetA (Engine, SmbPeek (Engine, CurrentColumnPos)); // store LSB of where we're at
    SmbAndA (Engine, 0x01);
    SmbWriteByteRaw (Engine, 0x05, SmbGetA (Engine));
    SmbSetY (Engine, SmbPeek (Engine, VRAM_Buffer2_Offset)); // store vram buffer offset
    SmbWriteByteRaw (Engine, 0x00, SmbGetY (Engine));
    SmbSetA (Engine, SmbPeek (Engine, CurrentNTAddr_Low)); // get current name table address we're supposed to render
    SmbWriteByteRaw (Engine, VRAM_Buffer2 + 1 + SmbGetY (Engine), SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, CurrentNTAddr_High));
    SmbWriteByteRaw (Engine, VRAM_Buffer2 + SmbGetY (Engine), SmbGetA (Engine));
    SmbSetA (Engine, 0x9a); // store length byte of 26 here with d7 set
    SmbWriteByteRaw (Engine, VRAM_Buffer2 + 2 + SmbGetY (Engine), SmbGetA (Engine)); // to increment by 32 (in columns)
    SmbSetA (Engine, 0x00); // init attribute row
    SmbWriteByteRaw (Engine, 0x04, SmbGetA (Engine));
    SmbSetX (Engine, SmbGetA (Engine));

DrawMTLoop: // store init value of 0 or incremented offset for buffer
    SmbWriteByteRaw (Engine, 0x01, SmbGetX (Engine));
    SmbSetA (Engine, SmbPeek (Engine, MetatileBuffer + SmbGetX (Engine))); // get first metatile number, and mask out all but 2 MSB
    SmbAndA (Engine, 0xc0);
    SmbWriteByteRaw (Engine, 0x03, SmbGetA (Engine)); // store attribute table bits here
    SmbShlA (Engine, 1); // note that metatile format is:
    SmbRolA (Engine); // %xx000000 - attribute table bits, 
    SmbRolA (Engine); // %00xxxxxx - metatile number
    SmbSetY (Engine, SmbGetA (Engine)); // rotate bits to d1-d0 and use as offset here
    SmbSetA (Engine, SmbPeek (Engine, MetatileGraphics_Low + SmbGetY (Engine))); // get address to graphics table from here
    SmbWriteByteRaw (Engine, 0x06, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, MetatileGraphics_High + SmbGetY (Engine)));
    SmbWriteByteRaw (Engine, 0x07, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, MetatileBuffer + SmbGetX (Engine))); // get metatile number again
    SmbShlA (Engine, 1); // multiply by 4 and use as tile offset
    SmbShlA (Engine, 1);
    SmbWriteByteRaw (Engine, 0x02, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, AreaParserTaskNum)); // get current task number for level processing and
    SmbAndA (Engine, 0x1); // mask out all but LSB, then invert LSB, multiply by 2
    SmbEorA (Engine, 0x1); // to get the correct column position in the metatile,
    SmbShlA (Engine, 1); // then add to the tile offset so we can draw either side
    SmbAdcA (Engine, M(0x02)); // of the metatiles
    SmbSetY (Engine, SmbGetA (Engine));
    SmbSetX (Engine, SmbPeek (Engine, 0x00)); // use vram buffer offset from before as X
    SmbSetA (Engine, M(W(0x06) + SmbGetY (Engine)));
    SmbWriteByteRaw (Engine, VRAM_Buffer2 + 3 + SmbGetX (Engine), SmbGetA (Engine)); // get first tile number (top left or top right) and store
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbSetA (Engine, M(W(0x06) + SmbGetY (Engine))); // now get the second (bottom left or bottom right) and store
    SmbWriteByteRaw (Engine, VRAM_Buffer2 + 4 + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetY (Engine, SmbPeek (Engine, 0x04)); // get current attribute row
    SmbSetA (Engine, SmbPeek (Engine, 0x05)); // get LSB of current column where we're at, and
    if (!Engine->z)
        goto RightCheck; // branch if set (clear = left attrib, set = right)
    SmbSetA (Engine, SmbPeek (Engine, 0x01)); // get current row we're rendering
    SmbShrA (Engine, 1); // branch if LSB set (clear = top left, set = bottom left)
    if (Engine->c)
        goto LLeft;
    SmbRolMem (Engine, 0x03); // rotate attribute bits 3 to the left
    SmbRolMem (Engine, 0x03); // thus in d1-d0, for upper left square
    SmbRolMem (Engine, 0x03);
    goto SetAttrib;

RightCheck: // get LSB of current row we're rendering
    SmbSetA (Engine, SmbPeek (Engine, 0x01));
    SmbShrA (Engine, 1); // branch if set (clear = top right, set = bottom right)
    if (Engine->c)
        goto NextMTRow;
    SmbShrMem (Engine, 0x03, 1); // shift attribute bits 4 to the right
    SmbShrMem (Engine, 0x03, 1); // thus in d3-d2, for upper right square
    SmbShrMem (Engine, 0x03, 1);
    SmbShrMem (Engine, 0x03, 1);
    goto SetAttrib;

LLeft: // shift attribute bits 2 to the right
    SmbShrMem (Engine, 0x03, 1);
    SmbShrMem (Engine, 0x03, 1); // thus in d5-d4 for lower left square

NextMTRow: // move onto next attribute row  
    SmbIncMem (Engine, 0x04);

SetAttrib: // get previously saved bits from before
    SmbSetA (Engine, SmbPeek (Engine, AttributeBuffer + SmbGetY (Engine)));
    SmbOraA (Engine, M(0x03)); // if any, and put new bits, if any, onto
    SmbWriteByteRaw (Engine, AttributeBuffer + SmbGetY (Engine), SmbGetA (Engine)); // the old, and store
    SmbIncMem (Engine, 0x00); // increment vram buffer offset by 2
    SmbIncMem (Engine, 0x00);
    SmbSetX (Engine, SmbPeek (Engine, 0x01)); // get current gfx buffer row, and check for
    SmbSetX (Engine, SmbGetX (Engine) + 1); // the bottom of the screen
    SmbCompare (Engine, SmbGetX (Engine), 0x0d);
    if (!Engine->c)
        goto DrawMTLoop; // if not there yet, loop back
    SmbSetY (Engine, SmbPeek (Engine, 0x00)); // get current vram buffer offset, increment by 3
    SmbSetY (Engine, SmbGetY (Engine) + 1); // (for name table address and length bytes)
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbSetA (Engine, 0x00);
    SmbWriteByteRaw (Engine, VRAM_Buffer2 + SmbGetY (Engine), SmbGetA (Engine)); // put null terminator at end of data for name table
    SmbWriteByteRaw (Engine, VRAM_Buffer2_Offset, SmbGetY (Engine)); // store new buffer offset
    SmbIncMem (Engine, CurrentNTAddr_Low); // increment name table address low
    SmbSetA (Engine, SmbPeek (Engine, CurrentNTAddr_Low)); // check current low byte
    SmbAndA (Engine, 0x1f); // if no wraparound, just skip this part
    if (!Engine->z)
        goto ExitDrawM;
    SmbSetA (Engine, 0x80); // if wraparound occurs, make sure low byte stays
    SmbWriteByteRaw (Engine, CurrentNTAddr_Low, SmbGetA (Engine)); // just under the status bar
    SmbSetA (Engine, SmbPeek (Engine, CurrentNTAddr_High)); // and then invert d2 of the name table address high
    SmbEorA (Engine, 0x4); // to move onto the next appropriate name table
    SmbWriteByteRaw (Engine, CurrentNTAddr_High, SmbGetA (Engine));

ExitDrawM: // jump to set buffer to $0341 and leave
    goto SetVRAMCtrl;

RenderAttributeTables:
    SmbSetA (Engine, SmbPeek (Engine, CurrentNTAddr_Low)); // get low byte of next name table address
    SmbAndA (Engine, 0x1f); // to be written to, mask out all but 5 LSB,
    Engine->c = 1; // subtract four 
    SmbSbcA (Engine, 0x04);
    SmbAndA (Engine, 0x1f); // mask out bits again and store
    SmbWriteByteRaw (Engine, 0x01, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, CurrentNTAddr_High)); // get high byte and branch if borrow not set
    if (Engine->c)
        goto SetATHigh;
    SmbEorA (Engine, 0x4); // otherwise invert d2

SetATHigh: // mask out all other bits
    SmbAndA (Engine, 0x4);
    SmbOraA (Engine, 0x23); // add $2300 to the high byte and store
    SmbWriteByteRaw (Engine, 0x00, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, 0x01)); // get low byte - 4, divide by 4, add offset for
    SmbShrA (Engine, 1); // attribute table and store
    SmbShrA (Engine, 1);
    SmbAdcA (Engine, 0xc0); // we should now have the appropriate block of
    SmbWriteByteRaw (Engine, 0x01, SmbGetA (Engine)); // attribute table in our temp address
    SmbSetX (Engine, 0x00);
    SmbSetY (Engine, SmbPeek (Engine, VRAM_Buffer2_Offset)); // get buffer offset

AttribLoop:
    SmbSetA (Engine, SmbPeek (Engine, 0x00));
    SmbWriteByteRaw (Engine, VRAM_Buffer2 + SmbGetY (Engine), SmbGetA (Engine)); // store high byte of attribute table address
    SmbSetA (Engine, SmbPeek (Engine, 0x01));
    Engine->c = 0; // get low byte, add 8 because we want to start
    SmbAdcA (Engine, 0x08); // below the status bar, and store
    SmbWriteByteRaw (Engine, VRAM_Buffer2 + 1 + SmbGetY (Engine), SmbGetA (Engine));
    SmbWriteByteRaw (Engine, 0x01, SmbGetA (Engine)); // also store in temp again
    SmbSetA (Engine, SmbPeek (Engine, AttributeBuffer + SmbGetX (Engine))); // fetch current attribute table byte and store
    SmbWriteByteRaw (Engine, VRAM_Buffer2 + 3 + SmbGetY (Engine), SmbGetA (Engine)); // in the buffer
    SmbSetA (Engine, 0x01);
    SmbWriteByteRaw (Engine, VRAM_Buffer2 + 2 + SmbGetY (Engine), SmbGetA (Engine)); // store length of 1 in buffer
    SmbShrA (Engine, 1);
    SmbWriteByteRaw (Engine, AttributeBuffer + SmbGetX (Engine), SmbGetA (Engine)); // clear current byte in attribute buffer
    SmbSetY (Engine, SmbGetY (Engine) + 1); // increment buffer offset by 4 bytes
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbSetX (Engine, SmbGetX (Engine) + 1); // increment attribute offset and check to see
    SmbCompare (Engine, SmbGetX (Engine), 0x07); // if we're at the end yet
    if (!Engine->c)
        goto AttribLoop;
    SmbWriteByteRaw (Engine, VRAM_Buffer2 + SmbGetY (Engine), SmbGetA (Engine)); // put null terminator at the end
    SmbWriteByteRaw (Engine, VRAM_Buffer2_Offset, SmbGetY (Engine)); // store offset in case we want to do any more

SetVRAMCtrl:
    SmbSetA (Engine, 0x06);
    SmbWriteByteRaw (Engine, VRAM_Buffer_AddrCtrl, SmbGetA (Engine)); // set buffer to $0341 and leave
    goto Return;

//------------------------------------------------------------------------

ColorRotation:
    SmbSetA (Engine, SmbPeek (Engine, FrameCounter)); // get frame counter
    SmbAndA (Engine, 0x07); // mask out all but three LSB
    if (!Engine->z)
        goto ExitColorRot; // branch if not set to zero to do this every eighth frame
    SmbSetX (Engine, SmbPeek (Engine, VRAM_Buffer1_Offset)); // check vram buffer offset
    SmbCompare (Engine, SmbGetX (Engine), 0x31);
    if (Engine->c)
        goto ExitColorRot; // if offset over 48 bytes, branch to leave
    SmbSetY (Engine, SmbGetA (Engine)); // otherwise use frame counter's 3 LSB as offset here

GetBlankPal: // get blank palette for palette 3
    SmbSetA (Engine, SmbPeek (Engine, BlankPalette + SmbGetY (Engine)));
    SmbWriteByteRaw (Engine, VRAM_Buffer1 + SmbGetX (Engine), SmbGetA (Engine)); // store it in the vram buffer
    SmbSetX (Engine, SmbGetX (Engine) + 1); // increment offsets
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbCompare (Engine, SmbGetY (Engine), 0x08);
    if (!Engine->c)
        goto GetBlankPal; // do this until all bytes are copied
    SmbSetX (Engine, SmbPeek (Engine, VRAM_Buffer1_Offset)); // get current vram buffer offset
    SmbSetA (Engine, 0x03);
    SmbWriteByteRaw (Engine, 0x00, SmbGetA (Engine)); // set counter here
    SmbSetA (Engine, SmbPeek (Engine, AreaType)); // get area type
    SmbShlA (Engine, 1); // multiply by 4 to get proper offset
    SmbShlA (Engine, 1);
    SmbSetY (Engine, SmbGetA (Engine)); // save as offset here

GetAreaPal: // fetch palette to be written based on area type
    SmbSetA (Engine, SmbPeek (Engine, Palette3Data + SmbGetY (Engine)));
    SmbWriteByteRaw (Engine, VRAM_Buffer1 + 3 + SmbGetX (Engine), SmbGetA (Engine)); // store it to overwrite blank palette in vram buffer
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbSetX (Engine, SmbGetX (Engine) + 1);
    SmbDecMem (Engine, 0x00); // decrement counter
    if (!Engine->n)
        goto GetAreaPal; // do this until the palette is all copied
    SmbSetX (Engine, SmbPeek (Engine, VRAM_Buffer1_Offset)); // get current vram buffer offset
    SmbSetY (Engine, SmbPeek (Engine, ColorRotateOffset)); // get color cycling offset
    SmbSetA (Engine, SmbPeek (Engine, ColorRotatePalette + SmbGetY (Engine)));
    SmbWriteByteRaw (Engine, VRAM_Buffer1 + 4 + SmbGetX (Engine), SmbGetA (Engine)); // get and store current color in second slot of palette
    SmbSetA (Engine, SmbPeek (Engine, VRAM_Buffer1_Offset));
    Engine->c = 0; // add seven bytes to vram buffer offset
    SmbAdcA (Engine, 0x07);
    SmbWriteByteRaw (Engine, VRAM_Buffer1_Offset, SmbGetA (Engine));
    SmbIncMem (Engine, ColorRotateOffset); // increment color cycling offset
    SmbSetA (Engine, SmbPeek (Engine, ColorRotateOffset));
    SmbCompare (Engine, SmbGetA (Engine), 0x06); // check to see if it's still in range
    if (!Engine->c)
        goto ExitColorRot; // if so, branch to leave
    SmbSetA (Engine, 0x00);
    SmbWriteByteRaw (Engine, ColorRotateOffset, SmbGetA (Engine)); // otherwise, init to keep it in range

ExitColorRot: // leave
    goto Return;

//------------------------------------------------------------------------

RemoveCoin_Axe:
    SmbSetY (Engine, 0x41); // set low byte so offset points to $0341
    SmbSetA (Engine, 0x03); // load offset for default blank metatile
    SmbSetX (Engine, SmbPeek (Engine, AreaType)); // check area type
    if (!Engine->z)
        goto WriteBlankMT; // if not water type, use offset
    SmbSetA (Engine, 0x04); // otherwise load offset for blank metatile used in water

WriteBlankMT: // do a sub to write blank metatile to vram buffer
    JSR (Engine, PutBlockMetatile, 42);
    SmbSetA (Engine, 0x06);
    SmbWriteByteRaw (Engine, VRAM_Buffer_AddrCtrl, SmbGetA (Engine)); // set vram address controller to $0341 and leave
    goto Return;

//------------------------------------------------------------------------

ReplaceBlockMetatile:
    JSR (Engine, WriteBlockMetatile, 43); // write metatile to vram buffer to replace block object
    SmbIncMem (Engine, Block_ResidualCounter); // increment unused counter (residual code)
    SmbDecMem (Engine, Block_RepFlag + SmbGetX (Engine)); // decrement flag (residual code)
    goto Return; // leave

//------------------------------------------------------------------------

DestroyBlockMetatile:
    SmbSetA (Engine, 0x00); // force blank metatile if branched/jumped to this point

WriteBlockMetatile:
    SmbSetY (Engine, 0x03); // load offset for blank metatile
    SmbCompare (Engine, SmbGetA (Engine), 0x00); // check contents of A for blank metatile
    if (Engine->z)
        goto UseBOffset; // branch if found (unconditional if branched from 8a6b)
    SmbSetY (Engine, 0x00); // load offset for brick metatile w/ line
    SmbCompare (Engine, SmbGetA (Engine), 0x58);
    if (Engine->z)
        goto UseBOffset; // use offset if metatile is brick with coins (w/ line)
    SmbCompare (Engine, SmbGetA (Engine), 0x51);
    if (Engine->z)
        goto UseBOffset; // use offset if metatile is breakable brick w/ line
    SmbSetY (Engine, SmbGetY (Engine) + 1); // increment offset for brick metatile w/o line
    SmbCompare (Engine, SmbGetA (Engine), 0x5d);
    if (Engine->z)
        goto UseBOffset; // use offset if metatile is brick with coins (w/o line)
    SmbCompare (Engine, SmbGetA (Engine), 0x52);
    if (Engine->z)
        goto UseBOffset; // use offset if metatile is breakable brick w/o line
    SmbSetY (Engine, SmbGetY (Engine) + 1); // if any other metatile, increment offset for empty block

UseBOffset: // put Y in A
    SmbSetA (Engine, SmbGetY (Engine));
    SmbSetY (Engine, SmbPeek (Engine, VRAM_Buffer1_Offset)); // get vram buffer offset
    SmbSetY (Engine, SmbGetY (Engine) + 1); // move onto next byte
    JSR (Engine, PutBlockMetatile, 44); // get appropriate block data and write to vram buffer

MoveVOffset: // decrement vram buffer offset
    SmbSetY (Engine, SmbGetY (Engine) - 1);
    SmbSetA (Engine, SmbGetY (Engine)); // add 10 bytes to it
    Engine->c = 0;
    SmbAdcA (Engine, 10);
    goto SetVRAMOffset; // branch to store as new vram buffer offset

PutBlockMetatile:
    SmbWriteByteRaw (Engine, 0x00, SmbGetX (Engine)); // store control bit from SprDataOffset_Ctrl
    SmbWriteByteRaw (Engine, 0x01, SmbGetY (Engine)); // store vram buffer offset for next byte
    SmbShlA (Engine, 1);
    SmbShlA (Engine, 1); // multiply A by four and use as X
    SmbSetX (Engine, SmbGetA (Engine));
    SmbSetY (Engine, 0x20); // load high byte for name table 0
    SmbSetA (Engine, SmbPeek (Engine, 0x06)); // get low byte of block buffer pointer
    SmbCompare (Engine, SmbGetA (Engine), 0xd0); // check to see if we're on odd-page block buffer
    if (!Engine->c)
        goto SaveHAdder; // if not, use current high byte
    SmbSetY (Engine, 0x24); // otherwise load high byte for name table 1

SaveHAdder: // save high byte here
    SmbWriteByteRaw (Engine, 0x03, SmbGetY (Engine));
    SmbAndA (Engine, 0x0f); // mask out high nybble of block buffer pointer
    SmbShlA (Engine, 1); // multiply by 2 to get appropriate name table low byte
    SmbWriteByteRaw (Engine, 0x04, SmbGetA (Engine)); // and then store it here
    SmbSetA (Engine, 0x00);
    SmbWriteByteRaw (Engine, 0x05, SmbGetA (Engine)); // initialize temp high byte
    SmbSetA (Engine, SmbPeek (Engine, 0x02)); // get vertical high nybble offset used in block buffer routine
    Engine->c = 0;
    SmbAdcA (Engine, 0x20); // add 32 pixels for the status bar
    SmbShlA (Engine, 1);
    SmbRolMem (Engine, 0x05); // shift and rotate d7 onto d0 and d6 into carry
    SmbShlA (Engine, 1);
    SmbRolMem (Engine, 0x05); // shift and rotate d6 onto d0 and d5 into carry
    SmbAdcA (Engine, M(0x04)); // add low byte of name table and carry to vertical high nybble
    SmbWriteByteRaw (Engine, 0x04, SmbGetA (Engine)); // and store here
    SmbSetA (Engine, SmbPeek (Engine, 0x05)); // get whatever was in d7 and d6 of vertical high nybble
    SmbAdcA (Engine, 0x00); // add carry
    Engine->c = 0;
    SmbAdcA (Engine, M(0x03)); // then add high byte of name table
    SmbWriteByteRaw (Engine, 0x05, SmbGetA (Engine)); // store here
    SmbSetY (Engine, SmbPeek (Engine, 0x01)); // get vram buffer offset to be used

RemBridge: // write top left and top right
    SmbSetA (Engine, SmbPeek (Engine, BlockGfxData + SmbGetX (Engine)));
    SmbWriteByteRaw (Engine, VRAM_Buffer1 + 2 + SmbGetY (Engine), SmbGetA (Engine)); // tile numbers into first spot
    SmbSetA (Engine, SmbPeek (Engine, BlockGfxData + 1 + SmbGetX (Engine)));
    SmbWriteByteRaw (Engine, VRAM_Buffer1 + 3 + SmbGetY (Engine), SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, BlockGfxData + 2 + SmbGetX (Engine))); // write bottom left and bottom
    SmbWriteByteRaw (Engine, VRAM_Buffer1 + 7 + SmbGetY (Engine), SmbGetA (Engine)); // right tiles numbers into
    SmbSetA (Engine, SmbPeek (Engine, BlockGfxData + 3 + SmbGetX (Engine))); // second spot
    SmbWriteByteRaw (Engine, VRAM_Buffer1 + 8 + SmbGetY (Engine), SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, 0x04));
    SmbWriteByteRaw (Engine, VRAM_Buffer1 + SmbGetY (Engine), SmbGetA (Engine)); // write low byte of name table
    Engine->c = 0; // into first slot as read
    SmbAdcA (Engine, 0x20); // add 32 bytes to value
    SmbWriteByteRaw (Engine, VRAM_Buffer1 + 5 + SmbGetY (Engine), SmbGetA (Engine)); // write low byte of name table
    SmbSetA (Engine, SmbPeek (Engine, 0x05)); // plus 32 bytes into second slot
    SmbWriteByteRaw (Engine, VRAM_Buffer1 - 1 + SmbGetY (Engine), SmbGetA (Engine)); // write high byte of name
    SmbWriteByteRaw (Engine, VRAM_Buffer1 + 4 + SmbGetY (Engine), SmbGetA (Engine)); // table address to both slots
    SmbSetA (Engine, 0x02);
    SmbWriteByteRaw (Engine, VRAM_Buffer1 + 1 + SmbGetY (Engine), SmbGetA (Engine)); // put length of 2 in
    SmbWriteByteRaw (Engine, VRAM_Buffer1 + 6 + SmbGetY (Engine), SmbGetA (Engine)); // both slots
    SmbSetA (Engine, 0x00);
    SmbWriteByteRaw (Engine, VRAM_Buffer1 + 9 + SmbGetY (Engine), SmbGetA (Engine)); // put null terminator at end
    SmbSetX (Engine, SmbPeek (Engine, 0x00)); // get offset control bit here
    goto Return; // and leave

//------------------------------------------------------------------------

JumpEngine:
    SmbShlA (Engine, 1); // shift bit from contents of A
    SmbSetY (Engine, SmbGetA (Engine));
    SmbPla (Engine); // pull saved return address from stack
    SmbWriteByteRaw (Engine, 0x04, SmbGetA (Engine)); // save to indirect
    SmbPla (Engine);
    SmbWriteByteRaw (Engine, 0x05, SmbGetA (Engine));
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbSetA (Engine, M(W(0x04) + SmbGetY (Engine))); // load pointer from indirect
    SmbWriteByteRaw (Engine, 0x06, SmbGetA (Engine)); // note that if an RTS is performed in next routine
    SmbSetY (Engine, SmbGetY (Engine) + 1); // it will return to the execution before the sub
    SmbSetA (Engine, M(W(0x04) + SmbGetY (Engine))); // that called this routine
    SmbWriteByteRaw (Engine, 0x07, SmbGetA (Engine));
     // jump to the address we loaded

InitializeNameTables:
    SmbSetA (Engine, SmbPeek (Engine, PPU_STATUS)); // reset flip-flop
    SmbSetA (Engine, SmbPeek (Engine, Mirror_PPU_CTRL_REG1)); // load mirror of ppu reg $2000
    SmbOraA (Engine, 0x10); // set sprites for first 4k and background for second 4k
    SmbAndA (Engine, 0xf0); // clear rest of lower nybble, leave higher alone
    JSR (Engine, WritePPUReg1, 45);
    SmbSetA (Engine, 0x24); // set vram address to start of name table 1
    JSR (Engine, WriteNTAddr, 46);
    SmbSetA (Engine, 0x20); // and then set it to name table 0

WriteNTAddr:
    SmbWriteByteRaw (Engine, PPU_ADDRESS, SmbGetA (Engine));
    SmbSetA (Engine, 0x00);
    SmbWriteByteRaw (Engine, PPU_ADDRESS, SmbGetA (Engine));
    SmbSetX (Engine, 0x04); // clear name table with blank tile #24
    SmbSetY (Engine, 0xc0);
    SmbSetA (Engine, 0x24);

InitNTLoop: // count out exactly 768 tiles
    SmbWriteByteRaw (Engine, PPU_DATA, SmbGetA (Engine));
    SmbSetY (Engine, SmbGetY (Engine) - 1);
    if (!Engine->z)
        goto InitNTLoop;
    SmbSetX (Engine, SmbGetX (Engine) - 1);
    if (!Engine->z)
        goto InitNTLoop;
    SmbSetY (Engine, 64); // now to clear the attribute table (with zero this time)
    SmbSetA (Engine, SmbGetX (Engine));
    SmbWriteByteRaw (Engine, VRAM_Buffer1_Offset, SmbGetA (Engine)); // init vram buffer 1 offset
    SmbWriteByteRaw (Engine, VRAM_Buffer1, SmbGetA (Engine)); // init vram buffer 1

InitATLoop:
    SmbWriteByteRaw (Engine, PPU_DATA, SmbGetA (Engine));
    SmbSetY (Engine, SmbGetY (Engine) - 1);
    if (!Engine->z)
        goto InitATLoop;
    SmbWriteByteRaw (Engine, HorizontalScroll, SmbGetA (Engine)); // reset scroll variables
    SmbWriteByteRaw (Engine, VerticalScroll, SmbGetA (Engine));
    goto InitScroll; // initialize scroll registers to zero

ReadJoypads:
    SmbSetA (Engine, 0x01); // reset and clear strobe of joypad ports
    SmbWriteByteRaw (Engine, JOYPAD_PORT, SmbGetA (Engine));
    SmbShrA (Engine, 1);
    SmbSetX (Engine, SmbGetA (Engine)); // start with joypad 1's port
    SmbWriteByteRaw (Engine, JOYPAD_PORT, SmbGetA (Engine));
    JSR (Engine, ReadPortBits, 47);
    SmbSetX (Engine, SmbGetX (Engine) + 1); // increment for joypad 2's port

ReadPortBits:
    SmbSetY (Engine, 0x08);

PortLoop: // push previous bit onto stack
    SmbPha (Engine);
    SmbSetA (Engine, SmbPeek (Engine, JOYPAD_PORT + SmbGetX (Engine))); // read current bit on joypad port
    SmbWriteByteRaw (Engine, 0x00, SmbGetA (Engine)); // check d1 and d0 of port output
    SmbShrA (Engine, 1); // this is necessary on the old
    SmbOraA (Engine, M(0x00)); // famicom systems in japan
    SmbShrA (Engine, 1);
    SmbPla (Engine); // read bits from stack
    SmbRolA (Engine); // rotate bit from carry flag
    SmbSetY (Engine, SmbGetY (Engine) - 1);
    if (!Engine->z)
        goto PortLoop; // count down bits left
    SmbWriteByteRaw (Engine, SavedJoypadBits + SmbGetX (Engine), SmbGetA (Engine)); // save controller status here always
    SmbPha (Engine);
    SmbAndA (Engine, 0x30); // check for select or start
    SmbAndA (Engine, M(JoypadBitMask + SmbGetX (Engine))); // if neither saved state nor current state
    if (Engine->z)
        goto Save8Bits; // have any of these two set, branch
    SmbPla (Engine);
    SmbAndA (Engine, 0xcf); // otherwise store without select
    SmbWriteByteRaw (Engine, SavedJoypadBits + SmbGetX (Engine), SmbGetA (Engine)); // or start bits and leave
    goto Return;

//------------------------------------------------------------------------

Save8Bits:
    SmbPla (Engine);
    SmbWriteByteRaw (Engine, JoypadBitMask + SmbGetX (Engine), SmbGetA (Engine)); // save with all bits in another place and leave
    goto Return;

//------------------------------------------------------------------------

WriteBufferToScreen:
    SmbWriteByteRaw (Engine, PPU_ADDRESS, SmbGetA (Engine)); // store high byte of vram address
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbSetA (Engine, M(W(0x00) + SmbGetY (Engine))); // load next byte (second)
    SmbWriteByteRaw (Engine, PPU_ADDRESS, SmbGetA (Engine)); // store low byte of vram address
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbSetA (Engine, M(W(0x00) + SmbGetY (Engine))); // load next byte (third)
    SmbShlA (Engine, 1); // shift to left and save in stack
    SmbPha (Engine);
    SmbSetA (Engine, SmbPeek (Engine, Mirror_PPU_CTRL_REG1)); // load mirror of $2000,
    SmbOraA (Engine, 0x4); // set ppu to increment by 32 by default
    if (Engine->c)
        goto SetupWrites; // if d7 of third byte was clear, ppu will
    SmbAndA (Engine, 0xfb); // only increment by 1

SetupWrites: // write to register
    JSR (Engine, WritePPUReg1, 48);
    SmbPla (Engine); // pull from stack and shift to left again
    SmbShlA (Engine, 1);
    if (!Engine->c)
        goto GetLength; // if d6 of third byte was clear, do not repeat byte
    SmbOraA (Engine, 0x2); // otherwise set d1 and increment Y
    SmbSetY (Engine, SmbGetY (Engine) + 1);

GetLength: // shift back to the right to get proper length
    SmbShrA (Engine, 1);
    SmbShrA (Engine, 1); // note that d1 will now be in carry
    SmbSetX (Engine, SmbGetA (Engine));

OutputToVRAM: // if carry set, repeat loading the same byte
    if (Engine->c)
        goto RepeatByte;
    SmbSetY (Engine, SmbGetY (Engine) + 1); // otherwise increment Y to load next byte

RepeatByte: // load more data from buffer and write to vram
    SmbSetA (Engine, M(W(0x00) + SmbGetY (Engine)));
    SmbWriteByteRaw (Engine, PPU_DATA, SmbGetA (Engine));
    SmbSetX (Engine, SmbGetX (Engine) - 1); // done writing?
    if (!Engine->z)
        goto OutputToVRAM;
    Engine->c = 1;
    SmbSetA (Engine, SmbGetY (Engine));
    SmbAdcA (Engine, M(0x00)); // add end length plus one to the indirect at $00
    SmbWriteByteRaw (Engine, 0x00, SmbGetA (Engine)); // to allow this routine to read another set of updates
    SmbSetA (Engine, 0x00);
    SmbAdcA (Engine, M(0x01));
    SmbWriteByteRaw (Engine, 0x01, SmbGetA (Engine));
    SmbSetA (Engine, 0x3f); // sets vram address to $3f00
    SmbWriteByteRaw (Engine, PPU_ADDRESS, SmbGetA (Engine));
    SmbSetA (Engine, 0x00);
    SmbWriteByteRaw (Engine, PPU_ADDRESS, SmbGetA (Engine));
    SmbWriteByteRaw (Engine, PPU_ADDRESS, SmbGetA (Engine)); // then reinitializes it for some reason
    SmbWriteByteRaw (Engine, PPU_ADDRESS, SmbGetA (Engine));

UpdateScreen: // reset flip-flop
    SmbSetX (Engine, SmbPeek (Engine, PPU_STATUS));
    SmbSetY (Engine, 0x00); // load first byte from indirect as a pointer
    SmbSetA (Engine, M(W(0x00) + SmbGetY (Engine)));
    if (!Engine->z)
        goto WriteBufferToScreen; // if byte is zero we have no further updates to make here

InitScroll: // store contents of A into scroll registers
    SmbWriteByteRaw (Engine, PPU_SCROLL_REG, SmbGetA (Engine));
    SmbWriteByteRaw (Engine, PPU_SCROLL_REG, SmbGetA (Engine)); // and end whatever subroutine led us here
    goto Return;

//------------------------------------------------------------------------

WritePPUReg1:
    SmbWriteByteRaw (Engine, PPU_CTRL_REG1, SmbGetA (Engine)); // write contents of A to PPU register 1
    SmbWriteByteRaw (Engine, Mirror_PPU_CTRL_REG1, SmbGetA (Engine)); // and its mirror
    goto Return;

//------------------------------------------------------------------------

PrintStatusBarNumbers:
    SmbWriteByteRaw (Engine, 0x00, SmbGetA (Engine)); // store player-specific offset
    JSR (Engine, OutputNumbers, 49); // use first nybble to print the coin display
    SmbSetA (Engine, SmbPeek (Engine, 0x00)); // move high nybble to low
    SmbShrA (Engine, 1); // and print to score display
    SmbShrA (Engine, 1);
    SmbShrA (Engine, 1);
    SmbShrA (Engine, 1);

OutputNumbers:
    Engine->c = 0; // add 1 to low nybble
    SmbAdcA (Engine, 0x01);
    SmbAndA (Engine, 0xf); // mask out high nybble
    SmbCompare (Engine, SmbGetA (Engine), 0x06);
    if (Engine->c)
        goto ExitOutputN;
    SmbPha (Engine); // save incremented value to stack for now and
    SmbShlA (Engine, 1); // shift to left and use as offset
    SmbSetY (Engine, SmbGetA (Engine));
    SmbSetX (Engine, SmbPeek (Engine, VRAM_Buffer1_Offset)); // get current buffer pointer
    SmbSetA (Engine, 0x20); // put at top of screen by default
    SmbCompare (Engine, SmbGetY (Engine), 0x00); // are we writing top score on title screen?
    if (!Engine->z)
        goto SetupNums;
    SmbSetA (Engine, 0x22); // if so, put further down on the screen

SetupNums:
    SmbWriteByteRaw (Engine, VRAM_Buffer1 + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, StatusBarData + SmbGetY (Engine))); // write low vram address and length of thing
    SmbWriteByteRaw (Engine, VRAM_Buffer1 + 1 + SmbGetX (Engine), SmbGetA (Engine)); // we're printing to the buffer
    SmbSetA (Engine, SmbPeek (Engine, StatusBarData + 1 + SmbGetY (Engine)));
    SmbWriteByteRaw (Engine, VRAM_Buffer1 + 2 + SmbGetX (Engine), SmbGetA (Engine));
    SmbWriteByteRaw (Engine, 0x03, SmbGetA (Engine)); // save length byte in counter
    SmbWriteByteRaw (Engine, 0x02, SmbGetX (Engine)); // and buffer pointer elsewhere for now
    SmbPla (Engine); // pull original incremented value from stack
    SmbSetX (Engine, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, StatusBarOffset + SmbGetX (Engine))); // load offset to value we want to write
    Engine->c = 1;
    SmbSbcA (Engine, M(StatusBarData + 1 + SmbGetY (Engine))); // subtract from length byte we read before
    SmbSetY (Engine, SmbGetA (Engine)); // use value as offset to display digits
    SmbSetX (Engine, SmbPeek (Engine, 0x02));

DigitPLoop: // write digits to the buffer
    SmbSetA (Engine, SmbPeek (Engine, DisplayDigits + SmbGetY (Engine)));
    SmbWriteByteRaw (Engine, VRAM_Buffer1 + 3 + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetX (Engine, SmbGetX (Engine) + 1);
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbDecMem (Engine, 0x03); // do this until all the digits are written
    if (!Engine->z)
        goto DigitPLoop;
    SmbSetA (Engine, 0x00); // put null terminator at end
    SmbWriteByteRaw (Engine, VRAM_Buffer1 + 3 + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetX (Engine, SmbGetX (Engine) + 1); // increment buffer pointer by 3
    SmbSetX (Engine, SmbGetX (Engine) + 1);
    SmbSetX (Engine, SmbGetX (Engine) + 1);
    SmbWriteByteRaw (Engine, VRAM_Buffer1_Offset, SmbGetX (Engine)); // store it in case we want to use it again

ExitOutputN:
    goto Return;

//------------------------------------------------------------------------

DigitsMathRoutine:
    SmbSetA (Engine, SmbPeek (Engine, OperMode)); // check mode of operation
    SmbCompare (Engine, SmbGetA (Engine), TitleScreenModeValue);
    if (Engine->z)
        goto EraseDMods; // if in title screen mode, branch to lock score
    SmbSetX (Engine, 0x05);

AddModLoop: // load digit amount to increment
    SmbSetA (Engine, SmbPeek (Engine, DigitModifier + SmbGetX (Engine)));
    Engine->c = 0;
    SmbAdcA (Engine, M(DisplayDigits + SmbGetY (Engine))); // add to current digit
    if (Engine->n)
        goto BorrowOne; // if result is a negative number, branch to subtract
    SmbCompare (Engine, SmbGetA (Engine), 10);
    if (Engine->c)
        goto CarryOne; // if digit greater than $09, branch to add

StoreNewD: // store as new score or game timer digit
    SmbWriteByteRaw (Engine, DisplayDigits + SmbGetY (Engine), SmbGetA (Engine));
    SmbSetY (Engine, SmbGetY (Engine) - 1); // move onto next digits in score or game timer
    SmbSetX (Engine, SmbGetX (Engine) - 1); // and digit amounts to increment
    if (!Engine->n)
        goto AddModLoop; // loop back if we're not done yet

EraseDMods: // store zero here
    SmbSetA (Engine, 0x00);
    SmbSetX (Engine, 0x06); // start with the last digit

EraseMLoop: // initialize the digit amounts to increment
    SmbWriteByteRaw (Engine, DigitModifier - 1 + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetX (Engine, SmbGetX (Engine) - 1);
    if (!Engine->n)
        goto EraseMLoop; // do this until they're all reset, then leave
    goto Return;

//------------------------------------------------------------------------

BorrowOne: // decrement the previous digit, then put $09 in
    SmbDecMem (Engine, DigitModifier - 1 + SmbGetX (Engine));
    SmbSetA (Engine, 0x09); // the game timer digit we're currently on to "borrow
    if (!Engine->z)
        goto StoreNewD; // the one", then do an unconditional branch back

CarryOne: // subtract ten from our digit to make it a
    Engine->c = 1;
    SmbSbcA (Engine, 10); // proper BCD number, then increment the digit
    SmbIncMem (Engine, DigitModifier - 1 + SmbGetX (Engine)); // preceding current digit to "carry the one" properly
    goto StoreNewD; // go back to just after we branched here

UpdateTopScore:
    SmbSetX (Engine, 0x05); // start with mario's score
    JSR (Engine, TopScoreCheck, 50);
    SmbSetX (Engine, 0x0b); // now do luigi's score

TopScoreCheck:
    SmbSetY (Engine, 0x05); // start with the lowest digit
    Engine->c = 1;

GetScoreDiff: // subtract each player digit from each high score digit
    SmbSetA (Engine, SmbPeek (Engine, PlayerScoreDisplay + SmbGetX (Engine)));
    SmbSbcA (Engine, M(TopScoreDisplay + SmbGetY (Engine))); // from lowest to highest, if any top score digit exceeds
    SmbSetX (Engine, SmbGetX (Engine) - 1); // any player digit, borrow will be set until a subsequent
    SmbSetY (Engine, SmbGetY (Engine) - 1); // subtraction clears it (player digit is higher than top)
    if (!Engine->n)
        goto GetScoreDiff;
    if (!Engine->c)
        goto NoTopSc; // check to see if borrow is still set, if so, no new high score
    SmbSetX (Engine, SmbGetX (Engine) + 1); // increment X and Y once to the start of the score
    SmbSetY (Engine, SmbGetY (Engine) + 1);

CopyScore: // store player's score digits into high score memory area
    SmbSetA (Engine, SmbPeek (Engine, PlayerScoreDisplay + SmbGetX (Engine)));
    SmbWriteByteRaw (Engine, TopScoreDisplay + SmbGetY (Engine), SmbGetA (Engine));
    SmbSetX (Engine, SmbGetX (Engine) + 1);
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbCompare (Engine, SmbGetY (Engine), 0x06); // do this until we have stored them all
    if (!Engine->c)
        goto CopyScore;

NoTopSc:
    goto Return;

//------------------------------------------------------------------------

InitializeGame:
    SmbSetY (Engine, 0x6f); // clear all memory as in initialization procedure,
    JSR (Engine, InitializeMemory, 51); // but this time, clear only as far as $076f
    SmbSetY (Engine, 0x1f);

ClrSndLoop: // clear out memory used
    SmbWriteByteRaw (Engine, SoundMemory + SmbGetY (Engine), SmbGetA (Engine));
    SmbSetY (Engine, SmbGetY (Engine) - 1); // by the sound engines
    if (!Engine->n)
        goto ClrSndLoop;
    SmbSetA (Engine, 0x18); // set demo timer
    SmbWriteByteRaw (Engine, DemoTimer, SmbGetA (Engine));
    JSR (Engine, LoadAreaPointer, 52);

InitializeArea:
    SmbSetY (Engine, 0x4b); // clear all memory again, only as far as $074b
    JSR (Engine, InitializeMemory, 53); // this is only necessary if branching from
    SmbSetX (Engine, 0x21);
    SmbSetA (Engine, 0x00);

ClrTimersLoop: // clear out memory between
    SmbWriteByteRaw (Engine, Timers + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetX (Engine, SmbGetX (Engine) - 1); // $0780 and $07a1
    if (!Engine->n)
        goto ClrTimersLoop;
    SmbSetA (Engine, SmbPeek (Engine, HalfwayPage));
    SmbSetY (Engine, SmbPeek (Engine, AltEntranceControl)); // if AltEntranceControl not set, use halfway page, if any found
    if (Engine->z)
        goto StartPage;
    SmbSetA (Engine, SmbPeek (Engine, EntrancePage)); // otherwise use saved entry page number here

StartPage: // set as value here
    SmbWriteByteRaw (Engine, ScreenLeft_PageLoc, SmbGetA (Engine));
    SmbWriteByteRaw (Engine, CurrentPageLoc, SmbGetA (Engine)); // also set as current page
    SmbWriteByteRaw (Engine, BackloadingFlag, SmbGetA (Engine)); // set flag here if halfway page or saved entry page number found
    JSR (Engine, GetScreenPosition, 54); // get pixel coordinates for screen borders
    SmbSetY (Engine, 0x20); // if on odd numbered page, use $2480 as start of rendering
    SmbAndA (Engine, 0x1); // otherwise use $2080, this address used later as name table
    if (Engine->z)
        goto SetInitNTHigh; // address for rendering of game area
    SmbSetY (Engine, 0x24);

SetInitNTHigh: // store name table address
    SmbWriteByteRaw (Engine, CurrentNTAddr_High, SmbGetY (Engine));
    SmbSetY (Engine, 0x80);
    SmbWriteByteRaw (Engine, CurrentNTAddr_Low, SmbGetY (Engine));
    SmbShlA (Engine, 1); // store LSB of page number in high nybble
    SmbShlA (Engine, 1); // of block buffer column position
    SmbShlA (Engine, 1);
    SmbShlA (Engine, 1);
    SmbWriteByteRaw (Engine, BlockBufferColumnPos, SmbGetA (Engine));
    SmbDecMem (Engine, AreaObjectLength); // set area object lengths for all empty
    SmbDecMem (Engine, AreaObjectLength + 1);
    SmbDecMem (Engine, AreaObjectLength + 2);
    SmbSetA (Engine, 0x0b); // set value for renderer to update 12 column sets
    SmbWriteByteRaw (Engine, ColumnSets, SmbGetA (Engine)); // 12 column sets = 24 metatile columns = 1 1/2 screens
    JSR (Engine, GetAreaDataAddrs, 55); // get enemy and level addresses and load header
    SmbSetA (Engine, SmbPeek (Engine, PrimaryHardMode)); // check to see if primary hard mode has been activated
    if (!Engine->z)
        goto SetSecHard; // if so, activate the secondary no matter where we're at
    SmbSetA (Engine, SmbPeek (Engine, WorldNumber)); // otherwise check world number
    SmbCompare (Engine, SmbGetA (Engine), World5); // if less than 5, do not activate secondary
    if (!Engine->c)
        goto CheckHalfway;
    if (!Engine->z)
        goto SetSecHard; // if not equal to, then world > 5, thus activate
    SmbSetA (Engine, SmbPeek (Engine, LevelNumber)); // otherwise, world 5, so check level number
    SmbCompare (Engine, SmbGetA (Engine), Level3); // if 1 or 2, do not set secondary hard mode flag
    if (!Engine->c)
        goto CheckHalfway;

SetSecHard: // set secondary hard mode flag for areas 5-3 and beyond
    SmbIncMem (Engine, SecondaryHardMode);

CheckHalfway:
    SmbSetA (Engine, SmbPeek (Engine, HalfwayPage));
    if (Engine->z)
        goto DoneInitArea;
    SmbSetA (Engine, 0x02); // if halfway page set, overwrite start position from header
    SmbWriteByteRaw (Engine, PlayerEntranceCtrl, SmbGetA (Engine));

DoneInitArea: // silence music
    SmbSetA (Engine, Silence);
    SmbWriteByteRaw (Engine, AreaMusicQueue, SmbGetA (Engine));
    SmbSetA (Engine, 0x01); // disable screen output
    SmbWriteByteRaw (Engine, DisableScreenFlag, SmbGetA (Engine));
    SmbIncMem (Engine, OperMode_Task); // increment one of the modes
    goto Return;

//------------------------------------------------------------------------

PrimaryGameSetup:
    SmbSetA (Engine, 0x01);
    SmbWriteByteRaw (Engine, FetchNewGameTimerFlag, SmbGetA (Engine)); // set flag to load game timer from header
    SmbWriteByteRaw (Engine, PlayerSize, SmbGetA (Engine)); // set player's size to small
    SmbSetA (Engine, 0x02);
    SmbWriteByteRaw (Engine, NumberofLives, SmbGetA (Engine)); // give each player three lives
    SmbWriteByteRaw (Engine, OffScr_NumberofLives, SmbGetA (Engine));
    SmbWriteByteRaw (Engine, PlayerStatus, SmbGetA (Engine)); // start as Fire Mario

SecondaryGameSetup:
    SmbSetA (Engine, 0x00);
    SmbWriteByteRaw (Engine, DisableScreenFlag, SmbGetA (Engine)); // enable screen output
    SmbSetY (Engine, SmbGetA (Engine));

ClearVRLoop: // clear buffer at $0300-$03ff
    SmbWriteByteRaw (Engine, VRAM_Buffer1 - 1 + SmbGetY (Engine), SmbGetA (Engine));
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    if (!Engine->z)
        goto ClearVRLoop;
    SmbWriteByteRaw (Engine, GameTimerExpiredFlag, SmbGetA (Engine)); // clear game timer exp flag
    SmbWriteByteRaw (Engine, DisableIntermediate, SmbGetA (Engine)); // clear skip lives display flag
    SmbWriteByteRaw (Engine, BackloadingFlag, SmbGetA (Engine)); // clear value here
    SmbSetA (Engine, 0xff);
    SmbWriteByteRaw (Engine, BalPlatformAlignment, SmbGetA (Engine)); // initialize balance platform assignment flag
    SmbSetA (Engine, SmbPeek (Engine, ScreenLeft_PageLoc)); // get left side page location
    SmbShrMem (Engine, Mirror_PPU_CTRL_REG1, 1); // shift LSB of ppu register #1 mirror out
    SmbAndA (Engine, 0x01); // mask out all but LSB of page location
    SmbRorA (Engine); // rotate LSB of page location into carry then onto mirror
    SmbRolMem (Engine, Mirror_PPU_CTRL_REG1); // this is to set the proper PPU name table
    JSR (Engine, GetAreaMusic, 56); // load proper music into queue
    SmbSetA (Engine, 0x38); // load sprite shuffle amounts to be used later
    SmbWriteByteRaw (Engine, SprShuffleAmt + 2, SmbGetA (Engine));
    SmbSetA (Engine, 0x48);
    SmbWriteByteRaw (Engine, SprShuffleAmt + 1, SmbGetA (Engine));
    SmbSetA (Engine, 0x58);
    SmbWriteByteRaw (Engine, SprShuffleAmt, SmbGetA (Engine));
    SmbSetX (Engine, 0x0e); // load default OAM offsets into $06e4-$06f2

ShufAmtLoop:
    SmbSetA (Engine, SmbPeek (Engine, DefaultSprOffsets + SmbGetX (Engine)));
    SmbWriteByteRaw (Engine, SprDataOffset + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetX (Engine, SmbGetX (Engine) - 1); // do this until they're all set
    if (!Engine->n)
        goto ShufAmtLoop;
    SmbSetY (Engine, 0x03); // set up sprite #0

ISpr0Loop:
    SmbSetA (Engine, SmbPeek (Engine, Sprite0Data + SmbGetY (Engine)));
    SmbWriteByteRaw (Engine, Sprite_Data + SmbGetY (Engine), SmbGetA (Engine));
    SmbSetY (Engine, SmbGetY (Engine) - 1);
    if (!Engine->n)
        goto ISpr0Loop;
    JSR (Engine, DoNothing2, 57); // these jsrs doesn't do anything useful
    JSR (Engine, DoNothing1, 58);
    SmbIncMem (Engine, Sprite0HitDetectFlag); // set sprite #0 check flag
    SmbIncMem (Engine, OperMode_Task); // increment to next task
    goto Return;

//------------------------------------------------------------------------

InitializeMemory:
    SmbSetX (Engine, 0x07); // set initial high byte to $0700-$07ff
    SmbSetA (Engine, 0x00); // set initial low byte to start of page (at $00 of page)
    SmbWriteByteRaw (Engine, 0x06, SmbGetA (Engine));

InitPageLoop:
    SmbWriteByteRaw (Engine, 0x07, SmbGetX (Engine));

InitByteLoop: // check to see if we're on the stack ($0100-$01ff)
    SmbCompare (Engine, SmbGetX (Engine), 0x01);
    if (!Engine->z)
        goto InitByte; // if not, go ahead anyway
    SmbCompare (Engine, SmbGetY (Engine), 0x60); // otherwise, check to see if we're at $0160-$01ff
    if (Engine->c)
        goto SkipByte; // if so, skip write

InitByte: // otherwise, initialize byte with current low byte in Y
    SmbWriteByteRaw (Engine, W(0x06) + SmbGetY (Engine), SmbGetA (Engine));

SkipByte:
    SmbSetY (Engine, SmbGetY (Engine) - 1);
    SmbCompare (Engine, SmbGetY (Engine), 0xff); // do this until all bytes in page have been erased
    if (!Engine->z)
        goto InitByteLoop;
    SmbSetX (Engine, SmbGetX (Engine) - 1); // go onto the next page
    if (!Engine->n)
        goto InitPageLoop; // do this until all pages of memory have been erased
    goto Return;

//------------------------------------------------------------------------

GetAreaMusic:
    SmbSetA (Engine, SmbPeek (Engine, OperMode)); // if in title screen mode, leave
    if (Engine->z)
        goto ExitGetM;
    SmbSetA (Engine, SmbPeek (Engine, AltEntranceControl)); // check for specific alternate mode of entry
    SmbCompare (Engine, SmbGetA (Engine), 0x02); // if found, branch without checking starting position
    if (Engine->z)
        goto ChkAreaType; // from area object data header
    SmbSetY (Engine, 0x05); // select music for pipe intro scene by default
    SmbSetA (Engine, SmbPeek (Engine, PlayerEntranceCtrl)); // check value from level header for certain values
    SmbCompare (Engine, SmbGetA (Engine), 0x06);
    if (Engine->z)
        goto StoreMusic; // load music for pipe intro scene if header
    SmbCompare (Engine, SmbGetA (Engine), 0x07); // start position either value $06 or $07
    if (Engine->z)
        goto StoreMusic;

ChkAreaType: // load area type as offset for music bit
    SmbSetY (Engine, SmbPeek (Engine, AreaType));
    SmbSetA (Engine, SmbPeek (Engine, CloudTypeOverride));
    if (Engine->z)
        goto StoreMusic; // check for cloud type override
    SmbSetY (Engine, 0x04); // select music for cloud type level if found

StoreMusic: // otherwise select appropriate music for level type
    SmbSetA (Engine, SmbPeek (Engine, MusicSelectData + SmbGetY (Engine)));
    SmbWriteByteRaw (Engine, AreaMusicQueue, SmbGetA (Engine)); // store in queue and leave

ExitGetM:
    goto Return;

//------------------------------------------------------------------------

Entrance_GameTimerSetup:
    SmbSetA (Engine, SmbPeek (Engine, ScreenLeft_PageLoc)); // set current page for area objects
    SmbWriteByteRaw (Engine, Player_PageLoc, SmbGetA (Engine)); // as page location for player
    SmbSetA (Engine, 0x28); // store value here
    SmbWriteByteRaw (Engine, VerticalForceDown, SmbGetA (Engine)); // for fractional movement downwards if necessary
    SmbSetA (Engine, 0x01); // set high byte of player position and
    SmbWriteByteRaw (Engine, PlayerFacingDir, SmbGetA (Engine)); // set facing direction so that player faces right
    SmbWriteByteRaw (Engine, Player_Y_HighPos, SmbGetA (Engine));
    SmbSetA (Engine, 0x00); // set player state to on the ground by default
    SmbWriteByteRaw (Engine, Player_State, SmbGetA (Engine));
    SmbDecMem (Engine, Player_CollisionBits); // initialize player's collision bits
    SmbSetY (Engine, 0x00); // initialize halfway page
    SmbWriteByteRaw (Engine, HalfwayPage, SmbGetY (Engine));
    SmbSetA (Engine, SmbPeek (Engine, AreaType)); // check area type
    if (!Engine->z)
        goto ChkStPos; // if water type, set swimming flag, otherwise do not set
    SmbSetY (Engine, SmbGetY (Engine) + 1);

ChkStPos:
    SmbWriteByteRaw (Engine, SwimmingFlag, SmbGetY (Engine));
    SmbSetX (Engine, SmbPeek (Engine, PlayerEntranceCtrl)); // get starting position loaded from header
    SmbSetY (Engine, SmbPeek (Engine, AltEntranceControl)); // check alternate mode of entry flag for 0 or 1
    if (Engine->z)
        goto SetStPos;
    SmbCompare (Engine, SmbGetY (Engine), 0x01);
    if (Engine->z)
        goto SetStPos;
    SmbSetX (Engine, SmbPeek (Engine, AltYPosOffset - 2 + SmbGetY (Engine))); // if not 0 or 1, override $0710 with new offset in X

SetStPos: // load appropriate horizontal position
    SmbSetA (Engine, SmbPeek (Engine, PlayerStarting_X_Pos + SmbGetY (Engine)));
    SmbWriteByteRaw (Engine, Player_X_Position, SmbGetA (Engine)); // and vertical positions for the player, using
    SmbSetA (Engine, SmbPeek (Engine, PlayerStarting_Y_Pos + SmbGetX (Engine))); // AltEntranceControl as offset for horizontal and either $0710
    SmbWriteByteRaw (Engine, Player_Y_Position, SmbGetA (Engine)); // or value that overwrote $0710 as offset for vertical
    SmbSetA (Engine, SmbPeek (Engine, PlayerBGPriorityData + SmbGetX (Engine)));
    SmbWriteByteRaw (Engine, Player_SprAttrib, SmbGetA (Engine)); // set player sprite attributes using offset in X
    JSR (Engine, GetPlayerColors, 59); // get appropriate player palette
    SmbSetY (Engine, SmbPeek (Engine, GameTimerSetting)); // get timer control value from header
    if (Engine->z)
        goto ChkOverR; // if set to zero, branch (do not use dummy byte for this)
    SmbSetA (Engine, SmbPeek (Engine, FetchNewGameTimerFlag)); // do we need to set the game timer? if not, use 
    if (Engine->z)
        goto ChkOverR; // old game timer setting
    SmbSetA (Engine, SmbPeek (Engine, GameTimerData + SmbGetY (Engine))); // if game timer is set and game timer flag is also set,
    SmbWriteByteRaw (Engine, GameTimerDisplay, SmbGetA (Engine)); // use value of game timer control for first digit of game timer
    SmbSetA (Engine, 0x01);
    SmbWriteByteRaw (Engine, GameTimerDisplay + 2, SmbGetA (Engine)); // set last digit of game timer to 1
    SmbShrA (Engine, 1);
    SmbWriteByteRaw (Engine, GameTimerDisplay + 1, SmbGetA (Engine)); // set second digit of game timer
    SmbWriteByteRaw (Engine, FetchNewGameTimerFlag, SmbGetA (Engine)); // clear flag for game timer reset
    SmbWriteByteRaw (Engine, StarInvincibleTimer, SmbGetA (Engine)); // clear star mario timer

ChkOverR: // if controller bits not set, branch to skip this part
    SmbSetY (Engine, SmbPeek (Engine, JoypadOverride));
    if (Engine->z)
        goto ChkSwimE;
    SmbSetA (Engine, 0x03); // set player state to climbing
    SmbWriteByteRaw (Engine, Player_State, SmbGetA (Engine));
    SmbSetX (Engine, 0x00); // set offset for first slot, for block object
    JSR (Engine, InitBlock_XY_Pos, 60);
    SmbSetA (Engine, 0xf0); // set vertical coordinate for block object
    SmbWriteByteRaw (Engine, Block_Y_Position, SmbGetA (Engine));
    SmbSetX (Engine, 0x05); // set offset in X for last enemy object buffer slot
    SmbSetY (Engine, 0x00); // set offset in Y for object coordinates used earlier
    JSR (Engine, Setup_Vine, 61); // do a sub to grow vine

ChkSwimE: // if level not water-type,
    SmbSetY (Engine, SmbPeek (Engine, AreaType));
    if (!Engine->z)
        goto SetPESub; // skip this subroutine
    JSR (Engine, SetupBubble, 62); // otherwise, execute sub to set up air bubbles

SetPESub: // set to run player entrance subroutine
    SmbSetA (Engine, 0x07);
    SmbWriteByteRaw (Engine, GameEngineSubroutine, SmbGetA (Engine)); // on the next frame of game engine
    goto Return;

//------------------------------------------------------------------------

PlayerLoseLife:
    SmbIncMem (Engine, DisableScreenFlag); // disable screen and sprite 0 check
    SmbSetA (Engine, 0x00);
    SmbWriteByteRaw (Engine, Sprite0HitDetectFlag, SmbGetA (Engine));
    SmbSetA (Engine, Silence); // silence music
    SmbWriteByteRaw (Engine, EventMusicQueue, SmbGetA (Engine));
    SmbDecMem (Engine, NumberofLives); // take one life from player
    if (!Engine->n)
        goto StillInGame; // if player still has lives, branch
    SmbSetA (Engine, 0x00);
    SmbWriteByteRaw (Engine, OperMode_Task, SmbGetA (Engine)); // initialize mode task, SmbSetA (Engine, GameOverModeValue); // switch to game over mode
    SmbWriteByteRaw (Engine, OperMode, SmbGetA (Engine)); // and leave
    goto Return;

//------------------------------------------------------------------------

StillInGame: // multiply world number by 2 and use
    SmbSetA (Engine, SmbPeek (Engine, WorldNumber));
    SmbShlA (Engine, 1); // as offset
    SmbSetX (Engine, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, LevelNumber)); // if in area -3 or -4, increment
    SmbAndA (Engine, 0x02); // offset by one byte, otherwise
    if (Engine->z)
        goto GetHalfway; // leave offset alone
    SmbSetX (Engine, SmbGetX (Engine) + 1);

GetHalfway: // get halfway page number with offset
    SmbSetY (Engine, SmbPeek (Engine, HalfwayPageNybbles + SmbGetX (Engine)));
    SmbSetA (Engine, SmbPeek (Engine, LevelNumber)); // check area number's LSB
    SmbShrA (Engine, 1);
    SmbSetA (Engine, SmbGetY (Engine)); // if in area -2 or -4, use lower nybble
    if (Engine->c)
        goto MaskHPNyb;
    SmbShrA (Engine, 1); // move higher nybble to lower if area
    SmbShrA (Engine, 1); // number is -1 or -3
    SmbShrA (Engine, 1);
    SmbShrA (Engine, 1);

MaskHPNyb: // mask out all but lower nybble
    SmbAndA (Engine, 0xf);
    SmbCompare (Engine, SmbGetA (Engine), M(ScreenLeft_PageLoc));
    if (Engine->z)
        goto SetHalfway; // left side of screen must be at the halfway page,
    if (!Engine->c)
        goto SetHalfway; // otherwise player must start at the
    SmbSetA (Engine, 0x00); // beginning of the level

SetHalfway: // store as halfway page for player
    SmbWriteByteRaw (Engine, HalfwayPage, SmbGetA (Engine));
    JSR (Engine, TransposePlayers, 63); // switch players around if 2-player game
    goto ContinueGame; // continue the game

GameOverMode:
    SmbSetA (Engine, SmbPeek (Engine, OperMode_Task));
    switch (SmbGetA (Engine))
    {
    case 0:
        goto SetupGameOver;
    case 1:
        goto ScreenRoutines;
    case 2:
        goto RunGameOver;
    }

SetupGameOver:
    SmbSetA (Engine, 0x00); // reset screen routine task control for title screen, game,
    SmbWriteByteRaw (Engine, ScreenRoutineTask, SmbGetA (Engine)); // and game over modes
    SmbWriteByteRaw (Engine, Sprite0HitDetectFlag, SmbGetA (Engine)); // disable sprite 0 check
    SmbSetA (Engine, GameOverMusic);
    SmbWriteByteRaw (Engine, EventMusicQueue, SmbGetA (Engine)); // put game over music in secondary queue
    SmbIncMem (Engine, DisableScreenFlag); // disable screen output
    SmbIncMem (Engine, OperMode_Task); // set secondary mode to 1
    goto Return;

//------------------------------------------------------------------------

RunGameOver:
    SmbSetA (Engine, 0x00); // reenable screen
    SmbWriteByteRaw (Engine, DisableScreenFlag, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, SavedJoypad1Bits)); // check controller for start pressed
    SmbAndA (Engine, Start_Button);
    if (!Engine->z)
        goto TerminateGame;
    SmbSetA (Engine, SmbPeek (Engine, ScreenTimer)); // if not pressed, wait for
    if (!Engine->z)
        goto GameIsOn; // screen timer to expire

TerminateGame:
    SmbSetA (Engine, Silence); // silence music
    SmbWriteByteRaw (Engine, EventMusicQueue, SmbGetA (Engine));
    JSR (Engine, TransposePlayers, 64); // check if other player can keep
    if (!Engine->c)
        goto ContinueGame; // going, and do so if possible
    SmbSetA (Engine, SmbPeek (Engine, WorldNumber)); // otherwise put world number of current
    SmbWriteByteRaw (Engine, ContinueWorld, SmbGetA (Engine)); // player into secret continue function variable
    SmbSetA (Engine, 0x00);
    SmbShlA (Engine, 1); // residual ASL instruction
    SmbWriteByteRaw (Engine, OperMode_Task, SmbGetA (Engine)); // reset all modes to title screen and
    SmbWriteByteRaw (Engine, ScreenTimer, SmbGetA (Engine)); // leave
    SmbWriteByteRaw (Engine, OperMode, SmbGetA (Engine));
    goto Return;

//------------------------------------------------------------------------

ContinueGame:
    JSR (Engine, LoadAreaPointer, 65); // update level pointer with
    SmbSetA (Engine, 0x01); // actual world and area numbers, then
    SmbWriteByteRaw (Engine, PlayerSize, SmbGetA (Engine)); // reset player's size, status, and
    SmbIncMem (Engine, FetchNewGameTimerFlag); // set game timer flag to reload
    SmbSetA (Engine, 0x00); // game timer from header
    SmbWriteByteRaw (Engine, TimerControl, SmbGetA (Engine)); // also set flag for timers to count again
    SmbWriteByteRaw (Engine, PlayerStatus, SmbGetA (Engine));
    SmbWriteByteRaw (Engine, GameEngineSubroutine, SmbGetA (Engine)); // reset task for game core
    SmbWriteByteRaw (Engine, OperMode_Task, SmbGetA (Engine)); // set modes and leave
    SmbSetA (Engine, 0x01); // if in game over mode, switch back to
    SmbWriteByteRaw (Engine, OperMode, SmbGetA (Engine)); // game mode, because game is still on

GameIsOn:
    goto Return;

//------------------------------------------------------------------------

TransposePlayers:
    Engine->c = 1; // set carry flag by default to end game
    SmbSetA (Engine, SmbPeek (Engine, NumberOfPlayers)); // if only a 1 player game, leave
    if (Engine->z)
        goto ExTrans;
    SmbSetA (Engine, SmbPeek (Engine, OffScr_NumberofLives)); // does offscreen player have any lives left?
    if (Engine->n)
        goto ExTrans; // branch if not
    SmbSetA (Engine, SmbPeek (Engine, CurrentPlayer)); // invert bit to update
    SmbEorA (Engine, 0x1); // which player is on the screen
    SmbWriteByteRaw (Engine, CurrentPlayer, SmbGetA (Engine));
    SmbSetX (Engine, 0x06);

TransLoop: // transpose the information
    SmbSetA (Engine, SmbPeek (Engine, OnscreenPlayerInfo + SmbGetX (Engine)));
    SmbPha (Engine); // of the onscreen player
    SmbSetA (Engine, SmbPeek (Engine, OffscreenPlayerInfo + SmbGetX (Engine))); // with that of the offscreen player
    SmbWriteByteRaw (Engine, OnscreenPlayerInfo + SmbGetX (Engine), SmbGetA (Engine));
    SmbPla (Engine);
    SmbWriteByteRaw (Engine, OffscreenPlayerInfo + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetX (Engine, SmbGetX (Engine) - 1);
    if (!Engine->n)
        goto TransLoop;
    Engine->c = 0; // clear carry flag to get game going

ExTrans:
    goto Return;

//------------------------------------------------------------------------

DoNothing1:
    SmbSetA (Engine, 0xff); // this is residual code, this value is
    SmbWriteByteRaw (Engine, 0x06c9, SmbGetA (Engine)); // not used anywhere in the program

DoNothing2:
    goto Return;

//------------------------------------------------------------------------

AreaParserTaskHandler:
    SmbSetY (Engine, SmbPeek (Engine, AreaParserTaskNum)); // check number of tasks here
    if (!Engine->z)
        goto DoAPTasks; // if already set, go ahead
    SmbSetY (Engine, 0x08);
    SmbWriteByteRaw (Engine, AreaParserTaskNum, SmbGetY (Engine)); // otherwise, set eight by default

DoAPTasks:
    SmbSetY (Engine, SmbGetY (Engine) - 1);
    SmbSetA (Engine, SmbGetY (Engine));
    JSR (Engine, AreaParserTasks, 66);
    SmbDecMem (Engine, AreaParserTaskNum); // if all tasks not complete do not
    if (!Engine->z)
        goto SkipATRender; // render attribute table yet
    JSR (Engine, RenderAttributeTables, 67);

SkipATRender:
    goto Return;

//------------------------------------------------------------------------

AreaParserTasks:
    switch (SmbGetA (Engine))
    {
    case 0:
        goto IncrementColumnPos;
    case 1:
        goto RenderAreaGraphics;
    case 2:
        goto RenderAreaGraphics;
    case 3:
        goto AreaParserCore;
    case 4:
        goto IncrementColumnPos;
    case 5:
        goto RenderAreaGraphics;
    case 6:
        goto RenderAreaGraphics;
    case 7:
        goto AreaParserCore;
    }

IncrementColumnPos:
    SmbIncMem (Engine, CurrentColumnPos); // increment column where we're at
    SmbSetA (Engine, SmbPeek (Engine, CurrentColumnPos));
    SmbAndA (Engine, 0xf); // mask out higher nybble
    if (!Engine->z)
        goto NoColWrap;
    SmbWriteByteRaw (Engine, CurrentColumnPos, SmbGetA (Engine)); // if no bits left set, wrap back to zero (0-f)
    SmbIncMem (Engine, CurrentPageLoc); // and increment page number where we're at

NoColWrap: // increment column offset where we're at
    SmbIncMem (Engine, BlockBufferColumnPos);
    SmbSetA (Engine, SmbPeek (Engine, BlockBufferColumnPos));
    SmbAndA (Engine, 0x1f); // mask out all but 5 LSB (0-1f)
    SmbWriteByteRaw (Engine, BlockBufferColumnPos, SmbGetA (Engine)); // and save
    goto Return;

//------------------------------------------------------------------------

AreaParserCore:
    SmbSetA (Engine, SmbPeek (Engine, BackloadingFlag)); // check to see if we are starting right of start
    if (Engine->z)
        goto RenderSceneryTerrain; // if not, go ahead and render background, foreground and terrain
    JSR (Engine, ProcessAreaData, 68); // otherwise skip ahead and load level data

RenderSceneryTerrain:
    SmbSetX (Engine, 0x0c);
    SmbSetA (Engine, 0x00);

ClrMTBuf: // clear out metatile buffer
    SmbWriteByteRaw (Engine, MetatileBuffer + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetX (Engine, SmbGetX (Engine) - 1);
    if (!Engine->n)
        goto ClrMTBuf;
    SmbSetY (Engine, SmbPeek (Engine, BackgroundScenery)); // do we need to render the background scenery?
    if (Engine->z)
        goto RendFore; // if not, skip to check the foreground
    SmbSetA (Engine, SmbPeek (Engine, CurrentPageLoc)); // otherwise check for every third page

ThirdP:
    SmbCompare (Engine, SmbGetA (Engine), 0x03);
    if (Engine->n)
        goto RendBack; // if less than three we're there
    Engine->c = 1;
    SmbSbcA (Engine, 0x03); // if 3 or more, subtract 3 and 
    if (!Engine->n)
        goto ThirdP; // do an unconditional branch

RendBack: // move results to higher nybble
    SmbShlA (Engine, 1);
    SmbShlA (Engine, 1);
    SmbShlA (Engine, 1);
    SmbShlA (Engine, 1);
    SmbAdcA (Engine, M(BSceneDataOffsets - 1 + SmbGetY (Engine))); // add to it offset loaded from here
    SmbAdcA (Engine, M(CurrentColumnPos)); // add to the result our current column position
    SmbSetX (Engine, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, BackSceneryData + SmbGetX (Engine))); // load data from sum of offsets
    if (Engine->z)
        goto RendFore; // if zero, no scenery for that part
    SmbPha (Engine);
    SmbAndA (Engine, 0x0f); // save to stack and clear high nybble
    Engine->c = 1;
    SmbSbcA (Engine, 0x01); // subtract one (because low nybble is $01-$0c)
    SmbWriteByteRaw (Engine, 0x00, SmbGetA (Engine)); // save low nybble
    SmbShlA (Engine, 1); // multiply by three (shift to left and add result to old one)
    SmbAdcA (Engine, M(0x00)); // note that since d7 was nulled, the carry flag is always clear
    SmbSetX (Engine, SmbGetA (Engine)); // save as offset for background scenery metatile data
    SmbPla (Engine); // get high nybble from stack, move low
    SmbShrA (Engine, 1);
    SmbShrA (Engine, 1);
    SmbShrA (Engine, 1);
    SmbShrA (Engine, 1);
    SmbSetY (Engine, SmbGetA (Engine)); // use as second offset (used to determine height)
    SmbSetA (Engine, 0x03); // use previously saved memory location for counter
    SmbWriteByteRaw (Engine, 0x00, SmbGetA (Engine));

SceLoop1: // load metatile data from offset of (lsb - 1) * 3
    SmbSetA (Engine, SmbPeek (Engine, BackSceneryMetatiles + SmbGetX (Engine)));
    SmbWriteByteRaw (Engine, MetatileBuffer + SmbGetY (Engine), SmbGetA (Engine)); // store into buffer from offset of (msb / 16)
    SmbSetX (Engine, SmbGetX (Engine) + 1);
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbCompare (Engine, SmbGetY (Engine), 0x0b); // if at this location, leave loop
    if (Engine->z)
        goto RendFore;
    SmbDecMem (Engine, 0x00); // decrement until counter expires, barring exception
    if (!Engine->z)
        goto SceLoop1;

RendFore: // check for foreground data needed or not
    SmbSetX (Engine, SmbPeek (Engine, ForegroundScenery));
    if (Engine->z)
        goto RendTerr; // if not, skip this part
    SmbSetY (Engine, SmbPeek (Engine, FSceneDataOffsets - 1 + SmbGetX (Engine))); // load offset from location offset by header value, then
    SmbSetX (Engine, 0x00); // reinit X

SceLoop2: // load data until counter expires
    SmbSetA (Engine, SmbPeek (Engine, ForeSceneryData + SmbGetY (Engine)));
    if (Engine->z)
        goto NoFore; // do not store if zero found
    SmbWriteByteRaw (Engine, MetatileBuffer + SmbGetX (Engine), SmbGetA (Engine));

NoFore:
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbSetX (Engine, SmbGetX (Engine) + 1);
    SmbCompare (Engine, SmbGetX (Engine), 0x0d); // store up to end of metatile buffer
    if (!Engine->z)
        goto SceLoop2;

RendTerr: // check world type for water level
    SmbSetY (Engine, SmbPeek (Engine, AreaType));
    if (!Engine->z)
        goto TerMTile; // if not water level, skip this part
    SmbSetA (Engine, SmbPeek (Engine, WorldNumber)); // check world number, if not world number eight
    SmbCompare (Engine, SmbGetA (Engine), World8); // then skip this part
    if (!Engine->z)
        goto TerMTile;
    SmbSetA (Engine, 0x62); // if set as water level and world number eight,
    goto StoreMT; // use castle wall metatile as terrain type

TerMTile: // otherwise get appropriate metatile for area type
    SmbSetA (Engine, SmbPeek (Engine, TerrainMetatiles + SmbGetY (Engine)));
    SmbSetY (Engine, SmbPeek (Engine, CloudTypeOverride)); // check for cloud type override
    if (Engine->z)
        goto StoreMT; // if not set, keep value otherwise
    SmbSetA (Engine, 0x88); // use cloud block terrain

StoreMT: // store value here
    SmbWriteByteRaw (Engine, 0x07, SmbGetA (Engine));
    SmbSetX (Engine, 0x00); // initialize X, use as metatile buffer offset
    SmbSetA (Engine, SmbPeek (Engine, TerrainControl)); // use yet another value from the header
    SmbShlA (Engine, 1); // multiply by 2 and use as yet another offset
    SmbSetY (Engine, SmbGetA (Engine));

TerrLoop: // get one of the terrain rendering bit data
    SmbSetA (Engine, SmbPeek (Engine, TerrainRenderBits + SmbGetY (Engine)));
    SmbWriteByteRaw (Engine, 0x00, SmbGetA (Engine));
    SmbSetY (Engine, SmbGetY (Engine) + 1); // increment Y and use as offset next time around
    SmbWriteByteRaw (Engine, 0x01, SmbGetY (Engine));
    SmbSetA (Engine, SmbPeek (Engine, CloudTypeOverride)); // skip if value here is zero
    if (Engine->z)
        goto NoCloud2;
    SmbCompare (Engine, SmbGetX (Engine), 0x00); // otherwise, check if we're doing the ceiling byte
    if (Engine->z)
        goto NoCloud2;
    SmbSetA (Engine, SmbPeek (Engine, 0x00)); // if not, mask out all but d3
    SmbAndA (Engine, 0x8);
    SmbWriteByteRaw (Engine, 0x00, SmbGetA (Engine));

NoCloud2: // start at beginning of bitmasks
    SmbSetY (Engine, 0x00);

TerrBChk: // load bitmask, then perform AND on contents of first byte
    SmbSetA (Engine, SmbPeek (Engine, Bitmasks + SmbGetY (Engine)));
    SmbBit (Engine, M(0x00));
    if (Engine->z)
        goto NextTBit; // if not set, skip this part (do not write terrain to buffer)
    SmbSetA (Engine, SmbPeek (Engine, 0x07));
    SmbWriteByteRaw (Engine, MetatileBuffer + SmbGetX (Engine), SmbGetA (Engine)); // load terrain type metatile number and store into buffer here

NextTBit: // continue until end of buffer
    SmbSetX (Engine, SmbGetX (Engine) + 1);
    SmbCompare (Engine, SmbGetX (Engine), 0x0d);
    if (Engine->z)
        goto RendBBuf; // if we're at the end, break out of this loop
    SmbSetA (Engine, SmbPeek (Engine, AreaType)); // check world type for underground area
    SmbCompare (Engine, SmbGetA (Engine), 0x02);
    if (!Engine->z)
        goto EndUChk; // if not underground, skip this part
    SmbCompare (Engine, SmbGetX (Engine), 0x0b);
    if (!Engine->z)
        goto EndUChk; // if we're at the bottom of the screen, override
    SmbSetA (Engine, 0x54); // old terrain type with ground level terrain type
    SmbWriteByteRaw (Engine, 0x07, SmbGetA (Engine));

EndUChk: // increment bitmasks offset in Y
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbCompare (Engine, SmbGetY (Engine), 0x08);
    if (!Engine->z)
        goto TerrBChk; // if not all bits checked, loop back    
    SmbSetY (Engine, SmbPeek (Engine, 0x01));
    if (!Engine->z)
        goto TerrLoop; // unconditional branch, use Y to load next byte

RendBBuf: // do the area data loading routine now
    JSR (Engine, ProcessAreaData, 69);
    SmbSetA (Engine, SmbPeek (Engine, BlockBufferColumnPos));
    JSR (Engine, GetBlockBufferAddr, 70); // get block buffer address from where we're at
    SmbSetX (Engine, 0x00);
    SmbSetY (Engine, 0x00); // init index regs and start at beginning of smaller buffer

ChkMTLow:
    SmbWriteByteRaw (Engine, 0x00, SmbGetY (Engine));
    SmbSetA (Engine, SmbPeek (Engine, MetatileBuffer + SmbGetX (Engine))); // load stored metatile number
    SmbAndA (Engine, 0xc0); // mask out all but 2 MSB
    SmbShlA (Engine, 1);
    SmbRolA (Engine); // make %xx000000 into %000000xx
    SmbRolA (Engine);
    SmbSetY (Engine, SmbGetA (Engine)); // use as offset in Y
    SmbSetA (Engine, SmbPeek (Engine, MetatileBuffer + SmbGetX (Engine))); // reload original unmasked value here
    SmbCompare (Engine, SmbGetA (Engine), M(BlockBuffLowBounds + SmbGetY (Engine))); // check for certain values depending on bits set
    if (Engine->c)
        goto StrBlock; // if equal or greater, branch
    SmbSetA (Engine, 0x00); // if less, init value before storing

StrBlock: // get offset for block buffer
    SmbSetY (Engine, SmbPeek (Engine, 0x00));
    SmbWriteByteRaw (Engine, W(0x06) + SmbGetY (Engine), SmbGetA (Engine)); // store value into block buffer
    SmbSetA (Engine, SmbGetY (Engine));
    Engine->c = 0; // add 16 (move down one row) to offset
    SmbAdcA (Engine, 0x10);
    SmbSetY (Engine, SmbGetA (Engine));
    SmbSetX (Engine, SmbGetX (Engine) + 1); // increment column value
    SmbCompare (Engine, SmbGetX (Engine), 0x0d);
    if (!Engine->c)
        goto ChkMTLow; // continue until we pass last row, then leave
    goto Return;

//------------------------------------------------------------------------

ProcessAreaData:
    SmbSetX (Engine, 0x02); // start at the end of area object buffer

ProcADLoop:
    SmbWriteByteRaw (Engine, ObjectOffset, SmbGetX (Engine));
    SmbSetA (Engine, 0x00); // reset flag
    SmbWriteByteRaw (Engine, BehindAreaParserFlag, SmbGetA (Engine));
    SmbSetY (Engine, SmbPeek (Engine, AreaDataOffset)); // get offset of area data pointer
    SmbSetA (Engine, M(W(AreaData) + SmbGetY (Engine))); // get first byte of area object
    SmbCompare (Engine, SmbGetA (Engine), 0xfd); // if end-of-area, skip all this crap
    if (Engine->z)
        goto RdyDecode;
    SmbSetA (Engine, SmbPeek (Engine, AreaObjectLength + SmbGetX (Engine))); // check area object buffer flag
    if (!Engine->n)
        goto RdyDecode; // if buffer not negative, branch, otherwise
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbSetA (Engine, M(W(AreaData) + SmbGetY (Engine))); // get second byte of area object
    SmbShlA (Engine, 1); // check for page select bit (d7), branch if not set
    if (!Engine->c)
        goto Chk1Row13;
    SmbSetA (Engine, SmbPeek (Engine, AreaObjectPageSel)); // check page select
    if (!Engine->z)
        goto Chk1Row13;
    SmbIncMem (Engine, AreaObjectPageSel); // if not already set, set it now
    SmbIncMem (Engine, AreaObjectPageLoc); // and increment page location

Chk1Row13:
    SmbSetY (Engine, SmbGetY (Engine) - 1);
    SmbSetA (Engine, M(W(AreaData) + SmbGetY (Engine))); // reread first byte of level object
    SmbAndA (Engine, 0x0f); // mask out high nybble
    SmbCompare (Engine, SmbGetA (Engine), 0x0d); // row 13?
    if (!Engine->z)
        goto Chk1Row14;
    SmbSetY (Engine, SmbGetY (Engine) + 1); // if so, reread second byte of level object
    SmbSetA (Engine, M(W(AreaData) + SmbGetY (Engine)));
    SmbSetY (Engine, SmbGetY (Engine) - 1); // decrement to get ready to read first byte
    SmbAndA (Engine, 0x40); // check for d6 set (if not, object is page control)
    if (!Engine->z)
        goto CheckRear;
    SmbSetA (Engine, SmbPeek (Engine, AreaObjectPageSel)); // if page select is set, do not reread
    if (!Engine->z)
        goto CheckRear;
    SmbSetY (Engine, SmbGetY (Engine) + 1); // if d6 not set, reread second byte
    SmbSetA (Engine, M(W(AreaData) + SmbGetY (Engine)));
    SmbAndA (Engine, 0x1f); // mask out all but 5 LSB and store in page control
    SmbWriteByteRaw (Engine, AreaObjectPageLoc, SmbGetA (Engine));
    SmbIncMem (Engine, AreaObjectPageSel); // increment page select
    goto NextAObj;

Chk1Row14: // row 14?
    SmbCompare (Engine, SmbGetA (Engine), 0x0e);
    if (!Engine->z)
        goto CheckRear;
    SmbSetA (Engine, SmbPeek (Engine, BackloadingFlag)); // check flag for saved page number and branch if set
    if (!Engine->z)
        goto RdyDecode; // to render the object (otherwise bg might not look right)

CheckRear: // check to see if current page of level object is
    SmbSetA (Engine, SmbPeek (Engine, AreaObjectPageLoc));
    SmbCompare (Engine, SmbGetA (Engine), M(CurrentPageLoc)); // behind current page of renderer
    if (!Engine->c)
        goto SetBehind; // if so branch

RdyDecode: // do sub and do not turn on flag
    JSR (Engine, DecodeAreaData, 71);
    goto ChkLength;

SetBehind: // turn on flag if object is behind renderer
    SmbIncMem (Engine, BehindAreaParserFlag);

NextAObj: // increment buffer offset and move on
    JSR (Engine, IncAreaObjOffset, 72);

ChkLength: // get buffer offset
    SmbSetX (Engine, SmbPeek (Engine, ObjectOffset));
    SmbSetA (Engine, SmbPeek (Engine, AreaObjectLength + SmbGetX (Engine))); // check object length for anything stored here
    if (Engine->n)
        goto ProcLoopb; // if not, branch to handle loopback
    SmbDecMem (Engine, AreaObjectLength + SmbGetX (Engine)); // otherwise decrement length or get rid of it

ProcLoopb: // decrement buffer offset
    SmbSetX (Engine, SmbGetX (Engine) - 1);
    if (!Engine->n)
        goto ProcADLoop; // and loopback unless exceeded buffer
    SmbSetA (Engine, SmbPeek (Engine, BehindAreaParserFlag)); // check for flag set if objects were behind renderer
    if (!Engine->z)
        goto ProcessAreaData; // branch if TRUE to load more level data, otherwise
    SmbSetA (Engine, SmbPeek (Engine, BackloadingFlag)); // check for flag set if starting right of page $00
    if (!Engine->z)
        goto ProcessAreaData; // branch if TRUE to load more level data, otherwise leave

EndAParse:
    goto Return;

//------------------------------------------------------------------------

IncAreaObjOffset:
    SmbIncMem (Engine, AreaDataOffset); // increment offset of level pointer
    SmbIncMem (Engine, AreaDataOffset);
    SmbSetA (Engine, 0x00); // reset page select
    SmbWriteByteRaw (Engine, AreaObjectPageSel, SmbGetA (Engine));
    goto Return;

//------------------------------------------------------------------------

DecodeAreaData:
    SmbSetA (Engine, SmbPeek (Engine, AreaObjectLength + SmbGetX (Engine))); // check current buffer flag
    if (Engine->n)
        goto Chk1stB;
    SmbSetY (Engine, SmbPeek (Engine, AreaObjOffsetBuffer + SmbGetX (Engine))); // if not, get offset from buffer

Chk1stB: // load offset of 16 for special row 15
    SmbSetX (Engine, 0x10);
    SmbSetA (Engine, M(W(AreaData) + SmbGetY (Engine))); // get first byte of level object again
    SmbCompare (Engine, SmbGetA (Engine), 0xfd);
    if (Engine->z)
        goto EndAParse; // if end of level, leave this routine
    SmbAndA (Engine, 0x0f); // otherwise, mask out low nybble
    SmbCompare (Engine, SmbGetA (Engine), 0x0f); // row 15?
    if (Engine->z)
        goto ChkRow14; // if so, keep the offset of 16
    SmbSetX (Engine, 0x08); // otherwise load offset of 8 for special row 12
    SmbCompare (Engine, SmbGetA (Engine), 0x0c); // row 12?
    if (Engine->z)
        goto ChkRow14; // if so, keep the offset value of 8
    SmbSetX (Engine, 0x00); // otherwise nullify value by default

ChkRow14: // store whatever value we just loaded here
    SmbWriteByteRaw (Engine, 0x07, SmbGetX (Engine));
    SmbSetX (Engine, SmbPeek (Engine, ObjectOffset)); // get object offset again
    SmbCompare (Engine, SmbGetA (Engine), 0x0e); // row 14?
    if (!Engine->z)
        goto ChkRow13;
    SmbSetA (Engine, 0x00); // if so, load offset with $00
    SmbWriteByteRaw (Engine, 0x07, SmbGetA (Engine));
    SmbSetA (Engine, 0x2e); // and load A with another value
    if (!Engine->z)
        goto NormObj; // unconditional branch

ChkRow13: // row 13?
    SmbCompare (Engine, SmbGetA (Engine), 0x0d);
    if (!Engine->z)
        goto ChkSRows;
    SmbSetA (Engine, 0x22); // if so, load offset with 34
    SmbWriteByteRaw (Engine, 0x07, SmbGetA (Engine));
    SmbSetY (Engine, SmbGetY (Engine) + 1); // get next byte
    SmbSetA (Engine, M(W(AreaData) + SmbGetY (Engine)));
    SmbAndA (Engine, 0x40); // mask out all but d6 (page control obj bit)
    if (Engine->z)
        goto LeavePar; // if d6 clear, branch to leave (we handled this earlier)
    SmbSetA (Engine, M(W(AreaData) + SmbGetY (Engine))); // otherwise, get byte again
    SmbAndA (Engine, 0x7f); // mask out d7
    SmbCompare (Engine, SmbGetA (Engine), 0x4b); // check for loop command in low nybble
    if (!Engine->z)
        goto Mask2MSB; // (plus d6 set for object other than page control)
    SmbIncMem (Engine, LoopCommand); // if loop command, set loop command flag

Mask2MSB: // mask out d7 and d6
    SmbAndA (Engine, 0x3f);
    goto NormObj; // and jump

ChkSRows: // row 12-15?
    SmbCompare (Engine, SmbGetA (Engine), 0x0c);
    if (Engine->c)
        goto SpecObj;
    SmbSetY (Engine, SmbGetY (Engine) + 1); // if not, get second byte of level object
    SmbSetA (Engine, M(W(AreaData) + SmbGetY (Engine)));
    SmbAndA (Engine, 0x70); // mask out all but d6-d4
    if (!Engine->z)
        goto LrgObj; // if any bits set, branch to handle large object
    SmbSetA (Engine, 0x16);
    SmbWriteByteRaw (Engine, 0x07, SmbGetA (Engine)); // otherwise set offset of 24 for small object
    SmbSetA (Engine, M(W(AreaData) + SmbGetY (Engine))); // reload second byte of level object
    SmbAndA (Engine, 0xf); // mask out higher nybble and jump
    goto NormObj;

LrgObj: // store value here (branch for large objects)
    SmbWriteByteRaw (Engine, 0x00, SmbGetA (Engine));
    SmbCompare (Engine, SmbGetA (Engine), 0x70); // check for vertical pipe object
    if (!Engine->z)
        goto NotWPipe;
    SmbSetA (Engine, M(W(AreaData) + SmbGetY (Engine))); // if not, reload second byte
    SmbAndA (Engine, 0x8); // mask out all but d3 (usage control bit)
    if (Engine->z)
        goto NotWPipe; // if d3 clear, branch to get original value
    SmbSetA (Engine, 0x00); // otherwise, nullify value for warp pipe
    SmbWriteByteRaw (Engine, 0x00, SmbGetA (Engine));

NotWPipe: // get value and jump ahead
    SmbSetA (Engine, SmbPeek (Engine, 0x00));
    goto MoveAOId;

SpecObj: // branch here for rows 12-15
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbSetA (Engine, M(W(AreaData) + SmbGetY (Engine)));
    SmbAndA (Engine, 0x70); // get next byte and mask out all but d6-d4

MoveAOId: // move d6-d4 to lower nybble
    SmbShrA (Engine, 1);
    SmbShrA (Engine, 1);
    SmbShrA (Engine, 1);
    SmbShrA (Engine, 1);

NormObj: // store value here (branch for small objects and rows 13 and 14)
    SmbWriteByteRaw (Engine, 0x00, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, AreaObjectLength + SmbGetX (Engine))); // is there something stored here already?
    if (!Engine->n)
        goto RunAObj; // if so, branch to do its particular sub
    SmbSetA (Engine, SmbPeek (Engine, AreaObjectPageLoc)); // otherwise check to see if the object we've loaded is on the
    SmbCompare (Engine, SmbGetA (Engine), M(CurrentPageLoc)); // same page as the renderer, and if so, branch
    if (Engine->z)
        goto InitRear;
    SmbSetY (Engine, SmbPeek (Engine, AreaDataOffset)); // if not, get old offset of level pointer
    SmbSetA (Engine, M(W(AreaData) + SmbGetY (Engine))); // and reload first byte
    SmbAndA (Engine, 0xf);
    SmbCompare (Engine, SmbGetA (Engine), 0x0e); // row 14?
    if (!Engine->z)
        goto LeavePar;
    SmbSetA (Engine, SmbPeek (Engine, BackloadingFlag)); // if so, check backloading flag
    if (!Engine->z)
        goto StrAObj; // if set, branch to render object, else leave

LeavePar:
    goto Return;

//------------------------------------------------------------------------

InitRear: // check backloading flag to see if it's been initialized
    SmbSetA (Engine, SmbPeek (Engine, BackloadingFlag));
    if (Engine->z)
        goto BackColC; // branch to column-wise check
    SmbSetA (Engine, 0x00); // if not, initialize both backloading and 
    SmbWriteByteRaw (Engine, BackloadingFlag, SmbGetA (Engine)); // behind-renderer flags and leave
    SmbWriteByteRaw (Engine, BehindAreaParserFlag, SmbGetA (Engine));
    SmbWriteByteRaw (Engine, ObjectOffset, SmbGetA (Engine));

LoopCmdE:
    goto Return;

//------------------------------------------------------------------------

BackColC: // get first byte again
    SmbSetY (Engine, SmbPeek (Engine, AreaDataOffset));
    SmbSetA (Engine, M(W(AreaData) + SmbGetY (Engine)));
    SmbAndA (Engine, 0xf0); // mask out low nybble and move high to low
    SmbShrA (Engine, 1);
    SmbShrA (Engine, 1);
    SmbShrA (Engine, 1);
    SmbShrA (Engine, 1);
    SmbCompare (Engine, SmbGetA (Engine), M(CurrentColumnPos)); // is this where we're at?
    if (!Engine->z)
        goto LeavePar; // if not, branch to leave

StrAObj: // if so, load area obj offset and store in buffer
    SmbSetA (Engine, SmbPeek (Engine, AreaDataOffset));
    SmbWriteByteRaw (Engine, AreaObjOffsetBuffer + SmbGetX (Engine), SmbGetA (Engine));
    JSR (Engine, IncAreaObjOffset, 73); // do sub to increment to next object data

RunAObj: // get stored value and add offset to it
    SmbSetA (Engine, SmbPeek (Engine, 0x00));
    Engine->c = 0; // then use the jump engine with current contents of A
    SmbAdcA (Engine, M(0x07));
    switch (SmbGetA (Engine))
    {
    case 0:
        goto VerticalPipe; // used by warp pipes
    case 1:
        goto AreaStyleObject;
    case 2:
        goto RowOfBricks;
    case 3:
        goto RowOfSolidBlocks;
    case 4:
        goto RowOfCoins;
    case 5:
        goto ColumnOfBricks;
    case 6:
        goto ColumnOfSolidBlocks;
    case 7:
        goto VerticalPipe; // used by decoration pipes
    case 8:
        goto Hole_Empty;
    case 9:
        goto PulleyRopeObject;
    case 10:
        goto Bridge_High;
    case 11:
        goto Bridge_Middle;
    case 12:
        goto Bridge_Low;
    case 13:
        goto Hole_Water;
    case 14:
        goto QuestionBlockRow_High;
    case 15:
        goto QuestionBlockRow_Low;
    case 16:
        goto EndlessRope;
    case 17:
        goto BalancePlatRope;
    case 18:
        goto CastleObject;
    case 19:
        goto StaircaseObject;
    case 20:
        goto ExitPipe;
    case 21:
        goto FlagBalls_Residual;
    case 22:
        goto QuestionBlock; // power-up
    case 23:
        goto QuestionBlock; // coin
    case 24:
        goto QuestionBlock; // hidden, coin
    case 25:
        goto Hidden1UpBlock; // hidden, 1-up
    case 26:
        goto BrickWithItem; // brick, power-up
    case 27:
        goto BrickWithItem; // brick, vine
    case 28:
        goto BrickWithItem; // brick, star
    case 29:
        goto BrickWithCoins; // brick, coins
    case 30:
        goto BrickWithItem; // brick, 1-up
    case 31:
        goto WaterPipe;
    case 32:
        goto EmptyBlock;
    case 33:
        goto Jumpspring;
    case 34:
        goto IntroPipe;
    case 35:
        goto FlagpoleObject;
    case 36:
        goto AxeObj;
    case 37:
        goto ChainObj;
    case 38:
        goto CastleBridgeObj;
    case 39:
        goto ScrollLockObject_Warp;
    case 40:
        goto ScrollLockObject;
    case 41:
        goto ScrollLockObject;
    case 42:
        goto AreaFrenzy; // flying cheep-cheeps 
    case 43:
        goto AreaFrenzy; // bullet bills or swimming cheep-cheeps
    case 44:
        goto AreaFrenzy; // stop frenzy
    case 45:
        goto LoopCmdE;
    case 46:
        goto AlterAreaAttributes;
    }

AlterAreaAttributes:
    SmbSetY (Engine, SmbPeek (Engine, AreaObjOffsetBuffer + SmbGetX (Engine))); // load offset for level object data saved in buffer
    SmbSetY (Engine, SmbGetY (Engine) + 1); // load second byte
    SmbSetA (Engine, M(W(AreaData) + SmbGetY (Engine)));
    SmbPha (Engine); // save in stack for now
    SmbAndA (Engine, 0x40);
    if (!Engine->z)
        goto Alter2; // branch if d6 is set
    SmbPla (Engine);
    SmbPha (Engine); // pull and push offset to copy to A
    SmbAndA (Engine, 0xf); // mask out high nybble and store as
    SmbWriteByteRaw (Engine, TerrainControl, SmbGetA (Engine)); // new terrain height type bits
    SmbPla (Engine);
    SmbAndA (Engine, 0x30); // pull and mask out all but d5 and d4
    SmbShrA (Engine, 1); // move bits to lower nybble and store
    SmbShrA (Engine, 1); // as new background scenery bits
    SmbShrA (Engine, 1);
    SmbShrA (Engine, 1);
    SmbWriteByteRaw (Engine, BackgroundScenery, SmbGetA (Engine)); // then leave
    goto Return;

//------------------------------------------------------------------------

Alter2:
    SmbPla (Engine);
    SmbAndA (Engine, 0x7); // mask out all but 3 LSB
    SmbCompare (Engine, SmbGetA (Engine), 0x04); // if four or greater, set color control bits
    if (!Engine->c)
        goto SetFore; // and nullify foreground scenery bits
    SmbWriteByteRaw (Engine, BackgroundColorCtrl, SmbGetA (Engine));
    SmbSetA (Engine, 0x00);

SetFore: // otherwise set new foreground scenery bits
    SmbWriteByteRaw (Engine, ForegroundScenery, SmbGetA (Engine));
    goto Return;

//------------------------------------------------------------------------

ScrollLockObject_Warp:
    SmbSetX (Engine, 0x04); // load value of 4 for game text routine as default
    SmbSetA (Engine, SmbPeek (Engine, WorldNumber)); // warp zone (4-3-2), then check world number
    if (Engine->z)
        goto WarpNum;
    SmbSetX (Engine, SmbGetX (Engine) + 1); // if world number > 1, increment for next warp zone (5)
    SmbSetY (Engine, SmbPeek (Engine, AreaType)); // check area type
    SmbSetY (Engine, SmbGetY (Engine) - 1);
    if (!Engine->z)
        goto WarpNum; // if ground area type, increment for last warp zone
    SmbSetX (Engine, SmbGetX (Engine) + 1); // (8-7-6) and move on

WarpNum:
    SmbSetA (Engine, SmbGetX (Engine));
    SmbWriteByteRaw (Engine, WarpZoneControl, SmbGetA (Engine)); // store number here to be used by warp zone routine
    JSR (Engine, WriteGameText, 74); // print text and warp zone numbers
    SmbSetA (Engine, PiranhaPlant);
    JSR (Engine, KillEnemies, 75); // load identifier for piranha plants and do sub

ScrollLockObject:
    SmbSetA (Engine, SmbPeek (Engine, ScrollLock)); // invert scroll lock to turn it on
    SmbEorA (Engine, 0x1);
    SmbWriteByteRaw (Engine, ScrollLock, SmbGetA (Engine));
    goto Return;

//------------------------------------------------------------------------

KillEnemies:
    SmbWriteByteRaw (Engine, 0x00, SmbGetA (Engine)); // store identifier here
    SmbSetA (Engine, 0x00);
    SmbSetX (Engine, 0x04); // check for identifier in enemy object buffer

KillELoop:
    SmbSetY (Engine, SmbPeek (Engine, Enemy_ID + SmbGetX (Engine)));
    SmbCompare (Engine, SmbGetY (Engine), M(0x00)); // if not found, branch
    if (!Engine->z)
        goto NoKillE;
    SmbWriteByteRaw (Engine, Enemy_Flag + SmbGetX (Engine), SmbGetA (Engine)); // if found, deactivate enemy object flag

NoKillE: // do this until all slots are checked
    SmbSetX (Engine, SmbGetX (Engine) - 1);
    if (!Engine->n)
        goto KillELoop;
    goto Return;

//------------------------------------------------------------------------

AreaFrenzy: // use area object identifier bit as offset
    SmbSetX (Engine, SmbPeek (Engine, 0x00));
    SmbSetA (Engine, SmbPeek (Engine, FrenzyIDData - 8 + SmbGetX (Engine))); // note that it starts at 8, thus weird address here
    SmbSetY (Engine, 0x05);

FreCompLoop: // check regular slots of enemy object buffer
    SmbSetY (Engine, SmbGetY (Engine) - 1);
    if (Engine->n)
        goto ExitAFrenzy; // if all slots checked and enemy object not found, branch to store
    SmbCompare (Engine, SmbGetA (Engine), M(Enemy_ID + SmbGetY (Engine))); // check for enemy object in buffer versus frenzy object
    if (!Engine->z)
        goto FreCompLoop;
    SmbSetA (Engine, 0x00); // if enemy object already present, nullify queue and leave

ExitAFrenzy: // store enemy into frenzy queue
    SmbWriteByteRaw (Engine, EnemyFrenzyQueue, SmbGetA (Engine));
    goto Return;

//------------------------------------------------------------------------

AreaStyleObject:
    SmbSetA (Engine, SmbPeek (Engine, AreaStyle)); // load level object style and jump to the right sub
    switch (SmbGetA (Engine))
    {
    case 0:
        goto TreeLedge; // also used for cloud type levels
    case 1:
        goto MushroomLedge;
    case 2:
        goto BulletBillCannon;
    }

TreeLedge:
    JSR (Engine, GetLrgObjAttrib, 76); // get row and length of green ledge
    SmbSetA (Engine, SmbPeek (Engine, AreaObjectLength + SmbGetX (Engine))); // check length counter for expiration
    if (Engine->z)
        goto EndTreeL;
    if (!Engine->n)
        goto MidTreeL;
    SmbSetA (Engine, SmbGetY (Engine));
    SmbWriteByteRaw (Engine, AreaObjectLength + SmbGetX (Engine), SmbGetA (Engine)); // store lower nybble into buffer flag as length of ledge
    SmbSetA (Engine, SmbPeek (Engine, CurrentPageLoc));
    SmbOraA (Engine, M(CurrentColumnPos)); // are we at the start of the level?
    if (Engine->z)
        goto MidTreeL;
    SmbSetA (Engine, 0x16); // render start of tree ledge
    goto NoUnder;

MidTreeL:
    SmbSetX (Engine, SmbPeek (Engine, 0x07));
    SmbSetA (Engine, 0x17); // render middle of tree ledge
    SmbWriteByteRaw (Engine, MetatileBuffer + SmbGetX (Engine), SmbGetA (Engine)); // note that this is also used if ledge position is
    SmbSetA (Engine, 0x4c); // at the start of level for continuous effect
    goto AllUnder; // now render the part underneath

EndTreeL: // render end of tree ledge
    SmbSetA (Engine, 0x18);
    goto NoUnder;

MushroomLedge:
    JSR (Engine, ChkLrgObjLength, 77); // get shroom dimensions
    SmbWriteByteRaw (Engine, 0x06, SmbGetY (Engine)); // store length here for now
    if (!Engine->c)
        goto EndMushL;
    SmbSetA (Engine, SmbPeek (Engine, AreaObjectLength + SmbGetX (Engine))); // divide length by 2 and store elsewhere
    SmbShrA (Engine, 1);
    SmbWriteByteRaw (Engine, MushroomLedgeHalfLen + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetA (Engine, 0x19); // render start of mushroom
    goto NoUnder;

EndMushL: // if at the end, render end of mushroom
    SmbSetA (Engine, 0x1b);
    SmbSetY (Engine, SmbPeek (Engine, AreaObjectLength + SmbGetX (Engine)));
    if (Engine->z)
        goto NoUnder;
    SmbSetA (Engine, SmbPeek (Engine, MushroomLedgeHalfLen + SmbGetX (Engine))); // get divided length and store where length
    SmbWriteByteRaw (Engine, 0x06, SmbGetA (Engine)); // was stored originally
    SmbSetX (Engine, SmbPeek (Engine, 0x07));
    SmbSetA (Engine, 0x1a);
    SmbWriteByteRaw (Engine, MetatileBuffer + SmbGetX (Engine), SmbGetA (Engine)); // render middle of mushroom
    SmbCompare (Engine, SmbGetY (Engine), M(0x06)); // are we smack dab in the center?
    if (!Engine->z)
        goto MushLExit; // if not, branch to leave
    SmbSetX (Engine, SmbGetX (Engine) + 1);
    SmbSetA (Engine, 0x4f);
    SmbWriteByteRaw (Engine, MetatileBuffer + SmbGetX (Engine), SmbGetA (Engine)); // render stem top of mushroom underneath the middle
    SmbSetA (Engine, 0x50);

AllUnder:
    SmbSetX (Engine, SmbGetX (Engine) + 1);
    SmbSetY (Engine, 0x0f); // set $0f to render all way down
    goto RenderUnderPart; // now render the stem of mushroom

NoUnder: // load row of ledge
    SmbSetX (Engine, SmbPeek (Engine, 0x07));
    SmbSetY (Engine, 0x00); // set 0 for no bottom on this part
    goto RenderUnderPart;

PulleyRopeObject:
    JSR (Engine, ChkLrgObjLength, 78); // get length of pulley/rope object
    SmbSetY (Engine, 0x00); // initialize metatile offset
    if (Engine->c)
        goto RenderPul; // if starting, render left pulley
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbSetA (Engine, SmbPeek (Engine, AreaObjectLength + SmbGetX (Engine))); // if not at the end, render rope
    if (!Engine->z)
        goto RenderPul;
    SmbSetY (Engine, SmbGetY (Engine) + 1); // otherwise render right pulley

RenderPul:
    SmbSetA (Engine, SmbPeek (Engine, PulleyRopeMetatiles + SmbGetY (Engine)));
    SmbWriteByteRaw (Engine, MetatileBuffer, SmbGetA (Engine)); // render at the top of the screen

MushLExit: // and leave
    goto Return;

//------------------------------------------------------------------------

CastleObject:
    JSR (Engine, GetLrgObjAttrib, 79); // save lower nybble as starting row
    SmbWriteByteRaw (Engine, 0x07, SmbGetY (Engine)); // if starting row is above $0a, game will crash!!!
    SmbSetY (Engine, 0x04);
    JSR (Engine, ChkLrgObjFixedLength, 80); // load length of castle if not already loaded
    SmbSetA (Engine, SmbGetX (Engine));
    SmbPha (Engine); // save obj buffer offset to stack
    SmbSetY (Engine, SmbPeek (Engine, AreaObjectLength + SmbGetX (Engine))); // use current length as offset for castle data
    SmbSetX (Engine, SmbPeek (Engine, 0x07)); // begin at starting row
    SmbSetA (Engine, 0x0b);
    SmbWriteByteRaw (Engine, 0x06, SmbGetA (Engine)); // load upper limit of number of rows to print

CRendLoop: // load current byte using offset
    SmbSetA (Engine, SmbPeek (Engine, CastleMetatiles + SmbGetY (Engine)));
    SmbWriteByteRaw (Engine, MetatileBuffer + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetX (Engine, SmbGetX (Engine) + 1); // store in buffer and increment buffer offset
    SmbSetA (Engine, SmbPeek (Engine, 0x06));
    if (Engine->z)
        goto ChkCFloor; // have we reached upper limit yet?
    SmbSetY (Engine, SmbGetY (Engine) + 1); // if not, increment column-wise
    SmbSetY (Engine, SmbGetY (Engine) + 1); // to byte in next row
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbDecMem (Engine, 0x06); // move closer to upper limit

ChkCFloor: // have we reached the row just before floor?
    SmbCompare (Engine, SmbGetX (Engine), 0x0b);
    if (!Engine->z)
        goto CRendLoop; // if not, go back and do another row
    SmbPla (Engine);
    SmbSetX (Engine, SmbGetA (Engine)); // get obj buffer offset from before
    SmbSetA (Engine, SmbPeek (Engine, CurrentPageLoc));
    if (Engine->z)
        goto ExitCastle; // if we're at page 0, we do not need to do anything else
    SmbSetA (Engine, SmbPeek (Engine, AreaObjectLength + SmbGetX (Engine))); // check length
    SmbCompare (Engine, SmbGetA (Engine), 0x01); // if length almost about to expire, put brick at floor
    if (Engine->z)
        goto PlayerStop;
    SmbSetY (Engine, SmbPeek (Engine, 0x07)); // check starting row for tall castle ($00)
    if (!Engine->z)
        goto NotTall;
    SmbCompare (Engine, SmbGetA (Engine), 0x03); // if found, then check to see if we're at the second column
    if (Engine->z)
        goto PlayerStop;

NotTall: // if not tall castle, check to see if we're at the third column
    SmbCompare (Engine, SmbGetA (Engine), 0x02);
    if (!Engine->z)
        goto ExitCastle; // if we aren't and the castle is tall, don't create flag yet
    JSR (Engine, GetAreaObjXPosition, 81); // otherwise, obtain and save horizontal pixel coordinate
    SmbPha (Engine);
    JSR (Engine, FindEmptyEnemySlot, 82); // find an empty place on the enemy object buffer
    SmbPla (Engine);
    SmbWriteByteRaw (Engine, Enemy_X_Position + SmbGetX (Engine), SmbGetA (Engine)); // then write horizontal coordinate for star flag
    SmbSetA (Engine, SmbPeek (Engine, CurrentPageLoc));
    SmbWriteByteRaw (Engine, Enemy_PageLoc + SmbGetX (Engine), SmbGetA (Engine)); // set page location for star flag
    SmbSetA (Engine, 0x01);
    SmbWriteByteRaw (Engine, Enemy_Y_HighPos + SmbGetX (Engine), SmbGetA (Engine)); // set vertical high byte
    SmbWriteByteRaw (Engine, Enemy_Flag + SmbGetX (Engine), SmbGetA (Engine)); // set flag for buffer
    SmbSetA (Engine, 0x90);
    SmbWriteByteRaw (Engine, Enemy_Y_Position + SmbGetX (Engine), SmbGetA (Engine)); // set vertical coordinate
    SmbSetA (Engine, StarFlagObject); // set star flag value in buffer itself
    SmbWriteByteRaw (Engine, Enemy_ID + SmbGetX (Engine), SmbGetA (Engine));
    goto Return;

//------------------------------------------------------------------------

PlayerStop: // put brick at floor to stop player at end of level
    SmbSetY (Engine, 0x52);
    SmbWriteByteRaw (Engine, MetatileBuffer + 10, SmbGetY (Engine)); // this is only done if we're on the second column

ExitCastle:
    goto Return;

//------------------------------------------------------------------------

WaterPipe:
    JSR (Engine, GetLrgObjAttrib, 83); // get row and lower nybble
    SmbSetY (Engine, SmbPeek (Engine, AreaObjectLength + SmbGetX (Engine))); // get length (residual code, water pipe is 1 col thick)
    SmbSetX (Engine, SmbPeek (Engine, 0x07)); // get row
    SmbSetA (Engine, 0x6b);
    SmbWriteByteRaw (Engine, MetatileBuffer + SmbGetX (Engine), SmbGetA (Engine)); // draw something here and below it
    SmbSetA (Engine, 0x6c);
    SmbWriteByteRaw (Engine, MetatileBuffer + 1 + SmbGetX (Engine), SmbGetA (Engine));
    goto Return;

//------------------------------------------------------------------------

IntroPipe:
    SmbSetY (Engine, 0x03); // check if length set, if not set, set it
    JSR (Engine, ChkLrgObjFixedLength, 84);
    SmbSetY (Engine, 0x0a); // set fixed value and render the sideways part
    JSR (Engine, RenderSidewaysPipe, 85);
    if (Engine->c)
        goto NoBlankP; // if carry flag set, not time to draw vertical pipe part
    SmbSetX (Engine, 0x06); // blank everything above the vertical pipe part

VPipeSectLoop: // all the way to the top of the screen
    SmbSetA (Engine, 0x00);
    SmbWriteByteRaw (Engine, MetatileBuffer + SmbGetX (Engine), SmbGetA (Engine)); // because otherwise it will look like exit pipe
    SmbSetX (Engine, SmbGetX (Engine) - 1);
    if (!Engine->n)
        goto VPipeSectLoop;
    SmbSetA (Engine, SmbPeek (Engine, VerticalPipeData + SmbGetY (Engine))); // draw the end of the vertical pipe part
    SmbWriteByteRaw (Engine, MetatileBuffer + 7, SmbGetA (Engine));

NoBlankP:
    goto Return;

//------------------------------------------------------------------------

ExitPipe:
    SmbSetY (Engine, 0x03); // check if length set, if not set, set it
    JSR (Engine, ChkLrgObjFixedLength, 86);
    JSR (Engine, GetLrgObjAttrib, 87); // get vertical length, then plow on through RenderSidewaysPipe

RenderSidewaysPipe:
    SmbSetY (Engine, SmbGetY (Engine) - 1); // decrement twice to make room for shaft at bottom
    SmbSetY (Engine, SmbGetY (Engine) - 1); // and store here for now as vertical length
    SmbWriteByteRaw (Engine, 0x05, SmbGetY (Engine));
    SmbSetY (Engine, SmbPeek (Engine, AreaObjectLength + SmbGetX (Engine))); // get length left over and store here
    SmbWriteByteRaw (Engine, 0x06, SmbGetY (Engine));
    SmbSetX (Engine, SmbPeek (Engine, 0x05)); // get vertical length plus one, use as buffer offset
    SmbSetX (Engine, SmbGetX (Engine) + 1);
    SmbSetA (Engine, SmbPeek (Engine, SidePipeShaftData + SmbGetY (Engine))); // check for value $00 based on horizontal offset
    SmbCompare (Engine, SmbGetA (Engine), 0x00);
    if (Engine->z)
        goto DrawSidePart; // if found, do not draw the vertical pipe shaft
    SmbSetX (Engine, 0x00);
    SmbSetY (Engine, SmbPeek (Engine, 0x05)); // init buffer offset and get vertical length
    JSR (Engine, RenderUnderPart, 88); // and render vertical shaft using tile number in A
    Engine->c = 0; // clear carry flag to be used by IntroPipe

DrawSidePart: // render side pipe part at the bottom
    SmbSetY (Engine, SmbPeek (Engine, 0x06));
    SmbSetA (Engine, SmbPeek (Engine, SidePipeTopPart + SmbGetY (Engine)));
    SmbWriteByteRaw (Engine, MetatileBuffer + SmbGetX (Engine), SmbGetA (Engine)); // note that the pipe parts are stored
    SmbSetA (Engine, SmbPeek (Engine, SidePipeBottomPart + SmbGetY (Engine))); // backwards horizontally
    SmbWriteByteRaw (Engine, MetatileBuffer + 1 + SmbGetX (Engine), SmbGetA (Engine));
    goto Return;

//------------------------------------------------------------------------

VerticalPipe:
    JSR (Engine, GetPipeHeight, 89);
    SmbSetA (Engine, SmbPeek (Engine, 0x00)); // check to see if value was nullified earlier
    if (Engine->z)
        goto WarpPipe; // (if d3, the usage control bit of second byte, was set)
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbSetY (Engine, SmbGetY (Engine) + 1); // add four if usage control bit was not set

WarpPipe: // save value in stack
    SmbSetA (Engine, SmbGetY (Engine));
    SmbPha (Engine);
    SmbSetA (Engine, SmbPeek (Engine, AreaNumber));
    SmbOraA (Engine, M(WorldNumber)); // if at world 1-1, do not add piranha plant ever
    if (Engine->z)
        goto DrawPipe;
    SmbSetY (Engine, SmbPeek (Engine, AreaObjectLength + SmbGetX (Engine))); // if on second column of pipe, branch
    if (Engine->z)
        goto DrawPipe; // (because we only need to do this once)
    JSR (Engine, FindEmptyEnemySlot, 90); // check for an empty moving data buffer space
    if (Engine->c)
        goto DrawPipe; // if not found, too many enemies, thus skip
    JSR (Engine, GetAreaObjXPosition, 91); // get horizontal pixel coordinate
    Engine->c = 0;
    SmbAdcA (Engine, 0x08); // add eight to put the piranha plant in the center
    SmbWriteByteRaw (Engine, Enemy_X_Position + SmbGetX (Engine), SmbGetA (Engine)); // store as enemy's horizontal coordinate
    SmbSetA (Engine, SmbPeek (Engine, CurrentPageLoc)); // add carry to current page number
    SmbAdcA (Engine, 0x00);
    SmbWriteByteRaw (Engine, Enemy_PageLoc + SmbGetX (Engine), SmbGetA (Engine)); // store as enemy's page coordinate
    SmbSetA (Engine, 0x01);
    SmbWriteByteRaw (Engine, Enemy_Y_HighPos + SmbGetX (Engine), SmbGetA (Engine));
    SmbWriteByteRaw (Engine, Enemy_Flag + SmbGetX (Engine), SmbGetA (Engine)); // activate enemy flag
    JSR (Engine, GetAreaObjYPosition, 92); // get piranha plant's vertical coordinate and store here
    SmbWriteByteRaw (Engine, Enemy_Y_Position + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetA (Engine, PiranhaPlant); // write piranha plant's value into buffer
    SmbWriteByteRaw (Engine, Enemy_ID + SmbGetX (Engine), SmbGetA (Engine));
    JSR (Engine, InitPiranhaPlant, 93);

DrawPipe: // get value saved earlier and use as Y
    SmbPla (Engine);
    SmbSetY (Engine, SmbGetA (Engine));
    SmbSetX (Engine, SmbPeek (Engine, 0x07)); // get buffer offset
    SmbSetA (Engine, SmbPeek (Engine, VerticalPipeData + SmbGetY (Engine))); // draw the appropriate pipe with the Y we loaded earlier
    SmbWriteByteRaw (Engine, MetatileBuffer + SmbGetX (Engine), SmbGetA (Engine)); // render the top of the pipe
    SmbSetX (Engine, SmbGetX (Engine) + 1);
    SmbSetA (Engine, SmbPeek (Engine, VerticalPipeData + 2 + SmbGetY (Engine))); // render the rest of the pipe
    SmbSetY (Engine, SmbPeek (Engine, 0x06)); // subtract one from length and render the part underneath
    SmbSetY (Engine, SmbGetY (Engine) - 1);
    goto RenderUnderPart;

GetPipeHeight:
    SmbSetY (Engine, 0x01); // check for length loaded, if not, load
    JSR (Engine, ChkLrgObjFixedLength, 94); // pipe length of 2 (horizontal)
    JSR (Engine, GetLrgObjAttrib, 95);
    SmbSetA (Engine, SmbGetY (Engine)); // get saved lower nybble as height
    SmbAndA (Engine, 0x07); // save only the three lower bits as
    SmbWriteByteRaw (Engine, 0x06, SmbGetA (Engine)); // vertical length, then load Y with
    SmbSetY (Engine, SmbPeek (Engine, AreaObjectLength + SmbGetX (Engine))); // length left over
    goto Return;

//------------------------------------------------------------------------

FindEmptyEnemySlot:
    SmbSetX (Engine, 0x00); // start at first enemy slot

EmptyChkLoop: // clear carry flag by default
    Engine->c = 0;
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Flag + SmbGetX (Engine))); // check enemy buffer for nonzero
    if (Engine->z)
        goto ExitEmptyChk; // if zero, leave
    SmbSetX (Engine, SmbGetX (Engine) + 1);
    SmbCompare (Engine, SmbGetX (Engine), 0x05); // if nonzero, check next value
    if (!Engine->z)
        goto EmptyChkLoop;

ExitEmptyChk: // if all values nonzero, carry flag is set
    goto Return;

//------------------------------------------------------------------------

Hole_Water:
    JSR (Engine, ChkLrgObjLength, 96); // get low nybble and save as length
    SmbSetA (Engine, 0x86); // render waves
    SmbWriteByteRaw (Engine, MetatileBuffer + 10, SmbGetA (Engine));
    SmbSetX (Engine, 0x0b);
    SmbSetY (Engine, 0x01); // now render the water underneath
    SmbSetA (Engine, 0x87);
    goto RenderUnderPart;

QuestionBlockRow_High:
    SmbSetA (Engine, 0x03); // start on the fourth row
    goto Skip_1;

QuestionBlockRow_Low:
    SmbSetA (Engine, 0x07); // start on the eighth row
Skip_1:
    SmbPha (Engine); // save whatever row to the stack for now
    JSR (Engine, ChkLrgObjLength, 97); // get low nybble and save as length
    SmbPla (Engine);
    SmbSetX (Engine, SmbGetA (Engine)); // render question boxes with coins
    SmbSetA (Engine, 0xc0);
    SmbWriteByteRaw (Engine, MetatileBuffer + SmbGetX (Engine), SmbGetA (Engine));
    goto Return;

//------------------------------------------------------------------------

Bridge_High:
    SmbSetA (Engine, 0x06); // start on the seventh row from top of screen
    goto Skip_2;

Bridge_Middle:
    SmbSetA (Engine, 0x07); // start on the eighth row
Skip_2:
    goto Skip_3;

Bridge_Low:
    SmbSetA (Engine, 0x09); // start on the tenth row
Skip_3:
    SmbPha (Engine); // save whatever row to the stack for now
    JSR (Engine, ChkLrgObjLength, 98); // get low nybble and save as length
    SmbPla (Engine);
    SmbSetX (Engine, SmbGetA (Engine)); // render bridge railing
    SmbSetA (Engine, 0x0b);
    SmbWriteByteRaw (Engine, MetatileBuffer + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetX (Engine, SmbGetX (Engine) + 1);
    SmbSetY (Engine, 0x00); // now render the bridge itself
    SmbSetA (Engine, 0x63);
    goto RenderUnderPart;

FlagBalls_Residual:
    JSR (Engine, GetLrgObjAttrib, 99); // get low nybble from object byte
    SmbSetX (Engine, 0x02); // render flag balls on third row from top
    SmbSetA (Engine, 0x6d); // of screen downwards based on low nybble
    goto RenderUnderPart;

FlagpoleObject:
    SmbSetA (Engine, 0x24); // render flagpole ball on top
    SmbWriteByteRaw (Engine, MetatileBuffer, SmbGetA (Engine));
    SmbSetX (Engine, 0x01); // now render the flagpole shaft
    SmbSetY (Engine, 0x08);
    SmbSetA (Engine, 0x25);
    JSR (Engine, RenderUnderPart, 100);
    SmbSetA (Engine, 0x61); // render solid block at the bottom
    SmbWriteByteRaw (Engine, MetatileBuffer + 10, SmbGetA (Engine));
    JSR (Engine, GetAreaObjXPosition, 101);
    Engine->c = 1; // get pixel coordinate of where the flagpole is,
    SmbSbcA (Engine, 0x08); // subtract eight pixels and use as horizontal
    SmbWriteByteRaw (Engine, Enemy_X_Position + 5, SmbGetA (Engine)); // coordinate for the flag
    SmbSetA (Engine, SmbPeek (Engine, CurrentPageLoc));
    SmbSbcA (Engine, 0x00); // subtract borrow from page location and use as
    SmbWriteByteRaw (Engine, Enemy_PageLoc + 5, SmbGetA (Engine)); // page location for the flag
    SmbSetA (Engine, 0x30);
    SmbWriteByteRaw (Engine, Enemy_Y_Position + 5, SmbGetA (Engine)); // set vertical coordinate for flag
    SmbSetA (Engine, 0xb0);
    SmbWriteByteRaw (Engine, FlagpoleFNum_Y_Pos, SmbGetA (Engine)); // set initial vertical coordinate for flagpole's floatey number
    SmbSetA (Engine, FlagpoleFlagObject);
    SmbWriteByteRaw (Engine, Enemy_ID + 5, SmbGetA (Engine)); // set flag identifier, note that identifier and coordinates
    SmbIncMem (Engine, Enemy_Flag + 5); // use last space in enemy object buffer
    goto Return;

//------------------------------------------------------------------------

EndlessRope:
    SmbSetX (Engine, 0x00); // render rope from the top to the bottom of screen
    SmbSetY (Engine, 0x0f);
    goto DrawRope;

BalancePlatRope:
    SmbSetA (Engine, SmbGetX (Engine)); // save object buffer offset for now
    SmbPha (Engine);
    SmbSetX (Engine, 0x01); // blank out all from second row to the bottom
    SmbSetY (Engine, 0x0f); // with blank used for balance platform rope
    SmbSetA (Engine, 0x44);
    JSR (Engine, RenderUnderPart, 102);
    SmbPla (Engine); // get back object buffer offset
    SmbSetX (Engine, SmbGetA (Engine));
    JSR (Engine, GetLrgObjAttrib, 103); // get vertical length from lower nybble
    SmbSetX (Engine, 0x01);

DrawRope: // render the actual rope
    SmbSetA (Engine, 0x40);
    goto RenderUnderPart;

RowOfCoins:
    SmbSetY (Engine, SmbPeek (Engine, AreaType)); // get area type
    SmbSetA (Engine, SmbPeek (Engine, CoinMetatileData + SmbGetY (Engine))); // load appropriate coin metatile
    goto GetRow;

CastleBridgeObj:
    SmbSetY (Engine, 0x0c); // load length of 13 columns
    JSR (Engine, ChkLrgObjFixedLength, 104);
    goto ChainObj;

AxeObj:
    SmbSetA (Engine, 0x08); // load bowser's palette into sprite portion of palette
    SmbWriteByteRaw (Engine, VRAM_Buffer_AddrCtrl, SmbGetA (Engine));

ChainObj:
    SmbSetY (Engine, SmbPeek (Engine, 0x00)); // get value loaded earlier from decoder
    SmbSetX (Engine, SmbPeek (Engine, C_ObjectRow - 2 + SmbGetY (Engine))); // get appropriate row and metatile for object
    SmbSetA (Engine, SmbPeek (Engine, C_ObjectMetatile - 2 + SmbGetY (Engine)));
    goto ColObj;

EmptyBlock:
    JSR (Engine, GetLrgObjAttrib, 105); // get row location
    SmbSetX (Engine, SmbPeek (Engine, 0x07));
    SmbSetA (Engine, 0xc4);

ColObj: // column length of 1
    SmbSetY (Engine, 0x00);
    goto RenderUnderPart;

RowOfBricks:
    SmbSetY (Engine, SmbPeek (Engine, AreaType)); // load area type obtained from area offset pointer
    SmbSetA (Engine, SmbPeek (Engine, CloudTypeOverride)); // check for cloud type override
    if (Engine->z)
        goto DrawBricks;
    SmbSetY (Engine, 0x04); // if cloud type, override area type

DrawBricks: // get appropriate metatile
    SmbSetA (Engine, SmbPeek (Engine, BrickMetatiles + SmbGetY (Engine)));
    goto GetRow; // and go render it

RowOfSolidBlocks:
    SmbSetY (Engine, SmbPeek (Engine, AreaType)); // load area type obtained from area offset pointer
    SmbSetA (Engine, SmbPeek (Engine, SolidBlockMetatiles + SmbGetY (Engine))); // get metatile

GetRow: // store metatile here
    SmbPha (Engine);
    JSR (Engine, ChkLrgObjLength, 106); // get row number, load length

DrawRow:
    SmbSetX (Engine, SmbPeek (Engine, 0x07));
    SmbSetY (Engine, 0x00); // set vertical height of 1
    SmbPla (Engine);
    goto RenderUnderPart; // render object

ColumnOfBricks:
    SmbSetY (Engine, SmbPeek (Engine, AreaType)); // load area type obtained from area offset
    SmbSetA (Engine, SmbPeek (Engine, BrickMetatiles + SmbGetY (Engine))); // get metatile (no cloud override as for row)
    goto GetRow2;

ColumnOfSolidBlocks:
    SmbSetY (Engine, SmbPeek (Engine, AreaType)); // load area type obtained from area offset
    SmbSetA (Engine, SmbPeek (Engine, SolidBlockMetatiles + SmbGetY (Engine))); // get metatile

GetRow2: // save metatile to stack for now
    SmbPha (Engine);
    JSR (Engine, GetLrgObjAttrib, 107); // get length and row
    SmbPla (Engine); // restore metatile
    SmbSetX (Engine, SmbPeek (Engine, 0x07)); // get starting row
    goto RenderUnderPart; // now render the column

BulletBillCannon:
    JSR (Engine, GetLrgObjAttrib, 108); // get row and length of bullet bill cannon
    SmbSetX (Engine, SmbPeek (Engine, 0x07)); // start at first row
    SmbSetA (Engine, 0x64); // render bullet bill cannon
    SmbWriteByteRaw (Engine, MetatileBuffer + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetX (Engine, SmbGetX (Engine) + 1);
    SmbSetY (Engine, SmbGetY (Engine) - 1); // done yet?
    if (Engine->n)
        goto SetupCannon;
    SmbSetA (Engine, 0x65); // if not, render middle part
    SmbWriteByteRaw (Engine, MetatileBuffer + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetX (Engine, SmbGetX (Engine) + 1);
    SmbSetY (Engine, SmbGetY (Engine) - 1); // done yet?
    if (Engine->n)
        goto SetupCannon;
    SmbSetA (Engine, 0x66); // if not, render bottom until length expires
    JSR (Engine, RenderUnderPart, 109);

SetupCannon: // get offset for data used by cannons and whirlpools
    SmbSetX (Engine, SmbPeek (Engine, Cannon_Offset));
    JSR (Engine, GetAreaObjYPosition, 110); // get proper vertical coordinate for cannon
    SmbWriteByteRaw (Engine, Cannon_Y_Position + SmbGetX (Engine), SmbGetA (Engine)); // and store it here
    SmbSetA (Engine, SmbPeek (Engine, CurrentPageLoc));
    SmbWriteByteRaw (Engine, Cannon_PageLoc + SmbGetX (Engine), SmbGetA (Engine)); // store page number for cannon here
    JSR (Engine, GetAreaObjXPosition, 111); // get proper horizontal coordinate for cannon
    SmbWriteByteRaw (Engine, Cannon_X_Position + SmbGetX (Engine), SmbGetA (Engine)); // and store it here
    SmbSetX (Engine, SmbGetX (Engine) + 1);
    SmbCompare (Engine, SmbGetX (Engine), 0x06); // increment and check offset
    if (!Engine->c)
        goto StrCOffset; // if not yet reached sixth cannon, branch to save offset
    SmbSetX (Engine, 0x00); // otherwise initialize it

StrCOffset: // save new offset and leave
    SmbWriteByteRaw (Engine, Cannon_Offset, SmbGetX (Engine));
    goto Return;

//------------------------------------------------------------------------

StaircaseObject:
    JSR (Engine, ChkLrgObjLength, 112); // check and load length
    if (!Engine->c)
        goto NextStair; // if length already loaded, skip init part
    SmbSetA (Engine, 0x09); // start past the end for the bottom
    SmbWriteByteRaw (Engine, StaircaseControl, SmbGetA (Engine)); // of the staircase

NextStair: // move onto next step (or first if starting)
    SmbDecMem (Engine, StaircaseControl);
    SmbSetY (Engine, SmbPeek (Engine, StaircaseControl));
    SmbSetX (Engine, SmbPeek (Engine, StaircaseRowData + SmbGetY (Engine))); // get starting row and height to render
    SmbSetA (Engine, SmbPeek (Engine, StaircaseHeightData + SmbGetY (Engine)));
    SmbSetY (Engine, SmbGetA (Engine));
    SmbSetA (Engine, 0x61); // now render solid block staircase
    goto RenderUnderPart;

Jumpspring:
    JSR (Engine, GetLrgObjAttrib, 113);
    JSR (Engine, FindEmptyEnemySlot, 114); // find empty space in enemy object buffer
    JSR (Engine, GetAreaObjXPosition, 115); // get horizontal coordinate for jumpspring
    SmbWriteByteRaw (Engine, Enemy_X_Position + SmbGetX (Engine), SmbGetA (Engine)); // and store
    SmbSetA (Engine, SmbPeek (Engine, CurrentPageLoc)); // store page location of jumpspring
    SmbWriteByteRaw (Engine, Enemy_PageLoc + SmbGetX (Engine), SmbGetA (Engine));
    JSR (Engine, GetAreaObjYPosition, 116); // get vertical coordinate for jumpspring
    SmbWriteByteRaw (Engine, Enemy_Y_Position + SmbGetX (Engine), SmbGetA (Engine)); // and store
    SmbWriteByteRaw (Engine, Jumpspring_FixedYPos + SmbGetX (Engine), SmbGetA (Engine)); // store as permanent coordinate here
    SmbSetA (Engine, JumpspringObject);
    SmbWriteByteRaw (Engine, Enemy_ID + SmbGetX (Engine), SmbGetA (Engine)); // write jumpspring object to enemy object buffer
    SmbSetY (Engine, 0x01);
    SmbWriteByteRaw (Engine, Enemy_Y_HighPos + SmbGetX (Engine), SmbGetY (Engine)); // store vertical high byte
    SmbIncMem (Engine, Enemy_Flag + SmbGetX (Engine)); // set flag for enemy object buffer
    SmbSetX (Engine, SmbPeek (Engine, 0x07));
    SmbSetA (Engine, 0x67); // draw metatiles in two rows where jumpspring is
    SmbWriteByteRaw (Engine, MetatileBuffer + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetA (Engine, 0x68);
    SmbWriteByteRaw (Engine, MetatileBuffer + 1 + SmbGetX (Engine), SmbGetA (Engine));
    goto Return;

//------------------------------------------------------------------------

Hidden1UpBlock:
    SmbSetA (Engine, SmbPeek (Engine, Hidden1UpFlag)); // if flag not set, do not render object
    if (Engine->z)
        goto ExitDecBlock;
    SmbSetA (Engine, 0x00); // if set, init for the next one
    SmbWriteByteRaw (Engine, Hidden1UpFlag, SmbGetA (Engine));
    goto BrickWithItem; // jump to code shared with unbreakable bricks

QuestionBlock:
    JSR (Engine, GetAreaObjectID, 117); // get value from level decoder routine
    goto DrawQBlk; // go to render it

BrickWithCoins:
    SmbSetA (Engine, 0x00); // initialize multi-coin timer flag
    SmbWriteByteRaw (Engine, BrickCoinTimerFlag, SmbGetA (Engine));

BrickWithItem:
    JSR (Engine, GetAreaObjectID, 118); // save area object ID
    SmbWriteByteRaw (Engine, 0x07, SmbGetY (Engine));
    SmbSetA (Engine, 0x00); // load default adder for bricks with lines
    SmbSetY (Engine, SmbPeek (Engine, AreaType)); // check level type for ground level
    SmbSetY (Engine, SmbGetY (Engine) - 1);
    if (Engine->z)
        goto BWithL; // if ground type, do not start with 5
    SmbSetA (Engine, 0x05); // otherwise use adder for bricks without lines

BWithL: // add object ID to adder
    Engine->c = 0;
    SmbAdcA (Engine, M(0x07));
    SmbSetY (Engine, SmbGetA (Engine)); // use as offset for metatile

DrawQBlk: // get appropriate metatile for brick (question block
    SmbSetA (Engine, SmbPeek (Engine, BrickQBlockMetatiles + SmbGetY (Engine)));
    SmbPha (Engine); // if branched to here from question block routine)
    JSR (Engine, GetLrgObjAttrib, 119); // get row from location byte
    goto DrawRow; // now render the object

GetAreaObjectID:
    SmbSetA (Engine, SmbPeek (Engine, 0x00)); // get value saved from area parser routine
    Engine->c = 1;
    SmbSbcA (Engine, 0x00); // possibly residual code
    SmbSetY (Engine, SmbGetA (Engine)); // save to Y

ExitDecBlock:
    goto Return;

//------------------------------------------------------------------------

Hole_Empty:
    JSR (Engine, ChkLrgObjLength, 120); // get lower nybble and save as length
    if (!Engine->c)
        goto NoWhirlP; // skip this part if length already loaded
    SmbSetA (Engine, SmbPeek (Engine, AreaType)); // check for water type level
    if (!Engine->z)
        goto NoWhirlP; // if not water type, skip this part
    SmbSetX (Engine, SmbPeek (Engine, Whirlpool_Offset)); // get offset for data used by cannons and whirlpools
    JSR (Engine, GetAreaObjXPosition, 121); // get proper vertical coordinate of where we're at
    Engine->c = 1;
    SmbSbcA (Engine, 0x10); // subtract 16 pixels
    SmbWriteByteRaw (Engine, Whirlpool_LeftExtent + SmbGetX (Engine), SmbGetA (Engine)); // store as left extent of whirlpool
    SmbSetA (Engine, SmbPeek (Engine, CurrentPageLoc)); // get page location of where we're at
    SmbSbcA (Engine, 0x00); // subtract borrow
    SmbWriteByteRaw (Engine, Whirlpool_PageLoc + SmbGetX (Engine), SmbGetA (Engine)); // save as page location of whirlpool
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbSetY (Engine, SmbGetY (Engine) + 1); // increment length by 2
    SmbSetA (Engine, SmbGetY (Engine));
    SmbShlA (Engine, 1); // multiply by 16 to get size of whirlpool
    SmbShlA (Engine, 1); // note that whirlpool will always be
    SmbShlA (Engine, 1); // two blocks bigger than actual size of hole
    SmbShlA (Engine, 1); // and extend one block beyond each edge
    SmbWriteByteRaw (Engine, Whirlpool_Length + SmbGetX (Engine), SmbGetA (Engine)); // save size of whirlpool here
    SmbSetX (Engine, SmbGetX (Engine) + 1);
    SmbCompare (Engine, SmbGetX (Engine), 0x05); // increment and check offset
    if (!Engine->c)
        goto StrWOffset; // if not yet reached fifth whirlpool, branch to save offset
    SmbSetX (Engine, 0x00); // otherwise initialize it

StrWOffset: // save new offset here
    SmbWriteByteRaw (Engine, Whirlpool_Offset, SmbGetX (Engine));

NoWhirlP: // get appropriate metatile, then
    SmbSetX (Engine, SmbPeek (Engine, AreaType));
    SmbSetA (Engine, SmbPeek (Engine, HoleMetatiles + SmbGetX (Engine))); // render the hole proper
    SmbSetX (Engine, 0x08);
    SmbSetY (Engine, 0x0f); // start at ninth row and go to bottom, run RenderUnderPart

RenderUnderPart:
    SmbWriteByteRaw (Engine, AreaObjectHeight, SmbGetY (Engine)); // store vertical length to render
    SmbSetY (Engine, SmbPeek (Engine, MetatileBuffer + SmbGetX (Engine))); // check current spot to see if there's something
    if (Engine->z)
        goto DrawThisRow; // we need to keep, if nothing, go ahead
    SmbCompare (Engine, SmbGetY (Engine), 0x17);
    if (Engine->z)
        goto WaitOneRow; // if middle part (tree ledge), wait until next row
    SmbCompare (Engine, SmbGetY (Engine), 0x1a);
    if (Engine->z)
        goto WaitOneRow; // if middle part (mushroom ledge), wait until next row
    SmbCompare (Engine, SmbGetY (Engine), 0xc0);
    if (Engine->z)
        goto DrawThisRow; // if question block w/ coin, overwrite
    SmbCompare (Engine, SmbGetY (Engine), 0xc0);
    if (Engine->c)
        goto WaitOneRow; // if any other metatile with palette 3, wait until next row
    SmbCompare (Engine, SmbGetY (Engine), 0x54);
    if (!Engine->z)
        goto DrawThisRow; // if cracked rock terrain, overwrite
    SmbCompare (Engine, SmbGetA (Engine), 0x50);
    if (Engine->z)
        goto WaitOneRow; // if stem top of mushroom, wait until next row

DrawThisRow: // render contents of A from routine that called this
    SmbWriteByteRaw (Engine, MetatileBuffer + SmbGetX (Engine), SmbGetA (Engine));

WaitOneRow:
    SmbSetX (Engine, SmbGetX (Engine) + 1);
    SmbCompare (Engine, SmbGetX (Engine), 0x0d); // stop rendering if we're at the bottom of the screen
    if (Engine->c)
        goto ExitUPartR;
    SmbSetY (Engine, SmbPeek (Engine, AreaObjectHeight)); // decrement, and stop rendering if there is no more length
    SmbSetY (Engine, SmbGetY (Engine) - 1);
    if (!Engine->n)
        goto RenderUnderPart;

ExitUPartR:
    goto Return;

//------------------------------------------------------------------------

ChkLrgObjLength:
    JSR (Engine, GetLrgObjAttrib, 122); // get row location and size (length if branched to from here)

ChkLrgObjFixedLength:
    SmbSetA (Engine, SmbPeek (Engine, AreaObjectLength + SmbGetX (Engine))); // check for set length counter
    Engine->c = 0; // clear carry flag for not just starting
    if (!Engine->n)
        goto LenSet; // if counter not set, load it, otherwise leave alone
    SmbSetA (Engine, SmbGetY (Engine)); // save length into length counter
    SmbWriteByteRaw (Engine, AreaObjectLength + SmbGetX (Engine), SmbGetA (Engine));
    Engine->c = 1; // set carry flag if just starting

LenSet:
    goto Return;

//------------------------------------------------------------------------

GetLrgObjAttrib:
    SmbSetY (Engine, SmbPeek (Engine, AreaObjOffsetBuffer + SmbGetX (Engine))); // get offset saved from area obj decoding routine
    SmbSetA (Engine, M(W(AreaData) + SmbGetY (Engine))); // get first byte of level object
    SmbAndA (Engine, 0xf);
    SmbWriteByteRaw (Engine, 0x07, SmbGetA (Engine)); // save row location
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbSetA (Engine, M(W(AreaData) + SmbGetY (Engine))); // get next byte, save lower nybble (length or height)
    SmbAndA (Engine, 0xf); // as Y, then leave
    SmbSetY (Engine, SmbGetA (Engine));
    goto Return;

//------------------------------------------------------------------------

GetAreaObjXPosition:
    SmbSetA (Engine, SmbPeek (Engine, CurrentColumnPos)); // multiply current offset where we're at by 16
    SmbShlA (Engine, 1); // to obtain horizontal pixel coordinate
    SmbShlA (Engine, 1);
    SmbShlA (Engine, 1);
    SmbShlA (Engine, 1);
    goto Return;

//------------------------------------------------------------------------

GetAreaObjYPosition:
    SmbSetA (Engine, SmbPeek (Engine, 0x07)); // multiply value by 16
    SmbShlA (Engine, 1);
    SmbShlA (Engine, 1); // this will give us the proper vertical pixel coordinate
    SmbShlA (Engine, 1);
    SmbShlA (Engine, 1);
    Engine->c = 0;
    SmbAdcA (Engine, 32); // add 32 pixels for the status bar
    goto Return;

//------------------------------------------------------------------------

GetBlockBufferAddr:
    SmbPha (Engine); // take value of A, save
    SmbShrA (Engine, 1); // move high nybble to low
    SmbShrA (Engine, 1);
    SmbShrA (Engine, 1);
    SmbShrA (Engine, 1);
    SmbSetY (Engine, SmbGetA (Engine)); // use nybble as pointer to high byte
    SmbSetA (Engine, SmbPeek (Engine, BlockBufferAddr + 2 + SmbGetY (Engine))); // of indirect here
    SmbWriteByteRaw (Engine, 0x07, SmbGetA (Engine));
    SmbPla (Engine);
    SmbAndA (Engine, 0xf); // pull from stack, mask out high nybble
    Engine->c = 0;
    SmbAdcA (Engine, M(BlockBufferAddr + SmbGetY (Engine))); // add to low byte
    SmbWriteByteRaw (Engine, 0x06, SmbGetA (Engine)); // store here and leave
    goto Return;

//------------------------------------------------------------------------

LoadAreaPointer:
    JSR (Engine, FindAreaPointer, 123); // find it and store it here
    SmbWriteByteRaw (Engine, AreaPointer, SmbGetA (Engine));

GetAreaType: // mask out all but d6 and d5
    SmbAndA (Engine, 0x60);
    SmbShlA (Engine, 1);
    SmbRolA (Engine);
    SmbRolA (Engine);
    SmbRolA (Engine); // make %0xx00000 into %000000xx
    SmbWriteByteRaw (Engine, AreaType, SmbGetA (Engine)); // save 2 MSB as area type
    goto Return;

//------------------------------------------------------------------------

FindAreaPointer:
    SmbSetY (Engine, SmbPeek (Engine, WorldNumber)); // load offset from world variable
    SmbSetA (Engine, SmbPeek (Engine, WorldAddrOffsets + SmbGetY (Engine)));
    Engine->c = 0; // add area number used to find data
    SmbAdcA (Engine, M(AreaNumber));
    SmbSetY (Engine, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, AreaAddrOffsets + SmbGetY (Engine))); // from there we have our area pointer
    goto Return;

//------------------------------------------------------------------------

GetAreaDataAddrs:
    SmbSetA (Engine, SmbPeek (Engine, AreaPointer)); // use 2 MSB for Y
    JSR (Engine, GetAreaType, 124);
    SmbSetY (Engine, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, AreaPointer)); // mask out all but 5 LSB
    SmbAndA (Engine, 0x1f);
    SmbWriteByteRaw (Engine, AreaAddrsLOffset, SmbGetA (Engine)); // save as low offset
    SmbSetA (Engine, SmbPeek (Engine, EnemyAddrHOffsets + SmbGetY (Engine))); // load base value with 2 altered MSB,
    Engine->c = 0; // then add base value to 5 LSB, result
    SmbAdcA (Engine, M(AreaAddrsLOffset)); // becomes offset for level data
    SmbSetY (Engine, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, EnemyDataAddrLow + SmbGetY (Engine))); // use offset to load pointer
    SmbWriteByteRaw (Engine, EnemyDataLow, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, EnemyDataAddrHigh + SmbGetY (Engine)));
    SmbWriteByteRaw (Engine, EnemyDataHigh, SmbGetA (Engine));
    SmbSetY (Engine, SmbPeek (Engine, AreaType)); // use area type as offset
    SmbSetA (Engine, SmbPeek (Engine, AreaDataHOffsets + SmbGetY (Engine))); // do the same thing but with different base value
    Engine->c = 0;
    SmbAdcA (Engine, M(AreaAddrsLOffset));
    SmbSetY (Engine, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, AreaDataAddrLow + SmbGetY (Engine))); // use this offset to load another pointer
    SmbWriteByteRaw (Engine, AreaDataLow, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, AreaDataAddrHigh + SmbGetY (Engine)));
    SmbWriteByteRaw (Engine, AreaDataHigh, SmbGetA (Engine));
    SmbSetY (Engine, 0x00); // load first byte of header
    SmbSetA (Engine, M(W(AreaData) + SmbGetY (Engine)));
    SmbPha (Engine); // save it to the stack for now
    SmbAndA (Engine, 0x7); // save 3 LSB for foreground scenery or bg color control
    SmbCompare (Engine, SmbGetA (Engine), 0x04);
    if (!Engine->c)
        goto StoreFore;
    SmbWriteByteRaw (Engine, BackgroundColorCtrl, SmbGetA (Engine)); // if 4 or greater, save value here as bg color control
    SmbSetA (Engine, 0x00);

StoreFore: // if less, save value here as foreground scenery
    SmbWriteByteRaw (Engine, ForegroundScenery, SmbGetA (Engine));
    SmbPla (Engine); // pull byte from stack and push it back
    SmbPha (Engine);
    SmbAndA (Engine, 0x38); // save player entrance control bits
    SmbShrA (Engine, 1); // shift bits over to LSBs
    SmbShrA (Engine, 1);
    SmbShrA (Engine, 1);
    SmbWriteByteRaw (Engine, PlayerEntranceCtrl, SmbGetA (Engine)); // save value here as player entrance control
    SmbPla (Engine); // pull byte again but do not push it back
    SmbAndA (Engine, 0xc0); // save 2 MSB for game timer setting
    Engine->c = 0;
    SmbRolA (Engine); // rotate bits over to LSBs
    SmbRolA (Engine);
    SmbRolA (Engine);
    SmbWriteByteRaw (Engine, GameTimerSetting, SmbGetA (Engine)); // save value here as game timer setting
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbSetA (Engine, M(W(AreaData) + SmbGetY (Engine))); // load second byte of header
    SmbPha (Engine); // save to stack
    SmbAndA (Engine, 0xf); // mask out all but lower nybble
    SmbWriteByteRaw (Engine, TerrainControl, SmbGetA (Engine));
    SmbPla (Engine); // pull and push byte to copy it to A
    SmbPha (Engine);
    SmbAndA (Engine, 0x30); // save 2 MSB for background scenery type
    SmbShrA (Engine, 1);
    SmbShrA (Engine, 1); // shift bits to LSBs
    SmbShrA (Engine, 1);
    SmbShrA (Engine, 1);
    SmbWriteByteRaw (Engine, BackgroundScenery, SmbGetA (Engine)); // save as background scenery
    SmbPla (Engine);
    SmbAndA (Engine, 0xc0);
    Engine->c = 0;
    SmbRolA (Engine); // rotate bits over to LSBs
    SmbRolA (Engine);
    SmbRolA (Engine);
    SmbCompare (Engine, SmbGetA (Engine), 0x3); // if set to 3, store here
    if (!Engine->z)
        goto StoreStyle; // and nullify other value
    SmbWriteByteRaw (Engine, CloudTypeOverride, SmbGetA (Engine)); // otherwise store value in other place
    SmbSetA (Engine, 0x00);

StoreStyle:
    SmbWriteByteRaw (Engine, AreaStyle, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, AreaDataLow)); // increment area data address by 2 bytes
    Engine->c = 0;
    SmbAdcA (Engine, 0x02);
    SmbWriteByteRaw (Engine, AreaDataLow, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, AreaDataHigh));
    SmbAdcA (Engine, 0x00);
    SmbWriteByteRaw (Engine, AreaDataHigh, SmbGetA (Engine));
    goto Return;

//------------------------------------------------------------------------

GameMode:
    SmbSetA (Engine, SmbPeek (Engine, OperMode_Task));
    switch (SmbGetA (Engine))
    {
    case 0:
        goto InitializeArea;
    case 1:
        goto ScreenRoutines;
    case 2:
        goto SecondaryGameSetup;
    case 3:
        goto GameCoreRoutine;
    }

GameCoreRoutine:
    SmbSetX (Engine, SmbPeek (Engine, CurrentPlayer)); // get which player is on the screen
    SmbSetA (Engine, SmbPeek (Engine, SavedJoypadBits + SmbGetX (Engine))); // use appropriate player's controller bits
    SmbWriteByteRaw (Engine, SavedJoypadBits, SmbGetA (Engine)); // as the master controller bits
    JSR (Engine, GameRoutines, 125); // execute one of many possible subs
    SmbSetA (Engine, SmbPeek (Engine, OperMode_Task)); // check major task of operating mode
    SmbCompare (Engine, SmbGetA (Engine), 0x03); // if we are supposed to be here,
    if (Engine->c)
        goto GameEngine; // branch to the game engine itself
    goto Return;

//------------------------------------------------------------------------

GameEngine:
    JSR (Engine, ProcFireball_Bubble, 126); // process fireballs and air bubbles
    SmbSetX (Engine, 0x00);

ProcELoop: // put incremented offset in X as enemy object offset
    SmbWriteByteRaw (Engine, ObjectOffset, SmbGetX (Engine));
    JSR (Engine, EnemiesAndLoopsCore, 127); // process enemy objects
    JSR (Engine, FloateyNumbersRoutine, 128); // process floatey numbers
    SmbSetX (Engine, SmbGetX (Engine) + 1);
    SmbCompare (Engine, SmbGetX (Engine), 0x06); // do these two subroutines until the whole buffer is done
    if (!Engine->z)
        goto ProcELoop;
    JSR (Engine, GetPlayerOffscreenBits, 129); // get offscreen bits for player object
    JSR (Engine, RelativePlayerPosition, 130); // get relative coordinates for player object
    JSR (Engine, PlayerGfxHandler, 131); // draw the player
    JSR (Engine, BlockObjMT_Updater, 132); // replace block objects with metatiles if necessary
    SmbSetX (Engine, 0x01);
    SmbWriteByteRaw (Engine, ObjectOffset, SmbGetX (Engine)); // set offset for second
    JSR (Engine, BlockObjectsCore, 133); // process second block object
    SmbSetX (Engine, SmbGetX (Engine) - 1);
    SmbWriteByteRaw (Engine, ObjectOffset, SmbGetX (Engine)); // set offset for first
    JSR (Engine, BlockObjectsCore, 134); // process first block object
    JSR (Engine, MiscObjectsCore, 135); // process misc objects (hammer, jumping coins)
    JSR (Engine, ProcessCannons, 136); // process bullet bill cannons
    JSR (Engine, ProcessWhirlpools, 137); // process whirlpools
    JSR (Engine, FlagpoleRoutine, 138); // process the flagpole
    JSR (Engine, RunGameTimer, 139); // count down the game timer
    JSR (Engine, ColorRotation, 140); // cycle one of the background colors
    SmbSetA (Engine, SmbPeek (Engine, Player_Y_HighPos));
    SmbCompare (Engine, SmbGetA (Engine), 0x02); // if player is below the screen, don't bother with the music
    if (!Engine->n)
        goto NoChgMus;
    SmbSetA (Engine, SmbPeek (Engine, StarInvincibleTimer)); // if star mario invincibility timer at zero,
    if (Engine->z)
        goto ClrPlrPal; // skip this part
    SmbCompare (Engine, SmbGetA (Engine), 0x04);
    if (!Engine->z)
        goto NoChgMus; // if not yet at a certain point, continue
    SmbSetA (Engine, SmbPeek (Engine, IntervalTimerControl)); // if interval timer not yet expired,
    if (!Engine->z)
        goto NoChgMus; // branch ahead, don't bother with the music
    JSR (Engine, GetAreaMusic, 141); // to re-attain appropriate level music

NoChgMus: // get invincibility timer
    SmbSetY (Engine, SmbPeek (Engine, StarInvincibleTimer));
    SmbSetA (Engine, SmbPeek (Engine, FrameCounter)); // get frame counter
    SmbCompare (Engine, SmbGetY (Engine), 0x08); // if timer still above certain point,
    if (Engine->c)
        goto CycleTwo; // branch to cycle player's palette quickly
    SmbShrA (Engine, 1); // otherwise, divide by 8 to cycle every eighth frame
    SmbShrA (Engine, 1);

CycleTwo: // if branched here, divide by 2 to cycle every other frame
    SmbShrA (Engine, 1);
    JSR (Engine, CyclePlayerPalette, 142); // do sub to cycle the palette (note: shares fire flower code)
    goto SaveAB; // then skip this sub to finish up the game engine

ClrPlrPal: // do sub to clear player's palette bits in attributes
    JSR (Engine, ResetPalStar, 143);

SaveAB: // save current A and B button
    SmbSetA (Engine, SmbPeek (Engine, A_B_Buttons));
    SmbWriteByteRaw (Engine, PreviousA_B_Buttons, SmbGetA (Engine)); // into temp variable to be used on next frame
    SmbSetA (Engine, 0x00);
    SmbWriteByteRaw (Engine, Left_Right_Buttons, SmbGetA (Engine)); // nullify left and right buttons temp variable

UpdScrollVar:
    SmbSetA (Engine, SmbPeek (Engine, VRAM_Buffer_AddrCtrl));
    SmbCompare (Engine, SmbGetA (Engine), 0x06); // if vram address controller set to 6 (one of two $0341s)
    if (Engine->z)
        goto ExitEng; // then branch to leave
    SmbSetA (Engine, SmbPeek (Engine, AreaParserTaskNum)); // otherwise check number of tasks
    if (!Engine->z)
        goto RunParser;
    SmbSetA (Engine, SmbPeek (Engine, ScrollThirtyTwo)); // get horizontal scroll in 0-31 or $00-$20 range
    SmbCompare (Engine, SmbGetA (Engine), 0x20); // check to see if exceeded $21
    if (Engine->n)
        goto ExitEng; // branch to leave if not
    SmbSetA (Engine, SmbPeek (Engine, ScrollThirtyTwo));
    SmbSbcA (Engine, 0x20); // otherwise subtract $20 to set appropriately
    SmbWriteByteRaw (Engine, ScrollThirtyTwo, SmbGetA (Engine)); // and store
    SmbSetA (Engine, 0x00); // reset vram buffer offset used in conjunction with
    SmbWriteByteRaw (Engine, VRAM_Buffer2_Offset, SmbGetA (Engine)); // level graphics buffer at $0341-$035f

RunParser: // update the name table with more level graphics
    JSR (Engine, AreaParserTaskHandler, 144);

ExitEng: // and after all that, we're finally done!
    goto Return;

//------------------------------------------------------------------------

ScrollHandler:
    SmbSetA (Engine, SmbPeek (Engine, Player_X_Scroll)); // load value saved here
    Engine->c = 0;
    SmbAdcA (Engine, M(Platform_X_Scroll)); // add value used by left/right platforms
    SmbWriteByteRaw (Engine, Player_X_Scroll, SmbGetA (Engine)); // save as new value here to impose force on scroll
    SmbSetA (Engine, SmbPeek (Engine, ScrollLock)); // check scroll lock flag
    if (!Engine->z)
        goto InitScrlAmt; // skip a bunch of code here if set
    SmbSetA (Engine, SmbPeek (Engine, Player_Pos_ForScroll));
    SmbCompare (Engine, SmbGetA (Engine), 0x50); // check player's horizontal screen position
    if (!Engine->c)
        goto InitScrlAmt; // if less than 80 pixels to the right, branch
    SmbSetA (Engine, SmbPeek (Engine, SideCollisionTimer)); // if timer related to player's side collision
    if (!Engine->z)
        goto InitScrlAmt; // not expired, branch
    SmbSetY (Engine, SmbPeek (Engine, Player_X_Scroll)); // get value and decrement by one
    SmbSetY (Engine, SmbGetY (Engine) - 1); // if value originally set to zero or otherwise
    if (Engine->n)
        goto InitScrlAmt; // negative for left movement, branch
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbCompare (Engine, SmbGetY (Engine), 0x02); // if value $01, branch and do not decrement
    if (!Engine->c)
        goto ChkNearMid;
    SmbSetY (Engine, SmbGetY (Engine) - 1); // otherwise decrement by one

ChkNearMid:
    SmbSetA (Engine, SmbPeek (Engine, Player_Pos_ForScroll));
    SmbCompare (Engine, SmbGetA (Engine), 0x70); // check player's horizontal screen position
    if (!Engine->c)
        goto ScrollScreen; // if less than 112 pixels to the right, branch
    SmbSetY (Engine, SmbPeek (Engine, Player_X_Scroll)); // otherwise get original value undecremented

ScrollScreen:
    SmbSetA (Engine, SmbGetY (Engine));
    SmbWriteByteRaw (Engine, ScrollAmount, SmbGetA (Engine)); // save value here
    Engine->c = 0;
    SmbAdcA (Engine, M(ScrollThirtyTwo)); // add to value already set here
    SmbWriteByteRaw (Engine, ScrollThirtyTwo, SmbGetA (Engine)); // save as new value here
    SmbSetA (Engine, SmbGetY (Engine));
    Engine->c = 0;
    SmbAdcA (Engine, M(ScreenLeft_X_Pos)); // add to left side coordinate
    SmbWriteByteRaw (Engine, ScreenLeft_X_Pos, SmbGetA (Engine)); // save as new left side coordinate
    SmbWriteByteRaw (Engine, HorizontalScroll, SmbGetA (Engine)); // save here also
    SmbSetA (Engine, SmbPeek (Engine, ScreenLeft_PageLoc));
    SmbAdcA (Engine, 0x00); // add carry to page location for left
    SmbWriteByteRaw (Engine, ScreenLeft_PageLoc, SmbGetA (Engine)); // side of the screen
    SmbAndA (Engine, 0x01); // get LSB of page location
    SmbWriteByteRaw (Engine, 0x00, SmbGetA (Engine)); // save as temp variable for PPU register 1 mirror
    SmbSetA (Engine, SmbPeek (Engine, Mirror_PPU_CTRL_REG1)); // get PPU register 1 mirror
    SmbAndA (Engine, 0xfe); // save all bits except d0
    SmbOraA (Engine, M(0x00)); // get saved bit here and save in PPU register 1
    SmbWriteByteRaw (Engine, Mirror_PPU_CTRL_REG1, SmbGetA (Engine)); // mirror to be used to set name table later
    JSR (Engine, GetScreenPosition, 145); // figure out where the right side is
    SmbSetA (Engine, 0x08);
    SmbWriteByteRaw (Engine, ScrollIntervalTimer, SmbGetA (Engine)); // set scroll timer (residual, not used elsewhere)
    goto ChkPOffscr; // skip this part

InitScrlAmt:
    SmbSetA (Engine, 0x00);
    SmbWriteByteRaw (Engine, ScrollAmount, SmbGetA (Engine)); // initialize value here

ChkPOffscr: // set X for player offset
    SmbSetX (Engine, 0x00);
    JSR (Engine, GetXOffscreenBits, 146); // get horizontal offscreen bits for player
    SmbWriteByteRaw (Engine, 0x00, SmbGetA (Engine)); // save them here
    SmbSetY (Engine, 0x00); // load default offset (left side)
    SmbShlA (Engine, 1); // if d7 of offscreen bits are set,
    if (Engine->c)
        goto KeepOnscr; // branch with default offset
    SmbSetY (Engine, SmbGetY (Engine) + 1); // otherwise use different offset (right side)
    SmbSetA (Engine, SmbPeek (Engine, 0x00));
    SmbAndA (Engine, 0x20); // check offscreen bits for d5 set
    if (Engine->z)
        goto InitPlatScrl; // if not set, branch ahead of this part

KeepOnscr: // get left or right side coordinate based on offset
    SmbSetA (Engine, SmbPeek (Engine, ScreenEdge_X_Pos + SmbGetY (Engine)));
    Engine->c = 1;
    SmbSbcA (Engine, M(X_SubtracterData + SmbGetY (Engine))); // subtract amount based on offset
    SmbWriteByteRaw (Engine, Player_X_Position, SmbGetA (Engine)); // store as player position to prevent movement further
    SmbSetA (Engine, SmbPeek (Engine, ScreenEdge_PageLoc + SmbGetY (Engine))); // get left or right page location based on offset
    SmbSbcA (Engine, 0x00); // subtract borrow
    SmbWriteByteRaw (Engine, Player_PageLoc, SmbGetA (Engine)); // save as player's page location
    SmbSetA (Engine, SmbPeek (Engine, Left_Right_Buttons)); // check saved controller bits
    SmbCompare (Engine, SmbGetA (Engine), M(OffscrJoypadBitsData + SmbGetY (Engine))); // against bits based on offset
    if (Engine->z)
        goto InitPlatScrl; // if not equal, branch
    SmbSetA (Engine, 0x00);
    SmbWriteByteRaw (Engine, Player_X_Speed, SmbGetA (Engine)); // otherwise nullify horizontal speed of player

InitPlatScrl: // nullify platform force imposed on scroll
    SmbSetA (Engine, 0x00);
    SmbWriteByteRaw (Engine, Platform_X_Scroll, SmbGetA (Engine));
    goto Return;

//------------------------------------------------------------------------

GetScreenPosition:
    SmbSetA (Engine, SmbPeek (Engine, ScreenLeft_X_Pos)); // get coordinate of screen's left boundary
    Engine->c = 0;
    SmbAdcA (Engine, 0xff); // add 255 pixels
    SmbWriteByteRaw (Engine, ScreenRight_X_Pos, SmbGetA (Engine)); // store as coordinate of screen's right boundary
    SmbSetA (Engine, SmbPeek (Engine, ScreenLeft_PageLoc)); // get page number where left boundary is
    SmbAdcA (Engine, 0x00); // add carry from before
    SmbWriteByteRaw (Engine, ScreenRight_PageLoc, SmbGetA (Engine)); // store as page number where right boundary is
    goto Return;

//------------------------------------------------------------------------

GameRoutines:
    SmbSetA (Engine, SmbPeek (Engine, GameEngineSubroutine)); // run routine based on number (a few of these routines are   
    switch (SmbGetA (Engine))
    {
    case 0:
        goto Entrance_GameTimerSetup;
    case 1:
        goto Vine_AutoClimb;
    case 2:
        goto SideExitPipeEntry;
    case 3:
        goto VerticalPipeEntry;
    case 4:
        goto FlagpoleSlide;
    case 5:
        goto PlayerEndLevel;
    case 6:
        goto PlayerLoseLife;
    case 7:
        goto PlayerEntrance;
    case 8:
        goto PlayerCtrlRoutine;
    case 9:
        goto PlayerChangeSize;
    case 10:
        goto PlayerInjuryBlink;
    case 11:
        goto PlayerDeath;
    case 12:
        goto PlayerFireFlower;
    } // merely placeholders as conditions for other routines)

PlayerEntrance:
    SmbSetA (Engine, SmbPeek (Engine, AltEntranceControl)); // check for mode of alternate entry
    SmbCompare (Engine, SmbGetA (Engine), 0x02);
    if (Engine->z)
        goto EntrMode2; // if found, branch to enter from pipe or with vine
    SmbSetA (Engine, 0x00);
    SmbSetY (Engine, SmbPeek (Engine, Player_Y_Position)); // if vertical position above a certain
    SmbCompare (Engine, SmbGetY (Engine), 0x30); // point, nullify controller bits and continue
    if (!Engine->c)
        goto AutoControlPlayer; // with player movement code, do not return
    SmbSetA (Engine, SmbPeek (Engine, PlayerEntranceCtrl)); // check player entry bits from header
    SmbCompare (Engine, SmbGetA (Engine), 0x06);
    if (Engine->z)
        goto ChkBehPipe; // if set to 6 or 7, execute pipe intro code
    SmbCompare (Engine, SmbGetA (Engine), 0x07); // otherwise branch to normal entry
    if (!Engine->z)
        goto PlayerRdy;

ChkBehPipe: // check for sprite attributes
    SmbSetA (Engine, SmbPeek (Engine, Player_SprAttrib));
    if (!Engine->z)
        goto IntroEntr; // branch if found
    SmbSetA (Engine, 0x01);
    goto AutoControlPlayer; // force player to walk to the right

IntroEntr: // execute sub to move player to the right
    JSR (Engine, EnterSidePipe, 147);
    SmbDecMem (Engine, ChangeAreaTimer); // decrement timer for change of area
    if (!Engine->z)
        goto ExitEntr; // branch to exit if not yet expired
    SmbIncMem (Engine, DisableIntermediate); // set flag to skip world and lives display
    goto NextArea; // jump to increment to next area and set modes

EntrMode2: // if controller override bits set here,
    SmbSetA (Engine, SmbPeek (Engine, JoypadOverride));
    if (!Engine->z)
        goto VineEntr; // branch to enter with vine
    SmbSetA (Engine, 0xff); // otherwise, set value here then execute sub
    JSR (Engine, MovePlayerYAxis, 148); // to move player upwards (note $ff = -1)
    SmbSetA (Engine, SmbPeek (Engine, Player_Y_Position)); // check to see if player is at a specific coordinate
    SmbCompare (Engine, SmbGetA (Engine), 0x91); // if player risen to a certain point (this requires pipes
    if (!Engine->c)
        goto PlayerRdy; // to be at specific height to look/function right) branch
    goto Return; // to the last part, otherwise leave

//------------------------------------------------------------------------

VineEntr:
    SmbSetA (Engine, SmbPeek (Engine, VineHeight));
    SmbCompare (Engine, SmbGetA (Engine), 0x60); // check vine height
    if (!Engine->z)
        goto ExitEntr; // if vine not yet reached maximum height, branch to leave
    SmbSetA (Engine, SmbPeek (Engine, Player_Y_Position)); // get player's vertical coordinate
    SmbCompare (Engine, SmbGetA (Engine), 0x99); // check player's vertical coordinate against preset value
    SmbSetY (Engine, 0x00); // load default values to be written to 
    SmbSetA (Engine, 0x01); // this value moves player to the right off the vine
    if (!Engine->c)
        goto OffVine; // if vertical coordinate < preset value, use defaults
    SmbSetA (Engine, 0x03);
    SmbWriteByteRaw (Engine, Player_State, SmbGetA (Engine)); // otherwise set player state to climbing
    SmbSetY (Engine, SmbGetY (Engine) + 1); // increment value in Y
    SmbSetA (Engine, 0x08); // set block in block buffer to cover hole, then 
    SmbWriteByteRaw (Engine, Block_Buffer_1 + 0xb4, SmbGetA (Engine)); // use same value to force player to climb

OffVine: // set collision detection disable flag
    SmbWriteByteRaw (Engine, DisableCollisionDet, SmbGetY (Engine));
    JSR (Engine, AutoControlPlayer, 149); // use contents of A to move player up or right, execute sub
    SmbSetA (Engine, SmbPeek (Engine, Player_X_Position));
    SmbCompare (Engine, SmbGetA (Engine), 0x48); // check player's horizontal position
    if (!Engine->c)
        goto ExitEntr; // if not far enough to the right, branch to leave

PlayerRdy: // set routine to be executed by game engine next frame
    SmbSetA (Engine, 0x08);
    SmbWriteByteRaw (Engine, GameEngineSubroutine, SmbGetA (Engine));
    SmbSetA (Engine, 0x01); // set to face player to the right
    SmbWriteByteRaw (Engine, PlayerFacingDir, SmbGetA (Engine));
    SmbShrA (Engine, 1); // init A
    SmbWriteByteRaw (Engine, AltEntranceControl, SmbGetA (Engine)); // init mode of entry
    SmbWriteByteRaw (Engine, DisableCollisionDet, SmbGetA (Engine)); // init collision detection disable flag
    SmbWriteByteRaw (Engine, JoypadOverride, SmbGetA (Engine)); // nullify controller override bits

ExitEntr: // leave!
    goto Return;

//------------------------------------------------------------------------

AutoControlPlayer:
    SmbWriteByteRaw (Engine, SavedJoypadBits, SmbGetA (Engine)); // override controller bits with contents of A if executing here

PlayerCtrlRoutine:
    SmbSetA (Engine, SmbPeek (Engine, GameEngineSubroutine)); // check task here
    SmbCompare (Engine, SmbGetA (Engine), 0x0b); // if certain value is set, branch to skip controller bit loading
    if (Engine->z)
        goto SizeChk;
    SmbSetA (Engine, SmbPeek (Engine, AreaType)); // are we in a water type area?
    if (!Engine->z)
        goto SaveJoyp; // if not, branch
    SmbSetY (Engine, SmbPeek (Engine, Player_Y_HighPos));
    SmbSetY (Engine, SmbGetY (Engine) - 1); // if not in vertical area between
    if (!Engine->z)
        goto DisJoyp; // status bar and bottom, branch
    SmbSetA (Engine, SmbPeek (Engine, Player_Y_Position));
    SmbCompare (Engine, SmbGetA (Engine), 0xd0); // if nearing the bottom of the screen or
    if (!Engine->c)
        goto SaveJoyp; // not in the vertical area between status bar or bottom,

DisJoyp: // disable controller bits
    SmbSetA (Engine, 0x00);
    SmbWriteByteRaw (Engine, SavedJoypadBits, SmbGetA (Engine));

SaveJoyp: // otherwise store A and B buttons in $0a
    SmbSetA (Engine, SmbPeek (Engine, SavedJoypadBits));
    SmbAndA (Engine, 0xc0);
    SmbWriteByteRaw (Engine, A_B_Buttons, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, SavedJoypadBits)); // store left and right buttons in $0c
    SmbAndA (Engine, 0x3);
    SmbWriteByteRaw (Engine, Left_Right_Buttons, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, SavedJoypadBits)); // store up and down buttons in $0b
    SmbAndA (Engine, 0xc);
    SmbWriteByteRaw (Engine, Up_Down_Buttons, SmbGetA (Engine));
    SmbAndA (Engine, 0x4); // check for pressing down
    if (Engine->z)
        goto SizeChk; // if not, branch
    SmbSetA (Engine, SmbPeek (Engine, Player_State)); // check player's state
    if (!Engine->z)
        goto SizeChk; // if not on the ground, branch
    SmbSetY (Engine, SmbPeek (Engine, Left_Right_Buttons)); // check left and right
    if (Engine->z)
        goto SizeChk; // if neither pressed, branch
    SmbSetA (Engine, 0x00);
    SmbWriteByteRaw (Engine, Left_Right_Buttons, SmbGetA (Engine)); // if pressing down while on the ground, SmbWriteByteRaw (Engine, Up_Down_Buttons, SmbGetA (Engine)); // nullify directional bits

SizeChk: // run movement subroutines
    JSR (Engine, PlayerMovementSubs, 150);
    SmbSetY (Engine, 0x01); // is player small?
    SmbSetA (Engine, SmbPeek (Engine, PlayerSize));
    if (!Engine->z)
        goto ChkMoveDir;
    SmbSetY (Engine, 0x00); // check for if crouching
    SmbSetA (Engine, SmbPeek (Engine, CrouchingFlag));
    if (Engine->z)
        goto ChkMoveDir; // if not, branch ahead
    SmbSetY (Engine, 0x02); // if big and crouching, load y with 2

ChkMoveDir: // set contents of Y as player's bounding box size control
    SmbWriteByteRaw (Engine, Player_BoundBoxCtrl, SmbGetY (Engine));
    SmbSetA (Engine, 0x01); // set moving direction to right by default
    SmbSetY (Engine, SmbPeek (Engine, Player_X_Speed)); // check player's horizontal speed
    if (Engine->z)
        goto PlayerSubs; // if not moving at all horizontally, skip this part
    if (!Engine->n)
        goto SetMoveDir; // if moving to the right, use default moving direction
    SmbShlA (Engine, 1); // otherwise change to move to the left

SetMoveDir: // set moving direction
    SmbWriteByteRaw (Engine, Player_MovingDir, SmbGetA (Engine));

PlayerSubs: // move the screen if necessary
    JSR (Engine, ScrollHandler, 151);
    JSR (Engine, GetPlayerOffscreenBits, 152); // get player's offscreen bits
    JSR (Engine, RelativePlayerPosition, 153); // get coordinates relative to the screen
    SmbSetX (Engine, 0x00); // set offset for player object
    JSR (Engine, BoundingBoxCore, 154); // get player's bounding box coordinates
    JSR (Engine, PlayerBGCollision, 155); // do collision detection and process
    SmbSetA (Engine, SmbPeek (Engine, Player_Y_Position));
    SmbCompare (Engine, SmbGetA (Engine), 0x40); // check to see if player is higher than 64th pixel
    if (!Engine->c)
        goto PlayerHole; // if so, branch ahead
    SmbSetA (Engine, SmbPeek (Engine, GameEngineSubroutine));
    SmbCompare (Engine, SmbGetA (Engine), 0x05); // if running end-of-level routine, branch ahead
    if (Engine->z)
        goto PlayerHole;
    SmbCompare (Engine, SmbGetA (Engine), 0x07); // if running player entrance routine, branch ahead
    if (Engine->z)
        goto PlayerHole;
    SmbCompare (Engine, SmbGetA (Engine), 0x04); // if running routines $00-$03, branch ahead
    if (!Engine->c)
        goto PlayerHole;
    SmbSetA (Engine, SmbPeek (Engine, Player_SprAttrib));
    SmbAndA (Engine, 0xdf); // otherwise nullify player's
    SmbWriteByteRaw (Engine, Player_SprAttrib, SmbGetA (Engine)); // background priority flag

PlayerHole: // check player's vertical high byte
    SmbSetA (Engine, SmbPeek (Engine, Player_Y_HighPos));
    SmbCompare (Engine, SmbGetA (Engine), 0x02); // for below the screen
    if (Engine->n)
        goto ExitCtrl; // branch to leave if not that far down
    SmbSetX (Engine, 0x01);
    SmbWriteByteRaw (Engine, ScrollLock, SmbGetX (Engine)); // set scroll lock
    SmbSetY (Engine, 0x04);
    SmbWriteByteRaw (Engine, 0x07, SmbGetY (Engine)); // set value here
    SmbSetX (Engine, 0x00); // use X as flag, and clear for cloud level
    SmbSetY (Engine, SmbPeek (Engine, GameTimerExpiredFlag)); // check game timer expiration flag
    if (!Engine->z)
        goto HoleDie; // if set, branch
    SmbSetY (Engine, SmbPeek (Engine, CloudTypeOverride)); // check for cloud type override
    if (!Engine->z)
        goto ChkHoleX; // skip to last part if found

HoleDie: // set flag in X for player death
    SmbSetX (Engine, SmbGetX (Engine) + 1);
    SmbSetY (Engine, SmbPeek (Engine, GameEngineSubroutine));
    SmbCompare (Engine, SmbGetY (Engine), 0x0b); // check for some other routine running
    if (Engine->z)
        goto ChkHoleX; // if so, branch ahead
    SmbSetY (Engine, SmbPeek (Engine, DeathMusicLoaded)); // check value here
    if (!Engine->z)
        goto HoleBottom; // if already set, branch to next part
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbWriteByteRaw (Engine, EventMusicQueue, SmbGetY (Engine)); // otherwise play death music
    SmbWriteByteRaw (Engine, DeathMusicLoaded, SmbGetY (Engine)); // and set value here

HoleBottom:
    SmbSetY (Engine, 0x06);
    SmbWriteByteRaw (Engine, 0x07, SmbGetY (Engine)); // change value here

ChkHoleX: // compare vertical high byte with value set here
    SmbCompare (Engine, SmbGetA (Engine), M(0x07));
    if (Engine->n)
        goto ExitCtrl; // if less, branch to leave
    SmbSetX (Engine, SmbGetX (Engine) - 1); // otherwise decrement flag in X
    if (Engine->n)
        goto CloudExit; // if flag was clear, branch to set modes and other values
    SmbSetY (Engine, SmbPeek (Engine, EventMusicBuffer)); // check to see if music is still playing
    if (!Engine->z)
        goto ExitCtrl; // branch to leave if so
    SmbSetA (Engine, 0x06); // otherwise set to run lose life routine
    SmbWriteByteRaw (Engine, GameEngineSubroutine, SmbGetA (Engine)); // on next frame

ExitCtrl: // leave
    goto Return;

//------------------------------------------------------------------------

CloudExit:
    SmbSetA (Engine, 0x00);
    SmbWriteByteRaw (Engine, JoypadOverride, SmbGetA (Engine)); // clear controller override bits if any are set
    JSR (Engine, SetEntr, 156); // do sub to set secondary mode
    SmbIncMem (Engine, AltEntranceControl); // set mode of entry to 3
    goto Return;

//------------------------------------------------------------------------

Vine_AutoClimb:
    SmbSetA (Engine, SmbPeek (Engine, Player_Y_HighPos)); // check to see whether player reached position
    if (!Engine->z)
        goto AutoClimb; // above the status bar yet and if so, set modes
    SmbSetA (Engine, SmbPeek (Engine, Player_Y_Position));
    SmbCompare (Engine, SmbGetA (Engine), 0xe4);
    if (!Engine->c)
        goto SetEntr;

AutoClimb: // set controller bits override to up
    SmbSetA (Engine, 0x8);
    SmbWriteByteRaw (Engine, JoypadOverride, SmbGetA (Engine));
    SmbSetY (Engine, 0x03); // set player state to climbing
    SmbWriteByteRaw (Engine, Player_State, SmbGetY (Engine));
    goto AutoControlPlayer;

SetEntr: // set starting position to override
    SmbSetA (Engine, 0x02);
    SmbWriteByteRaw (Engine, AltEntranceControl, SmbGetA (Engine));
    goto ChgAreaMode; // set modes

VerticalPipeEntry:
    SmbSetA (Engine, 0x01); // set 1 as movement amount
    JSR (Engine, MovePlayerYAxis, 157); // do sub to move player downwards
    JSR (Engine, ScrollHandler, 158); // do sub to scroll screen with saved force if necessary
    SmbSetY (Engine, 0x00); // load default mode of entry
    SmbSetA (Engine, SmbPeek (Engine, WarpZoneControl)); // check warp zone control variable/flag
    if (!Engine->z)
        goto ChgAreaPipe; // if set, branch to use mode 0
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbSetA (Engine, SmbPeek (Engine, AreaType)); // check for castle level type
    SmbCompare (Engine, SmbGetA (Engine), 0x03);
    if (!Engine->z)
        goto ChgAreaPipe; // if not castle type level, use mode 1
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    goto ChgAreaPipe; // otherwise use mode 2

MovePlayerYAxis:
    Engine->c = 0;
    SmbAdcA (Engine, M(Player_Y_Position)); // add contents of A to player position
    SmbWriteByteRaw (Engine, Player_Y_Position, SmbGetA (Engine));
    goto Return;

//------------------------------------------------------------------------

SideExitPipeEntry:
    JSR (Engine, EnterSidePipe, 159); // execute sub to move player to the right
    SmbSetY (Engine, 0x02);

ChgAreaPipe: // decrement timer for change of area
    SmbDecMem (Engine, ChangeAreaTimer);
    if (!Engine->z)
        goto ExitCAPipe;
    SmbWriteByteRaw (Engine, AltEntranceControl, SmbGetY (Engine)); // when timer expires set mode of alternate entry

ChgAreaMode: // set flag to disable screen output
    SmbIncMem (Engine, DisableScreenFlag);
    SmbSetA (Engine, 0x00);
    SmbWriteByteRaw (Engine, OperMode_Task, SmbGetA (Engine)); // set secondary mode of operation
    SmbWriteByteRaw (Engine, Sprite0HitDetectFlag, SmbGetA (Engine)); // disable sprite 0 check

ExitCAPipe: // leave
    goto Return;

//------------------------------------------------------------------------

EnterSidePipe:
    SmbSetA (Engine, 0x08); // set player's horizontal speed
    SmbWriteByteRaw (Engine, Player_X_Speed, SmbGetA (Engine));
    SmbSetY (Engine, 0x01); // set controller right button by default
    SmbSetA (Engine, SmbPeek (Engine, Player_X_Position)); // mask out higher nybble of player's
    SmbAndA (Engine, 0xf); // horizontal position
    if (!Engine->z)
        goto RightPipe;
    SmbWriteByteRaw (Engine, Player_X_Speed, SmbGetA (Engine)); // if lower nybble = 0, set as horizontal speed
    SmbSetY (Engine, SmbGetA (Engine)); // and nullify controller bit override here

RightPipe: // use contents of Y to
    SmbSetA (Engine, SmbGetY (Engine));
    JSR (Engine, AutoControlPlayer, 160); // execute player control routine with ctrl bits nulled
    goto Return;

//------------------------------------------------------------------------

PlayerChangeSize:
    SmbSetA (Engine, SmbPeek (Engine, TimerControl)); // check master timer control
    SmbCompare (Engine, SmbGetA (Engine), 0xf8); // for specific moment in time
    if (!Engine->z)
        goto EndChgSize; // branch if before or after that point
    goto InitChangeSize; // otherwise run code to get growing/shrinking going

EndChgSize: // check again for another specific moment
    SmbCompare (Engine, SmbGetA (Engine), 0xc4);
    if (!Engine->z)
        goto ExitChgSize; // and branch to leave if before or after that point
    JSR (Engine, DonePlayerTask, 161); // otherwise do sub to init timer control and set routine

ExitChgSize: // and then leave
    goto Return;

//------------------------------------------------------------------------

PlayerInjuryBlink:
    SmbSetA (Engine, SmbPeek (Engine, TimerControl)); // check master timer control
    SmbCompare (Engine, SmbGetA (Engine), 0xf0); // for specific moment in time
    if (Engine->c)
        goto ExitBlink; // branch if before that point
    SmbCompare (Engine, SmbGetA (Engine), 0xc8); // check again for another specific point
    if (Engine->z)
        goto DonePlayerTask; // branch if at that point, and not before or after
    goto PlayerCtrlRoutine; // otherwise run player control routine

ExitBlink: // do unconditional branch to leave
    if (!Engine->z)
        goto ExitBoth;

InitChangeSize:
    SmbSetY (Engine, SmbPeek (Engine, PlayerChangeSizeFlag)); // if growing/shrinking flag already set
    if (!Engine->z)
        goto ExitBoth; // then branch to leave
    SmbWriteByteRaw (Engine, PlayerAnimCtrl, SmbGetY (Engine)); // otherwise initialize player's animation frame control
    SmbIncMem (Engine, PlayerChangeSizeFlag); // set growing/shrinking flag
    SmbSetA (Engine, SmbPeek (Engine, PlayerSize));
    SmbEorA (Engine, 0x01); // invert player's size
    SmbWriteByteRaw (Engine, PlayerSize, SmbGetA (Engine));

ExitBoth: // leave
    goto Return;

//------------------------------------------------------------------------

PlayerDeath:
    SmbSetA (Engine, SmbPeek (Engine, TimerControl)); // check master timer control
    SmbCompare (Engine, SmbGetA (Engine), 0xf0); // for specific moment in time
    if (Engine->c)
        goto ExitDeath; // branch to leave if before that point
    goto PlayerCtrlRoutine; // otherwise run player control routine

DonePlayerTask:
    SmbSetA (Engine, 0x00);
    SmbWriteByteRaw (Engine, TimerControl, SmbGetA (Engine)); // initialize master timer control to continue timers
    SmbSetA (Engine, 0x08);
    SmbWriteByteRaw (Engine, GameEngineSubroutine, SmbGetA (Engine)); // set player control routine to run next frame
    goto Return; // leave

//------------------------------------------------------------------------

PlayerFireFlower:
    SmbSetA (Engine, SmbPeek (Engine, TimerControl)); // check master timer control
    SmbCompare (Engine, SmbGetA (Engine), 0xc0); // for specific moment in time
    if (Engine->z)
        goto ResetPalFireFlower; // branch if at moment, not before or after
    SmbSetA (Engine, SmbPeek (Engine, FrameCounter)); // get frame counter
    SmbShrA (Engine, 1);
    SmbShrA (Engine, 1); // divide by four to change every four frames

CyclePlayerPalette:
    SmbAndA (Engine, 0x03); // mask out all but d1-d0 (previously d3-d2)
    SmbWriteByteRaw (Engine, 0x00, SmbGetA (Engine)); // store result here to use as palette bits
    SmbSetA (Engine, SmbPeek (Engine, Player_SprAttrib)); // get player attributes
    SmbAndA (Engine, 0xfc); // save any other bits but palette bits
    SmbOraA (Engine, M(0x00)); // add palette bits
    SmbWriteByteRaw (Engine, Player_SprAttrib, SmbGetA (Engine)); // store as new player attributes
    goto Return; // and leave

//------------------------------------------------------------------------

ResetPalFireFlower:
    JSR (Engine, DonePlayerTask, 162); // do sub to init timer control and run player control routine

ResetPalStar:
    SmbSetA (Engine, SmbPeek (Engine, Player_SprAttrib)); // get player attributes
    SmbAndA (Engine, 0xfc); // mask out palette bits to force palette 0
    SmbWriteByteRaw (Engine, Player_SprAttrib, SmbGetA (Engine)); // store as new player attributes
    goto Return; // and leave

//------------------------------------------------------------------------

ExitDeath:
    goto Return; // leave from death routine

//------------------------------------------------------------------------

FlagpoleSlide:
    SmbSetA (Engine, SmbPeek (Engine, Enemy_ID + 5)); // check special use enemy slot
    SmbCompare (Engine, SmbGetA (Engine), FlagpoleFlagObject); // for flagpole flag object
    if (!Engine->z)
        goto NoFPObj; // if not found, branch to something residual
    SmbSetA (Engine, SmbPeek (Engine, FlagpoleSoundQueue)); // load flagpole sound
    SmbWriteByteRaw (Engine, Square1SoundQueue, SmbGetA (Engine)); // into square 1's sfx queue
    SmbSetA (Engine, 0x00);
    SmbWriteByteRaw (Engine, FlagpoleSoundQueue, SmbGetA (Engine)); // init flagpole sound queue
    SmbSetY (Engine, SmbPeek (Engine, Player_Y_Position));
    SmbCompare (Engine, SmbGetY (Engine), 0x9e); // check to see if player has slid down
    if (Engine->c)
        goto SlidePlayer; // far enough, and if so, branch with no controller bits set
    SmbSetA (Engine, 0x04); // otherwise force player to climb down (to slide)

SlidePlayer: // jump to player control routine
    goto AutoControlPlayer;

NoFPObj: // increment to next routine (this may
    SmbIncMem (Engine, GameEngineSubroutine);
    goto Return; // be residual code)

//------------------------------------------------------------------------

PlayerEndLevel:
    SmbSetA (Engine, 0x01); // force player to walk to the right
    JSR (Engine, AutoControlPlayer, 163);
    SmbSetA (Engine, SmbPeek (Engine, Player_Y_Position)); // check player's vertical position
    SmbCompare (Engine, SmbGetA (Engine), 0xae);
    if (!Engine->c)
        goto ChkStop; // if player is not yet off the flagpole, skip this part
    SmbSetA (Engine, SmbPeek (Engine, ScrollLock)); // if scroll lock not set, branch ahead to next part
    if (Engine->z)
        goto ChkStop; // because we only need to do this part once
    SmbSetA (Engine, EndOfLevelMusic);
    SmbWriteByteRaw (Engine, EventMusicQueue, SmbGetA (Engine)); // load win level music in event music queue
    SmbSetA (Engine, 0x00);
    SmbWriteByteRaw (Engine, ScrollLock, SmbGetA (Engine)); // turn off scroll lock to skip this part later

ChkStop: // get player collision bits
    SmbSetA (Engine, SmbPeek (Engine, Player_CollisionBits));
    SmbShrA (Engine, 1); // check for d0 set
    if (Engine->c)
        goto RdyNextA; // if d0 set, skip to next part
    SmbSetA (Engine, SmbPeek (Engine, StarFlagTaskControl)); // if star flag task control already set,
    if (!Engine->z)
        goto InCastle; // go ahead with the rest of the code
    SmbIncMem (Engine, StarFlagTaskControl); // otherwise set task control now (this gets ball rolling!)

InCastle: // set player's background priority bit to
    SmbSetA (Engine, 0x20);
    SmbWriteByteRaw (Engine, Player_SprAttrib, SmbGetA (Engine)); // give illusion of being inside the castle

RdyNextA:
    SmbSetA (Engine, SmbPeek (Engine, StarFlagTaskControl));
    SmbCompare (Engine, SmbGetA (Engine), 0x05); // if star flag task control not yet set
    if (!Engine->z)
        goto ExitNA; // beyond last valid task number, branch to leave
    SmbIncMem (Engine, LevelNumber); // increment level number used for game logic
    SmbSetA (Engine, SmbPeek (Engine, LevelNumber));
    SmbCompare (Engine, SmbGetA (Engine), 0x03); // check to see if we have yet reached level -4
    if (!Engine->z)
        goto NextArea; // and skip this last part here if not
    SmbSetY (Engine, SmbPeek (Engine, WorldNumber)); // get world number as offset
    SmbSetA (Engine, SmbPeek (Engine, CoinTallyFor1Ups)); // check third area coin tally for bonus 1-ups
    SmbCompare (Engine, SmbGetA (Engine), M(Hidden1UpCoinAmts + SmbGetY (Engine))); // against minimum value, if player has not collected
    if (!Engine->c)
        goto NextArea; // at least this number of coins, leave flag clear
    SmbIncMem (Engine, Hidden1UpFlag); // otherwise set hidden 1-up box control flag

NextArea: // increment area number used for address loader
    SmbIncMem (Engine, AreaNumber);
    JSR (Engine, LoadAreaPointer, 164); // get new level pointer
    SmbIncMem (Engine, FetchNewGameTimerFlag); // set flag to load new game timer
    JSR (Engine, ChgAreaMode, 165); // do sub to set secondary mode, disable screen and sprite 0
    SmbWriteByteRaw (Engine, HalfwayPage, SmbGetA (Engine)); // reset halfway page to 0 (beginning)
    SmbSetA (Engine, Silence);
    SmbWriteByteRaw (Engine, EventMusicQueue, SmbGetA (Engine)); // silence music and leave

ExitNA:
    goto Return;

//------------------------------------------------------------------------

PlayerMovementSubs:
    SmbSetA (Engine, 0x00); // set A to init crouch flag by default
    SmbSetY (Engine, SmbPeek (Engine, PlayerSize)); // is player small?
    if (!Engine->z)
        goto SetCrouch; // if so, branch
    SmbSetA (Engine, SmbPeek (Engine, Player_State)); // check state of player
    if (!Engine->z)
        goto ProcMove; // if not on the ground, branch
    SmbSetA (Engine, SmbPeek (Engine, Up_Down_Buttons)); // load controller bits for up and down
    SmbAndA (Engine, 0x4); // single out bit for down button

SetCrouch: // store value in crouch flag
    SmbWriteByteRaw (Engine, CrouchingFlag, SmbGetA (Engine));

ProcMove: // run sub related to jumping and swimming
    JSR (Engine, PlayerPhysicsSub, 166);
    SmbSetA (Engine, SmbPeek (Engine, PlayerChangeSizeFlag)); // if growing/shrinking flag set,
    if (!Engine->z)
        goto NoMoveSub; // branch to leave
    SmbSetA (Engine, SmbPeek (Engine, Player_State));
    SmbCompare (Engine, SmbGetA (Engine), 0x03); // get player state
    if (Engine->z)
        goto MoveSubs; // if climbing, branch ahead, leave timer unset
    SmbSetY (Engine, 0x18);
    SmbWriteByteRaw (Engine, ClimbSideTimer, SmbGetY (Engine)); // otherwise reset timer now

MoveSubs:
    switch (SmbGetA (Engine))
    {
    case 0:
        goto OnGroundStateSub;
    case 1:
        goto JumpSwimSub;
    case 2:
        goto FallingSub;
    case 3:
        goto ClimbingSub;
    }

NoMoveSub:
    goto Return;

//------------------------------------------------------------------------

OnGroundStateSub:
    JSR (Engine, GetPlayerAnimSpeed, 167); // do a sub to set animation frame timing
    SmbSetA (Engine, SmbPeek (Engine, Left_Right_Buttons));
    if (Engine->z)
        goto GndMove; // if left/right controller bits not set, skip instruction
    SmbWriteByteRaw (Engine, PlayerFacingDir, SmbGetA (Engine)); // otherwise set new facing direction

GndMove: // do a sub to impose friction on player's walk/run
    JSR (Engine, ImposeFriction, 168);
    JSR (Engine, MovePlayerHorizontally, 169); // do another sub to move player horizontally
    SmbWriteByteRaw (Engine, Player_X_Scroll, SmbGetA (Engine)); // set returned value as player's movement speed for scroll
    goto Return;

//------------------------------------------------------------------------

FallingSub:
    SmbSetA (Engine, SmbPeek (Engine, VerticalForceDown));
    SmbWriteByteRaw (Engine, VerticalForce, SmbGetA (Engine)); // dump vertical movement force for falling into main one
    goto LRAir; // movement force, then skip ahead to process left/right movement

JumpSwimSub:
    SmbSetY (Engine, SmbPeek (Engine, Player_Y_Speed)); // if player's vertical speed zero
    if (!Engine->n)
        goto DumpFall; // or moving downwards, branch to falling
    SmbSetA (Engine, SmbPeek (Engine, A_B_Buttons));
    SmbAndA (Engine, A_Button); // check to see if A button is being pressed
    SmbAndA (Engine, M(PreviousA_B_Buttons)); // and was pressed in previous frame
    if (!Engine->z)
        goto ProcSwim; // if so, branch elsewhere
    SmbSetA (Engine, SmbPeek (Engine, JumpOrigin_Y_Position)); // get vertical position player jumped from
    Engine->c = 1;
    SmbSbcA (Engine, M(Player_Y_Position)); // subtract current from original vertical coordinate
    SmbCompare (Engine, SmbGetA (Engine), M(DiffToHaltJump)); // compare to value set here to see if player is in mid-jump
    if (!Engine->c)
        goto ProcSwim; // or just starting to jump, if just starting, skip ahead

DumpFall: // otherwise dump falling into main fractional
    SmbSetA (Engine, SmbPeek (Engine, VerticalForceDown));
    SmbWriteByteRaw (Engine, VerticalForce, SmbGetA (Engine));

ProcSwim: // if swimming flag not set, SmbSetA (Engine, SmbPeek (Engine, SwimmingFlag));
    if (Engine->z)
        goto LRAir; // branch ahead to last part
    JSR (Engine, GetPlayerAnimSpeed, 170); // do a sub to get animation frame timing
    SmbSetA (Engine, SmbPeek (Engine, Player_Y_Position));
    SmbCompare (Engine, SmbGetA (Engine), 0x14); // check vertical position against preset value
    if (Engine->c)
        goto LRWater; // if not yet reached a certain position, branch ahead
    SmbSetA (Engine, 0x18);
    SmbWriteByteRaw (Engine, VerticalForce, SmbGetA (Engine)); // otherwise set fractional

LRWater: // check left/right controller bits (check for swimming)
    SmbSetA (Engine, SmbPeek (Engine, Left_Right_Buttons));
    if (Engine->z)
        goto LRAir; // if not pressing any, skip
    SmbWriteByteRaw (Engine, PlayerFacingDir, SmbGetA (Engine)); // otherwise set facing direction accordingly

LRAir: // check left/right controller bits (check for jumping/falling)
    SmbSetA (Engine, SmbPeek (Engine, Left_Right_Buttons));
    if (Engine->z)
        goto JSMove; // if not pressing any, skip
    JSR (Engine, ImposeFriction, 171); // otherwise process horizontal movement

JSMove: // do a sub to move player horizontally
    JSR (Engine, MovePlayerHorizontally, 172);
    SmbWriteByteRaw (Engine, Player_X_Scroll, SmbGetA (Engine)); // set player's speed here, to be used for scroll later
    SmbSetA (Engine, SmbPeek (Engine, GameEngineSubroutine));
    SmbCompare (Engine, SmbGetA (Engine), 0x0b); // check for specific routine selected
    if (!Engine->z)
        goto ExitMov1; // branch if not set to run
    SmbSetA (Engine, 0x28);
    SmbWriteByteRaw (Engine, VerticalForce, SmbGetA (Engine)); // otherwise set fractional

ExitMov1: // jump to move player vertically, then leave
    goto MovePlayerVertically;

ClimbingSub:
    SmbSetA (Engine, SmbPeek (Engine, Player_YMF_Dummy));
    Engine->c = 0; // add movement force to dummy variable
    SmbAdcA (Engine, M(Player_Y_MoveForce)); // save with carry
    SmbWriteByteRaw (Engine, Player_YMF_Dummy, SmbGetA (Engine));
    SmbSetY (Engine, 0x00); // set default adder here
    SmbSetA (Engine, SmbPeek (Engine, Player_Y_Speed)); // get player's vertical speed
    if (!Engine->n)
        goto MoveOnVine; // if not moving upwards, branch
    SmbSetY (Engine, SmbGetY (Engine) - 1); // otherwise set adder to $ff

MoveOnVine: // store adder here
    SmbWriteByteRaw (Engine, 0x00, SmbGetY (Engine));
    SmbAdcA (Engine, M(Player_Y_Position)); // add carry to player's vertical position
    SmbWriteByteRaw (Engine, Player_Y_Position, SmbGetA (Engine)); // and store to move player up or down
    SmbSetA (Engine, SmbPeek (Engine, Player_Y_HighPos));
    SmbAdcA (Engine, M(0x00)); // add carry to player's page location
    SmbWriteByteRaw (Engine, Player_Y_HighPos, SmbGetA (Engine)); // and store
    SmbSetA (Engine, SmbPeek (Engine, Left_Right_Buttons)); // compare left/right controller bits
    SmbAndA (Engine, M(Player_CollisionBits)); // to collision flag
    if (Engine->z)
        goto InitCSTimer; // if not set, skip to end
    SmbSetY (Engine, SmbPeek (Engine, ClimbSideTimer)); // otherwise check timer 
    if (!Engine->z)
        goto ExitCSub; // if timer not expired, branch to leave
    SmbSetY (Engine, 0x18);
    SmbWriteByteRaw (Engine, ClimbSideTimer, SmbGetY (Engine)); // otherwise set timer now
    SmbSetX (Engine, 0x00); // set default offset here
    SmbSetY (Engine, SmbPeek (Engine, PlayerFacingDir)); // get facing direction
    SmbShrA (Engine, 1); // move right button controller bit to carry
    if (Engine->c)
        goto ClimbFD; // if controller right pressed, branch ahead
    SmbSetX (Engine, SmbGetX (Engine) + 1);
    SmbSetX (Engine, SmbGetX (Engine) + 1); // otherwise increment offset by 2 bytes

ClimbFD: // check to see if facing right
    SmbSetY (Engine, SmbGetY (Engine) - 1);
    if (Engine->z)
        goto CSetFDir; // if so, branch, do not increment
    SmbSetX (Engine, SmbGetX (Engine) + 1); // otherwise increment by 1 byte

CSetFDir:
    SmbSetA (Engine, SmbPeek (Engine, Player_X_Position));
    Engine->c = 0; // add or subtract from player's horizontal position
    SmbAdcA (Engine, M(ClimbAdderLow + SmbGetX (Engine))); // using value here as adder and X as offset
    SmbWriteByteRaw (Engine, Player_X_Position, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, Player_PageLoc)); // add or subtract carry or borrow using value here
    SmbAdcA (Engine, M(ClimbAdderHigh + SmbGetX (Engine))); // from the player's page location
    SmbWriteByteRaw (Engine, Player_PageLoc, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, Left_Right_Buttons)); // get left/right controller bits again
    SmbEorA (Engine, 0x3); // invert them and store them while player
    SmbWriteByteRaw (Engine, PlayerFacingDir, SmbGetA (Engine)); // is on vine to face player in opposite direction

ExitCSub: // then leave
    goto Return;

//------------------------------------------------------------------------

InitCSTimer: // initialize timer here
    SmbWriteByteRaw (Engine, ClimbSideTimer, SmbGetA (Engine));
    goto Return;

//------------------------------------------------------------------------

PlayerPhysicsSub:
    SmbSetA (Engine, SmbPeek (Engine, Player_State)); // check player state
    SmbCompare (Engine, SmbGetA (Engine), 0x03);
    if (!Engine->z)
        goto CheckForJumping; // if not climbing, branch
    SmbSetY (Engine, 0x00);
    SmbSetA (Engine, SmbPeek (Engine, Up_Down_Buttons)); // get controller bits for up/down
    SmbAndA (Engine, M(Player_CollisionBits)); // check against player's collision detection bits
    if (Engine->z)
        goto ProcClimb; // if not pressing up or down, branch
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbAndA (Engine, 0x8); // check for pressing up
    if (!Engine->z)
        goto ProcClimb;
    SmbSetY (Engine, SmbGetY (Engine) + 1);

ProcClimb: // load value here
    SmbSetX (Engine, SmbPeek (Engine, Climb_Y_MForceData + SmbGetY (Engine)));
    SmbWriteByteRaw (Engine, Player_Y_MoveForce, SmbGetX (Engine)); // store as vertical movement force
    SmbSetA (Engine, 0x08); // load default animation timing
    SmbSetX (Engine, SmbPeek (Engine, Climb_Y_SpeedData + SmbGetY (Engine))); // load some other value here
    SmbWriteByteRaw (Engine, Player_Y_Speed, SmbGetX (Engine)); // store as vertical speed
    if (Engine->n)
        goto SetCAnim; // if climbing down, use default animation timing value
    SmbShrA (Engine, 1); // otherwise divide timer setting by 2

SetCAnim: // store animation timer setting and leave
    SmbWriteByteRaw (Engine, PlayerAnimTimerSet, SmbGetA (Engine));
    goto Return;

//------------------------------------------------------------------------

CheckForJumping:
    SmbSetA (Engine, SmbPeek (Engine, JumpspringAnimCtrl)); // if jumpspring animating, 
    if (!Engine->z)
        goto NoJump; // skip ahead to something else
    SmbSetA (Engine, SmbPeek (Engine, A_B_Buttons)); // check for A button press
    SmbAndA (Engine, A_Button);
    if (Engine->z)
        goto NoJump; // if not, branch to something else
    SmbAndA (Engine, M(PreviousA_B_Buttons)); // if button not pressed in previous frame, branch
    if (Engine->z)
        goto ProcJumping;

NoJump: // otherwise, jump to something else
    goto X_Physics;

ProcJumping:
    SmbSetA (Engine, SmbPeek (Engine, Player_State)); // check player state
    if (Engine->z)
        goto InitJS; // if on the ground, branch
    SmbSetA (Engine, SmbPeek (Engine, SwimmingFlag)); // if swimming flag not set, jump to do something else
    if (Engine->z)
        goto NoJump; // to prevent midair jumping, otherwise continue
    SmbSetA (Engine, SmbPeek (Engine, JumpSwimTimer)); // if jump/swim timer nonzero, branch
    if (!Engine->z)
        goto InitJS;
    SmbSetA (Engine, SmbPeek (Engine, Player_Y_Speed)); // check player's vertical speed
    if (!Engine->n)
        goto InitJS; // if player's vertical speed motionless or down, branch
    goto X_Physics; // if timer at zero and player still rising, do not swim

InitJS: // set jump/swim timer
    SmbSetA (Engine, 0x20);
    SmbWriteByteRaw (Engine, JumpSwimTimer, SmbGetA (Engine));
    SmbSetY (Engine, 0x00); // initialize vertical force and dummy variable
    SmbWriteByteRaw (Engine, Player_YMF_Dummy, SmbGetY (Engine));
    SmbWriteByteRaw (Engine, Player_Y_MoveForce, SmbGetY (Engine));
    SmbSetA (Engine, SmbPeek (Engine, Player_Y_HighPos)); // get vertical high and low bytes of jump origin
    SmbWriteByteRaw (Engine, JumpOrigin_Y_HighPos, SmbGetA (Engine)); // and store them next to each other here
    SmbSetA (Engine, SmbPeek (Engine, Player_Y_Position));
    SmbWriteByteRaw (Engine, JumpOrigin_Y_Position, SmbGetA (Engine));
    SmbSetA (Engine, 0x01); // set player state to jumping/swimming
    SmbWriteByteRaw (Engine, Player_State, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, Player_XSpeedAbsolute)); // check value related to walking/running speed
    SmbCompare (Engine, SmbGetA (Engine), 0x09);
    if (!Engine->c)
        goto ChkWtr; // branch if below certain values, increment Y
    SmbSetY (Engine, SmbGetY (Engine) + 1); // for each amount equal or exceeded
    SmbCompare (Engine, SmbGetA (Engine), 0x10);
    if (!Engine->c)
        goto ChkWtr;
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbCompare (Engine, SmbGetA (Engine), 0x19);
    if (!Engine->c)
        goto ChkWtr;
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbCompare (Engine, SmbGetA (Engine), 0x1c);
    if (!Engine->c)
        goto ChkWtr; // note that for jumping, range is 0-4 for Y
    SmbSetY (Engine, SmbGetY (Engine) + 1);

ChkWtr: // set value here (apparently always set to 1)
    SmbSetA (Engine, 0x01);
    SmbWriteByteRaw (Engine, DiffToHaltJump, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, SwimmingFlag)); // if swimming flag disabled, branch
    if (Engine->z)
        goto GetYPhy;
    SmbSetY (Engine, 0x05); // otherwise set Y to 5, range is 5-6
    SmbSetA (Engine, SmbPeek (Engine, Whirlpool_Flag)); // if whirlpool flag not set, branch
    if (Engine->z)
        goto GetYPhy;
    SmbSetY (Engine, SmbGetY (Engine) + 1); // otherwise increment to 6

GetYPhy: // store appropriate jump/swim
    SmbSetA (Engine, SmbPeek (Engine, JumpMForceData + SmbGetY (Engine)));
    SmbWriteByteRaw (Engine, VerticalForce, SmbGetA (Engine)); // data here
    SmbSetA (Engine, SmbPeek (Engine, FallMForceData + SmbGetY (Engine)));
    SmbWriteByteRaw (Engine, VerticalForceDown, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, InitMForceData + SmbGetY (Engine)));
    SmbWriteByteRaw (Engine, Player_Y_MoveForce, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, PlayerYSpdData + SmbGetY (Engine)));
    SmbWriteByteRaw (Engine, Player_Y_Speed, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, SwimmingFlag)); // if swimming flag disabled, branch
    if (Engine->z)
        goto PJumpSnd;
    SmbSetA (Engine, Sfx_EnemyStomp); // load swim/goomba stomp sound into
    SmbWriteByteRaw (Engine, Square1SoundQueue, SmbGetA (Engine)); // square 1's sfx queue
    SmbSetA (Engine, SmbPeek (Engine, Player_Y_Position));
    SmbCompare (Engine, SmbGetA (Engine), 0x14); // check vertical low byte of player position
    if (Engine->c)
        goto X_Physics; // if below a certain point, branch
    SmbSetA (Engine, 0x00); // otherwise reset player's vertical speed
    SmbWriteByteRaw (Engine, Player_Y_Speed, SmbGetA (Engine)); // and jump to something else to keep player
    goto X_Physics; // from swimming above water level

PJumpSnd: // load big mario's jump sound by default
    SmbSetA (Engine, Sfx_BigJump);
    SmbSetY (Engine, SmbPeek (Engine, PlayerSize)); // is mario big?
    if (Engine->z)
        goto SJumpSnd;
    SmbSetA (Engine, Sfx_SmallJump); // if not, load small mario's jump sound

SJumpSnd: // store appropriate jump sound in square 1 sfx queue
    SmbWriteByteRaw (Engine, Square1SoundQueue, SmbGetA (Engine));

X_Physics:
    SmbSetY (Engine, 0x00);
    SmbWriteByteRaw (Engine, 0x00, SmbGetY (Engine)); // init value here
    SmbSetA (Engine, SmbPeek (Engine, Player_State)); // if mario is on the ground, branch
    if (Engine->z)
        goto ProcPRun;
    SmbSetA (Engine, SmbPeek (Engine, Player_XSpeedAbsolute)); // check something that seems to be related
    SmbCompare (Engine, SmbGetA (Engine), 0x19); // to mario's speed
    if (Engine->c)
        goto GetXPhy; // if =>$19 branch here
    if (!Engine->c)
        goto ChkRFast; // if not branch elsewhere

ProcPRun: // if mario on the ground, increment Y
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbSetA (Engine, SmbPeek (Engine, AreaType)); // check area type
    if (Engine->z)
        goto ChkRFast; // if water type, branch
    SmbSetY (Engine, SmbGetY (Engine) - 1); // decrement Y by default for non-water type area
    SmbSetA (Engine, SmbPeek (Engine, Left_Right_Buttons)); // get left/right controller bits
    SmbCompare (Engine, SmbGetA (Engine), M(Player_MovingDir)); // check against moving direction
    if (!Engine->z)
        goto ChkRFast; // if controller bits <> moving direction, skip this part
    SmbSetA (Engine, SmbPeek (Engine, A_B_Buttons)); // check for b button pressed
    SmbAndA (Engine, B_Button);
    if (!Engine->z)
        goto SetRTmr; // if pressed, skip ahead to set timer
    SmbSetA (Engine, SmbPeek (Engine, RunningTimer)); // check for running timer set
    if (!Engine->z)
        goto GetXPhy; // if set, branch

ChkRFast: // if running timer not set or level type is water, 
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbIncMem (Engine, 0x00); // increment Y again and temp variable in memory
    SmbSetA (Engine, SmbPeek (Engine, RunningSpeed));
    if (!Engine->z)
        goto FastXSp; // if running speed set here, branch
    SmbSetA (Engine, SmbPeek (Engine, Player_XSpeedAbsolute));
    SmbCompare (Engine, SmbGetA (Engine), 0x21); // otherwise check player's walking/running speed
    if (!Engine->c)
        goto GetXPhy; // if less than a certain amount, branch ahead

FastXSp: // if running speed set or speed => $21 increment $00
    SmbIncMem (Engine, 0x00);
    goto GetXPhy; // and jump ahead

SetRTmr: // if b button pressed, set running timer
    SmbSetA (Engine, 0x0a);
    SmbWriteByteRaw (Engine, RunningTimer, SmbGetA (Engine));

GetXPhy: // get maximum speed to the left
    SmbSetA (Engine, SmbPeek (Engine, MaxLeftXSpdData + SmbGetY (Engine)));
    SmbWriteByteRaw (Engine, MaximumLeftSpeed, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, GameEngineSubroutine)); // check for specific routine running
    SmbCompare (Engine, SmbGetA (Engine), 0x07); // (player entrance)
    if (!Engine->z)
        goto GetXPhy2; // if not running, skip and use old value of Y
    SmbSetY (Engine, 0x03); // otherwise set Y to 3

GetXPhy2: // get maximum speed to the right
    SmbSetA (Engine, SmbPeek (Engine, MaxRightXSpdData + SmbGetY (Engine)));
    SmbWriteByteRaw (Engine, MaximumRightSpeed, SmbGetA (Engine));
    SmbSetY (Engine, SmbPeek (Engine, 0x00)); // get other value in memory
    SmbSetA (Engine, SmbPeek (Engine, FrictionData + SmbGetY (Engine))); // get value using value in memory as offset
    SmbWriteByteRaw (Engine, FrictionAdderLow, SmbGetA (Engine));
    SmbSetA (Engine, 0x00);
    SmbWriteByteRaw (Engine, FrictionAdderHigh, SmbGetA (Engine)); // init something here
    SmbSetA (Engine, SmbPeek (Engine, PlayerFacingDir));
    SmbCompare (Engine, SmbGetA (Engine), M(Player_MovingDir)); // check facing direction against moving direction
    if (Engine->z)
        goto ExitPhy; // if the same, branch to leave
    SmbShlMem (Engine, FrictionAdderLow, 1); // otherwise shift d7 of friction adder low into carry
    SmbRolMem (Engine, FrictionAdderHigh); // then rotate carry onto d0 of friction adder high

ExitPhy: // and then leave
    goto Return;

//------------------------------------------------------------------------

GetPlayerAnimSpeed:
    SmbSetY (Engine, 0x00); // initialize offset in Y
    SmbSetA (Engine, SmbPeek (Engine, Player_XSpeedAbsolute)); // check player's walking/running speed
    SmbCompare (Engine, SmbGetA (Engine), 0x1c); // against preset amount
    if (Engine->c)
        goto SetRunSpd; // if greater than a certain amount, branch ahead
    SmbSetY (Engine, SmbGetY (Engine) + 1); // otherwise increment Y
    SmbCompare (Engine, SmbGetA (Engine), 0x0e); // compare against lower amount
    if (Engine->c)
        goto ChkSkid; // if greater than this but not greater than first, skip increment
    SmbSetY (Engine, SmbGetY (Engine) + 1); // otherwise increment Y again

ChkSkid: // get controller bits
    SmbSetA (Engine, SmbPeek (Engine, SavedJoypadBits));
    SmbAndA (Engine, 0x7f); // mask out A button
    if (Engine->z)
        goto SetAnimSpd; // if no other buttons pressed, branch ahead of all this
    SmbAndA (Engine, 0x03); // mask out all others except left and right
    SmbCompare (Engine, SmbGetA (Engine), M(Player_MovingDir)); // check against moving direction
    if (!Engine->z)
        goto ProcSkid; // if left/right controller bits <> moving direction, branch
    SmbSetA (Engine, 0x00); // otherwise set zero value here

SetRunSpd: // store zero or running speed here
    SmbWriteByteRaw (Engine, RunningSpeed, SmbGetA (Engine));
    goto SetAnimSpd;

ProcSkid: // check player's walking/running speed
    SmbSetA (Engine, SmbPeek (Engine, Player_XSpeedAbsolute));
    SmbCompare (Engine, SmbGetA (Engine), 0x0b); // against one last amount
    if (Engine->c)
        goto SetAnimSpd; // if greater than this amount, branch
    SmbSetA (Engine, SmbPeek (Engine, PlayerFacingDir));
    SmbWriteByteRaw (Engine, Player_MovingDir, SmbGetA (Engine)); // otherwise use facing direction to set moving direction
    SmbSetA (Engine, 0x00);
    SmbWriteByteRaw (Engine, Player_X_Speed, SmbGetA (Engine)); // nullify player's horizontal speed
    SmbWriteByteRaw (Engine, Player_X_MoveForce, SmbGetA (Engine)); // and dummy variable for player

SetAnimSpd: // get animation timer setting using Y as offset
    SmbSetA (Engine, SmbPeek (Engine, PlayerAnimTmrData + SmbGetY (Engine)));
    SmbWriteByteRaw (Engine, PlayerAnimTimerSet, SmbGetA (Engine));
    goto Return;

//------------------------------------------------------------------------

ImposeFriction:
    SmbAndA (Engine, M(Player_CollisionBits)); // perform AND between left/right controller bits and collision flag
    SmbCompare (Engine, SmbGetA (Engine), 0x00); // then compare to zero (this instruction is redundant)
    if (!Engine->z)
        goto JoypFrict; // if any bits set, branch to next part
    SmbSetA (Engine, SmbPeek (Engine, Player_X_Speed));
    if (Engine->z)
        goto SetAbsSpd; // if player has no horizontal speed, branch ahead to last part
    if (!Engine->n)
        goto RghtFrict; // if player moving to the right, branch to slow
    if (Engine->n)
        goto LeftFrict; // otherwise logic dictates player moving left, branch to slow

JoypFrict: // put right controller bit into carry
    SmbShrA (Engine, 1);
    if (!Engine->c)
        goto RghtFrict; // if left button pressed, carry = 0, thus branch

LeftFrict: // load value set here
    SmbSetA (Engine, SmbPeek (Engine, Player_X_MoveForce));
    Engine->c = 0;
    SmbAdcA (Engine, M(FrictionAdderLow)); // add to it another value set here
    SmbWriteByteRaw (Engine, Player_X_MoveForce, SmbGetA (Engine)); // store here
    SmbSetA (Engine, SmbPeek (Engine, Player_X_Speed));
    SmbAdcA (Engine, M(FrictionAdderHigh)); // add value plus carry to horizontal speed
    SmbWriteByteRaw (Engine, Player_X_Speed, SmbGetA (Engine)); // set as new horizontal speed
    SmbCompare (Engine, SmbGetA (Engine), M(MaximumRightSpeed)); // compare against maximum value for right movement
    if (Engine->n)
        goto XSpdSign; // if horizontal speed greater negatively, branch
    SmbSetA (Engine, SmbPeek (Engine, MaximumRightSpeed)); // otherwise set preset value as horizontal speed
    SmbWriteByteRaw (Engine, Player_X_Speed, SmbGetA (Engine)); // thus slowing the player's left movement down
    goto SetAbsSpd; // skip to the end

RghtFrict: // load value set here
    SmbSetA (Engine, SmbPeek (Engine, Player_X_MoveForce));
    Engine->c = 1;
    SmbSbcA (Engine, M(FrictionAdderLow)); // subtract from it another value set here
    SmbWriteByteRaw (Engine, Player_X_MoveForce, SmbGetA (Engine)); // store here
    SmbSetA (Engine, SmbPeek (Engine, Player_X_Speed));
    SmbSbcA (Engine, M(FrictionAdderHigh)); // subtract value plus borrow from horizontal speed
    SmbWriteByteRaw (Engine, Player_X_Speed, SmbGetA (Engine)); // set as new horizontal speed
    SmbCompare (Engine, SmbGetA (Engine), M(MaximumLeftSpeed)); // compare against maximum value for left movement
    if (!Engine->n)
        goto XSpdSign; // if horizontal speed greater positively, branch
    SmbSetA (Engine, SmbPeek (Engine, MaximumLeftSpeed)); // otherwise set preset value as horizontal speed
    SmbWriteByteRaw (Engine, Player_X_Speed, SmbGetA (Engine)); // thus slowing the player's right movement down

XSpdSign: // if player not moving or moving to the right, SmbCompare (Engine, SmbGetA (Engine), 0x00);
    if (!Engine->n)
        goto SetAbsSpd; // branch and leave horizontal speed value unmodified
    SmbEorA (Engine, 0xff);
    Engine->c = 0; // otherwise get two's compliment to get absolute
    SmbAdcA (Engine, 0x01); // unsigned walking/running speed

SetAbsSpd: // store walking/running speed here and leave
    SmbWriteByteRaw (Engine, Player_XSpeedAbsolute, SmbGetA (Engine));
    goto Return;

//------------------------------------------------------------------------

ProcFireball_Bubble:
    SmbSetA (Engine, SmbPeek (Engine, PlayerStatus)); // check player's status
    SmbCompare (Engine, SmbGetA (Engine), 0x02);
    if (!Engine->c)
        goto ProcAirBubbles; // if not fiery, branch
    SmbSetA (Engine, SmbPeek (Engine, A_B_Buttons));
    SmbAndA (Engine, B_Button); // check for b button pressed
    if (Engine->z)
        goto ProcFireballs; // branch if not pressed
    SmbAndA (Engine, M(PreviousA_B_Buttons));
    if (!Engine->z)
        goto ProcFireballs; // if button pressed in previous frame, branch
    SmbSetA (Engine, SmbPeek (Engine, FireballCounter)); // load fireball counter
    SmbAndA (Engine, 0x1); // get LSB and use as offset for buffer
    SmbSetX (Engine, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, Fireball_State + SmbGetX (Engine))); // load fireball state
    if (!Engine->z)
        goto ProcFireballs; // if not inactive, branch
    SmbSetY (Engine, SmbPeek (Engine, Player_Y_HighPos)); // if player too high or too low, branch
    SmbSetY (Engine, SmbGetY (Engine) - 1);
    if (!Engine->z)
        goto ProcFireballs;
    SmbSetA (Engine, SmbPeek (Engine, CrouchingFlag)); // if player crouching, branch
    if (!Engine->z)
        goto ProcFireballs;
    SmbSetA (Engine, SmbPeek (Engine, Player_State)); // if player's state = climbing, branch
    SmbCompare (Engine, SmbGetA (Engine), 0x03);
    if (Engine->z)
        goto ProcFireballs;
    SmbSetA (Engine, Sfx_Fireball); // play fireball sound effect
    SmbWriteByteRaw (Engine, Square1SoundQueue, SmbGetA (Engine));
    SmbSetA (Engine, 0x02); // load state
    SmbWriteByteRaw (Engine, Fireball_State + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetY (Engine, SmbPeek (Engine, PlayerAnimTimerSet)); // copy animation frame timer setting
    SmbWriteByteRaw (Engine, FireballThrowingTimer, SmbGetY (Engine)); // into fireball throwing timer
    SmbSetY (Engine, SmbGetY (Engine) - 1);
    SmbWriteByteRaw (Engine, PlayerAnimTimer, SmbGetY (Engine)); // decrement and store in player's animation timer
    SmbIncMem (Engine, FireballCounter); // increment fireball counter

ProcFireballs:
    SmbSetX (Engine, 0x00);
    JSR (Engine, FireballObjCore, 173); // process first fireball object
    SmbSetX (Engine, 0x01);
    JSR (Engine, FireballObjCore, 174); // process second fireball object, then do air bubbles

ProcAirBubbles:
    SmbSetA (Engine, SmbPeek (Engine, AreaType)); // if not water type level, skip the rest of this
    if (!Engine->z)
        goto BublExit;
    SmbSetX (Engine, 0x02); // otherwise load counter and use as offset

BublLoop: // store offset
    SmbWriteByteRaw (Engine, ObjectOffset, SmbGetX (Engine));
    JSR (Engine, BubbleCheck, 175); // check timers and coordinates, create air bubble
    JSR (Engine, RelativeBubblePosition, 176); // get relative coordinates
    JSR (Engine, GetBubbleOffscreenBits, 177); // get offscreen information
    JSR (Engine, DrawBubble, 178); // draw the air bubble
    SmbSetX (Engine, SmbGetX (Engine) - 1);
    if (!Engine->n)
        goto BublLoop; // do this until all three are handled

BublExit: // then leave
    goto Return;

//------------------------------------------------------------------------

FireballObjCore:
    SmbWriteByteRaw (Engine, ObjectOffset, SmbGetX (Engine)); // store offset as current object
    SmbSetA (Engine, SmbPeek (Engine, Fireball_State + SmbGetX (Engine))); // check for d7 = 1
    SmbShlA (Engine, 1);
    if (Engine->c)
        goto FireballExplosion; // if so, branch to get relative coordinates and draw explosion
    SmbSetY (Engine, SmbPeek (Engine, Fireball_State + SmbGetX (Engine))); // if fireball inactive, branch to leave
    if (Engine->z)
        goto NoFBall;
    SmbSetY (Engine, SmbGetY (Engine) - 1); // if fireball state set to 1, skip this part and just run it
    if (Engine->z)
        goto RunFB;
    SmbSetA (Engine, SmbPeek (Engine, Player_X_Position)); // get player's horizontal position
    SmbAdcA (Engine, 0x04); // add four pixels and store as fireball's horizontal position
    SmbWriteByteRaw (Engine, Fireball_X_Position + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, Player_PageLoc)); // get player's page location
    SmbAdcA (Engine, 0x00); // add carry and store as fireball's page location
    SmbWriteByteRaw (Engine, Fireball_PageLoc + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, Player_Y_Position)); // get player's vertical position and store
    SmbWriteByteRaw (Engine, Fireball_Y_Position + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetA (Engine, 0x01); // set high byte of vertical position
    SmbWriteByteRaw (Engine, Fireball_Y_HighPos + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetY (Engine, SmbPeek (Engine, PlayerFacingDir)); // get player's facing direction
    SmbSetY (Engine, SmbGetY (Engine) - 1); // decrement to use as offset here
    SmbSetA (Engine, SmbPeek (Engine, FireballXSpdData + SmbGetY (Engine))); // set horizontal speed of fireball accordingly
    SmbWriteByteRaw (Engine, Fireball_X_Speed + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetA (Engine, 0x04); // set vertical speed of fireball
    SmbWriteByteRaw (Engine, Fireball_Y_Speed + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetA (Engine, 0x07);
    SmbWriteByteRaw (Engine, Fireball_BoundBoxCtrl + SmbGetX (Engine), SmbGetA (Engine)); // set bounding box size control for fireball
    SmbDecMem (Engine, Fireball_State + SmbGetX (Engine)); // decrement state to 1 to skip this part from now on

RunFB: // add 7 to offset to use
    SmbSetA (Engine, SmbGetX (Engine));
    Engine->c = 0; // as fireball offset for next routines
    SmbAdcA (Engine, 0x07);
    SmbSetX (Engine, SmbGetA (Engine));
    SmbSetA (Engine, 0x50); // set downward movement force here
    SmbWriteByteRaw (Engine, 0x00, SmbGetA (Engine));
    SmbSetA (Engine, 0x03); // set maximum speed here
    SmbWriteByteRaw (Engine, 0x02, SmbGetA (Engine));
    SmbSetA (Engine, 0x00);
    JSR (Engine, ImposeGravity, 179); // do sub here to impose gravity on fireball and move vertically
    JSR (Engine, MoveObjectHorizontally, 180); // do another sub to move it horizontally
    SmbSetX (Engine, SmbPeek (Engine, ObjectOffset)); // return fireball offset to X
    JSR (Engine, RelativeFireballPosition, 181); // get relative coordinates
    JSR (Engine, GetFireballOffscreenBits, 182); // get offscreen information
    JSR (Engine, GetFireballBoundBox, 183); // get bounding box coordinates
    JSR (Engine, FireballBGCollision, 184); // do fireball to background collision detection
    SmbSetA (Engine, SmbPeek (Engine, FBall_OffscreenBits)); // get fireball offscreen bits
    SmbAndA (Engine, 0xcc); // mask out certain bits
    if (!Engine->z)
        goto EraseFB; // if any bits still set, branch to kill fireball
    JSR (Engine, FireballEnemyCollision, 185); // do fireball to enemy collision detection and deal with collisions
    goto DrawFireball; // draw fireball appropriately and leave

EraseFB: // erase fireball state
    SmbSetA (Engine, 0x00);
    SmbWriteByteRaw (Engine, Fireball_State + SmbGetX (Engine), SmbGetA (Engine));

NoFBall: // leave
    goto Return;

//------------------------------------------------------------------------

FireballExplosion:
    JSR (Engine, RelativeFireballPosition, 186);
    goto DrawExplosion_Fireball;

BubbleCheck:
    SmbSetA (Engine, SmbPeek (Engine, PseudoRandomBitReg + 1 + SmbGetX (Engine))); // get part of LSFR
    SmbAndA (Engine, 0x01);
    SmbWriteByteRaw (Engine, 0x07, SmbGetA (Engine)); // store pseudorandom bit here
    SmbSetA (Engine, SmbPeek (Engine, Bubble_Y_Position + SmbGetX (Engine))); // get vertical coordinate for air bubble
    SmbCompare (Engine, SmbGetA (Engine), 0xf8); // if offscreen coordinate not set,
    if (!Engine->z)
        goto MoveBubl; // branch to move air bubble
    SmbSetA (Engine, SmbPeek (Engine, AirBubbleTimer)); // if air bubble timer not expired,
    if (!Engine->z)
        goto ExitBubl; // branch to leave, otherwise create new air bubble

SetupBubble:
    SmbSetY (Engine, 0x00); // load default value here
    SmbSetA (Engine, SmbPeek (Engine, PlayerFacingDir)); // get player's facing direction
    SmbShrA (Engine, 1); // move d0 to carry
    if (!Engine->c)
        goto PosBubl; // branch to use default value if facing left
    SmbSetY (Engine, 0x08); // otherwise load alternate value here

PosBubl: // use value loaded as adder
    SmbSetA (Engine, SmbGetY (Engine));
    SmbAdcA (Engine, M(Player_X_Position)); // add to player's horizontal position
    SmbWriteByteRaw (Engine, Bubble_X_Position + SmbGetX (Engine), SmbGetA (Engine)); // save as horizontal position for airbubble
    SmbSetA (Engine, SmbPeek (Engine, Player_PageLoc));
    SmbAdcA (Engine, 0x00); // add carry to player's page location
    SmbWriteByteRaw (Engine, Bubble_PageLoc + SmbGetX (Engine), SmbGetA (Engine)); // save as page location for airbubble
    SmbSetA (Engine, SmbPeek (Engine, Player_Y_Position));
    Engine->c = 0; // add eight pixels to player's vertical position
    SmbAdcA (Engine, 0x08);
    SmbWriteByteRaw (Engine, Bubble_Y_Position + SmbGetX (Engine), SmbGetA (Engine)); // save as vertical position for air bubble
    SmbSetA (Engine, 0x01);
    SmbWriteByteRaw (Engine, Bubble_Y_HighPos + SmbGetX (Engine), SmbGetA (Engine)); // set vertical high byte for air bubble
    SmbSetY (Engine, SmbPeek (Engine, 0x07)); // get pseudorandom bit, use as offset
    SmbSetA (Engine, SmbPeek (Engine, BubbleTimerData + SmbGetY (Engine))); // get data for air bubble timer
    SmbWriteByteRaw (Engine, AirBubbleTimer, SmbGetA (Engine)); // set air bubble timer

MoveBubl: // get pseudorandom bit again, use as offset
    SmbSetY (Engine, SmbPeek (Engine, 0x07));
    SmbSetA (Engine, SmbPeek (Engine, Bubble_YMF_Dummy + SmbGetX (Engine)));
    Engine->c = 1; // subtract pseudorandom amount from dummy variable
    SmbSbcA (Engine, M(Bubble_MForceData + SmbGetY (Engine)));
    SmbWriteByteRaw (Engine, Bubble_YMF_Dummy + SmbGetX (Engine), SmbGetA (Engine)); // save dummy variable
    SmbSetA (Engine, SmbPeek (Engine, Bubble_Y_Position + SmbGetX (Engine)));
    SmbSbcA (Engine, 0x00); // subtract borrow from airbubble's vertical coordinate
    SmbCompare (Engine, SmbGetA (Engine), 0x20); // if below the status bar,
    if (Engine->c)
        goto Y_Bubl; // branch to go ahead and use to move air bubble upwards
    SmbSetA (Engine, 0xf8); // otherwise set offscreen coordinate

Y_Bubl: // store as new vertical coordinate for air bubble
    SmbWriteByteRaw (Engine, Bubble_Y_Position + SmbGetX (Engine), SmbGetA (Engine));

ExitBubl: // leave
    goto Return;

//------------------------------------------------------------------------

RunGameTimer:
    SmbSetA (Engine, SmbPeek (Engine, OperMode)); // get primary mode of operation
    if (Engine->z)
        goto ExGTimer; // branch to leave if in title screen mode
    SmbSetA (Engine, SmbPeek (Engine, GameEngineSubroutine));
    SmbCompare (Engine, SmbGetA (Engine), 0x08); // if routine number less than eight running,
    if (!Engine->c)
        goto ExGTimer; // branch to leave
    SmbCompare (Engine, SmbGetA (Engine), 0x0b); // if running death routine,
    if (Engine->z)
        goto ExGTimer; // branch to leave
    SmbSetA (Engine, SmbPeek (Engine, Player_Y_HighPos));
    SmbCompare (Engine, SmbGetA (Engine), 0x02); // if player below the screen,
    if (Engine->c)
        goto ExGTimer; // branch to leave regardless of level type
    SmbSetA (Engine, SmbPeek (Engine, GameTimerCtrlTimer)); // if game timer control not yet expired,
    if (!Engine->z)
        goto ExGTimer; // branch to leave
    SmbSetA (Engine, SmbPeek (Engine, GameTimerDisplay));
    SmbOraA (Engine, M(GameTimerDisplay + 1)); // otherwise check game timer digits
    SmbOraA (Engine, M(GameTimerDisplay + 2));
    if (Engine->z)
        goto TimeUpOn; // if game timer digits at 000, branch to time-up code
    SmbSetY (Engine, SmbPeek (Engine, GameTimerDisplay)); // otherwise check first digit
    SmbSetY (Engine, SmbGetY (Engine) - 1); // if first digit not on 1,
    if (!Engine->z)
        goto ResGTCtrl; // branch to reset game timer control
    SmbSetA (Engine, SmbPeek (Engine, GameTimerDisplay + 1)); // otherwise check second and third digits
    SmbOraA (Engine, M(GameTimerDisplay + 2));
    if (!Engine->z)
        goto ResGTCtrl; // if timer not at 100, branch to reset game timer control
    SmbSetA (Engine, TimeRunningOutMusic);
    SmbWriteByteRaw (Engine, EventMusicQueue, SmbGetA (Engine)); // otherwise load time running out music

ResGTCtrl: // reset game timer control
    SmbSetA (Engine, 0x18);
    SmbWriteByteRaw (Engine, GameTimerCtrlTimer, SmbGetA (Engine));
    SmbSetY (Engine, 0x23); // set offset for last digit
    SmbSetA (Engine, 0xff); // set value to decrement game timer digit
    SmbWriteByteRaw (Engine, DigitModifier + 5, SmbGetA (Engine));
    JSR (Engine, DigitsMathRoutine, 187); // do sub to decrement game timer slowly
    SmbSetA (Engine, 0xa4); // set status nybbles to update game timer display
    goto PrintStatusBarNumbers; // do sub to update the display

TimeUpOn: // init player status (note A will always be zero here)
    SmbWriteByteRaw (Engine, PlayerStatus, SmbGetA (Engine));
    JSR (Engine, ForceInjury, 188); // do sub to kill the player (note player is small here)
    SmbIncMem (Engine, GameTimerExpiredFlag); // set game timer expiration flag

ExGTimer: // leave
    goto Return;

//------------------------------------------------------------------------

WarpZoneObject:
    SmbSetA (Engine, SmbPeek (Engine, ScrollLock)); // check for scroll lock flag
    if (Engine->z)
        goto ExGTimer; // branch if not set to leave
    SmbSetA (Engine, SmbPeek (Engine, Player_Y_Position)); // check to see if player's vertical coordinate has
    SmbAndA (Engine, M(Player_Y_HighPos)); // same bits set as in vertical high byte (why?)
    if (!Engine->z)
        goto ExGTimer; // if so, branch to leave
    SmbWriteByteRaw (Engine, ScrollLock, SmbGetA (Engine)); // otherwise nullify scroll lock flag
    SmbIncMem (Engine, WarpZoneControl); // increment warp zone flag to make warp pipes for warp zone
    goto EraseEnemyObject; // kill this object

ProcessWhirlpools:
    SmbSetA (Engine, SmbPeek (Engine, AreaType)); // check for water type level
    if (!Engine->z)
        goto ExitWh; // branch to leave if not found
    SmbWriteByteRaw (Engine, Whirlpool_Flag, SmbGetA (Engine)); // otherwise initialize whirlpool flag
    SmbSetA (Engine, SmbPeek (Engine, TimerControl)); // if master timer control set,
    if (!Engine->z)
        goto ExitWh; // branch to leave
    SmbSetY (Engine, 0x04); // otherwise start with last whirlpool data

WhLoop: // get left extent of whirlpool
    SmbSetA (Engine, SmbPeek (Engine, Whirlpool_LeftExtent + SmbGetY (Engine)));
    Engine->c = 0;
    SmbAdcA (Engine, M(Whirlpool_Length + SmbGetY (Engine))); // add length of whirlpool
    SmbWriteByteRaw (Engine, 0x02, SmbGetA (Engine)); // store result as right extent here
    SmbSetA (Engine, SmbPeek (Engine, Whirlpool_PageLoc + SmbGetY (Engine))); // get page location
    if (Engine->z)
        goto NextWh; // if none or page 0, branch to get next data
    SmbAdcA (Engine, 0x00); // add carry
    SmbWriteByteRaw (Engine, 0x01, SmbGetA (Engine)); // store result as page location of right extent here
    SmbSetA (Engine, SmbPeek (Engine, Player_X_Position)); // get player's horizontal position
    Engine->c = 1;
    SmbSbcA (Engine, M(Whirlpool_LeftExtent + SmbGetY (Engine))); // subtract left extent
    SmbSetA (Engine, SmbPeek (Engine, Player_PageLoc)); // get player's page location
    SmbSbcA (Engine, M(Whirlpool_PageLoc + SmbGetY (Engine))); // subtract borrow
    if (Engine->n)
        goto NextWh; // if player too far left, branch to get next data
    SmbSetA (Engine, SmbPeek (Engine, 0x02)); // otherwise get right extent
    Engine->c = 1;
    SmbSbcA (Engine, M(Player_X_Position)); // subtract player's horizontal coordinate
    SmbSetA (Engine, SmbPeek (Engine, 0x01)); // get right extent's page location
    SmbSbcA (Engine, M(Player_PageLoc)); // subtract borrow
    if (!Engine->n)
        goto WhirlpoolActivate; // if player within right extent, branch to whirlpool code

NextWh: // move onto next whirlpool data
    SmbSetY (Engine, SmbGetY (Engine) - 1);
    if (!Engine->n)
        goto WhLoop; // do this until all whirlpools are checked

ExitWh: // leave
    goto Return;

//------------------------------------------------------------------------

WhirlpoolActivate:
    SmbSetA (Engine, SmbPeek (Engine, Whirlpool_Length + SmbGetY (Engine))); // get length of whirlpool
    SmbShrA (Engine, 1); // divide by 2
    SmbWriteByteRaw (Engine, 0x00, SmbGetA (Engine)); // save here
    SmbSetA (Engine, SmbPeek (Engine, Whirlpool_LeftExtent + SmbGetY (Engine))); // get left extent of whirlpool
    Engine->c = 0;
    SmbAdcA (Engine, M(0x00)); // add length divided by 2
    SmbWriteByteRaw (Engine, 0x01, SmbGetA (Engine)); // save as center of whirlpool
    SmbSetA (Engine, SmbPeek (Engine, Whirlpool_PageLoc + SmbGetY (Engine))); // get page location
    SmbAdcA (Engine, 0x00); // add carry
    SmbWriteByteRaw (Engine, 0x00, SmbGetA (Engine)); // save as page location of whirlpool center
    SmbSetA (Engine, SmbPeek (Engine, FrameCounter)); // get frame counter
    SmbShrA (Engine, 1); // shift d0 into carry (to run on every other frame)
    if (!Engine->c)
        goto WhPull; // if d0 not set, branch to last part of code
    SmbSetA (Engine, SmbPeek (Engine, 0x01)); // get center
    Engine->c = 1;
    SmbSbcA (Engine, M(Player_X_Position)); // subtract player's horizontal coordinate
    SmbSetA (Engine, SmbPeek (Engine, 0x00)); // get page location of center
    SmbSbcA (Engine, M(Player_PageLoc)); // subtract borrow
    if (!Engine->n)
        goto LeftWh; // if player to the left of center, branch
    SmbSetA (Engine, SmbPeek (Engine, Player_X_Position)); // otherwise slowly pull player left, towards the center
    Engine->c = 1;
    SmbSbcA (Engine, 0x01); // subtract one pixel
    SmbWriteByteRaw (Engine, Player_X_Position, SmbGetA (Engine)); // set player's new horizontal coordinate
    SmbSetA (Engine, SmbPeek (Engine, Player_PageLoc));
    SmbSbcA (Engine, 0x00); // subtract borrow
    goto SetPWh; // jump to set player's new page location

LeftWh: // get player's collision bits
    SmbSetA (Engine, SmbPeek (Engine, Player_CollisionBits));
    SmbShrA (Engine, 1); // shift d0 into carry
    if (!Engine->c)
        goto WhPull; // if d0 not set, branch
    SmbSetA (Engine, SmbPeek (Engine, Player_X_Position)); // otherwise slowly pull player right, towards the center
    Engine->c = 0;
    SmbAdcA (Engine, 0x01); // add one pixel
    SmbWriteByteRaw (Engine, Player_X_Position, SmbGetA (Engine)); // set player's new horizontal coordinate
    SmbSetA (Engine, SmbPeek (Engine, Player_PageLoc));
    SmbAdcA (Engine, 0x00); // add carry

SetPWh: // set player's new page location
    SmbWriteByteRaw (Engine, Player_PageLoc, SmbGetA (Engine));

WhPull:
    SmbSetA (Engine, 0x10);
    SmbWriteByteRaw (Engine, 0x00, SmbGetA (Engine)); // set vertical movement force
    SmbSetA (Engine, 0x01);
    SmbWriteByteRaw (Engine, Whirlpool_Flag, SmbGetA (Engine)); // set whirlpool flag to be used later
    SmbWriteByteRaw (Engine, 0x02, SmbGetA (Engine)); // also set maximum vertical speed
    SmbShrA (Engine, 1);
    SmbSetX (Engine, SmbGetA (Engine)); // set X for player offset
    goto ImposeGravity; // jump to put whirlpool effect on player vertically, do not return

FlagpoleRoutine:
    SmbSetX (Engine, 0x05); // set enemy object offset
    SmbWriteByteRaw (Engine, ObjectOffset, SmbGetX (Engine)); // to special use slot
    SmbSetA (Engine, SmbPeek (Engine, Enemy_ID + SmbGetX (Engine)));
    SmbCompare (Engine, SmbGetA (Engine), FlagpoleFlagObject); // if flagpole flag not found,
    if (!Engine->z)
        goto ExitFlagP; // branch to leave
    SmbSetA (Engine, SmbPeek (Engine, GameEngineSubroutine));
    SmbCompare (Engine, SmbGetA (Engine), 0x04); // if flagpole slide routine not running,
    if (!Engine->z)
        goto SkipScore; // branch to near the end of code
    SmbSetA (Engine, SmbPeek (Engine, Player_State));
    SmbCompare (Engine, SmbGetA (Engine), 0x03); // if player state not climbing,
    if (!Engine->z)
        goto SkipScore; // branch to near the end of code
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Y_Position + SmbGetX (Engine))); // check flagpole flag's vertical coordinate
    SmbCompare (Engine, SmbGetA (Engine), 0xaa); // if flagpole flag down to a certain point,
    if (Engine->c)
        goto GiveFPScr; // branch to end the level
    SmbSetA (Engine, SmbPeek (Engine, Player_Y_Position)); // check player's vertical coordinate
    SmbCompare (Engine, SmbGetA (Engine), 0xa2); // if player down to a certain point,
    if (Engine->c)
        goto GiveFPScr; // branch to end the level
    SmbSetA (Engine, SmbPeek (Engine, Enemy_YMF_Dummy + SmbGetX (Engine)));
    SmbAdcA (Engine, 0xff); // add movement amount to dummy variable
    SmbWriteByteRaw (Engine, Enemy_YMF_Dummy + SmbGetX (Engine), SmbGetA (Engine)); // save dummy variable
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Y_Position + SmbGetX (Engine))); // get flag's vertical coordinate
    SmbAdcA (Engine, 0x01); // add 1 plus carry to move flag, and
    SmbWriteByteRaw (Engine, Enemy_Y_Position + SmbGetX (Engine), SmbGetA (Engine)); // store vertical coordinate
    SmbSetA (Engine, SmbPeek (Engine, FlagpoleFNum_YMFDummy));
    Engine->c = 1; // subtract movement amount from dummy variable
    SmbSbcA (Engine, 0xff);
    SmbWriteByteRaw (Engine, FlagpoleFNum_YMFDummy, SmbGetA (Engine)); // save dummy variable
    SmbSetA (Engine, SmbPeek (Engine, FlagpoleFNum_Y_Pos));
    SmbSbcA (Engine, 0x01); // subtract one plus borrow to move floatey number,
    SmbWriteByteRaw (Engine, FlagpoleFNum_Y_Pos, SmbGetA (Engine)); // and store vertical coordinate here

SkipScore: // jump to skip ahead and draw flag and floatey number
    goto FPGfx;

GiveFPScr: // get score offset from earlier (when player touched flagpole)
    SmbSetY (Engine, SmbPeek (Engine, FlagpoleScore));
    SmbSetA (Engine, SmbPeek (Engine, FlagpoleScoreMods + SmbGetY (Engine))); // get amount to award player points
    SmbSetX (Engine, SmbPeek (Engine, FlagpoleScoreDigits + SmbGetY (Engine))); // get digit with which to award points
    SmbWriteByteRaw (Engine, DigitModifier + SmbGetX (Engine), SmbGetA (Engine)); // store in digit modifier
    JSR (Engine, AddToScore, 189); // do sub to award player points depending on height of collision
    SmbSetA (Engine, 0x05);
    SmbWriteByteRaw (Engine, GameEngineSubroutine, SmbGetA (Engine)); // set to run end-of-level subroutine on next frame

FPGfx: // get offscreen information
    JSR (Engine, GetEnemyOffscreenBits, 190);
    JSR (Engine, RelativeEnemyPosition, 191); // get relative coordinates
    JSR (Engine, FlagpoleGfxHandler, 192); // draw flagpole flag and floatey number

ExitFlagP:
    goto Return;

//------------------------------------------------------------------------

JumpspringHandler:
    JSR (Engine, GetEnemyOffscreenBits, 193); // get offscreen information
    SmbSetA (Engine, SmbPeek (Engine, TimerControl)); // check master timer control
    if (!Engine->z)
        goto DrawJSpr; // branch to last section if set
    SmbSetA (Engine, SmbPeek (Engine, JumpspringAnimCtrl)); // check jumpspring frame control
    if (Engine->z)
        goto DrawJSpr; // branch to last section if not set
    SmbSetY (Engine, SmbGetA (Engine));
    SmbSetY (Engine, SmbGetY (Engine) - 1); // subtract one from frame control,
    SmbSetA (Engine, SmbGetY (Engine)); // the only way a poor nmos 6502 can
    SmbAndA (Engine, 0x2); // mask out all but d1, original value still in Y
    if (!Engine->z)
        goto DownJSpr; // if set, branch to move player up
    SmbIncMem (Engine, Player_Y_Position);
    SmbIncMem (Engine, Player_Y_Position); // move player's vertical position down two pixels
    goto PosJSpr; // skip to next part

DownJSpr: // move player's vertical position up two pixels
    SmbDecMem (Engine, Player_Y_Position);
    SmbDecMem (Engine, Player_Y_Position);

PosJSpr: // get permanent vertical position
    SmbSetA (Engine, SmbPeek (Engine, Jumpspring_FixedYPos + SmbGetX (Engine)));
    Engine->c = 0;
    SmbAdcA (Engine, M(Jumpspring_Y_PosData + SmbGetY (Engine))); // add value using frame control as offset
    SmbWriteByteRaw (Engine, Enemy_Y_Position + SmbGetX (Engine), SmbGetA (Engine)); // store as new vertical position
    SmbCompare (Engine, SmbGetY (Engine), 0x01); // check frame control offset (second frame is $00)
    if (!Engine->c)
        goto BounceJS; // if offset not yet at third frame ($01), skip to next part
    SmbSetA (Engine, SmbPeek (Engine, A_B_Buttons));
    SmbAndA (Engine, A_Button); // check saved controller bits for A button press
    if (Engine->z)
        goto BounceJS; // skip to next part if A not pressed
    SmbAndA (Engine, M(PreviousA_B_Buttons)); // check for A button pressed in previous frame
    if (!Engine->z)
        goto BounceJS; // skip to next part if so
    SmbSetA (Engine, 0xf4);
    SmbWriteByteRaw (Engine, JumpspringForce, SmbGetA (Engine)); // otherwise write new jumpspring force here

BounceJS: // check frame control offset again
    SmbCompare (Engine, SmbGetY (Engine), 0x03);
    if (!Engine->z)
        goto DrawJSpr; // skip to last part if not yet at fifth frame ($03)
    SmbSetA (Engine, SmbPeek (Engine, JumpspringForce));
    SmbWriteByteRaw (Engine, Player_Y_Speed, SmbGetA (Engine)); // store jumpspring force as player's new vertical speed
    SmbSetA (Engine, 0x00);
    SmbWriteByteRaw (Engine, JumpspringAnimCtrl, SmbGetA (Engine)); // initialize jumpspring frame control

DrawJSpr: // get jumpspring's relative coordinates
    JSR (Engine, RelativeEnemyPosition, 194);
    JSR (Engine, EnemyGfxHandler, 195); // draw jumpspring
    JSR (Engine, OffscreenBoundsCheck, 196); // check to see if we need to kill it
    SmbSetA (Engine, SmbPeek (Engine, JumpspringAnimCtrl)); // if frame control at zero, don't bother
    if (Engine->z)
        goto ExJSpring; // trying to animate it, just leave
    SmbSetA (Engine, SmbPeek (Engine, JumpspringTimer));
    if (!Engine->z)
        goto ExJSpring; // if jumpspring timer not expired yet, leave
    SmbSetA (Engine, 0x04);
    SmbWriteByteRaw (Engine, JumpspringTimer, SmbGetA (Engine)); // otherwise initialize jumpspring timer
    SmbIncMem (Engine, JumpspringAnimCtrl); // increment frame control to animate jumpspring

ExJSpring: // leave
    goto Return;

//------------------------------------------------------------------------

Setup_Vine:
    SmbSetA (Engine, VineObject); // load identifier for vine object
    SmbWriteByteRaw (Engine, Enemy_ID + SmbGetX (Engine), SmbGetA (Engine)); // store in buffer
    SmbSetA (Engine, 0x01);
    SmbWriteByteRaw (Engine, Enemy_Flag + SmbGetX (Engine), SmbGetA (Engine)); // set flag for enemy object buffer
    SmbSetA (Engine, SmbPeek (Engine, Block_PageLoc + SmbGetY (Engine)));
    SmbWriteByteRaw (Engine, Enemy_PageLoc + SmbGetX (Engine), SmbGetA (Engine)); // copy page location from previous object
    SmbSetA (Engine, SmbPeek (Engine, Block_X_Position + SmbGetY (Engine)));
    SmbWriteByteRaw (Engine, Enemy_X_Position + SmbGetX (Engine), SmbGetA (Engine)); // copy horizontal coordinate from previous object
    SmbSetA (Engine, SmbPeek (Engine, Block_Y_Position + SmbGetY (Engine)));
    SmbWriteByteRaw (Engine, Enemy_Y_Position + SmbGetX (Engine), SmbGetA (Engine)); // copy vertical coordinate from previous object
    SmbSetY (Engine, SmbPeek (Engine, VineFlagOffset)); // load vine flag/offset to next available vine slot
    if (!Engine->z)
        goto NextVO; // if set at all, don't bother to store vertical
    SmbWriteByteRaw (Engine, VineStart_Y_Position, SmbGetA (Engine)); // otherwise store vertical coordinate here

NextVO: // store object offset to next available vine slot
    SmbSetA (Engine, SmbGetX (Engine));
    SmbWriteByteRaw (Engine, VineObjOffset + SmbGetY (Engine), SmbGetA (Engine)); // using vine flag as offset
    SmbIncMem (Engine, VineFlagOffset); // increment vine flag offset
    SmbSetA (Engine, Sfx_GrowVine);
    SmbWriteByteRaw (Engine, Square2SoundQueue, SmbGetA (Engine)); // load vine grow sound
    goto Return;

//------------------------------------------------------------------------

VineObjectHandler:
    SmbCompare (Engine, SmbGetX (Engine), 0x05); // check enemy offset for special use slot
    if (!Engine->z)
        goto ExitVH; // if not in last slot, branch to leave
    SmbSetY (Engine, SmbPeek (Engine, VineFlagOffset));
    SmbSetY (Engine, SmbGetY (Engine) - 1); // decrement vine flag in Y, use as offset
    SmbSetA (Engine, SmbPeek (Engine, VineHeight));
    SmbCompare (Engine, SmbGetA (Engine), M(VineHeightData + SmbGetY (Engine))); // if vine has reached certain height,
    if (Engine->z)
        goto RunVSubs; // branch ahead to skip this part
    SmbSetA (Engine, SmbPeek (Engine, FrameCounter)); // get frame counter
    SmbShrA (Engine, 1); // shift d1 into carry
    SmbShrA (Engine, 1);
    if (!Engine->c)
        goto RunVSubs; // if d1 not set (2 frames every 4) skip this part
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Y_Position + 5));
    SmbSbcA (Engine, 0x01); // subtract vertical position of vine
    SmbWriteByteRaw (Engine, Enemy_Y_Position + 5, SmbGetA (Engine)); // one pixel every frame it's time
    SmbIncMem (Engine, VineHeight); // increment vine height

RunVSubs: // if vine still very small,
    SmbSetA (Engine, SmbPeek (Engine, VineHeight));
    SmbCompare (Engine, SmbGetA (Engine), 0x08); // branch to leave
    if (!Engine->c)
        goto ExitVH;
    JSR (Engine, RelativeEnemyPosition, 197); // get relative coordinates of vine,
    JSR (Engine, GetEnemyOffscreenBits, 198); // and any offscreen bits
    SmbSetY (Engine, 0x00); // initialize offset used in draw vine sub

VDrawLoop: // draw vine
    JSR (Engine, DrawVine, 199);
    SmbSetY (Engine, SmbGetY (Engine) + 1); // increment offset
    SmbCompare (Engine, SmbGetY (Engine), M(VineFlagOffset)); // if offset in Y and offset here
    if (!Engine->z)
        goto VDrawLoop; // do not yet match, loop back to draw more vine
    SmbSetA (Engine, SmbPeek (Engine, Enemy_OffscreenBits));
    SmbAndA (Engine, 0xc); // mask offscreen bits
    if (Engine->z)
        goto WrCMTile; // if none of the saved offscreen bits set, skip ahead
    SmbSetY (Engine, SmbGetY (Engine) - 1); // otherwise decrement Y to get proper offset again

KillVine: // get enemy object offset for this vine object
    SmbSetX (Engine, SmbPeek (Engine, VineObjOffset + SmbGetY (Engine)));
    JSR (Engine, EraseEnemyObject, 200); // kill this vine object
    SmbSetY (Engine, SmbGetY (Engine) - 1); // decrement Y
    if (!Engine->n)
        goto KillVine; // if any vine objects left, loop back to kill it
    SmbWriteByteRaw (Engine, VineFlagOffset, SmbGetA (Engine)); // initialize vine flag/offset
    SmbWriteByteRaw (Engine, VineHeight, SmbGetA (Engine)); // initialize vine height

WrCMTile: // check vine height
    SmbSetA (Engine, SmbPeek (Engine, VineHeight));
    SmbCompare (Engine, SmbGetA (Engine), 0x20); // if vine small (less than 32 pixels tall)
    if (!Engine->c)
        goto ExitVH; // then branch ahead to leave
    SmbSetX (Engine, 0x06); // set offset in X to last enemy slot
    SmbSetA (Engine, 0x01); // set A to obtain horizontal in $04, but we don't care
    SmbSetY (Engine, 0x1b); // set Y to offset to get block at ($04, $10) of coordinates
    JSR (Engine, BlockBufferCollision, 201); // do a sub to get block buffer address set, return contents
    SmbSetY (Engine, SmbPeek (Engine, 0x02));
    SmbCompare (Engine, SmbGetY (Engine), 0xd0); // if vertical high nybble offset beyond extent of
    if (Engine->c)
        goto ExitVH; // current block buffer, branch to leave, do not write
    SmbSetA (Engine, M(W(0x06) + SmbGetY (Engine))); // otherwise check contents of block buffer at 
    if (!Engine->z)
        goto ExitVH; // current offset, if not empty, branch to leave
    SmbSetA (Engine, 0x26);
    SmbWriteByteRaw (Engine, W(0x06) + SmbGetY (Engine), SmbGetA (Engine)); // otherwise, write climbing metatile to block buffer

ExitVH: // get enemy object offset and leave
    SmbSetX (Engine, SmbPeek (Engine, ObjectOffset));
    goto Return;

//------------------------------------------------------------------------

ProcessCannons:
    SmbSetA (Engine, SmbPeek (Engine, AreaType)); // get area type
    if (Engine->z)
        goto ExCannon; // if water type area, branch to leave
    SmbSetX (Engine, 0x02);

ThreeSChk: // start at third enemy slot
    SmbWriteByteRaw (Engine, ObjectOffset, SmbGetX (Engine));
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Flag + SmbGetX (Engine))); // check enemy buffer flag
    if (!Engine->z)
        goto Chk_BB; // if set, branch to check enemy
    SmbSetA (Engine, SmbPeek (Engine, PseudoRandomBitReg + 1 + SmbGetX (Engine))); // otherwise get part of LSFR
    SmbSetY (Engine, SmbPeek (Engine, SecondaryHardMode)); // get secondary hard mode flag, use as offset
    SmbAndA (Engine, M(CannonBitmasks + SmbGetY (Engine))); // mask out bits of LSFR as decided by flag
    SmbCompare (Engine, SmbGetA (Engine), 0x06); // check to see if lower nybble is above certain value
    if (Engine->c)
        goto Chk_BB; // if so, branch to check enemy
    SmbSetY (Engine, SmbGetA (Engine)); // transfer masked contents of LSFR to Y as pseudorandom offset
    SmbSetA (Engine, SmbPeek (Engine, Cannon_PageLoc + SmbGetY (Engine))); // get page location
    if (Engine->z)
        goto Chk_BB; // if not set or on page 0, branch to check enemy
    SmbSetA (Engine, SmbPeek (Engine, Cannon_Timer + SmbGetY (Engine))); // get cannon timer
    if (Engine->z)
        goto FireCannon; // if expired, branch to fire cannon
    SmbSbcA (Engine, 0x00); // otherwise subtract borrow (note carry will always be clear here)
    SmbWriteByteRaw (Engine, Cannon_Timer + SmbGetY (Engine), SmbGetA (Engine)); // to count timer down
    goto Chk_BB; // then jump ahead to check enemy

FireCannon:
    SmbSetA (Engine, SmbPeek (Engine, TimerControl)); // if master timer control set,
    if (!Engine->z)
        goto Chk_BB; // branch to check enemy
    SmbSetA (Engine, 0x0e); // otherwise we start creating one
    SmbWriteByteRaw (Engine, Cannon_Timer + SmbGetY (Engine), SmbGetA (Engine)); // first, reset cannon timer
    SmbSetA (Engine, SmbPeek (Engine, Cannon_PageLoc + SmbGetY (Engine))); // get page location of cannon
    SmbWriteByteRaw (Engine, Enemy_PageLoc + SmbGetX (Engine), SmbGetA (Engine)); // save as page location of bullet bill
    SmbSetA (Engine, SmbPeek (Engine, Cannon_X_Position + SmbGetY (Engine))); // get horizontal coordinate of cannon
    SmbWriteByteRaw (Engine, Enemy_X_Position + SmbGetX (Engine), SmbGetA (Engine)); // save as horizontal coordinate of bullet bill
    SmbSetA (Engine, SmbPeek (Engine, Cannon_Y_Position + SmbGetY (Engine))); // get vertical coordinate of cannon
    Engine->c = 1;
    SmbSbcA (Engine, 0x08); // subtract eight pixels (because enemies are 24 pixels tall)
    SmbWriteByteRaw (Engine, Enemy_Y_Position + SmbGetX (Engine), SmbGetA (Engine)); // save as vertical coordinate of bullet bill
    SmbSetA (Engine, 0x01);
    SmbWriteByteRaw (Engine, Enemy_Y_HighPos + SmbGetX (Engine), SmbGetA (Engine)); // set vertical high byte of bullet bill
    SmbWriteByteRaw (Engine, Enemy_Flag + SmbGetX (Engine), SmbGetA (Engine)); // set buffer flag
    SmbShrA (Engine, 1); // shift right once to init A
    SmbWriteByteRaw (Engine, Enemy_State + SmbGetX (Engine), SmbGetA (Engine)); // then initialize enemy's state
    SmbSetA (Engine, 0x09);
    SmbWriteByteRaw (Engine, Enemy_BoundBoxCtrl + SmbGetX (Engine), SmbGetA (Engine)); // set bounding box size control for bullet bill
    SmbSetA (Engine, BulletBill_CannonVar);
    SmbWriteByteRaw (Engine, Enemy_ID + SmbGetX (Engine), SmbGetA (Engine)); // load identifier for bullet bill (cannon variant)
    goto Next3Slt; // move onto next slot

Chk_BB: // check enemy identifier for bullet bill (cannon variant)
    SmbSetA (Engine, SmbPeek (Engine, Enemy_ID + SmbGetX (Engine)));
    SmbCompare (Engine, SmbGetA (Engine), BulletBill_CannonVar);
    if (!Engine->z)
        goto Next3Slt; // if not found, branch to get next slot
    JSR (Engine, OffscreenBoundsCheck, 202); // otherwise, check to see if it went offscreen
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Flag + SmbGetX (Engine))); // check enemy buffer flag
    if (Engine->z)
        goto Next3Slt; // if not set, branch to get next slot
    JSR (Engine, GetEnemyOffscreenBits, 203); // otherwise, get offscreen information
    JSR (Engine, BulletBillHandler, 204); // then do sub to handle bullet bill

Next3Slt: // move onto next slot
    SmbSetX (Engine, SmbGetX (Engine) - 1);
    if (!Engine->n)
        goto ThreeSChk; // do this until first three slots are checked

ExCannon: // then leave
    goto Return;

//------------------------------------------------------------------------

BulletBillHandler:
    SmbSetA (Engine, SmbPeek (Engine, TimerControl)); // if master timer control set,
    if (!Engine->z)
        goto RunBBSubs; // branch to run subroutines except movement sub
    SmbSetA (Engine, SmbPeek (Engine, Enemy_State + SmbGetX (Engine)));
    if (!Engine->z)
        goto ChkDSte; // if bullet bill's state set, branch to check defeated state
    SmbSetA (Engine, SmbPeek (Engine, Enemy_OffscreenBits)); // otherwise load offscreen bits
    SmbAndA (Engine, 0xc); // mask out bits
    SmbCompare (Engine, SmbGetA (Engine), 0xc); // check to see if all bits are set
    if (Engine->z)
        goto KillBB; // if so, branch to kill this object
    SmbSetY (Engine, 0x01); // set to move right by default
    JSR (Engine, PlayerEnemyDiff, 205); // get horizontal difference between player and bullet bill
    if (Engine->n)
        goto SetupBB; // if enemy to the left of player, branch
    SmbSetY (Engine, SmbGetY (Engine) + 1); // otherwise increment to move left

SetupBB: // set bullet bill's moving direction
    SmbWriteByteRaw (Engine, Enemy_MovingDir + SmbGetX (Engine), SmbGetY (Engine));
    SmbSetY (Engine, SmbGetY (Engine) - 1); // decrement to use as offset
    SmbSetA (Engine, SmbPeek (Engine, BulletBillXSpdData + SmbGetY (Engine))); // get horizontal speed based on moving direction
    SmbWriteByteRaw (Engine, Enemy_X_Speed + SmbGetX (Engine), SmbGetA (Engine)); // and store it
    SmbSetA (Engine, SmbPeek (Engine, 0x00)); // get horizontal difference
    SmbAdcA (Engine, 0x28); // add 40 pixels
    SmbCompare (Engine, SmbGetA (Engine), 0x50); // if less than a certain amount, player is too close
    if (!Engine->c)
        goto KillBB; // to cannon either on left or right side, thus branch
    SmbSetA (Engine, 0x01);
    SmbWriteByteRaw (Engine, Enemy_State + SmbGetX (Engine), SmbGetA (Engine)); // otherwise set bullet bill's state
    SmbSetA (Engine, 0x0a);
    SmbWriteByteRaw (Engine, EnemyFrameTimer + SmbGetX (Engine), SmbGetA (Engine)); // set enemy frame timer
    SmbSetA (Engine, Sfx_Blast);
    SmbWriteByteRaw (Engine, Square2SoundQueue, SmbGetA (Engine)); // play fireworks/gunfire sound

ChkDSte: // check enemy state for d5 set
    SmbSetA (Engine, SmbPeek (Engine, Enemy_State + SmbGetX (Engine)));
    SmbAndA (Engine, 0x20);
    if (Engine->z)
        goto BBFly; // if not set, skip to move horizontally
    JSR (Engine, MoveD_EnemyVertically, 206); // otherwise do sub to move bullet bill vertically

BBFly: // do sub to move bullet bill horizontally
    JSR (Engine, MoveEnemyHorizontally, 207);

RunBBSubs: // get offscreen information
    JSR (Engine, GetEnemyOffscreenBits, 208);
    JSR (Engine, RelativeEnemyPosition, 209); // get relative coordinates
    JSR (Engine, GetEnemyBoundBox, 210); // get bounding box coordinates
    JSR (Engine, PlayerEnemyCollision, 211); // handle player to enemy collisions
    goto EnemyGfxHandler; // draw the bullet bill and leave

KillBB: // kill bullet bill and leave
    JSR (Engine, EraseEnemyObject, 212);
    goto Return;

//------------------------------------------------------------------------

SpawnHammerObj:
    SmbSetA (Engine, SmbPeek (Engine, PseudoRandomBitReg + 1)); // get pseudorandom bits from
    SmbAndA (Engine, 0x7); // second part of LSFR
    if (!Engine->z)
        goto SetMOfs; // if any bits are set, branch and use as offset
    SmbSetA (Engine, SmbPeek (Engine, PseudoRandomBitReg + 1));
    SmbAndA (Engine, 0x8); // get d3 from same part of LSFR

SetMOfs: // use either d3 or d2-d0 for offset here
    SmbSetY (Engine, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, Misc_State + SmbGetY (Engine))); // if any values loaded in
    if (!Engine->z)
        goto NoHammer; // $2a-$32 where offset is then leave with carry clear
    SmbSetX (Engine, SmbPeek (Engine, HammerEnemyOfsData + SmbGetY (Engine))); // get offset of enemy slot to check using Y as offset
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Flag + SmbGetX (Engine))); // check enemy buffer flag at offset
    if (!Engine->z)
        goto NoHammer; // if buffer flag set, branch to leave with carry clear
    SmbSetX (Engine, SmbPeek (Engine, ObjectOffset)); // get original enemy object offset
    SmbSetA (Engine, SmbGetX (Engine));
    SmbWriteByteRaw (Engine, HammerEnemyOffset + SmbGetY (Engine), SmbGetA (Engine)); // save here
    SmbSetA (Engine, 0x90);
    SmbWriteByteRaw (Engine, Misc_State + SmbGetY (Engine), SmbGetA (Engine)); // save hammer's state here
    SmbSetA (Engine, 0x07);
    SmbWriteByteRaw (Engine, Misc_BoundBoxCtrl + SmbGetY (Engine), SmbGetA (Engine)); // set something else entirely, here
    Engine->c = 1; // return with carry set
    goto Return;

//------------------------------------------------------------------------

NoHammer: // get original enemy object offset
    SmbSetX (Engine, SmbPeek (Engine, ObjectOffset));
    Engine->c = 0; // return with carry clear
    goto Return;

//------------------------------------------------------------------------

ProcHammerObj:
    SmbSetA (Engine, SmbPeek (Engine, TimerControl)); // if master timer control set
    if (!Engine->z)
        goto RunHSubs; // skip all of this code and go to last subs at the end
    SmbSetA (Engine, SmbPeek (Engine, Misc_State + SmbGetX (Engine))); // otherwise get hammer's state
    SmbAndA (Engine, 0x7f); // mask out d7
    SmbSetY (Engine, SmbPeek (Engine, HammerEnemyOffset + SmbGetX (Engine))); // get enemy object offset that spawned this hammer
    SmbCompare (Engine, SmbGetA (Engine), 0x02); // check hammer's state
    if (Engine->z)
        goto SetHSpd; // if currently at 2, branch
    if (Engine->c)
        goto SetHPos; // if greater than 2, branch elsewhere
    SmbSetA (Engine, SmbGetX (Engine));
    Engine->c = 0; // add 13 bytes to use
    SmbAdcA (Engine, 0x0d); // proper misc object
    SmbSetX (Engine, SmbGetA (Engine)); // return offset to X
    SmbSetA (Engine, 0x10);
    SmbWriteByteRaw (Engine, 0x00, SmbGetA (Engine)); // set downward movement force
    SmbSetA (Engine, 0x0f);
    SmbWriteByteRaw (Engine, 0x01, SmbGetA (Engine)); // set upward movement force (not used)
    SmbSetA (Engine, 0x04);
    SmbWriteByteRaw (Engine, 0x02, SmbGetA (Engine)); // set maximum vertical speed
    SmbSetA (Engine, 0x00); // set A to impose gravity on hammer
    JSR (Engine, ImposeGravity, 213); // do sub to impose gravity on hammer and move vertically
    JSR (Engine, MoveObjectHorizontally, 214); // do sub to move it horizontally
    SmbSetX (Engine, SmbPeek (Engine, ObjectOffset)); // get original misc object offset
    goto RunAllH; // branch to essential subroutines

SetHSpd:
    SmbSetA (Engine, 0xfe);
    SmbWriteByteRaw (Engine, Misc_Y_Speed + SmbGetX (Engine), SmbGetA (Engine)); // set hammer's vertical speed
    SmbSetA (Engine, SmbPeek (Engine, Enemy_State + SmbGetY (Engine))); // get enemy object state
    SmbAndA (Engine, 0xf7); // mask out d3
    SmbWriteByteRaw (Engine, Enemy_State + SmbGetY (Engine), SmbGetA (Engine)); // store new state
    SmbSetX (Engine, SmbPeek (Engine, Enemy_MovingDir + SmbGetY (Engine))); // get enemy's moving direction
    SmbSetX (Engine, SmbGetX (Engine) - 1); // decrement to use as offset
    SmbSetA (Engine, SmbPeek (Engine, HammerXSpdData + SmbGetX (Engine))); // get proper speed to use based on moving direction
    SmbSetX (Engine, SmbPeek (Engine, ObjectOffset)); // reobtain hammer's buffer offset
    SmbWriteByteRaw (Engine, Misc_X_Speed + SmbGetX (Engine), SmbGetA (Engine)); // set hammer's horizontal speed

SetHPos: // decrement hammer's state
    SmbDecMem (Engine, Misc_State + SmbGetX (Engine));
    SmbSetA (Engine, SmbPeek (Engine, Enemy_X_Position + SmbGetY (Engine))); // get enemy's horizontal position
    Engine->c = 0;
    SmbAdcA (Engine, 0x02); // set position 2 pixels to the right
    SmbWriteByteRaw (Engine, Misc_X_Position + SmbGetX (Engine), SmbGetA (Engine)); // store as hammer's horizontal position
    SmbSetA (Engine, SmbPeek (Engine, Enemy_PageLoc + SmbGetY (Engine))); // get enemy's page location
    SmbAdcA (Engine, 0x00); // add carry
    SmbWriteByteRaw (Engine, Misc_PageLoc + SmbGetX (Engine), SmbGetA (Engine)); // store as hammer's page location
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Y_Position + SmbGetY (Engine))); // get enemy's vertical position
    Engine->c = 1;
    SmbSbcA (Engine, 0x0a); // move position 10 pixels upward
    SmbWriteByteRaw (Engine, Misc_Y_Position + SmbGetX (Engine), SmbGetA (Engine)); // store as hammer's vertical position
    SmbSetA (Engine, 0x01);
    SmbWriteByteRaw (Engine, Misc_Y_HighPos + SmbGetX (Engine), SmbGetA (Engine)); // set hammer's vertical high byte
    if (!Engine->z)
        goto RunHSubs; // unconditional branch to skip first routine

RunAllH: // handle collisions
    JSR (Engine, PlayerHammerCollision, 215);

RunHSubs: // get offscreen information
    JSR (Engine, GetMiscOffscreenBits, 216);
    JSR (Engine, RelativeMiscPosition, 217); // get relative coordinates
    JSR (Engine, GetMiscBoundBox, 218); // get bounding box coordinates
    JSR (Engine, DrawHammer, 219); // draw the hammer
    goto Return; // and we are done here

//------------------------------------------------------------------------

CoinBlock:
    JSR (Engine, FindEmptyMiscSlot, 220); // set offset for empty or last misc object buffer slot
    SmbSetA (Engine, SmbPeek (Engine, Block_PageLoc + SmbGetX (Engine))); // get page location of block object
    SmbWriteByteRaw (Engine, Misc_PageLoc + SmbGetY (Engine), SmbGetA (Engine)); // store as page location of misc object
    SmbSetA (Engine, SmbPeek (Engine, Block_X_Position + SmbGetX (Engine))); // get horizontal coordinate of block object
    SmbOraA (Engine, 0x05); // add 5 pixels
    SmbWriteByteRaw (Engine, Misc_X_Position + SmbGetY (Engine), SmbGetA (Engine)); // store as horizontal coordinate of misc object
    SmbSetA (Engine, SmbPeek (Engine, Block_Y_Position + SmbGetX (Engine))); // get vertical coordinate of block object
    SmbSbcA (Engine, 0x10); // subtract 16 pixels
    SmbWriteByteRaw (Engine, Misc_Y_Position + SmbGetY (Engine), SmbGetA (Engine)); // store as vertical coordinate of misc object
    goto JCoinC; // jump to rest of code as applies to this misc object

SetupJumpCoin:
    JSR (Engine, FindEmptyMiscSlot, 221); // set offset for empty or last misc object buffer slot
    SmbSetA (Engine, SmbPeek (Engine, Block_PageLoc2 + SmbGetX (Engine))); // get page location saved earlier
    SmbWriteByteRaw (Engine, Misc_PageLoc + SmbGetY (Engine), SmbGetA (Engine)); // and save as page location for misc object
    SmbSetA (Engine, SmbPeek (Engine, 0x06)); // get low byte of block buffer offset
    SmbShlA (Engine, 1);
    SmbShlA (Engine, 1); // multiply by 16 to use lower nybble
    SmbShlA (Engine, 1);
    SmbShlA (Engine, 1);
    SmbOraA (Engine, 0x05); // add five pixels
    SmbWriteByteRaw (Engine, Misc_X_Position + SmbGetY (Engine), SmbGetA (Engine)); // save as horizontal coordinate for misc object
    SmbSetA (Engine, SmbPeek (Engine, 0x02)); // get vertical high nybble offset from earlier
    SmbAdcA (Engine, 0x20); // add 32 pixels for the status bar
    SmbWriteByteRaw (Engine, Misc_Y_Position + SmbGetY (Engine), SmbGetA (Engine)); // store as vertical coordinate

JCoinC:
    SmbSetA (Engine, 0xfb);
    SmbWriteByteRaw (Engine, Misc_Y_Speed + SmbGetY (Engine), SmbGetA (Engine)); // set vertical speed
    SmbSetA (Engine, 0x01);
    SmbWriteByteRaw (Engine, Misc_Y_HighPos + SmbGetY (Engine), SmbGetA (Engine)); // set vertical high byte
    SmbWriteByteRaw (Engine, Misc_State + SmbGetY (Engine), SmbGetA (Engine)); // set state for misc object
    SmbWriteByteRaw (Engine, Square2SoundQueue, SmbGetA (Engine)); // load coin grab sound
    SmbWriteByteRaw (Engine, ObjectOffset, SmbGetX (Engine)); // store current control bit as misc object offset 
    JSR (Engine, GiveOneCoin, 222); // update coin tally on the screen and coin amount variable
    SmbIncMem (Engine, CoinTallyFor1Ups); // increment coin tally used to activate 1-up block flag
    goto Return;

//------------------------------------------------------------------------

FindEmptyMiscSlot:
    SmbSetY (Engine, 0x08); // start at end of misc objects buffer

FMiscLoop: // get misc object state
    SmbSetA (Engine, SmbPeek (Engine, Misc_State + SmbGetY (Engine)));
    if (Engine->z)
        goto UseMiscS; // branch if none found to use current offset
    SmbSetY (Engine, SmbGetY (Engine) - 1); // decrement offset
    SmbCompare (Engine, SmbGetY (Engine), 0x05); // do this for three slots
    if (!Engine->z)
        goto FMiscLoop; // do this until all slots are checked
    SmbSetY (Engine, 0x08); // if no empty slots found, use last slot

UseMiscS: // store offset of misc object buffer here (residual)
    SmbWriteByteRaw (Engine, JumpCoinMiscOffset, SmbGetY (Engine));
    goto Return;

//------------------------------------------------------------------------

MiscObjectsCore:
    SmbSetX (Engine, 0x08); // set at end of misc object buffer

MiscLoop: // store misc object offset here
    SmbWriteByteRaw (Engine, ObjectOffset, SmbGetX (Engine));
    SmbSetA (Engine, SmbPeek (Engine, Misc_State + SmbGetX (Engine))); // check misc object state
    if (Engine->z)
        goto MiscLoopBack; // branch to check next slot
    SmbShlA (Engine, 1); // otherwise shift d7 into carry
    if (!Engine->c)
        goto ProcJumpCoin; // if d7 not set, jumping coin, thus skip to rest of code here
    JSR (Engine, ProcHammerObj, 223); // otherwise go to process hammer,
    goto MiscLoopBack; // then check next slot

ProcJumpCoin:
    SmbSetY (Engine, SmbPeek (Engine, Misc_State + SmbGetX (Engine))); // check misc object state
    SmbSetY (Engine, SmbGetY (Engine) - 1); // decrement to see if it's set to 1
    if (Engine->z)
        goto JCoinRun; // if so, branch to handle jumping coin
    SmbIncMem (Engine, Misc_State + SmbGetX (Engine)); // otherwise increment state to either start off or as timer
    SmbSetA (Engine, SmbPeek (Engine, Misc_X_Position + SmbGetX (Engine))); // get horizontal coordinate for misc object
    Engine->c = 0; // whether its jumping coin (state 0 only) or floatey number
    SmbAdcA (Engine, M(ScrollAmount)); // add current scroll speed
    SmbWriteByteRaw (Engine, Misc_X_Position + SmbGetX (Engine), SmbGetA (Engine)); // store as new horizontal coordinate
    SmbSetA (Engine, SmbPeek (Engine, Misc_PageLoc + SmbGetX (Engine))); // get page location
    SmbAdcA (Engine, 0x00); // add carry
    SmbWriteByteRaw (Engine, Misc_PageLoc + SmbGetX (Engine), SmbGetA (Engine)); // store as new page location
    SmbSetA (Engine, SmbPeek (Engine, Misc_State + SmbGetX (Engine)));
    SmbCompare (Engine, SmbGetA (Engine), 0x30); // check state of object for preset value
    if (!Engine->z)
        goto RunJCSubs; // if not yet reached, branch to subroutines
    SmbSetA (Engine, 0x00);
    SmbWriteByteRaw (Engine, Misc_State + SmbGetX (Engine), SmbGetA (Engine)); // otherwise nullify object state
    goto MiscLoopBack; // and move onto next slot

JCoinRun:
    SmbSetA (Engine, SmbGetX (Engine));
    Engine->c = 0; // add 13 bytes to offset for next subroutine
    SmbAdcA (Engine, 0x0d);
    SmbSetX (Engine, SmbGetA (Engine));
    SmbSetA (Engine, 0x50); // set downward movement amount
    SmbWriteByteRaw (Engine, 0x00, SmbGetA (Engine));
    SmbSetA (Engine, 0x06); // set maximum vertical speed
    SmbWriteByteRaw (Engine, 0x02, SmbGetA (Engine));
    SmbShrA (Engine, 1); // divide by 2 and set
    SmbWriteByteRaw (Engine, 0x01, SmbGetA (Engine)); // as upward movement amount (apparently residual)
    SmbSetA (Engine, 0x00); // set A to impose gravity on jumping coin
    JSR (Engine, ImposeGravity, 224); // do sub to move coin vertically and impose gravity on it
    SmbSetX (Engine, SmbPeek (Engine, ObjectOffset)); // get original misc object offset
    SmbSetA (Engine, SmbPeek (Engine, Misc_Y_Speed + SmbGetX (Engine))); // check vertical speed
    SmbCompare (Engine, SmbGetA (Engine), 0x05);
    if (!Engine->z)
        goto RunJCSubs; // if not moving downward fast enough, keep state as-is
    SmbIncMem (Engine, Misc_State + SmbGetX (Engine)); // otherwise increment state to change to floatey number

RunJCSubs: // get relative coordinates
    JSR (Engine, RelativeMiscPosition, 225);
    JSR (Engine, GetMiscOffscreenBits, 226); // get offscreen information
    JSR (Engine, GetMiscBoundBox, 227); // get bounding box coordinates (why?)
    JSR (Engine, JCoinGfxHandler, 228); // draw the coin or floatey number

MiscLoopBack:
    SmbSetX (Engine, SmbGetX (Engine) - 1); // decrement misc object offset
    if (!Engine->n)
        goto MiscLoop; // loop back until all misc objects handled
    goto Return; // then leave

//------------------------------------------------------------------------

GiveOneCoin:
    SmbSetA (Engine, 0x01); // set digit modifier to add 1 coin
    SmbWriteByteRaw (Engine, DigitModifier + 5, SmbGetA (Engine)); // to the current player's coin tally
    SmbSetX (Engine, SmbPeek (Engine, CurrentPlayer)); // get current player on the screen
    SmbSetY (Engine, SmbPeek (Engine, CoinTallyOffsets + SmbGetX (Engine))); // get offset for player's coin tally
    JSR (Engine, DigitsMathRoutine, 229); // update the coin tally
    SmbIncMem (Engine, CoinTally); // increment onscreen player's coin amount
    SmbSetA (Engine, SmbPeek (Engine, CoinTally));
    SmbCompare (Engine, SmbGetA (Engine), 100); // does player have 100 coins yet?
    if (!Engine->z)
        goto CoinPoints; // if not, skip all of this
    SmbSetA (Engine, 0x00);
    SmbWriteByteRaw (Engine, CoinTally, SmbGetA (Engine)); // otherwise, reinitialize coin amount
    SmbIncMem (Engine, NumberofLives); // give the player an extra life
    SmbSetA (Engine, Sfx_ExtraLife);
    SmbWriteByteRaw (Engine, Square2SoundQueue, SmbGetA (Engine)); // play 1-up sound

CoinPoints:
    SmbSetA (Engine, 0x02); // set digit modifier to award
    SmbWriteByteRaw (Engine, DigitModifier + 4, SmbGetA (Engine)); // 200 points to the player

AddToScore:
    SmbSetX (Engine, SmbPeek (Engine, CurrentPlayer)); // get current player
    SmbSetY (Engine, SmbPeek (Engine, ScoreOffsets + SmbGetX (Engine))); // get offset for player's score
    JSR (Engine, DigitsMathRoutine, 230); // update the score internally with value in digit modifier

GetSBNybbles:
    SmbSetY (Engine, SmbPeek (Engine, CurrentPlayer)); // get current player
    SmbSetA (Engine, SmbPeek (Engine, StatusBarNybbles + SmbGetY (Engine))); // get nybbles based on player, use to update score and coins

UpdateNumber:
    JSR (Engine, PrintStatusBarNumbers, 231); // print status bar numbers based on nybbles, whatever they be
    SmbSetY (Engine, SmbPeek (Engine, VRAM_Buffer1_Offset));
    SmbSetA (Engine, SmbPeek (Engine, VRAM_Buffer1 - 6 + SmbGetY (Engine))); // check highest digit of score
    if (!Engine->z)
        goto NoZSup; // if zero, overwrite with space tile for zero suppression
    SmbSetA (Engine, 0x24);
    SmbWriteByteRaw (Engine, VRAM_Buffer1 - 6 + SmbGetY (Engine), SmbGetA (Engine));

NoZSup: // get enemy object buffer offset
    SmbSetX (Engine, SmbPeek (Engine, ObjectOffset));
    goto Return;

//------------------------------------------------------------------------

SetupPowerUp:
    SmbSetA (Engine, PowerUpObject); // load power-up identifier into
    SmbWriteByteRaw (Engine, Enemy_ID + 5, SmbGetA (Engine)); // special use slot of enemy object buffer
    SmbSetA (Engine, SmbPeek (Engine, Block_PageLoc + SmbGetX (Engine))); // store page location of block object
    SmbWriteByteRaw (Engine, Enemy_PageLoc + 5, SmbGetA (Engine)); // as page location of power-up object
    SmbSetA (Engine, SmbPeek (Engine, Block_X_Position + SmbGetX (Engine))); // store horizontal coordinate of block object
    SmbWriteByteRaw (Engine, Enemy_X_Position + 5, SmbGetA (Engine)); // as horizontal coordinate of power-up object
    SmbSetA (Engine, 0x01);
    SmbWriteByteRaw (Engine, Enemy_Y_HighPos + 5, SmbGetA (Engine)); // set vertical high byte of power-up object
    SmbSetA (Engine, SmbPeek (Engine, Block_Y_Position + SmbGetX (Engine))); // get vertical coordinate of block object
    Engine->c = 1;
    SmbSbcA (Engine, 0x08); // subtract 8 pixels
    SmbWriteByteRaw (Engine, Enemy_Y_Position + 5, SmbGetA (Engine)); // and use as vertical coordinate of power-up object

PwrUpJmp: // this is a residual jump point in enemy object jump table
    SmbSetA (Engine, 0x01);
    SmbWriteByteRaw (Engine, Enemy_State + 5, SmbGetA (Engine)); // set power-up object's state
    SmbWriteByteRaw (Engine, Enemy_Flag + 5, SmbGetA (Engine)); // set buffer flag
    SmbSetA (Engine, 0x03);
    SmbWriteByteRaw (Engine, Enemy_BoundBoxCtrl + 5, SmbGetA (Engine)); // set bounding box size control for power-up object
    SmbSetA (Engine, SmbPeek (Engine, PowerUpType));
    SmbCompare (Engine, SmbGetA (Engine), 0x02); // check currently loaded power-up type
    if (Engine->c)
        goto PutBehind; // if star or 1-up, branch ahead
    SmbSetA (Engine, SmbPeek (Engine, PlayerStatus)); // otherwise check player's current status
    SmbCompare (Engine, SmbGetA (Engine), 0x02);
    if (!Engine->c)
        goto StrType; // if player not fiery, use status as power-up type
    SmbShrA (Engine, 1); // otherwise shift right to force fire flower type

StrType: // store type here
    SmbWriteByteRaw (Engine, PowerUpType, SmbGetA (Engine));

PutBehind:
    SmbSetA (Engine, 0x20);
    SmbWriteByteRaw (Engine, Enemy_SprAttrib + 5, SmbGetA (Engine)); // set background priority bit
    SmbSetA (Engine, Sfx_GrowPowerUp);
    SmbWriteByteRaw (Engine, Square2SoundQueue, SmbGetA (Engine)); // load power-up reveal sound and leave
    goto Return;

//------------------------------------------------------------------------

PowerUpObjHandler:
    SmbSetX (Engine, 0x05); // set object offset for last slot in enemy object buffer
    SmbWriteByteRaw (Engine, ObjectOffset, SmbGetX (Engine));
    SmbSetA (Engine, SmbPeek (Engine, Enemy_State + 5)); // check power-up object's state
    if (Engine->z)
        goto ExitPUp; // if not set, branch to leave
    SmbShlA (Engine, 1); // shift to check if d7 was set in object state
    if (!Engine->c)
        goto GrowThePowerUp; // if not set, branch ahead to skip this part
    SmbSetA (Engine, SmbPeek (Engine, TimerControl)); // if master timer control set,
    if (!Engine->z)
        goto RunPUSubs; // branch ahead to enemy object routines
    SmbSetA (Engine, SmbPeek (Engine, PowerUpType)); // check power-up type
    if (Engine->z)
        goto ShroomM; // if normal mushroom, branch ahead to move it
    SmbCompare (Engine, SmbGetA (Engine), 0x03);
    if (Engine->z)
        goto ShroomM; // if 1-up mushroom, branch ahead to move it
    SmbCompare (Engine, SmbGetA (Engine), 0x02);
    if (!Engine->z)
        goto RunPUSubs; // if not star, branch elsewhere to skip movement
    JSR (Engine, MoveJumpingEnemy, 232); // otherwise impose gravity on star power-up and make it jump
    JSR (Engine, EnemyJump, 233); // note that green paratroopa shares the same code here 
    goto RunPUSubs; // then jump to other power-up subroutines

ShroomM: // do sub to make mushrooms move
    JSR (Engine, MoveNormalEnemy, 234);
    JSR (Engine, EnemyToBGCollisionDet, 235); // deal with collisions
    goto RunPUSubs; // run the other subroutines

GrowThePowerUp:
    SmbSetA (Engine, SmbPeek (Engine, FrameCounter)); // get frame counter
    SmbAndA (Engine, 0x03); // mask out all but 2 LSB
    if (!Engine->z)
        goto ChkPUSte; // if any bits set here, branch
    SmbDecMem (Engine, Enemy_Y_Position + 5); // otherwise decrement vertical coordinate slowly
    SmbSetA (Engine, SmbPeek (Engine, Enemy_State + 5)); // load power-up object state
    SmbIncMem (Engine, Enemy_State + 5); // increment state for next frame (to make power-up rise)
    SmbCompare (Engine, SmbGetA (Engine), 0x11); // if power-up object state not yet past 16th pixel,
    if (!Engine->c)
        goto ChkPUSte; // branch ahead to last part here
    SmbSetA (Engine, 0x10);
    SmbWriteByteRaw (Engine, Enemy_X_Speed + SmbGetX (Engine), SmbGetA (Engine)); // otherwise set horizontal speed
    SmbSetA (Engine, 0x80);
    SmbWriteByteRaw (Engine, Enemy_State + 5, SmbGetA (Engine)); // and then set d7 in power-up object's state
    SmbShlA (Engine, 1); // shift once to init A
    SmbWriteByteRaw (Engine, Enemy_SprAttrib + 5, SmbGetA (Engine)); // initialize background priority bit set here
    SmbRolA (Engine); // rotate A to set right moving direction
    SmbWriteByteRaw (Engine, Enemy_MovingDir + SmbGetX (Engine), SmbGetA (Engine)); // set moving direction

ChkPUSte: // check power-up object's state
    SmbSetA (Engine, SmbPeek (Engine, Enemy_State + 5));
    SmbCompare (Engine, SmbGetA (Engine), 0x06); // for if power-up has risen enough
    if (!Engine->c)
        goto ExitPUp; // if not, don't even bother running these routines

RunPUSubs: // get coordinates relative to screen
    JSR (Engine, RelativeEnemyPosition, 236);
    JSR (Engine, GetEnemyOffscreenBits, 237); // get offscreen bits
    JSR (Engine, GetEnemyBoundBox, 238); // get bounding box coordinates
    JSR (Engine, DrawPowerUp, 239); // draw the power-up object
    JSR (Engine, PlayerEnemyCollision, 240); // check for collision with player
    JSR (Engine, OffscreenBoundsCheck, 241); // check to see if it went offscreen

ExitPUp: // and we're done
    goto Return;

//------------------------------------------------------------------------

PlayerHeadCollision:
    SmbPha (Engine); // store metatile number to stack
    SmbSetA (Engine, 0x11); // load unbreakable block object state by default
    SmbSetX (Engine, SmbPeek (Engine, SprDataOffset_Ctrl)); // load offset control bit here
    SmbSetY (Engine, SmbPeek (Engine, PlayerSize)); // check player's size
    if (!Engine->z)
        goto DBlockSte; // if small, branch
    SmbSetA (Engine, 0x12); // otherwise load breakable block object state

DBlockSte: // store into block object buffer
    SmbWriteByteRaw (Engine, Block_State + SmbGetX (Engine), SmbGetA (Engine));
    JSR (Engine, DestroyBlockMetatile, 242); // store blank metatile in vram buffer to write to name table
    SmbSetX (Engine, SmbPeek (Engine, SprDataOffset_Ctrl)); // load offset control bit
    SmbSetA (Engine, SmbPeek (Engine, 0x02)); // get vertical high nybble offset used in block buffer routine
    SmbWriteByteRaw (Engine, Block_Orig_YPos + SmbGetX (Engine), SmbGetA (Engine)); // set as vertical coordinate for block object
    SmbSetY (Engine, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, 0x06)); // get low byte of block buffer address used in same routine
    SmbWriteByteRaw (Engine, Block_BBuf_Low + SmbGetX (Engine), SmbGetA (Engine)); // save as offset here to be used later
    SmbSetA (Engine, M(W(0x06) + SmbGetY (Engine))); // get contents of block buffer at old address at $06, $07
    JSR (Engine, BlockBumpedChk, 243); // do a sub to check which block player bumped head on
    SmbWriteByteRaw (Engine, 0x00, SmbGetA (Engine)); // store metatile here
    SmbSetY (Engine, SmbPeek (Engine, PlayerSize)); // check player's size
    if (!Engine->z)
        goto ChkBrick; // if small, use metatile itself as contents of A
    SmbSetA (Engine, SmbGetY (Engine)); // otherwise init A (note: big = 0)

ChkBrick: // if no match was found in previous sub, skip ahead
    if (!Engine->c)
        goto PutMTileB;
    SmbSetY (Engine, 0x11); // otherwise load unbreakable state into block object buffer
    SmbWriteByteRaw (Engine, Block_State + SmbGetX (Engine), SmbGetY (Engine)); // note this applies to both player sizes
    SmbSetA (Engine, 0xc4); // load empty block metatile into A for now
    SmbSetY (Engine, SmbPeek (Engine, 0x00)); // get metatile from before
    SmbCompare (Engine, SmbGetY (Engine), 0x58); // is it brick with coins (with line)?
    if (Engine->z)
        goto StartBTmr; // if so, branch
    SmbCompare (Engine, SmbGetY (Engine), 0x5d); // is it brick with coins (without line)?
    if (!Engine->z)
        goto PutMTileB; // if not, branch ahead to store empty block metatile

StartBTmr: // check brick coin timer flag
    SmbSetA (Engine, SmbPeek (Engine, BrickCoinTimerFlag));
    if (!Engine->z)
        goto ContBTmr; // if set, timer expired or counting down, thus branch
    SmbSetA (Engine, 0x0b);
    SmbWriteByteRaw (Engine, BrickCoinTimer, SmbGetA (Engine)); // if not set, set brick coin timer
    SmbIncMem (Engine, BrickCoinTimerFlag); // and set flag linked to it

ContBTmr: // check brick coin timer
    SmbSetA (Engine, SmbPeek (Engine, BrickCoinTimer));
    if (!Engine->z)
        goto PutOldMT; // if not yet expired, branch to use current metatile
    SmbSetY (Engine, 0xc4); // otherwise use empty block metatile

PutOldMT: // put metatile into A
    SmbSetA (Engine, SmbGetY (Engine));

PutMTileB: // store whatever metatile be appropriate here
    SmbWriteByteRaw (Engine, Block_Metatile + SmbGetX (Engine), SmbGetA (Engine));
    JSR (Engine, InitBlock_XY_Pos, 244); // get block object horizontal coordinates saved
    SmbSetY (Engine, SmbPeek (Engine, 0x02)); // get vertical high nybble offset
    SmbSetA (Engine, 0x23);
    SmbWriteByteRaw (Engine, W(0x06) + SmbGetY (Engine), SmbGetA (Engine)); // write blank metatile $23 to block buffer
    SmbSetA (Engine, 0x10);
    SmbWriteByteRaw (Engine, BlockBounceTimer, SmbGetA (Engine)); // set block bounce timer
    SmbPla (Engine); // pull original metatile from stack
    SmbWriteByteRaw (Engine, 0x05, SmbGetA (Engine)); // and save here
    SmbSetY (Engine, 0x00); // set default offset
    SmbSetA (Engine, SmbPeek (Engine, CrouchingFlag)); // is player crouching?
    if (!Engine->z)
        goto SmallBP; // if so, branch to increment offset
    SmbSetA (Engine, SmbPeek (Engine, PlayerSize)); // is player big?
    if (Engine->z)
        goto BigBP; // if so, branch to use default offset

SmallBP: // increment for small or big and crouching
    SmbSetY (Engine, SmbGetY (Engine) + 1);

BigBP: // get player's vertical coordinate
    SmbSetA (Engine, SmbPeek (Engine, Player_Y_Position));
    Engine->c = 0;
    SmbAdcA (Engine, M(BlockYPosAdderData + SmbGetY (Engine))); // add value determined by size
    SmbAndA (Engine, 0xf0); // mask out low nybble to get 16-pixel correspondence
    SmbWriteByteRaw (Engine, Block_Y_Position + SmbGetX (Engine), SmbGetA (Engine)); // save as vertical coordinate for block object
    SmbSetY (Engine, SmbPeek (Engine, Block_State + SmbGetX (Engine))); // get block object state
    SmbCompare (Engine, SmbGetY (Engine), 0x11);
    if (Engine->z)
        goto Unbreak; // if set to value loaded for unbreakable, branch
    JSR (Engine, BrickShatter, 245); // execute code for breakable brick
    goto InvOBit; // skip subroutine to do last part of code here

Unbreak: // execute code for unbreakable brick or question block
    JSR (Engine, BumpBlock, 246);

InvOBit: // invert control bit used by block objects
    SmbSetA (Engine, SmbPeek (Engine, SprDataOffset_Ctrl));
    SmbEorA (Engine, 0x01); // and floatey numbers
    SmbWriteByteRaw (Engine, SprDataOffset_Ctrl, SmbGetA (Engine));
    goto Return; // leave!

//------------------------------------------------------------------------

InitBlock_XY_Pos:
    SmbSetA (Engine, SmbPeek (Engine, Player_X_Position)); // get player's horizontal coordinate
    Engine->c = 0;
    SmbAdcA (Engine, 0x08); // add eight pixels
    SmbAndA (Engine, 0xf0); // mask out low nybble to give 16-pixel correspondence
    SmbWriteByteRaw (Engine, Block_X_Position + SmbGetX (Engine), SmbGetA (Engine)); // save as horizontal coordinate for block object
    SmbSetA (Engine, SmbPeek (Engine, Player_PageLoc));
    SmbAdcA (Engine, 0x00); // add carry to page location of player
    SmbWriteByteRaw (Engine, Block_PageLoc + SmbGetX (Engine), SmbGetA (Engine)); // save as page location of block object
    SmbWriteByteRaw (Engine, Block_PageLoc2 + SmbGetX (Engine), SmbGetA (Engine)); // save elsewhere to be used later
    SmbSetA (Engine, SmbPeek (Engine, Player_Y_HighPos));
    SmbWriteByteRaw (Engine, Block_Y_HighPos + SmbGetX (Engine), SmbGetA (Engine)); // save vertical high byte of player into
    goto Return; // vertical high byte of block object and leave

//------------------------------------------------------------------------

BumpBlock:
    JSR (Engine, CheckTopOfBlock, 247); // check to see if there's a coin directly above this block
    SmbSetA (Engine, Sfx_Bump);
    SmbWriteByteRaw (Engine, Square1SoundQueue, SmbGetA (Engine)); // play bump sound
    SmbSetA (Engine, 0x00);
    SmbWriteByteRaw (Engine, Block_X_Speed + SmbGetX (Engine), SmbGetA (Engine)); // initialize horizontal speed for block object
    SmbWriteByteRaw (Engine, Block_Y_MoveForce + SmbGetX (Engine), SmbGetA (Engine)); // init fractional movement force
    SmbWriteByteRaw (Engine, Player_Y_Speed, SmbGetA (Engine)); // init player's vertical speed
    SmbSetA (Engine, 0xfe);
    SmbWriteByteRaw (Engine, Block_Y_Speed + SmbGetX (Engine), SmbGetA (Engine)); // set vertical speed for block object
    SmbSetA (Engine, SmbPeek (Engine, 0x05)); // get original metatile from stack
    JSR (Engine, BlockBumpedChk, 248); // do a sub to check which block player bumped head on
    if (!Engine->c)
        goto ExitBlockChk; // if no match was found, branch to leave
    SmbSetA (Engine, SmbGetY (Engine)); // move block number to A
    SmbCompare (Engine, SmbGetA (Engine), 0x09); // if block number was within 0-8 range,
    if (!Engine->c)
        goto BlockCode; // branch to use current number
    SmbSbcA (Engine, 0x05); // otherwise subtract 5 for second set to get proper number

BlockCode: // run appropriate subroutine depending on block number
    switch (SmbGetA (Engine))
    {
    case 0:
        goto MushFlowerBlock;
    case 1:
        goto CoinBlock;
    case 2:
        goto CoinBlock;
    case 3:
        goto ExtraLifeMushBlock;
    case 4:
        goto MushFlowerBlock;
    case 5:
        goto VineBlock;
    case 6:
        goto StarBlock;
    case 7:
        goto CoinBlock;
    case 8:
        goto ExtraLifeMushBlock;
    }

MushFlowerBlock:
    SmbSetA (Engine, 0x00); // load mushroom/fire flower into power-up type
    goto Skip_4;

StarBlock:
    SmbSetA (Engine, 0x02); // load star into power-up type
Skip_4:
    goto Skip_5;

ExtraLifeMushBlock:
    SmbSetA (Engine, 0x03); // load 1-up mushroom into power-up type
Skip_5:
    SmbWriteByteRaw (Engine, 0x39, SmbGetA (Engine)); // store correct power-up type
    goto SetupPowerUp;

VineBlock:
    SmbSetX (Engine, 0x05); // load last slot for enemy object buffer
    SmbSetY (Engine, SmbPeek (Engine, SprDataOffset_Ctrl)); // get control bit
    JSR (Engine, Setup_Vine, 249); // set up vine object

ExitBlockChk:
    goto Return; // leave

//------------------------------------------------------------------------

BlockBumpedChk:
    SmbSetY (Engine, 0x0d); // start at end of metatile data

BumpChkLoop: // check to see if current metatile matches
    SmbCompare (Engine, SmbGetA (Engine), M(BrickQBlockMetatiles + SmbGetY (Engine)));
    if (Engine->z)
        goto MatchBump; // metatile found in block buffer, branch if so
    SmbSetY (Engine, SmbGetY (Engine) - 1); // otherwise move onto next metatile
    if (!Engine->n)
        goto BumpChkLoop; // do this until all metatiles are checked
    Engine->c = 0; // if none match, return with carry clear

MatchBump: // note carry is set if found match
    goto Return;

//------------------------------------------------------------------------

BrickShatter:
    JSR (Engine, CheckTopOfBlock, 250); // check to see if there's a coin directly above this block
    SmbSetA (Engine, Sfx_BrickShatter);
    SmbWriteByteRaw (Engine, Block_RepFlag + SmbGetX (Engine), SmbGetA (Engine)); // set flag for block object to immediately replace metatile
    SmbWriteByteRaw (Engine, NoiseSoundQueue, SmbGetA (Engine)); // load brick shatter sound
    JSR (Engine, SpawnBrickChunks, 251); // create brick chunk objects
    SmbSetA (Engine, 0xfe);
    SmbWriteByteRaw (Engine, Player_Y_Speed, SmbGetA (Engine)); // set vertical speed for player
    SmbSetA (Engine, 0x05);
    SmbWriteByteRaw (Engine, DigitModifier + 5, SmbGetA (Engine)); // set digit modifier to give player 50 points
    JSR (Engine, AddToScore, 252); // do sub to update the score
    SmbSetX (Engine, SmbPeek (Engine, SprDataOffset_Ctrl)); // load control bit and leave
    goto Return;

//------------------------------------------------------------------------

CheckTopOfBlock:
    SmbSetX (Engine, SmbPeek (Engine, SprDataOffset_Ctrl)); // load control bit
    SmbSetY (Engine, SmbPeek (Engine, 0x02)); // get vertical high nybble offset used in block buffer
    if (Engine->z)
        goto TopEx; // branch to leave if set to zero, because we're at the top
    SmbSetA (Engine, SmbGetY (Engine)); // otherwise set to A
    Engine->c = 1;
    SmbSbcA (Engine, 0x10); // subtract $10 to move up one row in the block buffer
    SmbWriteByteRaw (Engine, 0x02, SmbGetA (Engine)); // store as new vertical high nybble offset
    SmbSetY (Engine, SmbGetA (Engine));
    SmbSetA (Engine, M(W(0x06) + SmbGetY (Engine))); // get contents of block buffer in same column, one row up
    SmbCompare (Engine, SmbGetA (Engine), 0xc2); // is it a coin? (not underwater)
    if (!Engine->z)
        goto TopEx; // if not, branch to leave
    SmbSetA (Engine, 0x00);
    SmbWriteByteRaw (Engine, W(0x06) + SmbGetY (Engine), SmbGetA (Engine)); // otherwise put blank metatile where coin was
    JSR (Engine, RemoveCoin_Axe, 253); // write blank metatile to vram buffer
    SmbSetX (Engine, SmbPeek (Engine, SprDataOffset_Ctrl)); // get control bit
    JSR (Engine, SetupJumpCoin, 254); // create jumping coin object and update coin variables

TopEx: // leave!
    goto Return;

//------------------------------------------------------------------------

SpawnBrickChunks:
    SmbSetA (Engine, SmbPeek (Engine, Block_X_Position + SmbGetX (Engine))); // set horizontal coordinate of block object
    SmbWriteByteRaw (Engine, Block_Orig_XPos + SmbGetX (Engine), SmbGetA (Engine)); // as original horizontal coordinate here
    SmbSetA (Engine, 0xf0);
    SmbWriteByteRaw (Engine, Block_X_Speed + SmbGetX (Engine), SmbGetA (Engine)); // set horizontal speed for brick chunk objects
    SmbWriteByteRaw (Engine, Block_X_Speed + 2 + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetA (Engine, 0xfa);
    SmbWriteByteRaw (Engine, Block_Y_Speed + SmbGetX (Engine), SmbGetA (Engine)); // set vertical speed for one
    SmbSetA (Engine, 0xfc);
    SmbWriteByteRaw (Engine, Block_Y_Speed + 2 + SmbGetX (Engine), SmbGetA (Engine)); // set lower vertical speed for the other
    SmbSetA (Engine, 0x00);
    SmbWriteByteRaw (Engine, Block_Y_MoveForce + SmbGetX (Engine), SmbGetA (Engine)); // init fractional movement force for both
    SmbWriteByteRaw (Engine, Block_Y_MoveForce + 2 + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, Block_PageLoc + SmbGetX (Engine)));
    SmbWriteByteRaw (Engine, Block_PageLoc + 2 + SmbGetX (Engine), SmbGetA (Engine)); // copy page location
    SmbSetA (Engine, SmbPeek (Engine, Block_X_Position + SmbGetX (Engine)));
    SmbWriteByteRaw (Engine, Block_X_Position + 2 + SmbGetX (Engine), SmbGetA (Engine)); // copy horizontal coordinate
    SmbSetA (Engine, SmbPeek (Engine, Block_Y_Position + SmbGetX (Engine)));
    Engine->c = 0; // add 8 pixels to vertical coordinate
    SmbAdcA (Engine, 0x08); // and save as vertical coordinate for one of them
    SmbWriteByteRaw (Engine, Block_Y_Position + 2 + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetA (Engine, 0xfa);
    SmbWriteByteRaw (Engine, Block_Y_Speed + SmbGetX (Engine), SmbGetA (Engine)); // set vertical speed...again??? (redundant)
    goto Return;

//------------------------------------------------------------------------

BlockObjectsCore:
    SmbSetA (Engine, SmbPeek (Engine, Block_State + SmbGetX (Engine))); // get state of block object
    if (Engine->z)
        goto UpdSte; // if not set, branch to leave
    SmbAndA (Engine, 0x0f); // mask out high nybble
    SmbPha (Engine); // push to stack
    SmbSetY (Engine, SmbGetA (Engine)); // put in Y for now
    SmbSetA (Engine, SmbGetX (Engine));
    Engine->c = 0;
    SmbAdcA (Engine, 0x09); // add 9 bytes to offset (note two block objects are created
    SmbSetX (Engine, SmbGetA (Engine)); // when using brick chunks, but only one offset for both)
    SmbSetY (Engine, SmbGetY (Engine) - 1); // decrement Y to check for solid block state
    if (Engine->z)
        goto BouncingBlockHandler; // branch if found, otherwise continue for brick chunks
    JSR (Engine, ImposeGravityBlock, 255); // do sub to impose gravity on one block object object
    JSR (Engine, MoveObjectHorizontally, 256); // do another sub to move horizontally
    SmbSetA (Engine, SmbGetX (Engine));
    Engine->c = 0; // move onto next block object
    SmbAdcA (Engine, 0x02);
    SmbSetX (Engine, SmbGetA (Engine));
    JSR (Engine, ImposeGravityBlock, 257); // do sub to impose gravity on other block object
    JSR (Engine, MoveObjectHorizontally, 258); // do another sub to move horizontally
    SmbSetX (Engine, SmbPeek (Engine, ObjectOffset)); // get block object offset used for both
    JSR (Engine, RelativeBlockPosition, 259); // get relative coordinates
    JSR (Engine, GetBlockOffscreenBits, 260); // get offscreen information
    JSR (Engine, DrawBrickChunks, 261); // draw the brick chunks
    SmbPla (Engine); // get lower nybble of saved state
    SmbSetY (Engine, SmbPeek (Engine, Block_Y_HighPos + SmbGetX (Engine))); // check vertical high byte of block object
    if (Engine->z)
        goto UpdSte; // if above the screen, branch to kill it
    SmbPha (Engine); // otherwise save state back into stack
    SmbSetA (Engine, 0xf0);
    SmbCompare (Engine, SmbGetA (Engine), M(Block_Y_Position + 2 + SmbGetX (Engine))); // check to see if bottom block object went
    if (Engine->c)
        goto ChkTop; // to the bottom of the screen, and branch if not
    SmbWriteByteRaw (Engine, Block_Y_Position + 2 + SmbGetX (Engine), SmbGetA (Engine)); // otherwise set offscreen coordinate

ChkTop: // get top block object's vertical coordinate
    SmbSetA (Engine, SmbPeek (Engine, Block_Y_Position + SmbGetX (Engine)));
    SmbCompare (Engine, SmbGetA (Engine), 0xf0); // see if it went to the bottom of the screen
    SmbPla (Engine); // pull block object state from stack
    if (!Engine->c)
        goto UpdSte; // if not, branch to save state
    if (Engine->c)
        goto KillBlock; // otherwise do unconditional branch to kill it

BouncingBlockHandler:
    JSR (Engine, ImposeGravityBlock, 262); // do sub to impose gravity on block object
    SmbSetX (Engine, SmbPeek (Engine, ObjectOffset)); // get block object offset
    JSR (Engine, RelativeBlockPosition, 263); // get relative coordinates
    JSR (Engine, GetBlockOffscreenBits, 264); // get offscreen information
    JSR (Engine, DrawBlock, 265); // draw the block
    SmbSetA (Engine, SmbPeek (Engine, Block_Y_Position + SmbGetX (Engine))); // get vertical coordinate
    SmbAndA (Engine, 0x0f); // mask out high nybble
    SmbCompare (Engine, SmbGetA (Engine), 0x05); // check to see if low nybble wrapped around
    SmbPla (Engine); // pull state from stack
    if (Engine->c)
        goto UpdSte; // if still above amount, not time to kill block yet, thus branch
    SmbSetA (Engine, 0x01);
    SmbWriteByteRaw (Engine, Block_RepFlag + SmbGetX (Engine), SmbGetA (Engine)); // otherwise set flag to replace metatile

KillBlock: // if branched here, nullify object state
    SmbSetA (Engine, 0x00);

UpdSte: // store contents of A in block object state
    SmbWriteByteRaw (Engine, Block_State + SmbGetX (Engine), SmbGetA (Engine));
    goto Return;

//------------------------------------------------------------------------

BlockObjMT_Updater:
    SmbSetX (Engine, 0x01); // set offset to start with second block object

UpdateLoop: // set offset here
    SmbWriteByteRaw (Engine, ObjectOffset, SmbGetX (Engine));
    SmbSetA (Engine, SmbPeek (Engine, VRAM_Buffer1)); // if vram buffer already being used here,
    if (!Engine->z)
        goto NextBUpd; // branch to move onto next block object
    SmbSetA (Engine, SmbPeek (Engine, Block_RepFlag + SmbGetX (Engine))); // if flag for block object already clear,
    if (Engine->z)
        goto NextBUpd; // branch to move onto next block object
    SmbSetA (Engine, SmbPeek (Engine, Block_BBuf_Low + SmbGetX (Engine))); // get low byte of block buffer
    SmbWriteByteRaw (Engine, 0x06, SmbGetA (Engine)); // store into block buffer address
    SmbSetA (Engine, 0x05);
    SmbWriteByteRaw (Engine, 0x07, SmbGetA (Engine)); // set high byte of block buffer address
    SmbSetA (Engine, SmbPeek (Engine, Block_Orig_YPos + SmbGetX (Engine))); // get original vertical coordinate of block object
    SmbWriteByteRaw (Engine, 0x02, SmbGetA (Engine)); // store here and use as offset to block buffer
    SmbSetY (Engine, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, Block_Metatile + SmbGetX (Engine))); // get metatile to be written
    SmbWriteByteRaw (Engine, W(0x06) + SmbGetY (Engine), SmbGetA (Engine)); // write it to the block buffer
    JSR (Engine, ReplaceBlockMetatile, 266); // do sub to replace metatile where block object is
    SmbSetA (Engine, 0x00);
    SmbWriteByteRaw (Engine, Block_RepFlag + SmbGetX (Engine), SmbGetA (Engine)); // clear block object flag

NextBUpd: // decrement block object offset
    SmbSetX (Engine, SmbGetX (Engine) - 1);
    if (!Engine->n)
        goto UpdateLoop; // do this until both block objects are dealt with
    goto Return; // then leave

//------------------------------------------------------------------------

MoveEnemyHorizontally:
    SmbSetX (Engine, SmbGetX (Engine) + 1); // increment offset for enemy offset
    JSR (Engine, MoveObjectHorizontally, 267); // position object horizontally according to
    SmbSetX (Engine, SmbPeek (Engine, ObjectOffset)); // counters, return with saved value in A,
    goto Return; // put enemy offset back in X and leave

//------------------------------------------------------------------------

MovePlayerHorizontally:
    SmbSetA (Engine, SmbPeek (Engine, JumpspringAnimCtrl)); // if jumpspring currently animating,
    if (!Engine->z)
        goto ExXMove; // branch to leave
    SmbSetX (Engine, SmbGetA (Engine)); // otherwise set zero for offset to use player's stuff

MoveObjectHorizontally:
    SmbSetA (Engine, SmbPeek (Engine, SprObject_X_Speed + SmbGetX (Engine))); // get currently saved value (horizontal
    SmbShlA (Engine, 1); // speed, secondary counter, whatever)
    SmbShlA (Engine, 1); // and move low nybble to high
    SmbShlA (Engine, 1);
    SmbShlA (Engine, 1);
    SmbWriteByteRaw (Engine, 0x01, SmbGetA (Engine)); // store result here
    SmbSetA (Engine, SmbPeek (Engine, SprObject_X_Speed + SmbGetX (Engine))); // get saved value again
    SmbShrA (Engine, 1); // move high nybble to low
    SmbShrA (Engine, 1);
    SmbShrA (Engine, 1);
    SmbShrA (Engine, 1);
    SmbCompare (Engine, SmbGetA (Engine), 0x08); // if < 8, branch, do not change
    if (!Engine->c)
        goto SaveXSpd;
    SmbOraA (Engine, 0xf0); // otherwise alter high nybble

SaveXSpd: // save result here
    SmbWriteByteRaw (Engine, 0x00, SmbGetA (Engine));
    SmbSetY (Engine, 0x00); // load default Y value here
    SmbCompare (Engine, SmbGetA (Engine), 0x00); // if result positive, leave Y alone
    if (!Engine->n)
        goto UseAdder;
    SmbSetY (Engine, SmbGetY (Engine) - 1); // otherwise decrement Y

UseAdder: // save Y here
    SmbWriteByteRaw (Engine, 0x02, SmbGetY (Engine));
    SmbSetA (Engine, SmbPeek (Engine, SprObject_X_MoveForce + SmbGetX (Engine))); // get whatever number's here
    Engine->c = 0;
    SmbAdcA (Engine, M(0x01)); // add low nybble moved to high
    SmbWriteByteRaw (Engine, SprObject_X_MoveForce + SmbGetX (Engine), SmbGetA (Engine)); // store result here
    SmbSetA (Engine, 0x00); // init A
    SmbRolA (Engine); // rotate carry into d0
    SmbPha (Engine); // push onto stack
    SmbRorA (Engine); // rotate d0 back onto carry
    SmbSetA (Engine, SmbPeek (Engine, SprObject_X_Position + SmbGetX (Engine)));
    SmbAdcA (Engine, M(0x00)); // add carry plus saved value (high nybble moved to low
    SmbWriteByteRaw (Engine, SprObject_X_Position + SmbGetX (Engine), SmbGetA (Engine)); // plus $f0 if necessary) to object's horizontal position
    SmbSetA (Engine, SmbPeek (Engine, SprObject_PageLoc + SmbGetX (Engine)));
    SmbAdcA (Engine, M(0x02)); // add carry plus other saved value to the
    SmbWriteByteRaw (Engine, SprObject_PageLoc + SmbGetX (Engine), SmbGetA (Engine)); // object's page location and save
    SmbPla (Engine);
    Engine->c = 0; // pull old carry from stack and add
    SmbAdcA (Engine, M(0x00)); // to high nybble moved to low

ExXMove: // and leave
    goto Return;

//------------------------------------------------------------------------

MovePlayerVertically:
    SmbSetX (Engine, 0x00); // set X for player offset
    SmbSetA (Engine, SmbPeek (Engine, TimerControl));
    if (!Engine->z)
        goto NoJSChk; // if master timer control set, branch ahead
    SmbSetA (Engine, SmbPeek (Engine, JumpspringAnimCtrl)); // otherwise check to see if jumpspring is animating
    if (!Engine->z)
        goto ExXMove; // branch to leave if so

NoJSChk: // dump vertical force 
    SmbSetA (Engine, SmbPeek (Engine, VerticalForce));
    SmbWriteByteRaw (Engine, 0x00, SmbGetA (Engine));
    SmbSetA (Engine, 0x04); // set maximum vertical speed here
    goto ImposeGravitySprObj; // then jump to move player vertically

MoveD_EnemyVertically:
    SmbSetY (Engine, 0x3d); // set quick movement amount downwards
    SmbSetA (Engine, SmbPeek (Engine, Enemy_State + SmbGetX (Engine))); // then check enemy state
    SmbCompare (Engine, SmbGetA (Engine), 0x05); // if not set to unique state for spiny's egg, go ahead
    if (!Engine->z)
        goto ContVMove; // and use, otherwise set different movement amount, continue on

MoveFallingPlatform:
    SmbSetY (Engine, 0x20); // set movement amount

ContVMove: // jump to skip the rest of this
    goto SetHiMax;

MoveRedPTroopaDown:
    SmbSetY (Engine, 0x00); // set Y to move downwards
    goto MoveRedPTroopa; // skip to movement routine

MoveRedPTroopaUp:
    SmbSetY (Engine, 0x01); // set Y to move upwards

MoveRedPTroopa:
    SmbSetX (Engine, SmbGetX (Engine) + 1); // increment X for enemy offset
    SmbSetA (Engine, 0x03);
    SmbWriteByteRaw (Engine, 0x00, SmbGetA (Engine)); // set downward movement amount here
    SmbSetA (Engine, 0x06);
    SmbWriteByteRaw (Engine, 0x01, SmbGetA (Engine)); // set upward movement amount here
    SmbSetA (Engine, 0x02);
    SmbWriteByteRaw (Engine, 0x02, SmbGetA (Engine)); // set maximum speed here
    SmbSetA (Engine, SmbGetY (Engine)); // set movement direction in A, and
    goto RedPTroopaGrav; // jump to move this thing

MoveDropPlatform:
    SmbSetY (Engine, 0x7f); // set movement amount for drop platform
    if (!Engine->z)
        goto SetMdMax; // skip ahead of other value set here

MoveEnemySlowVert:
    SmbSetY (Engine, 0x0f); // set movement amount for bowser/other objects

SetMdMax: // set maximum speed in A
    SmbSetA (Engine, 0x02);
    if (!Engine->z)
        goto SetXMoveAmt; // unconditional branch

MoveJ_EnemyVertically:
    SmbSetY (Engine, 0x1c); // set movement amount for podoboo/other objects

SetHiMax: // set maximum speed in A
    SmbSetA (Engine, 0x03);

SetXMoveAmt: // set movement amount here
    SmbWriteByteRaw (Engine, 0x00, SmbGetY (Engine));
    SmbSetX (Engine, SmbGetX (Engine) + 1); // increment X for enemy offset
    JSR (Engine, ImposeGravitySprObj, 268); // do a sub to move enemy object downwards
    SmbSetX (Engine, SmbPeek (Engine, ObjectOffset)); // get enemy object buffer offset and leave
    goto Return;

//------------------------------------------------------------------------

ResidualGravityCode:
    SmbSetY (Engine, 0x00); // this part appears to be residual,
    goto Skip_6;

ImposeGravityBlock:
    SmbSetY (Engine, 0x01); // set offset for maximum speed
Skip_6:
    SmbSetA (Engine, 0x50); // set movement amount here
    SmbWriteByteRaw (Engine, 0x00, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, MaxSpdBlockData + SmbGetY (Engine))); // get maximum speed

ImposeGravitySprObj:
    SmbWriteByteRaw (Engine, 0x02, SmbGetA (Engine)); // set maximum speed here
    SmbSetA (Engine, 0x00); // set value to move downwards
    goto ImposeGravity; // jump to the code that actually moves it

MovePlatformDown:
    SmbSetA (Engine, 0x00); // save value to stack (if branching here, execute next
    goto Skip_7;

MovePlatformUp:
    SmbSetA (Engine, 0x01); // save value to stack
Skip_7:
    SmbPha (Engine);
    SmbSetY (Engine, SmbPeek (Engine, Enemy_ID + SmbGetX (Engine))); // get enemy object identifier
    SmbSetX (Engine, SmbGetX (Engine) + 1); // increment offset for enemy object
    SmbSetA (Engine, 0x05); // load default value here
    SmbCompare (Engine, SmbGetY (Engine), 0x29); // residual comparison, object #29 never executes
    if (!Engine->z)
        goto SetDplSpd; // this code, thus unconditional branch here
    SmbSetA (Engine, 0x09); // residual code

SetDplSpd: // save downward movement amount here
    SmbWriteByteRaw (Engine, 0x00, SmbGetA (Engine));
    SmbSetA (Engine, 0x0a); // save upward movement amount here
    SmbWriteByteRaw (Engine, 0x01, SmbGetA (Engine));
    SmbSetA (Engine, 0x03); // save maximum vertical speed here
    SmbWriteByteRaw (Engine, 0x02, SmbGetA (Engine));
    SmbPla (Engine); // get value from stack
    SmbSetY (Engine, SmbGetA (Engine)); // use as Y, then move onto code shared by red koopa

RedPTroopaGrav:
    JSR (Engine, ImposeGravity, 269); // do a sub to move object gradually
    SmbSetX (Engine, SmbPeek (Engine, ObjectOffset)); // get enemy object offset and leave
    goto Return;

//------------------------------------------------------------------------

ImposeGravity:
    SmbPha (Engine); // push value to stack
    SmbSetA (Engine, SmbPeek (Engine, SprObject_YMF_Dummy + SmbGetX (Engine)));
    Engine->c = 0; // add value in movement force to contents of dummy variable
    SmbAdcA (Engine, M(SprObject_Y_MoveForce + SmbGetX (Engine)));
    SmbWriteByteRaw (Engine, SprObject_YMF_Dummy + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetY (Engine, 0x00); // set Y to zero by default
    SmbSetA (Engine, SmbPeek (Engine, SprObject_Y_Speed + SmbGetX (Engine))); // get current vertical speed
    if (!Engine->n)
        goto AlterYP; // if currently moving downwards, do not decrement Y
    SmbSetY (Engine, SmbGetY (Engine) - 1); // otherwise decrement Y

AlterYP: // store Y here
    SmbWriteByteRaw (Engine, 0x07, SmbGetY (Engine));
    SmbAdcA (Engine, M(SprObject_Y_Position + SmbGetX (Engine))); // add vertical position to vertical speed plus carry
    SmbWriteByteRaw (Engine, SprObject_Y_Position + SmbGetX (Engine), SmbGetA (Engine)); // store as new vertical position
    SmbSetA (Engine, SmbPeek (Engine, SprObject_Y_HighPos + SmbGetX (Engine)));
    SmbAdcA (Engine, M(0x07)); // add carry plus contents of $07 to vertical high byte
    SmbWriteByteRaw (Engine, SprObject_Y_HighPos + SmbGetX (Engine), SmbGetA (Engine)); // store as new vertical high byte
    SmbSetA (Engine, SmbPeek (Engine, SprObject_Y_MoveForce + SmbGetX (Engine)));
    Engine->c = 0;
    SmbAdcA (Engine, M(0x00)); // add downward movement amount to contents of $0433
    SmbWriteByteRaw (Engine, SprObject_Y_MoveForce + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, SprObject_Y_Speed + SmbGetX (Engine))); // add carry to vertical speed and store
    SmbAdcA (Engine, 0x00);
    SmbWriteByteRaw (Engine, SprObject_Y_Speed + SmbGetX (Engine), SmbGetA (Engine));
    SmbCompare (Engine, SmbGetA (Engine), M(0x02)); // compare to maximum speed
    if (Engine->n)
        goto ChkUpM; // if less than preset value, skip this part
    SmbSetA (Engine, SmbPeek (Engine, SprObject_Y_MoveForce + SmbGetX (Engine)));
    SmbCompare (Engine, SmbGetA (Engine), 0x80); // if less positively than preset maximum, skip this part
    if (!Engine->c)
        goto ChkUpM;
    SmbSetA (Engine, SmbPeek (Engine, 0x02));
    SmbWriteByteRaw (Engine, SprObject_Y_Speed + SmbGetX (Engine), SmbGetA (Engine)); // keep vertical speed within maximum value
    SmbSetA (Engine, 0x00);
    SmbWriteByteRaw (Engine, SprObject_Y_MoveForce + SmbGetX (Engine), SmbGetA (Engine)); // clear fractional

ChkUpM: // get value from stack
    SmbPla (Engine);
    if (Engine->z)
        goto ExVMove; // if set to zero, branch to leave
    SmbSetA (Engine, SmbPeek (Engine, 0x02));
    SmbEorA (Engine, 0xff); // otherwise get two's compliment of maximum speed
    SmbSetY (Engine, SmbGetA (Engine));
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbWriteByteRaw (Engine, 0x07, SmbGetY (Engine)); // store two's compliment here
    SmbSetA (Engine, SmbPeek (Engine, SprObject_Y_MoveForce + SmbGetX (Engine)));
    Engine->c = 1; // subtract upward movement amount from contents
    SmbSbcA (Engine, M(0x01)); // of movement force, note that $01 is twice as large as $00,
    SmbWriteByteRaw (Engine, SprObject_Y_MoveForce + SmbGetX (Engine), SmbGetA (Engine)); // thus it effectively undoes add we did earlier
    SmbSetA (Engine, SmbPeek (Engine, SprObject_Y_Speed + SmbGetX (Engine)));
    SmbSbcA (Engine, 0x00); // subtract borrow from vertical speed and store
    SmbWriteByteRaw (Engine, SprObject_Y_Speed + SmbGetX (Engine), SmbGetA (Engine));
    SmbCompare (Engine, SmbGetA (Engine), M(0x07)); // compare vertical speed to two's compliment
    if (!Engine->n)
        goto ExVMove; // if less negatively than preset maximum, skip this part
    SmbSetA (Engine, SmbPeek (Engine, SprObject_Y_MoveForce + SmbGetX (Engine)));
    SmbCompare (Engine, SmbGetA (Engine), 0x80); // check if fractional part is above certain amount,
    if (Engine->c)
        goto ExVMove; // and if so, branch to leave
    SmbSetA (Engine, SmbPeek (Engine, 0x07));
    SmbWriteByteRaw (Engine, SprObject_Y_Speed + SmbGetX (Engine), SmbGetA (Engine)); // keep vertical speed within maximum value
    SmbSetA (Engine, 0xff);
    SmbWriteByteRaw (Engine, SprObject_Y_MoveForce + SmbGetX (Engine), SmbGetA (Engine)); // clear fractional

ExVMove: // leave!
    goto Return;

//------------------------------------------------------------------------

EnemiesAndLoopsCore:
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Flag + SmbGetX (Engine))); // check data here for MSB set
    SmbPha (Engine); // save in stack
    SmbShlA (Engine, 1);
    if (Engine->c)
        goto ChkBowserF; // if MSB set in enemy flag, branch ahead of jumps
    SmbPla (Engine); // get from stack
    if (Engine->z)
        goto ChkAreaTsk; // if data zero, branch
    goto RunEnemyObjectsCore; // otherwise, jump to run enemy subroutines

ChkAreaTsk: // check number of tasks to perform
    SmbSetA (Engine, SmbPeek (Engine, AreaParserTaskNum));
    SmbAndA (Engine, 0x07);
    SmbCompare (Engine, SmbGetA (Engine), 0x07); // if at a specific task, jump and leave
    if (Engine->z)
        goto ExitELCore;
    goto ProcLoopCommand; // otherwise, jump to process loop command/load enemies

ChkBowserF: // get data from stack
    SmbPla (Engine);
    SmbAndA (Engine, 0xf); // mask out high nybble
    SmbSetY (Engine, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Flag + SmbGetY (Engine))); // use as pointer and load same place with different offset
    if (!Engine->z)
        goto ExitELCore;
    SmbWriteByteRaw (Engine, Enemy_Flag + SmbGetX (Engine), SmbGetA (Engine)); // if second enemy flag not set, also clear first one

ExitELCore:
    goto Return;

//------------------------------------------------------------------------

ExecGameLoopback:
    SmbSetA (Engine, SmbPeek (Engine, Player_PageLoc)); // send player back four pages
    Engine->c = 1;
    SmbSbcA (Engine, 0x04);
    SmbWriteByteRaw (Engine, Player_PageLoc, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, CurrentPageLoc)); // send current page back four pages
    Engine->c = 1;
    SmbSbcA (Engine, 0x04);
    SmbWriteByteRaw (Engine, CurrentPageLoc, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, ScreenLeft_PageLoc)); // subtract four from page location
    Engine->c = 1; // of screen's left border
    SmbSbcA (Engine, 0x04);
    SmbWriteByteRaw (Engine, ScreenLeft_PageLoc, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, ScreenRight_PageLoc)); // do the same for the page location
    Engine->c = 1; // of screen's right border
    SmbSbcA (Engine, 0x04);
    SmbWriteByteRaw (Engine, ScreenRight_PageLoc, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, AreaObjectPageLoc)); // subtract four from page control
    Engine->c = 1; // for area objects
    SmbSbcA (Engine, 0x04);
    SmbWriteByteRaw (Engine, AreaObjectPageLoc, SmbGetA (Engine));
    SmbSetA (Engine, 0x00); // initialize page select for both
    SmbWriteByteRaw (Engine, EnemyObjectPageSel, SmbGetA (Engine)); // area and enemy objects
    SmbWriteByteRaw (Engine, AreaObjectPageSel, SmbGetA (Engine));
    SmbWriteByteRaw (Engine, EnemyDataOffset, SmbGetA (Engine)); // initialize enemy object data offset
    SmbWriteByteRaw (Engine, EnemyObjectPageLoc, SmbGetA (Engine)); // and enemy object page control
    SmbSetA (Engine, SmbPeek (Engine, AreaDataOfsLoopback + SmbGetY (Engine))); // adjust area object offset based on
    SmbWriteByteRaw (Engine, AreaDataOffset, SmbGetA (Engine)); // which loop command we encountered
    goto Return;

//------------------------------------------------------------------------

ProcLoopCommand:
    SmbSetA (Engine, SmbPeek (Engine, LoopCommand)); // check if loop command was found
    if (Engine->z)
        goto ChkEnemyFrenzy;
    SmbSetA (Engine, SmbPeek (Engine, CurrentColumnPos)); // check to see if we're still on the first page
    if (!Engine->z)
        goto ChkEnemyFrenzy; // if not, do not loop yet
    SmbSetY (Engine, 0x0b); // start at the end of each set of loop data

FindLoop:
    SmbSetY (Engine, SmbGetY (Engine) - 1);
    if (Engine->n)
        goto ChkEnemyFrenzy; // if all data is checked and not match, do not loop
    SmbSetA (Engine, SmbPeek (Engine, WorldNumber)); // check to see if one of the world numbers
    SmbCompare (Engine, SmbGetA (Engine), M(LoopCmdWorldNumber + SmbGetY (Engine))); // matches our current world number
    if (!Engine->z)
        goto FindLoop;
    SmbSetA (Engine, SmbPeek (Engine, CurrentPageLoc)); // check to see if one of the page numbers
    SmbCompare (Engine, SmbGetA (Engine), M(LoopCmdPageNumber + SmbGetY (Engine))); // matches the page we're currently on
    if (!Engine->z)
        goto FindLoop;
    SmbSetA (Engine, SmbPeek (Engine, Player_Y_Position)); // check to see if the player is at the correct position
    SmbCompare (Engine, SmbGetA (Engine), M(LoopCmdYPosition + SmbGetY (Engine))); // if not, branch to check for world 7
    if (!Engine->z)
        goto WrongChk;
    SmbSetA (Engine, SmbPeek (Engine, Player_State)); // check to see if the player is
    SmbCompare (Engine, SmbGetA (Engine), 0x00); // on solid ground (i.e. not jumping or falling)
    if (!Engine->z)
        goto WrongChk; // if not, player fails to pass loop, and loopback
    SmbSetA (Engine, SmbPeek (Engine, WorldNumber)); // are we in world 7? (check performed on correct
    SmbCompare (Engine, SmbGetA (Engine), World7); // vertical position and on solid ground)
    if (!Engine->z)
        goto InitMLp; // if not, initialize flags used there, otherwise
    SmbIncMem (Engine, MultiLoopCorrectCntr); // increment counter for correct progression

IncMLoop: // increment master multi-part counter
    SmbIncMem (Engine, MultiLoopPassCntr);
    SmbSetA (Engine, SmbPeek (Engine, MultiLoopPassCntr)); // have we done all three parts?
    SmbCompare (Engine, SmbGetA (Engine), 0x03);
    if (!Engine->z)
        goto InitLCmd; // if not, skip this part
    SmbSetA (Engine, SmbPeek (Engine, MultiLoopCorrectCntr)); // if so, have we done them all correctly?
    SmbCompare (Engine, SmbGetA (Engine), 0x03);
    if (Engine->z)
        goto InitMLp; // if so, branch past unnecessary check here
    if (!Engine->z)
        goto DoLpBack; // unconditional branch if previous branch fails

WrongChk: // are we in world 7? (check performed on
    SmbSetA (Engine, SmbPeek (Engine, WorldNumber));
    SmbCompare (Engine, SmbGetA (Engine), World7); // incorrect vertical position or not on solid ground)
    if (Engine->z)
        goto IncMLoop;

DoLpBack: // if player is not in right place, loop back
    JSR (Engine, ExecGameLoopback, 270);
    JSR (Engine, KillAllEnemies, 271);

InitMLp: // initialize counters used for multi-part loop commands
    SmbSetA (Engine, 0x00);
    SmbWriteByteRaw (Engine, MultiLoopPassCntr, SmbGetA (Engine));
    SmbWriteByteRaw (Engine, MultiLoopCorrectCntr, SmbGetA (Engine));

InitLCmd: // initialize loop command flag
    SmbSetA (Engine, 0x00);
    SmbWriteByteRaw (Engine, LoopCommand, SmbGetA (Engine));

ChkEnemyFrenzy:
    SmbSetA (Engine, SmbPeek (Engine, EnemyFrenzyQueue)); // check for enemy object in frenzy queue
    if (Engine->z)
        goto ProcessEnemyData; // if not, skip this part
    SmbWriteByteRaw (Engine, Enemy_ID + SmbGetX (Engine), SmbGetA (Engine)); // store as enemy object identifier here
    SmbSetA (Engine, 0x01);
    SmbWriteByteRaw (Engine, Enemy_Flag + SmbGetX (Engine), SmbGetA (Engine)); // activate enemy object flag
    SmbSetA (Engine, 0x00);
    SmbWriteByteRaw (Engine, Enemy_State + SmbGetX (Engine), SmbGetA (Engine)); // initialize state and frenzy queue
    SmbWriteByteRaw (Engine, EnemyFrenzyQueue, SmbGetA (Engine));
    goto InitEnemyObject; // and then jump to deal with this enemy

ProcessEnemyData:
    SmbSetY (Engine, SmbPeek (Engine, EnemyDataOffset)); // get offset of enemy object data
    SmbSetA (Engine, M(W(EnemyData) + SmbGetY (Engine))); // load first byte
    SmbCompare (Engine, SmbGetA (Engine), 0xff); // check for EOD terminator
    if (!Engine->z)
        goto CheckEndofBuffer;
    goto CheckFrenzyBuffer; // if found, jump to check frenzy buffer, otherwise

CheckEndofBuffer:
    SmbAndA (Engine, 0xf); // check for special row $0e
    SmbCompare (Engine, SmbGetA (Engine), 0x0e);
    if (Engine->z)
        goto CheckRightBounds; // if found, branch, otherwise
    SmbCompare (Engine, SmbGetX (Engine), 0x05); // check for end of buffer
    if (!Engine->c)
        goto CheckRightBounds; // if not at end of buffer, branch
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbSetA (Engine, M(W(EnemyData) + SmbGetY (Engine))); // check for specific value here
    SmbAndA (Engine, 0x3f); // not sure what this was intended for, exactly
    SmbCompare (Engine, SmbGetA (Engine), 0x2e); // this part is quite possibly residual code
    if (Engine->z)
        goto CheckRightBounds; // but it has the effect of keeping enemies out of
    goto Return; // the sixth slot

//------------------------------------------------------------------------

CheckRightBounds:
    SmbSetA (Engine, SmbPeek (Engine, ScreenRight_X_Pos)); // add 48 to pixel coordinate of right boundary
    Engine->c = 0;
    SmbAdcA (Engine, 0x30);
    SmbAndA (Engine, 0xf0); // store high nybble
    SmbWriteByteRaw (Engine, 0x07, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, ScreenRight_PageLoc)); // add carry to page location of right boundary
    SmbAdcA (Engine, 0x00);
    SmbWriteByteRaw (Engine, 0x06, SmbGetA (Engine)); // store page location + carry
    SmbSetY (Engine, SmbPeek (Engine, EnemyDataOffset));
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbSetA (Engine, M(W(EnemyData) + SmbGetY (Engine))); // if MSB of enemy object is clear, branch to check for row $0f
    SmbShlA (Engine, 1);
    if (!Engine->c)
        goto CheckPageCtrlRow;
    SmbSetA (Engine, SmbPeek (Engine, EnemyObjectPageSel)); // if page select already set, do not set again
    if (!Engine->z)
        goto CheckPageCtrlRow;
    SmbIncMem (Engine, EnemyObjectPageSel); // otherwise, if MSB is set, set page select 
    SmbIncMem (Engine, EnemyObjectPageLoc); // and increment page control

CheckPageCtrlRow:
    SmbSetY (Engine, SmbGetY (Engine) - 1);
    SmbSetA (Engine, M(W(EnemyData) + SmbGetY (Engine))); // reread first byte
    SmbAndA (Engine, 0x0f);
    SmbCompare (Engine, SmbGetA (Engine), 0x0f); // check for special row $0f
    if (!Engine->z)
        goto PositionEnemyObj; // if not found, branch to position enemy object
    SmbSetA (Engine, SmbPeek (Engine, EnemyObjectPageSel)); // if page select set,
    if (!Engine->z)
        goto PositionEnemyObj; // branch without reading second byte
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbSetA (Engine, M(W(EnemyData) + SmbGetY (Engine))); // otherwise, get second byte, mask out 2 MSB
    SmbAndA (Engine, 0x3f);
    SmbWriteByteRaw (Engine, EnemyObjectPageLoc, SmbGetA (Engine)); // store as page control for enemy object data
    SmbIncMem (Engine, EnemyDataOffset); // increment enemy object data offset 2 bytes
    SmbIncMem (Engine, EnemyDataOffset);
    SmbIncMem (Engine, EnemyObjectPageSel); // set page select for enemy object data and 
    goto ProcLoopCommand; // jump back to process loop commands again

PositionEnemyObj:
    SmbSetA (Engine, SmbPeek (Engine, EnemyObjectPageLoc)); // store page control as page location
    SmbWriteByteRaw (Engine, Enemy_PageLoc + SmbGetX (Engine), SmbGetA (Engine)); // for enemy object
    SmbSetA (Engine, M(W(EnemyData) + SmbGetY (Engine))); // get first byte of enemy object
    SmbAndA (Engine, 0xf0);
    SmbWriteByteRaw (Engine, Enemy_X_Position + SmbGetX (Engine), SmbGetA (Engine)); // store column position
    SmbCompare (Engine, SmbGetA (Engine), M(ScreenRight_X_Pos)); // check column position against right boundary
    SmbSetA (Engine, SmbPeek (Engine, Enemy_PageLoc + SmbGetX (Engine))); // without subtracting, then subtract borrow
    SmbSbcA (Engine, M(ScreenRight_PageLoc)); // from page location
    if (Engine->c)
        goto CheckRightExtBounds; // if enemy object beyond or at boundary, branch
    SmbSetA (Engine, M(W(EnemyData) + SmbGetY (Engine)));
    SmbAndA (Engine, 0xf); // check for special row $0e
    SmbCompare (Engine, SmbGetA (Engine), 0x0e); // if found, jump elsewhere
    if (Engine->z)
        goto ParseRow0e;
    goto CheckThreeBytes; // if not found, unconditional jump

CheckRightExtBounds:
    SmbSetA (Engine, SmbPeek (Engine, 0x07)); // check right boundary + 48 against
    SmbCompare (Engine, SmbGetA (Engine), M(Enemy_X_Position + SmbGetX (Engine))); // column position without subtracting,
    SmbSetA (Engine, SmbPeek (Engine, 0x06)); // then subtract borrow from page control temp
    SmbSbcA (Engine, M(Enemy_PageLoc + SmbGetX (Engine))); // plus carry
    if (!Engine->c)
        goto CheckFrenzyBuffer; // if enemy object beyond extended boundary, branch
    SmbSetA (Engine, 0x01); // store value in vertical high byte
    SmbWriteByteRaw (Engine, Enemy_Y_HighPos + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetA (Engine, M(W(EnemyData) + SmbGetY (Engine))); // get first byte again
    SmbShlA (Engine, 1); // multiply by four to get the vertical
    SmbShlA (Engine, 1); // coordinate
    SmbShlA (Engine, 1);
    SmbShlA (Engine, 1);
    SmbWriteByteRaw (Engine, Enemy_Y_Position + SmbGetX (Engine), SmbGetA (Engine));
    SmbCompare (Engine, SmbGetA (Engine), 0xe0); // do one last check for special row $0e
    if (Engine->z)
        goto ParseRow0e; // (necessary if branched to $c1cb)
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbSetA (Engine, M(W(EnemyData) + SmbGetY (Engine))); // get second byte of object
    SmbAndA (Engine, 0x40); // check to see if hard mode bit is set
    if (Engine->z)
        goto CheckForEnemyGroup; // if not, branch to check for group enemy objects
    SmbSetA (Engine, SmbPeek (Engine, SecondaryHardMode)); // if set, check to see if secondary hard mode flag
    if (Engine->z)
        goto Inc2B; // is on, and if not, branch to skip this object completely

CheckForEnemyGroup:
    SmbSetA (Engine, M(W(EnemyData) + SmbGetY (Engine))); // get second byte and mask out 2 MSB
    SmbAndA (Engine, 0x3f);
    SmbCompare (Engine, SmbGetA (Engine), 0x37); // check for value below $37
    if (!Engine->c)
        goto BuzzyBeetleMutate;
    SmbCompare (Engine, SmbGetA (Engine), 0x3f); // if $37 or greater, check for value
    if (!Engine->c)
        goto DoGroup; // below $3f, branch if below $3f

BuzzyBeetleMutate:
    SmbCompare (Engine, SmbGetA (Engine), Goomba); // if below $37, check for goomba
    if (!Engine->z)
        goto StrID; // value ($3f or more always fails)
    SmbSetY (Engine, SmbPeek (Engine, PrimaryHardMode)); // check if primary hard mode flag is set
    if (Engine->z)
        goto StrID; // and if so, change goomba to buzzy beetle
    SmbSetA (Engine, BuzzyBeetle);

StrID: // store enemy object number into buffer
    SmbWriteByteRaw (Engine, Enemy_ID + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetA (Engine, 0x01);
    SmbWriteByteRaw (Engine, Enemy_Flag + SmbGetX (Engine), SmbGetA (Engine)); // set flag for enemy in buffer
    JSR (Engine, InitEnemyObject, 272);
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Flag + SmbGetX (Engine))); // check to see if flag is set
    if (!Engine->z)
        goto Inc2B; // if not, leave, otherwise branch
    goto Return;

//------------------------------------------------------------------------

CheckFrenzyBuffer:
    SmbSetA (Engine, SmbPeek (Engine, EnemyFrenzyBuffer)); // if enemy object stored in frenzy buffer
    if (!Engine->z)
        goto StrFre; // then branch ahead to store in enemy object buffer
    SmbSetA (Engine, SmbPeek (Engine, VineFlagOffset)); // otherwise check vine flag offset
    SmbCompare (Engine, SmbGetA (Engine), 0x01);
    if (!Engine->z)
        goto ExEPar; // if other value <> 1, leave
    SmbSetA (Engine, VineObject); // otherwise put vine in enemy identifier

StrFre: // store contents of frenzy buffer into enemy identifier value
    SmbWriteByteRaw (Engine, Enemy_ID + SmbGetX (Engine), SmbGetA (Engine));

InitEnemyObject:
    SmbSetA (Engine, 0x00); // initialize enemy state
    SmbWriteByteRaw (Engine, Enemy_State + SmbGetX (Engine), SmbGetA (Engine));
    JSR (Engine, CheckpointEnemyID, 273); // jump ahead to run jump engine and subroutines

ExEPar: // then leave
    goto Return;

//------------------------------------------------------------------------

DoGroup:
    goto HandleGroupEnemies; // handle enemy group objects

ParseRow0e:
    SmbSetY (Engine, SmbGetY (Engine) + 1); // increment Y to load third byte of object
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbSetA (Engine, M(W(EnemyData) + SmbGetY (Engine)));
    SmbShrA (Engine, 1); // move 3 MSB to the bottom, effectively
    SmbShrA (Engine, 1); // making %xxx00000 into %00000xxx
    SmbShrA (Engine, 1);
    SmbShrA (Engine, 1);
    SmbShrA (Engine, 1);
    SmbCompare (Engine, SmbGetA (Engine), M(WorldNumber)); // is it the same world number as we're on?
    if (!Engine->z)
        goto NotUse; // if not, do not use (this allows multiple uses
    SmbSetY (Engine, SmbGetY (Engine) - 1); // of the same area, like the underground bonus areas)
    SmbSetA (Engine, M(W(EnemyData) + SmbGetY (Engine))); // otherwise, get second byte and use as offset
    SmbWriteByteRaw (Engine, AreaPointer, SmbGetA (Engine)); // to addresses for level and enemy object data
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbSetA (Engine, M(W(EnemyData) + SmbGetY (Engine))); // get third byte again, and this time mask out
    SmbAndA (Engine, 0x1f); // the 3 MSB from before, save as page number to be
    SmbWriteByteRaw (Engine, EntrancePage, SmbGetA (Engine)); // used upon entry to area, if area is entered

NotUse:
    goto Inc3B;

CheckThreeBytes:
    SmbSetY (Engine, SmbPeek (Engine, EnemyDataOffset)); // load current offset for enemy object data
    SmbSetA (Engine, M(W(EnemyData) + SmbGetY (Engine))); // get first byte
    SmbAndA (Engine, 0xf); // check for special row $0e
    SmbCompare (Engine, SmbGetA (Engine), 0x0e);
    if (!Engine->z)
        goto Inc2B;

Inc3B: // if row = $0e, increment three bytes
    SmbIncMem (Engine, EnemyDataOffset);

Inc2B: // otherwise increment two bytes
    SmbIncMem (Engine, EnemyDataOffset);
    SmbIncMem (Engine, EnemyDataOffset);
    SmbSetA (Engine, 0x00); // init page select for enemy objects
    SmbWriteByteRaw (Engine, EnemyObjectPageSel, SmbGetA (Engine));
    SmbSetX (Engine, SmbPeek (Engine, ObjectOffset)); // reload current offset in enemy buffers
    goto Return; // and leave

//------------------------------------------------------------------------

CheckpointEnemyID:
    SmbSetA (Engine, SmbPeek (Engine, Enemy_ID + SmbGetX (Engine)));
    SmbCompare (Engine, SmbGetA (Engine), 0x15); // check enemy object identifier for $15 or greater
    if (Engine->c)
        goto InitEnemyRoutines; // and branch straight to the jump engine if found
    SmbSetY (Engine, SmbGetA (Engine)); // save identifier in Y register for now
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Y_Position + SmbGetX (Engine)));
    SmbAdcA (Engine, 0x08); // add eight pixels to what will eventually be the
    SmbWriteByteRaw (Engine, Enemy_Y_Position + SmbGetX (Engine), SmbGetA (Engine)); // enemy object's vertical coordinate ($00-$14 only)
    SmbSetA (Engine, 0x01);
    SmbWriteByteRaw (Engine, EnemyOffscrBitsMasked + SmbGetX (Engine), SmbGetA (Engine)); // set offscreen masked bit
    SmbSetA (Engine, SmbGetY (Engine)); // get identifier back and use as offset for jump engine

InitEnemyRoutines:
    switch (SmbGetA (Engine))
    {
    case 0:
        goto InitNormalEnemy; // for objects $00-$0f
    case 1:
        goto InitNormalEnemy;
    case 2:
        goto InitNormalEnemy;
    case 3:
        goto InitRedKoopa;
    case 4:
        goto NoInitCode;
    case 5:
        goto InitHammerBro;
    case 6:
        goto InitGoomba;
    case 7:
        goto InitBloober;
    case 8:
        goto InitBulletBill;
    case 9:
        goto NoInitCode;
    case 10:
        goto InitCheepCheep;
    case 11:
        goto InitCheepCheep;
    case 12:
        goto InitPodoboo;
    case 13:
        goto InitPiranhaPlant;
    case 14:
        goto InitJumpGPTroopa;
    case 15:
        goto InitRedPTroopa;
    case 16:
        goto InitHorizFlySwimEnemy; // for objects $10-$1f
    case 17:
        goto InitLakitu;
    case 18:
        goto InitEnemyFrenzy;
    case 19:
        goto NoInitCode;
    case 20:
        goto InitEnemyFrenzy;
    case 21:
        goto InitEnemyFrenzy;
    case 22:
        goto InitEnemyFrenzy;
    case 23:
        goto InitEnemyFrenzy;
    case 24:
        goto EndFrenzy;
    case 25:
        goto NoInitCode;
    case 26:
        goto NoInitCode;
    case 27:
        goto InitShortFirebar;
    case 28:
        goto InitShortFirebar;
    case 29:
        goto InitShortFirebar;
    case 30:
        goto InitShortFirebar;
    case 31:
        goto InitLongFirebar;
    case 32:
        goto NoInitCode; // for objects $20-$2f
    case 33:
        goto NoInitCode;
    case 34:
        goto NoInitCode;
    case 35:
        goto NoInitCode;
    case 36:
        goto InitBalPlatform;
    case 37:
        goto InitVertPlatform;
    case 38:
        goto LargeLiftUp;
    case 39:
        goto LargeLiftDown;
    case 40:
        goto InitHoriPlatform;
    case 41:
        goto InitDropPlatform;
    case 42:
        goto InitHoriPlatform;
    case 43:
        goto PlatLiftUp;
    case 44:
        goto PlatLiftDown;
    case 45:
        goto InitBowser;
    case 46:
        goto PwrUpJmp; // possibly dummy value
    case 47:
        goto Setup_Vine;
    case 48:
        goto NoInitCode; // for objects $30-$36
    case 49:
        goto NoInitCode;
    case 50:
        goto NoInitCode;
    case 51:
        goto NoInitCode;
    case 52:
        goto NoInitCode;
    case 53:
        goto InitRetainerObj;
    case 54:
        goto EndOfEnemyInitCode;
    }

NoInitCode:
    goto Return; // this executed when enemy object has no init code

//------------------------------------------------------------------------

InitGoomba:
    JSR (Engine, InitNormalEnemy, 274); // set appropriate horizontal speed
    goto SmallBBox; // set $09 as bounding box control, set other values

InitPodoboo:
    SmbSetA (Engine, 0x02); // set enemy position to below
    SmbWriteByteRaw (Engine, Enemy_Y_HighPos + SmbGetX (Engine), SmbGetA (Engine)); // the bottom of the screen
    SmbWriteByteRaw (Engine, Enemy_Y_Position + SmbGetX (Engine), SmbGetA (Engine));
    SmbShrA (Engine, 1);
    SmbWriteByteRaw (Engine, EnemyIntervalTimer + SmbGetX (Engine), SmbGetA (Engine)); // set timer for enemy
    SmbShrA (Engine, 1);
    SmbWriteByteRaw (Engine, Enemy_State + SmbGetX (Engine), SmbGetA (Engine)); // initialize enemy state, then jump to use
    goto SmallBBox; // $09 as bounding box size and set other things

InitRetainerObj:
    SmbSetA (Engine, 0xb8); // set fixed vertical position for
    SmbWriteByteRaw (Engine, Enemy_Y_Position + SmbGetX (Engine), SmbGetA (Engine)); // princess/mushroom retainer object
    goto Return;

//------------------------------------------------------------------------

InitNormalEnemy:
    SmbSetY (Engine, 0x01); // load offset of 1 by default
    SmbSetA (Engine, SmbPeek (Engine, PrimaryHardMode)); // check for primary hard mode flag set
    if (!Engine->z)
        goto GetESpd;
    SmbSetY (Engine, SmbGetY (Engine) - 1); // if not set, decrement offset

GetESpd: // get appropriate horizontal speed
    SmbSetA (Engine, SmbPeek (Engine, NormalXSpdData + SmbGetY (Engine)));

SetESpd: // store as speed for enemy object
    SmbWriteByteRaw (Engine, Enemy_X_Speed + SmbGetX (Engine), SmbGetA (Engine));
    goto TallBBox; // branch to set bounding box control and other data

InitRedKoopa:
    JSR (Engine, InitNormalEnemy, 275); // load appropriate horizontal speed
    SmbSetA (Engine, 0x01); // set enemy state for red koopa troopa $03
    SmbWriteByteRaw (Engine, Enemy_State + SmbGetX (Engine), SmbGetA (Engine));
    goto Return;

//------------------------------------------------------------------------

InitHammerBro:
    SmbSetA (Engine, 0x00); // init horizontal speed and timer used by hammer bro
    SmbWriteByteRaw (Engine, HammerThrowingTimer + SmbGetX (Engine), SmbGetA (Engine)); // apparently to time hammer throwing
    SmbWriteByteRaw (Engine, Enemy_X_Speed + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetY (Engine, SmbPeek (Engine, SecondaryHardMode)); // get secondary hard mode flag
    SmbSetA (Engine, SmbPeek (Engine, HBroWalkingTimerData + SmbGetY (Engine)));
    SmbWriteByteRaw (Engine, EnemyIntervalTimer + SmbGetX (Engine), SmbGetA (Engine)); // set value as delay for hammer bro to walk left
    SmbSetA (Engine, 0x0b); // set specific value for bounding box size control
    goto SetBBox;

InitHorizFlySwimEnemy:
    SmbSetA (Engine, 0x00); // initialize horizontal speed
    goto SetESpd;

InitBloober:
    SmbSetA (Engine, 0x00); // initialize horizontal speed
    SmbWriteByteRaw (Engine, BlooperMoveSpeed + SmbGetX (Engine), SmbGetA (Engine));

SmallBBox: // set specific bounding box size control
    SmbSetA (Engine, 0x09);
    if (!Engine->z)
        goto SetBBox; // unconditional branch

InitRedPTroopa:
    SmbSetY (Engine, 0x30); // load central position adder for 48 pixels down
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Y_Position + SmbGetX (Engine))); // set vertical coordinate into location to
    SmbWriteByteRaw (Engine, RedPTroopaOrigXPos + SmbGetX (Engine), SmbGetA (Engine)); // be used as original vertical coordinate
    if (!Engine->n)
        goto GetCent; // if vertical coordinate < $80
    SmbSetY (Engine, 0xe0); // if => $80, load position adder for 32 pixels up

GetCent: // send central position adder to A
    SmbSetA (Engine, SmbGetY (Engine));
    SmbAdcA (Engine, M(Enemy_Y_Position + SmbGetX (Engine))); // add to current vertical coordinate
    SmbWriteByteRaw (Engine, RedPTroopaCenterYPos + SmbGetX (Engine), SmbGetA (Engine)); // store as central vertical coordinate

TallBBox: // set specific bounding box size control
    SmbSetA (Engine, 0x03);

SetBBox: // set bounding box control here
    SmbWriteByteRaw (Engine, Enemy_BoundBoxCtrl + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetA (Engine, 0x02); // set moving direction for left
    SmbWriteByteRaw (Engine, Enemy_MovingDir + SmbGetX (Engine), SmbGetA (Engine));

InitVStf: // initialize vertical speed
    SmbSetA (Engine, 0x00);
    SmbWriteByteRaw (Engine, Enemy_Y_Speed + SmbGetX (Engine), SmbGetA (Engine)); // and movement force
    SmbWriteByteRaw (Engine, Enemy_Y_MoveForce + SmbGetX (Engine), SmbGetA (Engine));
    goto Return;

//------------------------------------------------------------------------

InitBulletBill:
    SmbSetA (Engine, 0x02); // set moving direction for left
    SmbWriteByteRaw (Engine, Enemy_MovingDir + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetA (Engine, 0x09); // set bounding box control for $09
    SmbWriteByteRaw (Engine, Enemy_BoundBoxCtrl + SmbGetX (Engine), SmbGetA (Engine));
    goto Return;

//------------------------------------------------------------------------

InitCheepCheep:
    JSR (Engine, SmallBBox, 276); // set vertical bounding box, speed, init others
    SmbSetA (Engine, SmbPeek (Engine, PseudoRandomBitReg + SmbGetX (Engine))); // check one portion of LSFR
    SmbAndA (Engine, 0x10); // get d4 from it
    SmbWriteByteRaw (Engine, CheepCheepMoveMFlag + SmbGetX (Engine), SmbGetA (Engine)); // save as movement flag of some sort
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Y_Position + SmbGetX (Engine)));
    SmbWriteByteRaw (Engine, CheepCheepOrigYPos + SmbGetX (Engine), SmbGetA (Engine)); // save original vertical coordinate here
    goto Return;

//------------------------------------------------------------------------

InitLakitu:
    SmbSetA (Engine, SmbPeek (Engine, EnemyFrenzyBuffer)); // check to see if an enemy is already in
    if (!Engine->z)
        goto KillLakitu; // the frenzy buffer, and branch to kill lakitu if so

SetupLakitu:
    SmbSetA (Engine, 0x00); // erase counter for lakitu's reappearance
    SmbWriteByteRaw (Engine, LakituReappearTimer, SmbGetA (Engine));
    JSR (Engine, InitHorizFlySwimEnemy, 277); // set $03 as bounding box, set other attributes
    goto TallBBox2; // set $03 as bounding box again (not necessary) and leave

KillLakitu:
    goto EraseEnemyObject;

LakituAndSpinyHandler:
    SmbSetA (Engine, SmbPeek (Engine, FrenzyEnemyTimer)); // if timer here not expired, leave
    if (!Engine->z)
        goto ExLSHand;
    SmbCompare (Engine, SmbGetX (Engine), 0x05); // if we are on the special use slot, leave
    if (Engine->c)
        goto ExLSHand;
    SmbSetA (Engine, 0x80); // set timer
    SmbWriteByteRaw (Engine, FrenzyEnemyTimer, SmbGetA (Engine));
    SmbSetY (Engine, 0x04); // start with the last enemy slot

ChkLak: // check all enemy slots to see
    SmbSetA (Engine, SmbPeek (Engine, Enemy_ID + SmbGetY (Engine)));
    SmbCompare (Engine, SmbGetA (Engine), Lakitu); // if lakitu is on one of them
    if (Engine->z)
        goto CreateSpiny; // if so, branch out of this loop
    SmbSetY (Engine, SmbGetY (Engine) - 1); // otherwise check another slot
    if (!Engine->n)
        goto ChkLak; // loop until all slots are checked
    SmbIncMem (Engine, LakituReappearTimer); // increment reappearance timer
    SmbSetA (Engine, SmbPeek (Engine, LakituReappearTimer));
    SmbCompare (Engine, SmbGetA (Engine), 0x07); // check to see if we're up to a certain value yet
    if (!Engine->c)
        goto ExLSHand; // if not, leave
    SmbSetX (Engine, 0x04); // start with the last enemy slot again

ChkNoEn: // check enemy buffer flag for non-active enemy slot
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Flag + SmbGetX (Engine)));
    if (Engine->z)
        goto CreateL; // branch out of loop if found
    SmbSetX (Engine, SmbGetX (Engine) - 1); // otherwise check next slot
    if (!Engine->n)
        goto ChkNoEn; // branch until all slots are checked
    if (Engine->n)
        goto RetEOfs; // if no empty slots were found, branch to leave

CreateL: // initialize enemy state
    SmbSetA (Engine, 0x00);
    SmbWriteByteRaw (Engine, Enemy_State + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetA (Engine, Lakitu); // create lakitu enemy object
    SmbWriteByteRaw (Engine, Enemy_ID + SmbGetX (Engine), SmbGetA (Engine));
    JSR (Engine, SetupLakitu, 278); // do a sub to set up lakitu
    SmbSetA (Engine, 0x20);
    JSR (Engine, PutAtRightExtent, 279); // finish setting up lakitu

RetEOfs: // get enemy object buffer offset again and leave
    SmbSetX (Engine, SmbPeek (Engine, ObjectOffset));

ExLSHand:
    goto Return;

//------------------------------------------------------------------------

CreateSpiny:
    SmbSetA (Engine, SmbPeek (Engine, Player_Y_Position)); // if player above a certain point, branch to leave
    SmbCompare (Engine, SmbGetA (Engine), 0x2c);
    if (!Engine->c)
        goto ExLSHand;
    SmbSetA (Engine, SmbPeek (Engine, Enemy_State + SmbGetY (Engine))); // if lakitu is not in normal state, branch to leave
    if (!Engine->z)
        goto ExLSHand;
    SmbSetA (Engine, SmbPeek (Engine, Enemy_PageLoc + SmbGetY (Engine))); // store horizontal coordinates (high and low) of lakitu
    SmbWriteByteRaw (Engine, Enemy_PageLoc + SmbGetX (Engine), SmbGetA (Engine)); // into the coordinates of the spiny we're going to create
    SmbSetA (Engine, SmbPeek (Engine, Enemy_X_Position + SmbGetY (Engine)));
    SmbWriteByteRaw (Engine, Enemy_X_Position + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetA (Engine, 0x01); // put spiny within vertical screen unit
    SmbWriteByteRaw (Engine, Enemy_Y_HighPos + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Y_Position + SmbGetY (Engine))); // put spiny eight pixels above where lakitu is
    Engine->c = 1;
    SmbSbcA (Engine, 0x08);
    SmbWriteByteRaw (Engine, Enemy_Y_Position + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, PseudoRandomBitReg + SmbGetX (Engine))); // get 2 LSB of LSFR and save to Y
    SmbAndA (Engine, 0x3);
    SmbSetY (Engine, SmbGetA (Engine));
    SmbSetX (Engine, 0x02);

DifLoop: // get three values and save them
    SmbSetA (Engine, SmbPeek (Engine, PRDiffAdjustData + SmbGetY (Engine)));
    SmbWriteByteRaw (Engine, 0x01 + SmbGetX (Engine), SmbGetA (Engine)); // to $01-$03
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbSetY (Engine, SmbGetY (Engine) + 1); // increment Y four bytes for each value
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbSetX (Engine, SmbGetX (Engine) - 1); // decrement X for each one
    if (!Engine->n)
        goto DifLoop; // loop until all three are written
    SmbSetX (Engine, SmbPeek (Engine, ObjectOffset)); // get enemy object buffer offset
    JSR (Engine, PlayerLakituDiff, 280); // move enemy, change direction, get value - difference
    SmbSetY (Engine, SmbPeek (Engine, Player_X_Speed)); // check player's horizontal speed
    SmbCompare (Engine, SmbGetY (Engine), 0x08);
    if (Engine->c)
        goto SetSpSpd; // if moving faster than a certain amount, branch elsewhere
    SmbSetY (Engine, SmbGetA (Engine)); // otherwise save value in A to Y for now
    SmbSetA (Engine, SmbPeek (Engine, PseudoRandomBitReg + 1 + SmbGetX (Engine)));
    SmbAndA (Engine, 0x3); // get one of the LSFR parts and save the 2 LSB
    if (Engine->z)
        goto UsePosv; // branch if neither bits are set
    SmbSetA (Engine, SmbGetY (Engine));
    SmbEorA (Engine, 0xff); // otherwise get two's compliment of Y
    SmbSetY (Engine, SmbGetA (Engine));
    SmbSetY (Engine, SmbGetY (Engine) + 1);

UsePosv: // put value from A in Y back to A (they will be lost anyway)
    SmbSetA (Engine, SmbGetY (Engine));

SetSpSpd: // set bounding box control, init attributes, lose contents of A
    JSR (Engine, SmallBBox, 281);
    SmbSetY (Engine, 0x02);
    SmbWriteByteRaw (Engine, Enemy_X_Speed + SmbGetX (Engine), SmbGetA (Engine)); // set horizontal speed to zero because previous contents
    SmbCompare (Engine, SmbGetA (Engine), 0x00); // of A were lost...branch here will never be taken for
    if (Engine->n)
        goto SpinyRte; // the same reason
    SmbSetY (Engine, SmbGetY (Engine) - 1);

SpinyRte: // set moving direction to the right
    SmbWriteByteRaw (Engine, Enemy_MovingDir + SmbGetX (Engine), SmbGetY (Engine));
    SmbSetA (Engine, 0xfd);
    SmbWriteByteRaw (Engine, Enemy_Y_Speed + SmbGetX (Engine), SmbGetA (Engine)); // set vertical speed to move upwards
    SmbSetA (Engine, 0x01);
    SmbWriteByteRaw (Engine, Enemy_Flag + SmbGetX (Engine), SmbGetA (Engine)); // enable enemy object by setting flag
    SmbSetA (Engine, 0x05);
    SmbWriteByteRaw (Engine, Enemy_State + SmbGetX (Engine), SmbGetA (Engine)); // put spiny in egg state and leave

ChpChpEx:
    goto Return;

//------------------------------------------------------------------------

InitLongFirebar:
    JSR (Engine, DuplicateEnemyObj, 282); // create enemy object for long firebar

InitShortFirebar:
    SmbSetA (Engine, 0x00); // initialize low byte of spin state
    SmbWriteByteRaw (Engine, FirebarSpinState_Low + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, Enemy_ID + SmbGetX (Engine))); // subtract $1b from enemy identifier
    Engine->c = 1; // to get proper offset for firebar data
    SmbSbcA (Engine, 0x1b);
    SmbSetY (Engine, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, FirebarSpinSpdData + SmbGetY (Engine))); // get spinning speed of firebar
    SmbWriteByteRaw (Engine, FirebarSpinSpeed + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, FirebarSpinDirData + SmbGetY (Engine))); // get spinning direction of firebar
    SmbWriteByteRaw (Engine, FirebarSpinDirection + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Y_Position + SmbGetX (Engine)));
    Engine->c = 0; // add four pixels to vertical coordinate
    SmbAdcA (Engine, 0x04);
    SmbWriteByteRaw (Engine, Enemy_Y_Position + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, Enemy_X_Position + SmbGetX (Engine)));
    Engine->c = 0; // add four pixels to horizontal coordinate
    SmbAdcA (Engine, 0x04);
    SmbWriteByteRaw (Engine, Enemy_X_Position + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, Enemy_PageLoc + SmbGetX (Engine)));
    SmbAdcA (Engine, 0x00); // add carry to page location
    SmbWriteByteRaw (Engine, Enemy_PageLoc + SmbGetX (Engine), SmbGetA (Engine));
    goto TallBBox2; // set bounding box control (not used) and leave

InitFlyingCheepCheep:
    SmbSetA (Engine, SmbPeek (Engine, FrenzyEnemyTimer)); // if timer here not expired yet, branch to leave
    if (!Engine->z)
        goto ChpChpEx;
    JSR (Engine, SmallBBox, 283); // jump to set bounding box size $09 and init other values
    SmbSetA (Engine, SmbPeek (Engine, PseudoRandomBitReg + 1 + SmbGetX (Engine)));
    SmbAndA (Engine, 0x3); // set pseudorandom offset here
    SmbSetY (Engine, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, FlyCCTimerData + SmbGetY (Engine))); // load timer with pseudorandom offset
    SmbWriteByteRaw (Engine, FrenzyEnemyTimer, SmbGetA (Engine));
    SmbSetY (Engine, 0x03); // load Y with default value
    SmbSetA (Engine, SmbPeek (Engine, SecondaryHardMode));
    if (Engine->z)
        goto MaxCC; // if secondary hard mode flag not set, do not increment Y
    SmbSetY (Engine, SmbGetY (Engine) + 1); // otherwise, increment Y to allow as many as four onscreen

MaxCC: // store whatever pseudorandom bits are in Y
    SmbWriteByteRaw (Engine, 0x00, SmbGetY (Engine));
    SmbCompare (Engine, SmbGetX (Engine), M(0x00)); // compare enemy object buffer offset with Y
    if (Engine->c)
        goto ChpChpEx; // if X => Y, branch to leave
    SmbSetA (Engine, SmbPeek (Engine, PseudoRandomBitReg + SmbGetX (Engine)));
    SmbAndA (Engine, 0x3); // get last two bits of LSFR, first part
    SmbWriteByteRaw (Engine, 0x00, SmbGetA (Engine)); // and store in two places
    SmbWriteByteRaw (Engine, 0x01, SmbGetA (Engine));
    SmbSetA (Engine, 0xfb); // set vertical speed for cheep-cheep
    SmbWriteByteRaw (Engine, Enemy_Y_Speed + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetA (Engine, 0x00); // load default value
    SmbSetY (Engine, SmbPeek (Engine, Player_X_Speed)); // check player's horizontal speed
    if (Engine->z)
        goto GSeed; // if player not moving left or right, skip this part
    SmbSetA (Engine, 0x04);
    SmbCompare (Engine, SmbGetY (Engine), 0x19); // if moving to the right but not very quickly,
    if (!Engine->c)
        goto GSeed; // do not change A
    SmbShlA (Engine, 1); // otherwise, multiply A by 2

GSeed: // save to stack
    SmbPha (Engine);
    Engine->c = 0;
    SmbAdcA (Engine, M(0x00)); // add to last two bits of LSFR we saved earlier
    SmbWriteByteRaw (Engine, 0x00, SmbGetA (Engine)); // save it there
    SmbSetA (Engine, SmbPeek (Engine, PseudoRandomBitReg + 1 + SmbGetX (Engine)));
    SmbAndA (Engine, 0x3); // if neither of the last two bits of second LSFR set,
    if (Engine->z)
        goto RSeed; // skip this part and save contents of $00
    SmbSetA (Engine, SmbPeek (Engine, PseudoRandomBitReg + 2 + SmbGetX (Engine)));
    SmbAndA (Engine, 0xf); // otherwise overwrite with lower nybble of
    SmbWriteByteRaw (Engine, 0x00, SmbGetA (Engine)); // third LSFR part

RSeed: // get value from stack we saved earlier
    SmbPla (Engine);
    Engine->c = 0;
    SmbAdcA (Engine, M(0x01)); // add to last two bits of LSFR we saved in other place
    SmbSetY (Engine, SmbGetA (Engine)); // use as pseudorandom offset here
    SmbSetA (Engine, SmbPeek (Engine, FlyCCXSpeedData + SmbGetY (Engine))); // get horizontal speed using pseudorandom offset
    SmbWriteByteRaw (Engine, Enemy_X_Speed + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetA (Engine, 0x01); // set to move towards the right
    SmbWriteByteRaw (Engine, Enemy_MovingDir + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, Player_X_Speed)); // if player moving left or right, branch ahead of this part
    if (!Engine->z)
        goto D2XPos1;
    SmbSetY (Engine, SmbPeek (Engine, 0x00)); // get first LSFR or third LSFR lower nybble
    SmbSetA (Engine, SmbGetY (Engine)); // and check for d1 set
    SmbAndA (Engine, 0x2);
    if (Engine->z)
        goto D2XPos1; // if d1 not set, branch
    SmbSetA (Engine, SmbPeek (Engine, Enemy_X_Speed + SmbGetX (Engine)));
    SmbEorA (Engine, 0xff); // if d1 set, change horizontal speed
    Engine->c = 0; // into two's compliment, thus moving in the opposite
    SmbAdcA (Engine, 0x01); // direction
    SmbWriteByteRaw (Engine, Enemy_X_Speed + SmbGetX (Engine), SmbGetA (Engine));
    SmbIncMem (Engine, Enemy_MovingDir + SmbGetX (Engine)); // increment to move towards the left

D2XPos1: // get first LSFR or third LSFR lower nybble again
    SmbSetA (Engine, SmbGetY (Engine));
    SmbAndA (Engine, 0x2);
    if (Engine->z)
        goto D2XPos2; // check for d1 set again, branch again if not set
    SmbSetA (Engine, SmbPeek (Engine, Player_X_Position)); // get player's horizontal position
    Engine->c = 0;
    SmbAdcA (Engine, M(FlyCCXPositionData + SmbGetY (Engine))); // if d1 set, add value obtained from pseudorandom offset
    SmbWriteByteRaw (Engine, Enemy_X_Position + SmbGetX (Engine), SmbGetA (Engine)); // and save as enemy's horizontal position
    SmbSetA (Engine, SmbPeek (Engine, Player_PageLoc)); // get player's page location
    SmbAdcA (Engine, 0x00); // add carry and jump past this part
    goto FinCCSt;

D2XPos2: // get player's horizontal position
    SmbSetA (Engine, SmbPeek (Engine, Player_X_Position));
    Engine->c = 1;
    SmbSbcA (Engine, M(FlyCCXPositionData + SmbGetY (Engine))); // if d1 not set, subtract value obtained from pseudorandom
    SmbWriteByteRaw (Engine, Enemy_X_Position + SmbGetX (Engine), SmbGetA (Engine)); // offset and save as enemy's horizontal position
    SmbSetA (Engine, SmbPeek (Engine, Player_PageLoc)); // get player's page location
    SmbSbcA (Engine, 0x00); // subtract borrow

FinCCSt: // save as enemy's page location
    SmbWriteByteRaw (Engine, Enemy_PageLoc + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetA (Engine, 0x01);
    SmbWriteByteRaw (Engine, Enemy_Flag + SmbGetX (Engine), SmbGetA (Engine)); // set enemy's buffer flag
    SmbWriteByteRaw (Engine, Enemy_Y_HighPos + SmbGetX (Engine), SmbGetA (Engine)); // set enemy's high vertical byte
    SmbSetA (Engine, 0xf8);
    SmbWriteByteRaw (Engine, Enemy_Y_Position + SmbGetX (Engine), SmbGetA (Engine)); // put enemy below the screen, and we are done
    goto Return;

//------------------------------------------------------------------------

InitBowser:
    JSR (Engine, DuplicateEnemyObj, 284); // jump to create another bowser object
    SmbWriteByteRaw (Engine, BowserFront_Offset, SmbGetX (Engine)); // save offset of first here
    SmbSetA (Engine, 0x00);
    SmbWriteByteRaw (Engine, BowserBodyControls, SmbGetA (Engine)); // initialize bowser's body controls
    SmbWriteByteRaw (Engine, BridgeCollapseOffset, SmbGetA (Engine)); // and bridge collapse offset
    SmbSetA (Engine, SmbPeek (Engine, Enemy_X_Position + SmbGetX (Engine)));
    SmbWriteByteRaw (Engine, BowserOrigXPos, SmbGetA (Engine)); // store original horizontal position here
    SmbSetA (Engine, 0xdf);
    SmbWriteByteRaw (Engine, BowserFireBreathTimer, SmbGetA (Engine)); // store something here
    SmbWriteByteRaw (Engine, Enemy_MovingDir + SmbGetX (Engine), SmbGetA (Engine)); // and in moving direction
    SmbSetA (Engine, 0x20);
    SmbWriteByteRaw (Engine, BowserFeetCounter, SmbGetA (Engine)); // set bowser's feet timer and in enemy timer
    SmbWriteByteRaw (Engine, EnemyFrameTimer + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetA (Engine, 0x05);
    SmbWriteByteRaw (Engine, BowserHitPoints, SmbGetA (Engine)); // give bowser 5 hit points
    SmbShrA (Engine, 1);
    SmbWriteByteRaw (Engine, BowserMovementSpeed, SmbGetA (Engine)); // set default movement speed here
    goto Return;

//------------------------------------------------------------------------

DuplicateEnemyObj:
    SmbSetY (Engine, 0xff); // start at beginning of enemy slots

FSLoop: // increment one slot
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Flag + SmbGetY (Engine))); // check enemy buffer flag for empty slot
    if (!Engine->z)
        goto FSLoop; // if set, branch and keep checking
    SmbWriteByteRaw (Engine, DuplicateObj_Offset, SmbGetY (Engine)); // otherwise set offset here
    SmbSetA (Engine, SmbGetX (Engine)); // transfer original enemy buffer offset
    SmbOraA (Engine, 0x80); // store with d7 set as flag in new enemy
    SmbWriteByteRaw (Engine, Enemy_Flag + SmbGetY (Engine), SmbGetA (Engine)); // slot as well as enemy offset
    SmbSetA (Engine, SmbPeek (Engine, Enemy_PageLoc + SmbGetX (Engine)));
    SmbWriteByteRaw (Engine, Enemy_PageLoc + SmbGetY (Engine), SmbGetA (Engine)); // copy page location and horizontal coordinates
    SmbSetA (Engine, SmbPeek (Engine, Enemy_X_Position + SmbGetX (Engine))); // from original enemy to new enemy
    SmbWriteByteRaw (Engine, Enemy_X_Position + SmbGetY (Engine), SmbGetA (Engine));
    SmbSetA (Engine, 0x01);
    SmbWriteByteRaw (Engine, Enemy_Flag + SmbGetX (Engine), SmbGetA (Engine)); // set flag as normal for original enemy
    SmbWriteByteRaw (Engine, Enemy_Y_HighPos + SmbGetY (Engine), SmbGetA (Engine)); // set high vertical byte for new enemy
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Y_Position + SmbGetX (Engine)));
    SmbWriteByteRaw (Engine, Enemy_Y_Position + SmbGetY (Engine), SmbGetA (Engine)); // copy vertical coordinate from original to new

FlmEx: // and then leave
    goto Return;

//------------------------------------------------------------------------

InitBowserFlame:
    SmbSetA (Engine, SmbPeek (Engine, FrenzyEnemyTimer)); // if timer not expired yet, branch to leave
    if (!Engine->z)
        goto FlmEx;
    SmbWriteByteRaw (Engine, Enemy_Y_MoveForce + SmbGetX (Engine), SmbGetA (Engine)); // reset something here
    SmbSetA (Engine, SmbPeek (Engine, NoiseSoundQueue));
    SmbOraA (Engine, Sfx_BowserFlame); // load bowser's flame sound into queue
    SmbWriteByteRaw (Engine, NoiseSoundQueue, SmbGetA (Engine));
    SmbSetY (Engine, SmbPeek (Engine, BowserFront_Offset)); // get bowser's buffer offset
    SmbSetA (Engine, SmbPeek (Engine, Enemy_ID + SmbGetY (Engine))); // check for bowser
    SmbCompare (Engine, SmbGetA (Engine), Bowser);
    if (Engine->z)
        goto SpawnFromMouth; // branch if found
    JSR (Engine, SetFlameTimer, 285); // get timer data based on flame counter
    Engine->c = 0;
    SmbAdcA (Engine, 0x20); // add 32 frames by default
    SmbSetY (Engine, SmbPeek (Engine, SecondaryHardMode));
    if (Engine->z)
        goto SetFrT; // if secondary mode flag not set, use as timer setting
    Engine->c = 1;
    SmbSbcA (Engine, 0x10); // otherwise subtract 16 frames for secondary hard mode

SetFrT: // set timer accordingly
    SmbWriteByteRaw (Engine, FrenzyEnemyTimer, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, PseudoRandomBitReg + SmbGetX (Engine)));
    SmbAndA (Engine, 0x3); // get 2 LSB from first part of LSFR
    SmbWriteByteRaw (Engine, BowserFlamePRandomOfs + SmbGetX (Engine), SmbGetA (Engine)); // set here
    SmbSetY (Engine, SmbGetA (Engine)); // use as offset
    SmbSetA (Engine, SmbPeek (Engine, FlameYPosData + SmbGetY (Engine))); // load vertical position based on pseudorandom offset

PutAtRightExtent:
    SmbWriteByteRaw (Engine, Enemy_Y_Position + SmbGetX (Engine), SmbGetA (Engine)); // set vertical position
    SmbSetA (Engine, SmbPeek (Engine, ScreenRight_X_Pos));
    Engine->c = 0;
    SmbAdcA (Engine, 0x20); // place enemy 32 pixels beyond right side of screen
    SmbWriteByteRaw (Engine, Enemy_X_Position + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, ScreenRight_PageLoc));
    SmbAdcA (Engine, 0x00); // add carry
    SmbWriteByteRaw (Engine, Enemy_PageLoc + SmbGetX (Engine), SmbGetA (Engine));
    goto FinishFlame; // skip this part to finish setting values

SpawnFromMouth:
    SmbSetA (Engine, SmbPeek (Engine, Enemy_X_Position + SmbGetY (Engine))); // get bowser's horizontal position
    Engine->c = 1;
    SmbSbcA (Engine, 0x0e); // subtract 14 pixels
    SmbWriteByteRaw (Engine, Enemy_X_Position + SmbGetX (Engine), SmbGetA (Engine)); // save as flame's horizontal position
    SmbSetA (Engine, SmbPeek (Engine, Enemy_PageLoc + SmbGetY (Engine)));
    SmbWriteByteRaw (Engine, Enemy_PageLoc + SmbGetX (Engine), SmbGetA (Engine)); // copy page location from bowser to flame
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Y_Position + SmbGetY (Engine)));
    Engine->c = 0; // add 8 pixels to bowser's vertical position
    SmbAdcA (Engine, 0x08);
    SmbWriteByteRaw (Engine, Enemy_Y_Position + SmbGetX (Engine), SmbGetA (Engine)); // save as flame's vertical position
    SmbSetA (Engine, SmbPeek (Engine, PseudoRandomBitReg + SmbGetX (Engine)));
    SmbAndA (Engine, 0x3); // get 2 LSB from first part of LSFR
    SmbWriteByteRaw (Engine, Enemy_YMF_Dummy + SmbGetX (Engine), SmbGetA (Engine)); // save here
    SmbSetY (Engine, SmbGetA (Engine)); // use as offset
    SmbSetA (Engine, SmbPeek (Engine, FlameYPosData + SmbGetY (Engine))); // get value here using bits as offset
    SmbSetY (Engine, 0x00); // load default offset
    SmbCompare (Engine, SmbGetA (Engine), M(Enemy_Y_Position + SmbGetX (Engine))); // compare value to flame's current vertical position
    if (!Engine->c)
        goto SetMF; // if less, do not increment offset
    SmbSetY (Engine, SmbGetY (Engine) + 1); // otherwise increment now

SetMF: // get value here and save
    SmbSetA (Engine, SmbPeek (Engine, FlameYMFAdderData + SmbGetY (Engine)));
    SmbWriteByteRaw (Engine, Enemy_Y_MoveForce + SmbGetX (Engine), SmbGetA (Engine)); // to vertical movement force
    SmbSetA (Engine, 0x00);
    SmbWriteByteRaw (Engine, EnemyFrenzyBuffer, SmbGetA (Engine)); // clear enemy frenzy buffer

FinishFlame:
    SmbSetA (Engine, 0x08); // set $08 for bounding box control
    SmbWriteByteRaw (Engine, Enemy_BoundBoxCtrl + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetA (Engine, 0x01); // set high byte of vertical and
    SmbWriteByteRaw (Engine, Enemy_Y_HighPos + SmbGetX (Engine), SmbGetA (Engine)); // enemy buffer flag
    SmbWriteByteRaw (Engine, Enemy_Flag + SmbGetX (Engine), SmbGetA (Engine));
    SmbShrA (Engine, 1);
    SmbWriteByteRaw (Engine, Enemy_X_MoveForce + SmbGetX (Engine), SmbGetA (Engine)); // initialize horizontal movement force, and
    SmbWriteByteRaw (Engine, Enemy_State + SmbGetX (Engine), SmbGetA (Engine)); // enemy state
    goto Return;

//------------------------------------------------------------------------

InitFireworks:
    SmbSetA (Engine, SmbPeek (Engine, FrenzyEnemyTimer)); // if timer not expired yet, branch to leave
    if (!Engine->z)
        goto ExitFWk;
    SmbSetA (Engine, 0x20); // otherwise reset timer
    SmbWriteByteRaw (Engine, FrenzyEnemyTimer, SmbGetA (Engine));
    SmbDecMem (Engine, FireworksCounter); // decrement for each explosion
    SmbSetY (Engine, 0x06); // start at last slot

StarFChk:
    SmbSetY (Engine, SmbGetY (Engine) - 1);
    SmbSetA (Engine, SmbPeek (Engine, Enemy_ID + SmbGetY (Engine))); // check for presence of star flag object
    SmbCompare (Engine, SmbGetA (Engine), StarFlagObject); // if there isn't a star flag object,
    if (!Engine->z)
        goto StarFChk; // routine goes into infinite loop = crash
    SmbSetA (Engine, SmbPeek (Engine, Enemy_X_Position + SmbGetY (Engine)));
    Engine->c = 1; // get horizontal coordinate of star flag object, then
    SmbSbcA (Engine, 0x30); // subtract 48 pixels from it and save to
    SmbPha (Engine); // the stack
    SmbSetA (Engine, SmbPeek (Engine, Enemy_PageLoc + SmbGetY (Engine)));
    SmbSbcA (Engine, 0x00); // subtract the carry from the page location
    SmbWriteByteRaw (Engine, 0x00, SmbGetA (Engine)); // of the star flag object
    SmbSetA (Engine, SmbPeek (Engine, FireworksCounter)); // get fireworks counter
    Engine->c = 0;
    SmbAdcA (Engine, M(Enemy_State + SmbGetY (Engine))); // add state of star flag object (possibly not necessary)
    SmbSetY (Engine, SmbGetA (Engine)); // use as offset
    SmbPla (Engine); // get saved horizontal coordinate of star flag - 48 pixels
    Engine->c = 0;
    SmbAdcA (Engine, M(FireworksXPosData + SmbGetY (Engine))); // add number based on offset of fireworks counter
    SmbWriteByteRaw (Engine, Enemy_X_Position + SmbGetX (Engine), SmbGetA (Engine)); // store as the fireworks object horizontal coordinate
    SmbSetA (Engine, SmbPeek (Engine, 0x00));
    SmbAdcA (Engine, 0x00); // add carry and store as page location for
    SmbWriteByteRaw (Engine, Enemy_PageLoc + SmbGetX (Engine), SmbGetA (Engine)); // the fireworks object
    SmbSetA (Engine, SmbPeek (Engine, FireworksYPosData + SmbGetY (Engine))); // get vertical position using same offset
    SmbWriteByteRaw (Engine, Enemy_Y_Position + SmbGetX (Engine), SmbGetA (Engine)); // and store as vertical coordinate for fireworks object
    SmbSetA (Engine, 0x01);
    SmbWriteByteRaw (Engine, Enemy_Y_HighPos + SmbGetX (Engine), SmbGetA (Engine)); // store in vertical high byte
    SmbWriteByteRaw (Engine, Enemy_Flag + SmbGetX (Engine), SmbGetA (Engine)); // and activate enemy buffer flag
    SmbShrA (Engine, 1);
    SmbWriteByteRaw (Engine, ExplosionGfxCounter + SmbGetX (Engine), SmbGetA (Engine)); // initialize explosion counter
    SmbSetA (Engine, 0x08);
    SmbWriteByteRaw (Engine, ExplosionTimerCounter + SmbGetX (Engine), SmbGetA (Engine)); // set explosion timing counter

ExitFWk:
    goto Return;

//------------------------------------------------------------------------

BulletBillCheepCheep:
    SmbSetA (Engine, SmbPeek (Engine, FrenzyEnemyTimer)); // if timer not expired yet, branch to leave
    if (!Engine->z)
        goto ExF17;
    SmbSetA (Engine, SmbPeek (Engine, AreaType)); // are we in a water-type level?
    if (!Engine->z)
        goto DoBulletBills; // if not, branch elsewhere
    SmbCompare (Engine, SmbGetX (Engine), 0x03); // are we past third enemy slot?
    if (Engine->c)
        goto ExF17; // if so, branch to leave
    SmbSetY (Engine, 0x00); // load default offset
    SmbSetA (Engine, SmbPeek (Engine, PseudoRandomBitReg + SmbGetX (Engine)));
    SmbCompare (Engine, SmbGetA (Engine), 0xaa); // check first part of LSFR against preset value
    if (!Engine->c)
        goto ChkW2; // if less than preset, do not increment offset
    SmbSetY (Engine, SmbGetY (Engine) + 1); // otherwise increment

ChkW2: // check world number
    SmbSetA (Engine, SmbPeek (Engine, WorldNumber));
    SmbCompare (Engine, SmbGetA (Engine), World2);
    if (Engine->z)
        goto Get17ID; // if we're on world 2, do not increment offset
    SmbSetY (Engine, SmbGetY (Engine) + 1); // otherwise increment

Get17ID:
    SmbSetA (Engine, SmbGetY (Engine));
    SmbAndA (Engine, 0x1); // mask out all but last bit of offset
    SmbSetY (Engine, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, SwimCC_IDData + SmbGetY (Engine))); // load identifier for cheep-cheeps

Set17ID: // store whatever's in A as enemy identifier
    SmbWriteByteRaw (Engine, Enemy_ID + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, BitMFilter));
    SmbCompare (Engine, SmbGetA (Engine), 0xff); // if not all bits set, skip init part and compare bits
    if (!Engine->z)
        goto GetRBit;
    SmbSetA (Engine, 0x00); // initialize vertical position filter
    SmbWriteByteRaw (Engine, BitMFilter, SmbGetA (Engine));

GetRBit: // get first part of LSFR
    SmbSetA (Engine, SmbPeek (Engine, PseudoRandomBitReg + SmbGetX (Engine)));
    SmbAndA (Engine, 0x7); // mask out all but 3 LSB

ChkRBit: // use as offset
    SmbSetY (Engine, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, Bitmasks + SmbGetY (Engine))); // load bitmask
    SmbBit (Engine, M(BitMFilter)); // perform AND on filter without changing it
    if (Engine->z)
        goto AddFBit;
    SmbSetY (Engine, SmbGetY (Engine) + 1); // increment offset
    SmbSetA (Engine, SmbGetY (Engine));
    SmbAndA (Engine, 0x7); // mask out all but 3 LSB thus keeping it 0-7
    goto ChkRBit; // do another check

AddFBit: // add bit to already set bits in filter
    SmbOraA (Engine, M(BitMFilter));
    SmbWriteByteRaw (Engine, BitMFilter, SmbGetA (Engine)); // and store
    SmbSetA (Engine, SmbPeek (Engine, Enemy17YPosData + SmbGetY (Engine))); // load vertical position using offset
    JSR (Engine, PutAtRightExtent, 286); // set vertical position and other values
    SmbWriteByteRaw (Engine, Enemy_YMF_Dummy + SmbGetX (Engine), SmbGetA (Engine)); // initialize dummy variable
    SmbSetA (Engine, 0x20); // set timer
    SmbWriteByteRaw (Engine, FrenzyEnemyTimer, SmbGetA (Engine));
    goto CheckpointEnemyID; // process our new enemy object

DoBulletBills:
    SmbSetY (Engine, 0xff); // start at beginning of enemy slots

BB_SLoop: // move onto the next slot
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbCompare (Engine, SmbGetY (Engine), 0x05); // branch to play sound if we've done all slots
    if (Engine->c)
        goto FireBulletBill;
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Flag + SmbGetY (Engine))); // if enemy buffer flag not set,
    if (Engine->z)
        goto BB_SLoop; // loop back and check another slot
    SmbSetA (Engine, SmbPeek (Engine, Enemy_ID + SmbGetY (Engine)));
    SmbCompare (Engine, SmbGetA (Engine), BulletBill_FrenzyVar); // check enemy identifier for
    if (!Engine->z)
        goto BB_SLoop; // bullet bill object (frenzy variant)

ExF17: // if found, leave
    goto Return;

//------------------------------------------------------------------------

FireBulletBill:
    SmbSetA (Engine, SmbPeek (Engine, Square2SoundQueue));
    SmbOraA (Engine, Sfx_Blast); // play fireworks/gunfire sound
    SmbWriteByteRaw (Engine, Square2SoundQueue, SmbGetA (Engine));
    SmbSetA (Engine, BulletBill_FrenzyVar); // load identifier for bullet bill object
    if (!Engine->z)
        goto Set17ID; // unconditional branch

HandleGroupEnemies:
    SmbSetY (Engine, 0x00); // load value for green koopa troopa
    Engine->c = 1;
    SmbSbcA (Engine, 0x37); // subtract $37 from second byte read
    SmbPha (Engine); // save result in stack for now
    SmbCompare (Engine, SmbGetA (Engine), 0x04); // was byte in $3b-$3e range?
    if (Engine->c)
        goto SnglID; // if so, branch
    SmbPha (Engine); // save another copy to stack
    SmbSetY (Engine, Goomba); // load value for goomba enemy
    SmbSetA (Engine, SmbPeek (Engine, PrimaryHardMode)); // if primary hard mode flag not set,
    if (Engine->z)
        goto PullID; // branch, otherwise change to value
    SmbSetY (Engine, BuzzyBeetle); // for buzzy beetle

PullID: // get second copy from stack
    SmbPla (Engine);

SnglID: // save enemy id here
    SmbWriteByteRaw (Engine, 0x01, SmbGetY (Engine));
    SmbSetY (Engine, 0xb0); // load default y coordinate
    SmbAndA (Engine, 0x02); // check to see if d1 was set
    if (Engine->z)
        goto SetYGp; // if so, move y coordinate up,
    SmbSetY (Engine, 0x70); // otherwise branch and use default

SetYGp: // save y coordinate here
    SmbWriteByteRaw (Engine, 0x00, SmbGetY (Engine));
    SmbSetA (Engine, SmbPeek (Engine, ScreenRight_PageLoc)); // get page number of right edge of screen
    SmbWriteByteRaw (Engine, 0x02, SmbGetA (Engine)); // save here
    SmbSetA (Engine, SmbPeek (Engine, ScreenRight_X_Pos)); // get pixel coordinate of right edge
    SmbWriteByteRaw (Engine, 0x03, SmbGetA (Engine)); // save here
    SmbSetY (Engine, 0x02); // load two enemies by default
    SmbPla (Engine); // get first copy from stack
    SmbShrA (Engine, 1); // check to see if d0 was set
    if (!Engine->c)
        goto CntGrp; // if not, use default value
    SmbSetY (Engine, SmbGetY (Engine) + 1); // otherwise increment to three enemies

CntGrp: // save number of enemies here
    SmbWriteByteRaw (Engine, NumberofGroupEnemies, SmbGetY (Engine));

GrLoop: // start at beginning of enemy buffers
    SmbSetX (Engine, 0xff);

GSltLp: // increment and branch if past
    SmbSetX (Engine, SmbGetX (Engine) + 1);
    SmbCompare (Engine, SmbGetX (Engine), 0x05); // end of buffers
    if (Engine->c)
        goto NextED;
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Flag + SmbGetX (Engine))); // check to see if enemy is already
    if (!Engine->z)
        goto GSltLp; // stored in buffer, and branch if so
    SmbSetA (Engine, SmbPeek (Engine, 0x01));
    SmbWriteByteRaw (Engine, Enemy_ID + SmbGetX (Engine), SmbGetA (Engine)); // store enemy object identifier
    SmbSetA (Engine, SmbPeek (Engine, 0x02));
    SmbWriteByteRaw (Engine, Enemy_PageLoc + SmbGetX (Engine), SmbGetA (Engine)); // store page location for enemy object
    SmbSetA (Engine, SmbPeek (Engine, 0x03));
    SmbWriteByteRaw (Engine, Enemy_X_Position + SmbGetX (Engine), SmbGetA (Engine)); // store x coordinate for enemy object
    Engine->c = 0;
    SmbAdcA (Engine, 0x18); // add 24 pixels for next enemy
    SmbWriteByteRaw (Engine, 0x03, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, 0x02)); // add carry to page location for
    SmbAdcA (Engine, 0x00); // next enemy
    SmbWriteByteRaw (Engine, 0x02, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, 0x00)); // store y coordinate for enemy object
    SmbWriteByteRaw (Engine, Enemy_Y_Position + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetA (Engine, 0x01); // activate flag for buffer, and
    SmbWriteByteRaw (Engine, Enemy_Y_HighPos + SmbGetX (Engine), SmbGetA (Engine)); // put enemy within the screen vertically
    SmbWriteByteRaw (Engine, Enemy_Flag + SmbGetX (Engine), SmbGetA (Engine));
    JSR (Engine, CheckpointEnemyID, 287); // process each enemy object separately
    SmbDecMem (Engine, NumberofGroupEnemies); // do this until we run out of enemy objects
    if (!Engine->z)
        goto GrLoop;

NextED: // jump to increment data offset and leave
    goto Inc2B;

InitPiranhaPlant:
    SmbSetA (Engine, 0x01); // set initial speed
    SmbWriteByteRaw (Engine, PiranhaPlant_Y_Speed + SmbGetX (Engine), SmbGetA (Engine));
    SmbShrA (Engine, 1);
    SmbWriteByteRaw (Engine, Enemy_State + SmbGetX (Engine), SmbGetA (Engine)); // initialize enemy state and what would normally
    SmbWriteByteRaw (Engine, PiranhaPlant_MoveFlag + SmbGetX (Engine), SmbGetA (Engine)); // be used as vertical speed, but not in this case
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Y_Position + SmbGetX (Engine)));
    SmbWriteByteRaw (Engine, PiranhaPlantDownYPos + SmbGetX (Engine), SmbGetA (Engine)); // save original vertical coordinate here
    Engine->c = 1;
    SmbSbcA (Engine, 0x18);
    SmbWriteByteRaw (Engine, PiranhaPlantUpYPos + SmbGetX (Engine), SmbGetA (Engine)); // save original vertical coordinate - 24 pixels here
    SmbSetA (Engine, 0x09);
    goto SetBBox2; // set specific value for bounding box control

InitEnemyFrenzy:
    SmbSetA (Engine, SmbPeek (Engine, Enemy_ID + SmbGetX (Engine))); // load enemy identifier
    SmbWriteByteRaw (Engine, EnemyFrenzyBuffer, SmbGetA (Engine)); // save in enemy frenzy buffer
    Engine->c = 1;
    SmbSbcA (Engine, 0x12); // subtract 12 and use as offset for jump engine
    switch (SmbGetA (Engine))
    {
    case 0:
        goto LakituAndSpinyHandler;
    case 1:
        goto NoFrenzyCode;
    case 2:
        goto InitFlyingCheepCheep;
    case 3:
        goto InitBowserFlame;
    case 4:
        goto InitFireworks;
    case 5:
        goto BulletBillCheepCheep;
    }

NoFrenzyCode:
    goto Return;

//------------------------------------------------------------------------

EndFrenzy:
    SmbSetY (Engine, 0x05); // start at last slot

LakituChk: // check enemy identifiers
    SmbSetA (Engine, SmbPeek (Engine, Enemy_ID + SmbGetY (Engine)));
    SmbCompare (Engine, SmbGetA (Engine), Lakitu); // for lakitu
    if (!Engine->z)
        goto NextFSlot;
    SmbSetA (Engine, 0x01); // if found, set state
    SmbWriteByteRaw (Engine, Enemy_State + SmbGetY (Engine), SmbGetA (Engine));

NextFSlot: // move onto the next slot
    SmbSetY (Engine, SmbGetY (Engine) - 1);
    if (!Engine->n)
        goto LakituChk; // do this until all slots are checked
    SmbSetA (Engine, 0x00);
    SmbWriteByteRaw (Engine, EnemyFrenzyBuffer, SmbGetA (Engine)); // empty enemy frenzy buffer
    SmbWriteByteRaw (Engine, Enemy_Flag + SmbGetX (Engine), SmbGetA (Engine)); // disable enemy buffer flag for this object
    goto Return;

//------------------------------------------------------------------------

InitJumpGPTroopa:
    SmbSetA (Engine, 0x02); // set for movement to the left
    SmbWriteByteRaw (Engine, Enemy_MovingDir + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetA (Engine, 0xf8); // set horizontal speed
    SmbWriteByteRaw (Engine, Enemy_X_Speed + SmbGetX (Engine), SmbGetA (Engine));

TallBBox2: // set specific value for bounding box control
    SmbSetA (Engine, 0x03);

SetBBox2: // set bounding box control then leave
    SmbWriteByteRaw (Engine, Enemy_BoundBoxCtrl + SmbGetX (Engine), SmbGetA (Engine));
    goto Return;

//------------------------------------------------------------------------

InitBalPlatform:
    SmbDecMem (Engine, Enemy_Y_Position + SmbGetX (Engine)); // raise vertical position by two pixels
    SmbDecMem (Engine, Enemy_Y_Position + SmbGetX (Engine));
    SmbSetY (Engine, SmbPeek (Engine, SecondaryHardMode)); // if secondary hard mode flag not set,
    if (!Engine->z)
        goto AlignP; // branch ahead
    SmbSetY (Engine, 0x02); // otherwise set value here
    JSR (Engine, PosPlatform, 288); // do a sub to add or subtract pixels

AlignP: // set default value here for now
    SmbSetY (Engine, 0xff);
    SmbSetA (Engine, SmbPeek (Engine, BalPlatformAlignment)); // get current balance platform alignment
    SmbWriteByteRaw (Engine, Enemy_State + SmbGetX (Engine), SmbGetA (Engine)); // set platform alignment to object state here
    if (!Engine->n)
        goto SetBPA; // if old alignment $ff, put $ff as alignment for negative
    SmbSetA (Engine, SmbGetX (Engine)); // if old contents already $ff, put
    SmbSetY (Engine, SmbGetA (Engine)); // object offset as alignment to make next positive

SetBPA: // store whatever value's in Y here
    SmbWriteByteRaw (Engine, BalPlatformAlignment, SmbGetY (Engine));
    SmbSetA (Engine, 0x00);
    SmbWriteByteRaw (Engine, Enemy_MovingDir + SmbGetX (Engine), SmbGetA (Engine)); // init moving direction
    SmbSetY (Engine, SmbGetA (Engine)); // init Y
    JSR (Engine, PosPlatform, 289); // do a sub to add 8 pixels, then run shared code here

InitDropPlatform:
    SmbSetA (Engine, 0xff);
    SmbWriteByteRaw (Engine, PlatformCollisionFlag + SmbGetX (Engine), SmbGetA (Engine)); // set some value here
    goto CommonPlatCode; // then jump ahead to execute more code

InitHoriPlatform:
    SmbSetA (Engine, 0x00);
    SmbWriteByteRaw (Engine, XMoveSecondaryCounter + SmbGetX (Engine), SmbGetA (Engine)); // init one of the moving counters
    goto CommonPlatCode; // jump ahead to execute more code

InitVertPlatform:
    SmbSetY (Engine, 0x40); // set default value here
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Y_Position + SmbGetX (Engine))); // check vertical position
    if (!Engine->n)
        goto SetYO; // if above a certain point, skip this part
    SmbEorA (Engine, 0xff);
    Engine->c = 0; // otherwise get two's compliment
    SmbAdcA (Engine, 0x01);
    SmbSetY (Engine, 0xc0); // get alternate value to add to vertical position

SetYO: // save as top vertical position
    SmbWriteByteRaw (Engine, YPlatformTopYPos + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetA (Engine, SmbGetY (Engine));
    Engine->c = 0; // load value from earlier, add number of pixels 
    SmbAdcA (Engine, M(Enemy_Y_Position + SmbGetX (Engine))); // to vertical position
    SmbWriteByteRaw (Engine, YPlatformCenterYPos + SmbGetX (Engine), SmbGetA (Engine)); // save result as central vertical position

CommonPlatCode:
    JSR (Engine, InitVStf, 290); // do a sub to init certain other values 

SPBBox: // set default bounding box size control
    SmbSetA (Engine, 0x05);
    SmbSetY (Engine, SmbPeek (Engine, AreaType));
    SmbCompare (Engine, SmbGetY (Engine), 0x03); // check for castle-type level
    if (Engine->z)
        goto CasPBB; // use default value if found
    SmbSetY (Engine, SmbPeek (Engine, SecondaryHardMode)); // otherwise check for secondary hard mode flag
    if (!Engine->z)
        goto CasPBB; // if set, use default value
    SmbSetA (Engine, 0x06); // use alternate value if not castle or secondary not set

CasPBB: // set bounding box size control here and leave
    SmbWriteByteRaw (Engine, Enemy_BoundBoxCtrl + SmbGetX (Engine), SmbGetA (Engine));
    goto Return;

//------------------------------------------------------------------------

LargeLiftUp:
    JSR (Engine, PlatLiftUp, 291); // execute code for platforms going up
    goto LargeLiftBBox; // overwrite bounding box for large platforms

LargeLiftDown:
    JSR (Engine, PlatLiftDown, 292); // execute code for platforms going down

LargeLiftBBox:
    goto SPBBox; // jump to overwrite bounding box size control

PlatLiftUp:
    SmbSetA (Engine, 0x10); // set movement amount here
    SmbWriteByteRaw (Engine, Enemy_Y_MoveForce + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetA (Engine, 0xff); // set moving speed for platforms going up
    SmbWriteByteRaw (Engine, Enemy_Y_Speed + SmbGetX (Engine), SmbGetA (Engine));
    goto CommonSmallLift; // skip ahead to part we should be executing

PlatLiftDown:
    SmbSetA (Engine, 0xf0); // set movement amount here
    SmbWriteByteRaw (Engine, Enemy_Y_MoveForce + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetA (Engine, 0x00); // set moving speed for platforms going down
    SmbWriteByteRaw (Engine, Enemy_Y_Speed + SmbGetX (Engine), SmbGetA (Engine));

CommonSmallLift:
    SmbSetY (Engine, 0x01);
    JSR (Engine, PosPlatform, 293); // do a sub to add 12 pixels due to preset value  
    SmbSetA (Engine, 0x04);
    SmbWriteByteRaw (Engine, Enemy_BoundBoxCtrl + SmbGetX (Engine), SmbGetA (Engine)); // set bounding box control for small platforms
    goto Return;

//------------------------------------------------------------------------

PosPlatform:
    SmbSetA (Engine, SmbPeek (Engine, Enemy_X_Position + SmbGetX (Engine))); // get horizontal coordinate
    Engine->c = 0;
    SmbAdcA (Engine, M(PlatPosDataLow + SmbGetY (Engine))); // add or subtract pixels depending on offset
    SmbWriteByteRaw (Engine, Enemy_X_Position + SmbGetX (Engine), SmbGetA (Engine)); // store as new horizontal coordinate
    SmbSetA (Engine, SmbPeek (Engine, Enemy_PageLoc + SmbGetX (Engine)));
    SmbAdcA (Engine, M(PlatPosDataHigh + SmbGetY (Engine))); // add or subtract page location depending on offset
    SmbWriteByteRaw (Engine, Enemy_PageLoc + SmbGetX (Engine), SmbGetA (Engine)); // store as new page location
    goto Return; // and go back

//------------------------------------------------------------------------

EndOfEnemyInitCode:
    goto Return;

//------------------------------------------------------------------------

RunEnemyObjectsCore:
    SmbSetX (Engine, SmbPeek (Engine, ObjectOffset)); // get offset for enemy object buffer
    SmbSetA (Engine, 0x00); // load value 0 for jump engine by default
    SmbSetY (Engine, SmbPeek (Engine, Enemy_ID + SmbGetX (Engine)));
    SmbCompare (Engine, SmbGetY (Engine), 0x15); // if enemy object < $15, use default value
    if (!Engine->c)
        goto JmpEO;
    SmbSetA (Engine, SmbGetY (Engine)); // otherwise subtract $14 from the value and use
    SmbSbcA (Engine, 0x14); // as value for jump engine

JmpEO:
    switch (SmbGetA (Engine))
    {
    case 0:
        goto RunNormalEnemies; // for objects $00-$14
    case 1:
        goto RunBowserFlame; // for objects $15-$1f
    case 2:
        goto RunFireworks;
    case 3:
        goto NoRunCode;
    case 4:
        goto NoRunCode;
    case 5:
        goto NoRunCode;
    case 6:
        goto NoRunCode;
    case 7:
        goto RunFirebarObj;
    case 8:
        goto RunFirebarObj;
    case 9:
        goto RunFirebarObj;
    case 10:
        goto RunFirebarObj;
    case 11:
        goto RunFirebarObj;
    case 12:
        goto RunFirebarObj; // for objects $20-$2f
    case 13:
        goto RunFirebarObj;
    case 14:
        goto RunFirebarObj;
    case 15:
        goto NoRunCode;
    case 16:
        goto RunLargePlatform;
    case 17:
        goto RunLargePlatform;
    case 18:
        goto RunLargePlatform;
    case 19:
        goto RunLargePlatform;
    case 20:
        goto RunLargePlatform;
    case 21:
        goto RunLargePlatform;
    case 22:
        goto RunLargePlatform;
    case 23:
        goto RunSmallPlatform;
    case 24:
        goto RunSmallPlatform;
    case 25:
        goto RunBowser;
    case 26:
        goto PowerUpObjHandler;
    case 27:
        goto VineObjectHandler;
    case 28:
        goto NoRunCode; // for objects $30-$35
    case 29:
        goto RunStarFlagObj;
    case 30:
        goto JumpspringHandler;
    case 31:
        goto NoRunCode;
    case 32:
        goto WarpZoneObject;
    case 33:
        goto RunRetainerObj;
    }

NoRunCode:
    goto Return;

//------------------------------------------------------------------------

RunRetainerObj:
    JSR (Engine, GetEnemyOffscreenBits, 294);
    JSR (Engine, RelativeEnemyPosition, 295);
    goto EnemyGfxHandler;

RunNormalEnemies:
    SmbSetA (Engine, 0x00); // init sprite attributes
    SmbWriteByteRaw (Engine, Enemy_SprAttrib + SmbGetX (Engine), SmbGetA (Engine));
    JSR (Engine, GetEnemyOffscreenBits, 296);
    JSR (Engine, RelativeEnemyPosition, 297);
    JSR (Engine, EnemyGfxHandler, 298);
    JSR (Engine, GetEnemyBoundBox, 299);
    JSR (Engine, EnemyToBGCollisionDet, 300);
    JSR (Engine, EnemiesCollision, 301);
    JSR (Engine, PlayerEnemyCollision, 302);
    SmbSetY (Engine, SmbPeek (Engine, TimerControl)); // if master timer control set, skip to last routine
    if (!Engine->z)
        goto SkipMove;
    JSR (Engine, EnemyMovementSubs, 303);

SkipMove:
    goto OffscreenBoundsCheck;

EnemyMovementSubs:
    SmbSetA (Engine, SmbPeek (Engine, Enemy_ID + SmbGetX (Engine)));
    switch (SmbGetA (Engine))
    {
    case 0:
        goto MoveNormalEnemy; // only objects $00-$14 use this table
    case 1:
        goto MoveNormalEnemy;
    case 2:
        goto MoveNormalEnemy;
    case 3:
        goto MoveNormalEnemy;
    case 4:
        goto MoveNormalEnemy;
    case 5:
        goto ProcHammerBro;
    case 6:
        goto MoveNormalEnemy;
    case 7:
        goto MoveBloober;
    case 8:
        goto MoveBulletBill;
    case 9:
        goto NoMoveCode;
    case 10:
        goto MoveSwimmingCheepCheep;
    case 11:
        goto MoveSwimmingCheepCheep;
    case 12:
        goto MovePodoboo;
    case 13:
        goto MovePiranhaPlant;
    case 14:
        goto MoveJumpingEnemy;
    case 15:
        goto ProcMoveRedPTroopa;
    case 16:
        goto MoveFlyGreenPTroopa;
    case 17:
        goto MoveLakitu;
    case 18:
        goto MoveNormalEnemy;
    case 19:
        goto NoMoveCode; // dummy
    case 20:
        goto MoveFlyingCheepCheep;
    }

NoMoveCode:
    goto Return;

//------------------------------------------------------------------------

RunBowserFlame:
    JSR (Engine, ProcBowserFlame, 304);
    JSR (Engine, GetEnemyOffscreenBits, 305);
    JSR (Engine, RelativeEnemyPosition, 306);
    JSR (Engine, GetEnemyBoundBox, 307);
    JSR (Engine, PlayerEnemyCollision, 308);
    goto OffscreenBoundsCheck;

RunFirebarObj:
    JSR (Engine, ProcFirebar, 309);
    goto OffscreenBoundsCheck;

RunSmallPlatform:
    JSR (Engine, GetEnemyOffscreenBits, 310);
    JSR (Engine, RelativeEnemyPosition, 311);
    JSR (Engine, SmallPlatformBoundBox, 312);
    JSR (Engine, SmallPlatformCollision, 313);
    JSR (Engine, RelativeEnemyPosition, 314);
    JSR (Engine, DrawSmallPlatform, 315);
    JSR (Engine, MoveSmallPlatform, 316);
    goto OffscreenBoundsCheck;

RunLargePlatform:
    JSR (Engine, GetEnemyOffscreenBits, 317);
    JSR (Engine, RelativeEnemyPosition, 318);
    JSR (Engine, LargePlatformBoundBox, 319);
    JSR (Engine, LargePlatformCollision, 320);
    SmbSetA (Engine, SmbPeek (Engine, TimerControl)); // if master timer control set,
    if (!Engine->z)
        goto SkipPT; // skip subroutine tree
    JSR (Engine, LargePlatformSubroutines, 321);

SkipPT:
    JSR (Engine, RelativeEnemyPosition, 322);
    JSR (Engine, DrawLargePlatform, 323);
    goto OffscreenBoundsCheck;

LargePlatformSubroutines:
    SmbSetA (Engine, SmbPeek (Engine, Enemy_ID + SmbGetX (Engine))); // subtract $24 to get proper offset for jump table
    Engine->c = 1;
    SmbSbcA (Engine, 0x24);
    switch (SmbGetA (Engine))
    {
    case 0:
        goto BalancePlatform; // table used by objects $24-$2a
    case 1:
        goto YMovingPlatform;
    case 2:
        goto MoveLargeLiftPlat;
    case 3:
        goto MoveLargeLiftPlat;
    case 4:
        goto XMovingPlatform;
    case 5:
        goto DropPlatform;
    case 6:
        goto RightPlatform;
    }

EraseEnemyObject:
    SmbSetA (Engine, 0x00); // clear all enemy object variables
    SmbWriteByteRaw (Engine, Enemy_Flag + SmbGetX (Engine), SmbGetA (Engine));
    SmbWriteByteRaw (Engine, Enemy_ID + SmbGetX (Engine), SmbGetA (Engine));
    SmbWriteByteRaw (Engine, Enemy_State + SmbGetX (Engine), SmbGetA (Engine));
    SmbWriteByteRaw (Engine, FloateyNum_Control + SmbGetX (Engine), SmbGetA (Engine));
    SmbWriteByteRaw (Engine, EnemyIntervalTimer + SmbGetX (Engine), SmbGetA (Engine));
    SmbWriteByteRaw (Engine, ShellChainCounter + SmbGetX (Engine), SmbGetA (Engine));
    SmbWriteByteRaw (Engine, Enemy_SprAttrib + SmbGetX (Engine), SmbGetA (Engine));
    SmbWriteByteRaw (Engine, EnemyFrameTimer + SmbGetX (Engine), SmbGetA (Engine));
    goto Return;

//------------------------------------------------------------------------

MovePodoboo:
    SmbSetA (Engine, SmbPeek (Engine, EnemyIntervalTimer + SmbGetX (Engine))); // check enemy timer
    if (!Engine->z)
        goto PdbM; // branch to move enemy if not expired
    JSR (Engine, InitPodoboo, 324); // otherwise set up podoboo again
    SmbSetA (Engine, SmbPeek (Engine, PseudoRandomBitReg + 1 + SmbGetX (Engine))); // get part of LSFR
    SmbOraA (Engine, 0x80); // set d7
    SmbWriteByteRaw (Engine, Enemy_Y_MoveForce + SmbGetX (Engine), SmbGetA (Engine)); // store as movement force
    SmbAndA (Engine, 0xf); // mask out high nybble
    SmbOraA (Engine, 0x06); // set for at least six intervals
    SmbWriteByteRaw (Engine, EnemyIntervalTimer + SmbGetX (Engine), SmbGetA (Engine)); // store as new enemy timer
    SmbSetA (Engine, 0xf9);
    SmbWriteByteRaw (Engine, Enemy_Y_Speed + SmbGetX (Engine), SmbGetA (Engine)); // set vertical speed to move podoboo upwards

PdbM: // branch to impose gravity on podoboo
    goto MoveJ_EnemyVertically;

ProcHammerBro:
    SmbSetA (Engine, SmbPeek (Engine, Enemy_State + SmbGetX (Engine))); // check hammer bro's enemy state for d5 set
    SmbAndA (Engine, 0x20);
    if (Engine->z)
        goto ChkJH; // if not set, go ahead with code
    goto MoveDefeatedEnemy; // otherwise jump to something else

ChkJH: // check jump timer
    SmbSetA (Engine, SmbPeek (Engine, HammerBroJumpTimer + SmbGetX (Engine)));
    if (Engine->z)
        goto HammerBroJumpCode; // if expired, branch to jump
    SmbDecMem (Engine, HammerBroJumpTimer + SmbGetX (Engine)); // otherwise decrement jump timer
    SmbSetA (Engine, SmbPeek (Engine, Enemy_OffscreenBits));
    SmbAndA (Engine, 0xc); // check offscreen bits
    if (!Engine->z)
        goto MoveHammerBroXDir; // if hammer bro a little offscreen, skip to movement code
    SmbSetA (Engine, SmbPeek (Engine, HammerThrowingTimer + SmbGetX (Engine))); // check hammer throwing timer
    if (!Engine->z)
        goto DecHT; // if not expired, skip ahead, do not throw hammer
    SmbSetY (Engine, SmbPeek (Engine, SecondaryHardMode)); // otherwise get secondary hard mode flag
    SmbSetA (Engine, SmbPeek (Engine, HammerThrowTmrData + SmbGetY (Engine))); // get timer data using flag as offset
    SmbWriteByteRaw (Engine, HammerThrowingTimer + SmbGetX (Engine), SmbGetA (Engine)); // set as new timer
    JSR (Engine, SpawnHammerObj, 325); // do a sub here to spawn hammer object
    if (!Engine->c)
        goto DecHT; // if carry clear, hammer not spawned, skip to decrement timer
    SmbSetA (Engine, SmbPeek (Engine, Enemy_State + SmbGetX (Engine)));
    SmbOraA (Engine, 0x8); // set d3 in enemy state for hammer throw
    SmbWriteByteRaw (Engine, Enemy_State + SmbGetX (Engine), SmbGetA (Engine));
    goto MoveHammerBroXDir; // jump to move hammer bro

DecHT: // decrement timer
    SmbDecMem (Engine, HammerThrowingTimer + SmbGetX (Engine));
    goto MoveHammerBroXDir; // jump to move hammer bro

HammerBroJumpCode:
    SmbSetA (Engine, SmbPeek (Engine, Enemy_State + SmbGetX (Engine))); // get hammer bro's enemy state
    SmbAndA (Engine, 0x7); // mask out all but 3 LSB
    SmbCompare (Engine, SmbGetA (Engine), 0x01); // check for d0 set (for jumping)
    if (Engine->z)
        goto MoveHammerBroXDir; // if set, branch ahead to moving code
    SmbSetA (Engine, 0x00); // load default value here
    SmbWriteByteRaw (Engine, 0x00, SmbGetA (Engine)); // save into temp variable for now
    SmbSetY (Engine, 0xfa); // set default vertical speed
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Y_Position + SmbGetX (Engine))); // check hammer bro's vertical coordinate
    if (Engine->n)
        goto SetHJ; // if on the bottom half of the screen, use current speed
    SmbSetY (Engine, 0xfd); // otherwise set alternate vertical speed
    SmbCompare (Engine, SmbGetA (Engine), 0x70); // check to see if hammer bro is above the middle of screen
    SmbIncMem (Engine, 0x00); // increment preset value to $01
    if (!Engine->c)
        goto SetHJ; // if above the middle of the screen, use current speed and $01
    SmbDecMem (Engine, 0x00); // otherwise return value to $00
    SmbSetA (Engine, SmbPeek (Engine, PseudoRandomBitReg + 1 + SmbGetX (Engine))); // get part of LSFR, mask out all but LSB
    SmbAndA (Engine, 0x01);
    if (!Engine->z)
        goto SetHJ; // if d0 of LSFR set, branch and use current speed and $00
    SmbSetY (Engine, 0xfa); // otherwise reset to default vertical speed

SetHJ: // set vertical speed for jumping
    SmbWriteByteRaw (Engine, Enemy_Y_Speed + SmbGetX (Engine), SmbGetY (Engine));
    SmbSetA (Engine, SmbPeek (Engine, Enemy_State + SmbGetX (Engine))); // set d0 in enemy state for jumping
    SmbOraA (Engine, 0x01);
    SmbWriteByteRaw (Engine, Enemy_State + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, 0x00)); // load preset value here to use as bitmask
    SmbAndA (Engine, M(PseudoRandomBitReg + 2 + SmbGetX (Engine))); // and do bit-wise comparison with part of LSFR
    SmbSetY (Engine, SmbGetA (Engine)); // then use as offset
    SmbSetA (Engine, SmbPeek (Engine, SecondaryHardMode)); // check secondary hard mode flag
    if (!Engine->z)
        goto HJump;
    SmbSetY (Engine, SmbGetA (Engine)); // if secondary hard mode flag clear, set offset to 0

HJump: // get jump length timer data using offset from before
    SmbSetA (Engine, SmbPeek (Engine, HammerBroJumpLData + SmbGetY (Engine)));
    SmbWriteByteRaw (Engine, EnemyFrameTimer + SmbGetX (Engine), SmbGetA (Engine)); // save in enemy timer
    SmbSetA (Engine, SmbPeek (Engine, PseudoRandomBitReg + 1 + SmbGetX (Engine)));
    SmbOraA (Engine, 0xc0); // get contents of part of LSFR, set d7 and d6, then
    SmbWriteByteRaw (Engine, HammerBroJumpTimer + SmbGetX (Engine), SmbGetA (Engine)); // store in jump timer

MoveHammerBroXDir:
    SmbSetY (Engine, 0xfc); // move hammer bro a little to the left
    SmbSetA (Engine, SmbPeek (Engine, FrameCounter));
    SmbAndA (Engine, 0x40); // change hammer bro's direction every 64 frames
    if (!Engine->z)
        goto Shimmy;
    SmbSetY (Engine, 0x04); // if d6 set in counter, move him a little to the right

Shimmy: // store horizontal speed
    SmbWriteByteRaw (Engine, Enemy_X_Speed + SmbGetX (Engine), SmbGetY (Engine));
    SmbSetY (Engine, 0x01); // set to face right by default
    JSR (Engine, PlayerEnemyDiff, 326); // get horizontal difference between player and hammer bro
    if (Engine->n)
        goto SetShim; // if enemy to the left of player, skip this part
    SmbSetY (Engine, SmbGetY (Engine) + 1); // set to face left
    SmbSetA (Engine, SmbPeek (Engine, EnemyIntervalTimer + SmbGetX (Engine))); // check walking timer
    if (!Engine->z)
        goto SetShim; // if not yet expired, skip to set moving direction
    SmbSetA (Engine, 0xf8);
    SmbWriteByteRaw (Engine, Enemy_X_Speed + SmbGetX (Engine), SmbGetA (Engine)); // otherwise, make the hammer bro walk left towards player

SetShim: // set moving direction
    SmbWriteByteRaw (Engine, Enemy_MovingDir + SmbGetX (Engine), SmbGetY (Engine));

MoveNormalEnemy:
    SmbSetY (Engine, 0x00); // init Y to leave horizontal movement as-is 
    SmbSetA (Engine, SmbPeek (Engine, Enemy_State + SmbGetX (Engine)));
    SmbAndA (Engine, 0x40); // check enemy state for d6 set, if set skip
    if (!Engine->z)
        goto FallE; // to move enemy vertically, then horizontally if necessary
    SmbSetA (Engine, SmbPeek (Engine, Enemy_State + SmbGetX (Engine)));
    SmbShlA (Engine, 1); // check enemy state for d7 set
    if (Engine->c)
        goto SteadM; // if set, branch to move enemy horizontally
    SmbSetA (Engine, SmbPeek (Engine, Enemy_State + SmbGetX (Engine)));
    SmbAndA (Engine, 0x20); // check enemy state for d5 set
    if (!Engine->z)
        goto MoveDefeatedEnemy; // if set, branch to move defeated enemy object
    SmbSetA (Engine, SmbPeek (Engine, Enemy_State + SmbGetX (Engine)));
    SmbAndA (Engine, 0x7); // check d2-d0 of enemy state for any set bits
    if (Engine->z)
        goto SteadM; // if enemy in normal state, branch to move enemy horizontally
    SmbCompare (Engine, SmbGetA (Engine), 0x05);
    if (Engine->z)
        goto FallE; // if enemy in state used by spiny's egg, go ahead here
    SmbCompare (Engine, SmbGetA (Engine), 0x03);
    if (Engine->c)
        goto ReviveStunned; // if enemy in states $03 or $04, skip ahead to yet another part

FallE: // do a sub here to move enemy downwards
    JSR (Engine, MoveD_EnemyVertically, 327);
    SmbSetY (Engine, 0x00);
    SmbSetA (Engine, SmbPeek (Engine, Enemy_State + SmbGetX (Engine))); // check for enemy state $02
    SmbCompare (Engine, SmbGetA (Engine), 0x02);
    if (Engine->z)
        goto MEHor; // if found, branch to move enemy horizontally
    SmbAndA (Engine, 0x40); // check for d6 set
    if (Engine->z)
        goto SteadM; // if not set, branch to something else
    SmbSetA (Engine, SmbPeek (Engine, Enemy_ID + SmbGetX (Engine)));
    SmbCompare (Engine, SmbGetA (Engine), PowerUpObject); // check for power-up object
    if (Engine->z)
        goto SteadM;
    if (!Engine->z)
        goto SlowM; // if any other object where d6 set, jump to set Y

MEHor: // jump here to move enemy horizontally for <> $2e and d6 set
    goto MoveEnemyHorizontally;

SlowM: // if branched here, increment Y to slow horizontal movement
    SmbSetY (Engine, 0x01);

SteadM: // get current horizontal speed
    SmbSetA (Engine, SmbPeek (Engine, Enemy_X_Speed + SmbGetX (Engine)));
    SmbPha (Engine); // save to stack
    if (!Engine->n)
        goto AddHS; // if not moving or moving right, skip, leave Y alone
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbSetY (Engine, SmbGetY (Engine) + 1); // otherwise increment Y to next data

AddHS:
    Engine->c = 0;
    SmbAdcA (Engine, M(XSpeedAdderData + SmbGetY (Engine))); // add value here to slow enemy down if necessary
    SmbWriteByteRaw (Engine, Enemy_X_Speed + SmbGetX (Engine), SmbGetA (Engine)); // save as horizontal speed temporarily
    JSR (Engine, MoveEnemyHorizontally, 328); // then do a sub to move horizontally
    SmbPla (Engine);
    SmbWriteByteRaw (Engine, Enemy_X_Speed + SmbGetX (Engine), SmbGetA (Engine)); // get old horizontal speed from stack and return to
    goto Return; // original memory location, then leave

//------------------------------------------------------------------------

ReviveStunned:
    SmbSetA (Engine, SmbPeek (Engine, EnemyIntervalTimer + SmbGetX (Engine))); // if enemy timer not expired yet,
    if (!Engine->z)
        goto ChkKillGoomba; // skip ahead to something else
    SmbWriteByteRaw (Engine, Enemy_State + SmbGetX (Engine), SmbGetA (Engine)); // otherwise initialize enemy state to normal
    SmbSetA (Engine, SmbPeek (Engine, FrameCounter));
    SmbAndA (Engine, 0x01); // get d0 of frame counter
    SmbSetY (Engine, SmbGetA (Engine)); // use as Y and increment for movement direction
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbWriteByteRaw (Engine, Enemy_MovingDir + SmbGetX (Engine), SmbGetY (Engine)); // store as pseudorandom movement direction
    SmbSetY (Engine, SmbGetY (Engine) - 1); // decrement for use as pointer
    SmbSetA (Engine, SmbPeek (Engine, PrimaryHardMode)); // check primary hard mode flag
    if (Engine->z)
        goto SetRSpd; // if not set, use pointer as-is
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbSetY (Engine, SmbGetY (Engine) + 1); // otherwise increment 2 bytes to next data

SetRSpd: // load and store new horizontal speed
    SmbSetA (Engine, SmbPeek (Engine, RevivedXSpeed + SmbGetY (Engine)));
    SmbWriteByteRaw (Engine, Enemy_X_Speed + SmbGetX (Engine), SmbGetA (Engine)); // and leave
    goto Return;

//------------------------------------------------------------------------

MoveDefeatedEnemy:
    JSR (Engine, MoveD_EnemyVertically, 329); // execute sub to move defeated enemy downwards
    goto MoveEnemyHorizontally; // now move defeated enemy horizontally

ChkKillGoomba:
    SmbCompare (Engine, SmbGetA (Engine), 0x0e); // check to see if enemy timer has reached
    if (!Engine->z)
        goto NKGmba; // a certain point, and branch to leave if not
    SmbSetA (Engine, SmbPeek (Engine, Enemy_ID + SmbGetX (Engine)));
    SmbCompare (Engine, SmbGetA (Engine), Goomba); // check for goomba object
    if (!Engine->z)
        goto NKGmba; // branch if not found
    JSR (Engine, EraseEnemyObject, 330); // otherwise, kill this goomba object

NKGmba: // leave!
    goto Return;

//------------------------------------------------------------------------

MoveJumpingEnemy:
    JSR (Engine, MoveJ_EnemyVertically, 331); // do a sub to impose gravity on green paratroopa
    goto MoveEnemyHorizontally; // jump to move enemy horizontally

ProcMoveRedPTroopa:
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Y_Speed + SmbGetX (Engine)));
    SmbOraA (Engine, M(Enemy_Y_MoveForce + SmbGetX (Engine))); // check for any vertical force or speed
    if (!Engine->z)
        goto MoveRedPTUpOrDown; // branch if any found
    SmbWriteByteRaw (Engine, Enemy_YMF_Dummy + SmbGetX (Engine), SmbGetA (Engine)); // initialize something here
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Y_Position + SmbGetX (Engine))); // check current vs. original vertical coordinate
    SmbCompare (Engine, SmbGetA (Engine), M(RedPTroopaOrigXPos + SmbGetX (Engine)));
    if (Engine->c)
        goto MoveRedPTUpOrDown; // if current => original, skip ahead to more code
    SmbSetA (Engine, SmbPeek (Engine, FrameCounter)); // get frame counter
    SmbAndA (Engine, 0x7); // mask out all but 3 LSB
    if (!Engine->z)
        goto NoIncPT; // if any bits set, branch to leave
    SmbIncMem (Engine, Enemy_Y_Position + SmbGetX (Engine)); // otherwise increment red paratroopa's vertical position

NoIncPT: // leave
    goto Return;

//------------------------------------------------------------------------

MoveRedPTUpOrDown:
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Y_Position + SmbGetX (Engine))); // check current vs. central vertical coordinate
    SmbCompare (Engine, SmbGetA (Engine), M(RedPTroopaCenterYPos + SmbGetX (Engine)));
    if (!Engine->c)
        goto MovPTDwn; // if current < central, jump to move downwards
    goto MoveRedPTroopaUp; // otherwise jump to move upwards

MovPTDwn: // move downwards
    goto MoveRedPTroopaDown;

MoveFlyGreenPTroopa:
    JSR (Engine, XMoveCntr_GreenPTroopa, 332); // do sub to increment primary and secondary counters
    JSR (Engine, MoveWithXMCntrs, 333); // do sub to move green paratroopa accordingly, and horizontally
    SmbSetY (Engine, 0x01); // set Y to move green paratroopa down
    SmbSetA (Engine, SmbPeek (Engine, FrameCounter));
    SmbAndA (Engine, 0x3); // check frame counter 2 LSB for any bits set
    if (!Engine->z)
        goto NoMGPT; // branch to leave if set to move up/down every fourth frame
    SmbSetA (Engine, SmbPeek (Engine, FrameCounter));
    SmbAndA (Engine, 0x40); // check frame counter for d6 set
    if (!Engine->z)
        goto YSway; // branch to move green paratroopa down if set
    SmbSetY (Engine, 0xff); // otherwise set Y to move green paratroopa up

YSway: // store adder here
    SmbWriteByteRaw (Engine, 0x00, SmbGetY (Engine));
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Y_Position + SmbGetX (Engine)));
    Engine->c = 0; // add or subtract from vertical position
    SmbAdcA (Engine, M(0x00)); // to give green paratroopa a wavy flight
    SmbWriteByteRaw (Engine, Enemy_Y_Position + SmbGetX (Engine), SmbGetA (Engine));

NoMGPT: // leave!
    goto Return;

//------------------------------------------------------------------------

XMoveCntr_GreenPTroopa:
    SmbSetA (Engine, 0x13); // load preset maximum value for secondary counter

XMoveCntr_Platform:
    SmbWriteByteRaw (Engine, 0x01, SmbGetA (Engine)); // store value here
    SmbSetA (Engine, SmbPeek (Engine, FrameCounter));
    SmbAndA (Engine, 0x3); // branch to leave if not on
    if (!Engine->z)
        goto NoIncXM; // every fourth frame
    SmbSetY (Engine, SmbPeek (Engine, XMoveSecondaryCounter + SmbGetX (Engine))); // get secondary counter
    SmbSetA (Engine, SmbPeek (Engine, XMovePrimaryCounter + SmbGetX (Engine))); // get primary counter
    SmbShrA (Engine, 1);
    if (Engine->c)
        goto DecSeXM; // if d0 of primary counter set, branch elsewhere
    SmbCompare (Engine, SmbGetY (Engine), M(0x01)); // compare secondary counter to preset maximum value
    if (Engine->z)
        goto IncPXM; // if equal, branch ahead of this part
    SmbIncMem (Engine, XMoveSecondaryCounter + SmbGetX (Engine)); // increment secondary counter and leave

NoIncXM:
    goto Return;

//------------------------------------------------------------------------

IncPXM: // increment primary counter and leave
    SmbIncMem (Engine, XMovePrimaryCounter + SmbGetX (Engine));
    goto Return;

//------------------------------------------------------------------------

DecSeXM: // put secondary counter in A
    SmbSetA (Engine, SmbGetY (Engine));
    if (Engine->z)
        goto IncPXM; // if secondary counter at zero, branch back
    SmbDecMem (Engine, XMoveSecondaryCounter + SmbGetX (Engine)); // otherwise decrement secondary counter and leave
    goto Return;

//------------------------------------------------------------------------

MoveWithXMCntrs:
    SmbSetA (Engine, SmbPeek (Engine, XMoveSecondaryCounter + SmbGetX (Engine))); // save secondary counter to stack
    SmbPha (Engine);
    SmbSetY (Engine, 0x01); // set value here by default
    SmbSetA (Engine, SmbPeek (Engine, XMovePrimaryCounter + SmbGetX (Engine)));
    SmbAndA (Engine, 0x2); // if d1 of primary counter is
    if (!Engine->z)
        goto XMRight; // set, branch ahead of this part here
    SmbSetA (Engine, SmbPeek (Engine, XMoveSecondaryCounter + SmbGetX (Engine)));
    SmbEorA (Engine, 0xff); // otherwise change secondary
    Engine->c = 0; // counter to two's compliment
    SmbAdcA (Engine, 0x01);
    SmbWriteByteRaw (Engine, XMoveSecondaryCounter + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetY (Engine, 0x02); // load alternate value here

XMRight: // store as moving direction
    SmbWriteByteRaw (Engine, Enemy_MovingDir + SmbGetX (Engine), SmbGetY (Engine));
    JSR (Engine, MoveEnemyHorizontally, 334);
    SmbWriteByteRaw (Engine, 0x00, SmbGetA (Engine)); // save value obtained from sub here
    SmbPla (Engine); // get secondary counter from stack
    SmbWriteByteRaw (Engine, XMoveSecondaryCounter + SmbGetX (Engine), SmbGetA (Engine)); // and return to original place
    goto Return;

//------------------------------------------------------------------------

MoveBloober:
    SmbSetA (Engine, SmbPeek (Engine, Enemy_State + SmbGetX (Engine)));
    SmbAndA (Engine, 0x20); // check enemy state for d5 set
    if (!Engine->z)
        goto MoveDefeatedBloober; // branch if set to move defeated bloober
    SmbSetY (Engine, SmbPeek (Engine, SecondaryHardMode)); // use secondary hard mode flag as offset
    SmbSetA (Engine, SmbPeek (Engine, PseudoRandomBitReg + 1 + SmbGetX (Engine))); // get LSFR
    SmbAndA (Engine, M(BlooberBitmasks + SmbGetY (Engine))); // mask out bits in LSFR using bitmask loaded with offset
    if (!Engine->z)
        goto BlooberSwim; // if any bits set, skip ahead to make swim
    SmbSetA (Engine, SmbGetX (Engine));
    SmbShrA (Engine, 1); // check to see if on second or fourth slot (1 or 3)
    if (!Engine->c)
        goto FBLeft; // if not, branch to figure out moving direction
    SmbSetY (Engine, SmbPeek (Engine, Player_MovingDir)); // otherwise, load player's moving direction and
    if (Engine->c)
        goto SBMDir; // do an unconditional branch to set

FBLeft: // set left moving direction by default
    SmbSetY (Engine, 0x02);
    JSR (Engine, PlayerEnemyDiff, 335); // get horizontal difference between player and bloober
    if (!Engine->n)
        goto SBMDir; // if enemy to the right of player, keep left
    SmbSetY (Engine, SmbGetY (Engine) - 1); // otherwise decrement to set right moving direction

SBMDir: // set moving direction of bloober, then continue on here
    SmbWriteByteRaw (Engine, Enemy_MovingDir + SmbGetX (Engine), SmbGetY (Engine));

BlooberSwim:
    JSR (Engine, ProcSwimmingB, 336); // execute sub to make bloober swim characteristically
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Y_Position + SmbGetX (Engine))); // get vertical coordinate
    Engine->c = 1;
    SmbSbcA (Engine, M(Enemy_Y_MoveForce + SmbGetX (Engine))); // subtract movement force
    SmbCompare (Engine, SmbGetA (Engine), 0x20); // check to see if position is above edge of status bar
    if (!Engine->c)
        goto SwimX; // if so, don't do it
    SmbWriteByteRaw (Engine, Enemy_Y_Position + SmbGetX (Engine), SmbGetA (Engine)); // otherwise, set new vertical position, make bloober swim

SwimX: // check moving direction
    SmbSetY (Engine, SmbPeek (Engine, Enemy_MovingDir + SmbGetX (Engine)));
    SmbSetY (Engine, SmbGetY (Engine) - 1);
    if (!Engine->z)
        goto LeftSwim; // if moving to the left, branch to second part
    SmbSetA (Engine, SmbPeek (Engine, Enemy_X_Position + SmbGetX (Engine)));
    Engine->c = 0; // add movement speed to horizontal coordinate
    SmbAdcA (Engine, M(BlooperMoveSpeed + SmbGetX (Engine)));
    SmbWriteByteRaw (Engine, Enemy_X_Position + SmbGetX (Engine), SmbGetA (Engine)); // store result as new horizontal coordinate
    SmbSetA (Engine, SmbPeek (Engine, Enemy_PageLoc + SmbGetX (Engine)));
    SmbAdcA (Engine, 0x00); // add carry to page location
    SmbWriteByteRaw (Engine, Enemy_PageLoc + SmbGetX (Engine), SmbGetA (Engine)); // store as new page location and leave
    goto Return;

//------------------------------------------------------------------------

LeftSwim:
    SmbSetA (Engine, SmbPeek (Engine, Enemy_X_Position + SmbGetX (Engine)));
    Engine->c = 1; // subtract movement speed from horizontal coordinate
    SmbSbcA (Engine, M(BlooperMoveSpeed + SmbGetX (Engine)));
    SmbWriteByteRaw (Engine, Enemy_X_Position + SmbGetX (Engine), SmbGetA (Engine)); // store result as new horizontal coordinate
    SmbSetA (Engine, SmbPeek (Engine, Enemy_PageLoc + SmbGetX (Engine)));
    SmbSbcA (Engine, 0x00); // subtract borrow from page location
    SmbWriteByteRaw (Engine, Enemy_PageLoc + SmbGetX (Engine), SmbGetA (Engine)); // store as new page location and leave
    goto Return;

//------------------------------------------------------------------------

MoveDefeatedBloober:
    goto MoveEnemySlowVert; // jump to move defeated bloober downwards

ProcSwimmingB:
    SmbSetA (Engine, SmbPeek (Engine, BlooperMoveCounter + SmbGetX (Engine))); // get enemy's movement counter
    SmbAndA (Engine, 0x2); // check for d1 set
    if (!Engine->z)
        goto ChkForFloatdown; // branch if set
    SmbSetA (Engine, SmbPeek (Engine, FrameCounter));
    SmbAndA (Engine, 0x7); // get 3 LSB of frame counter
    SmbPha (Engine); // and save it to the stack
    SmbSetA (Engine, SmbPeek (Engine, BlooperMoveCounter + SmbGetX (Engine))); // get enemy's movement counter
    SmbShrA (Engine, 1); // check for d0 set
    if (Engine->c)
        goto SlowSwim; // branch if set
    SmbPla (Engine); // pull 3 LSB of frame counter from the stack
    if (!Engine->z)
        goto BSwimE; // branch to leave, execute code only every eighth frame
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Y_MoveForce + SmbGetX (Engine)));
    Engine->c = 0; // add to movement force to speed up swim
    SmbAdcA (Engine, 0x01);
    SmbWriteByteRaw (Engine, Enemy_Y_MoveForce + SmbGetX (Engine), SmbGetA (Engine)); // set movement force
    SmbWriteByteRaw (Engine, BlooperMoveSpeed + SmbGetX (Engine), SmbGetA (Engine)); // set as movement speed
    SmbCompare (Engine, SmbGetA (Engine), 0x02);
    if (!Engine->z)
        goto BSwimE; // if certain horizontal speed, branch to leave
    SmbIncMem (Engine, BlooperMoveCounter + SmbGetX (Engine)); // otherwise increment movement counter

BSwimE:
    goto Return;

//------------------------------------------------------------------------

SlowSwim:
    SmbPla (Engine); // pull 3 LSB of frame counter from the stack
    if (!Engine->z)
        goto NoSSw; // branch to leave, execute code only every eighth frame
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Y_MoveForce + SmbGetX (Engine)));
    Engine->c = 1; // subtract from movement force to slow swim
    SmbSbcA (Engine, 0x01);
    SmbWriteByteRaw (Engine, Enemy_Y_MoveForce + SmbGetX (Engine), SmbGetA (Engine)); // set movement force
    SmbWriteByteRaw (Engine, BlooperMoveSpeed + SmbGetX (Engine), SmbGetA (Engine)); // set as movement speed
    if (!Engine->z)
        goto NoSSw; // if any speed, branch to leave
    SmbIncMem (Engine, BlooperMoveCounter + SmbGetX (Engine)); // otherwise increment movement counter
    SmbSetA (Engine, 0x02);
    SmbWriteByteRaw (Engine, EnemyIntervalTimer + SmbGetX (Engine), SmbGetA (Engine)); // set enemy's timer

NoSSw: // leave
    goto Return;

//------------------------------------------------------------------------

ChkForFloatdown:
    SmbSetA (Engine, SmbPeek (Engine, EnemyIntervalTimer + SmbGetX (Engine))); // get enemy timer
    if (Engine->z)
        goto ChkNearPlayer; // branch if expired

Floatdown:
    SmbSetA (Engine, SmbPeek (Engine, FrameCounter)); // get frame counter
    SmbShrA (Engine, 1); // check for d0 set
    if (Engine->c)
        goto NoFD; // branch to leave on every other frame
    SmbIncMem (Engine, Enemy_Y_Position + SmbGetX (Engine)); // otherwise increment vertical coordinate

NoFD: // leave
    goto Return;

//------------------------------------------------------------------------

ChkNearPlayer:
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Y_Position + SmbGetX (Engine))); // get vertical coordinate
    SmbAdcA (Engine, 0x10); // add sixteen pixels
    SmbCompare (Engine, SmbGetA (Engine), M(Player_Y_Position)); // compare result with player's vertical coordinate
    if (!Engine->c)
        goto Floatdown; // if modified vertical less than player's, branch
    SmbSetA (Engine, 0x00);
    SmbWriteByteRaw (Engine, BlooperMoveCounter + SmbGetX (Engine), SmbGetA (Engine)); // otherwise nullify movement counter
    goto Return;

//------------------------------------------------------------------------

MoveBulletBill:
    SmbSetA (Engine, SmbPeek (Engine, Enemy_State + SmbGetX (Engine))); // check bullet bill's enemy object state for d5 set
    SmbAndA (Engine, 0x20);
    if (Engine->z)
        goto NotDefB; // if not set, continue with movement code
    goto MoveJ_EnemyVertically; // otherwise jump to move defeated bullet bill downwards

NotDefB: // set bullet bill's horizontal speed
    SmbSetA (Engine, 0xe8);
    SmbWriteByteRaw (Engine, Enemy_X_Speed + SmbGetX (Engine), SmbGetA (Engine)); // and move it accordingly (note: this bullet bill
    goto MoveEnemyHorizontally; // object occurs in frenzy object $17, not from cannons)

MoveSwimmingCheepCheep:
    SmbSetA (Engine, SmbPeek (Engine, Enemy_State + SmbGetX (Engine))); // check cheep-cheep's enemy object state
    SmbAndA (Engine, 0x20); // for d5 set
    if (Engine->z)
        goto CCSwim; // if not set, continue with movement code
    goto MoveEnemySlowVert; // otherwise jump to move defeated cheep-cheep downwards

CCSwim: // save enemy state in $03
    SmbWriteByteRaw (Engine, 0x03, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, Enemy_ID + SmbGetX (Engine))); // get enemy identifier
    Engine->c = 1;
    SmbSbcA (Engine, 0x0a); // subtract ten for cheep-cheep identifiers
    SmbSetY (Engine, SmbGetA (Engine)); // use as offset
    SmbSetA (Engine, SmbPeek (Engine, SwimCCXMoveData + SmbGetY (Engine))); // load value here
    SmbWriteByteRaw (Engine, 0x02, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, Enemy_X_MoveForce + SmbGetX (Engine))); // load horizontal force
    Engine->c = 1;
    SmbSbcA (Engine, M(0x02)); // subtract preset value from horizontal force
    SmbWriteByteRaw (Engine, Enemy_X_MoveForce + SmbGetX (Engine), SmbGetA (Engine)); // store as new horizontal force
    SmbSetA (Engine, SmbPeek (Engine, Enemy_X_Position + SmbGetX (Engine))); // get horizontal coordinate
    SmbSbcA (Engine, 0x00); // subtract borrow (thus moving it slowly)
    SmbWriteByteRaw (Engine, Enemy_X_Position + SmbGetX (Engine), SmbGetA (Engine)); // and save as new horizontal coordinate
    SmbSetA (Engine, SmbPeek (Engine, Enemy_PageLoc + SmbGetX (Engine)));
    SmbSbcA (Engine, 0x00); // subtract borrow again, this time from the
    SmbWriteByteRaw (Engine, Enemy_PageLoc + SmbGetX (Engine), SmbGetA (Engine)); // page location, then save
    SmbSetA (Engine, 0x20);
    SmbWriteByteRaw (Engine, 0x02, SmbGetA (Engine)); // save new value here
    SmbCompare (Engine, SmbGetX (Engine), 0x02); // check enemy object offset
    if (!Engine->c)
        goto ExSwCC; // if in first or second slot, branch to leave
    SmbSetA (Engine, SmbPeek (Engine, CheepCheepMoveMFlag + SmbGetX (Engine))); // check movement flag
    SmbCompare (Engine, SmbGetA (Engine), 0x10); // if movement speed set to $00,
    if (!Engine->c)
        goto CCSwimUpwards; // branch to move upwards
    SmbSetA (Engine, SmbPeek (Engine, Enemy_YMF_Dummy + SmbGetX (Engine)));
    Engine->c = 0;
    SmbAdcA (Engine, M(0x02)); // add preset value to dummy variable to get carry
    SmbWriteByteRaw (Engine, Enemy_YMF_Dummy + SmbGetX (Engine), SmbGetA (Engine)); // and save dummy
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Y_Position + SmbGetX (Engine))); // get vertical coordinate
    SmbAdcA (Engine, M(0x03)); // add carry to it plus enemy state to slowly move it downwards
    SmbWriteByteRaw (Engine, Enemy_Y_Position + SmbGetX (Engine), SmbGetA (Engine)); // save as new vertical coordinate
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Y_HighPos + SmbGetX (Engine)));
    SmbAdcA (Engine, 0x00); // add carry to page location and
    goto ChkSwimYPos; // jump to end of movement code

CCSwimUpwards:
    SmbSetA (Engine, SmbPeek (Engine, Enemy_YMF_Dummy + SmbGetX (Engine)));
    Engine->c = 1;
    SmbSbcA (Engine, M(0x02)); // subtract preset value to dummy variable to get borrow
    SmbWriteByteRaw (Engine, Enemy_YMF_Dummy + SmbGetX (Engine), SmbGetA (Engine)); // and save dummy
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Y_Position + SmbGetX (Engine))); // get vertical coordinate
    SmbSbcA (Engine, M(0x03)); // subtract borrow to it plus enemy state to slowly move it upwards
    SmbWriteByteRaw (Engine, Enemy_Y_Position + SmbGetX (Engine), SmbGetA (Engine)); // save as new vertical coordinate
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Y_HighPos + SmbGetX (Engine)));
    SmbSbcA (Engine, 0x00); // subtract borrow from page location

ChkSwimYPos:
    SmbWriteByteRaw (Engine, Enemy_Y_HighPos + SmbGetX (Engine), SmbGetA (Engine)); // save new page location here
    SmbSetY (Engine, 0x00); // load movement speed to upwards by default
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Y_Position + SmbGetX (Engine))); // get vertical coordinate
    Engine->c = 1;
    SmbSbcA (Engine, M(CheepCheepOrigYPos + SmbGetX (Engine))); // subtract original coordinate from current
    if (!Engine->n)
        goto YPDiff; // if result positive, skip to next part
    SmbSetY (Engine, 0x10); // otherwise load movement speed to downwards
    SmbEorA (Engine, 0xff);
    Engine->c = 0; // get two's compliment of result
    SmbAdcA (Engine, 0x01); // to obtain total difference of original vs. current

YPDiff: // if difference between original vs. current vertical
    SmbCompare (Engine, SmbGetA (Engine), 0x0f);
    if (!Engine->c)
        goto ExSwCC; // coordinates < 15 pixels, leave movement speed alone
    SmbSetA (Engine, SmbGetY (Engine));
    SmbWriteByteRaw (Engine, CheepCheepMoveMFlag + SmbGetX (Engine), SmbGetA (Engine)); // otherwise change movement speed

ExSwCC: // leave
    goto Return;

//------------------------------------------------------------------------

ProcFirebar:
    JSR (Engine, GetEnemyOffscreenBits, 337); // get offscreen information
    SmbSetA (Engine, SmbPeek (Engine, Enemy_OffscreenBits)); // check for d3 set
    SmbAndA (Engine, 0x8); // if so, branch to leave
    if (!Engine->z)
        goto SkipFBar;
    SmbSetA (Engine, SmbPeek (Engine, TimerControl)); // if master timer control set, branch
    if (!Engine->z)
        goto SusFbar; // ahead of this part
    SmbSetA (Engine, SmbPeek (Engine, FirebarSpinSpeed + SmbGetX (Engine))); // load spinning speed of firebar
    JSR (Engine, FirebarSpin, 338); // modify current spinstate
    SmbAndA (Engine, 0x1f); // mask out all but 5 LSB
    SmbWriteByteRaw (Engine, FirebarSpinState_High + SmbGetX (Engine), SmbGetA (Engine)); // and store as new high byte of spinstate

SusFbar: // get high byte of spinstate
    SmbSetA (Engine, SmbPeek (Engine, FirebarSpinState_High + SmbGetX (Engine)));
    SmbSetY (Engine, SmbPeek (Engine, Enemy_ID + SmbGetX (Engine))); // check enemy identifier
    SmbCompare (Engine, SmbGetY (Engine), 0x1f);
    if (!Engine->c)
        goto SetupGFB; // if < $1f (long firebar), branch
    SmbCompare (Engine, SmbGetA (Engine), 0x08); // check high byte of spinstate
    if (Engine->z)
        goto SkpFSte; // if eight, branch to change
    SmbCompare (Engine, SmbGetA (Engine), 0x18);
    if (!Engine->z)
        goto SetupGFB; // if not at twenty-four branch to not change

SkpFSte:
    Engine->c = 0;
    SmbAdcA (Engine, 0x01); // add one to spinning thing to avoid horizontal state
    SmbWriteByteRaw (Engine, FirebarSpinState_High + SmbGetX (Engine), SmbGetA (Engine));

SetupGFB: // save high byte of spinning thing, modified or otherwise
    SmbWriteByteRaw (Engine, 0xef, SmbGetA (Engine));
    JSR (Engine, RelativeEnemyPosition, 339); // get relative coordinates to screen
    JSR (Engine, GetFirebarPosition, 340); // do a sub here (residual, too early to be used now)
    SmbSetY (Engine, SmbPeek (Engine, Enemy_SprDataOffset + SmbGetX (Engine))); // get OAM data offset
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Rel_YPos)); // get relative vertical coordinate
    SmbWriteByteRaw (Engine, Sprite_Y_Position + SmbGetY (Engine), SmbGetA (Engine)); // store as Y in OAM data
    SmbWriteByteRaw (Engine, 0x07, SmbGetA (Engine)); // also save here
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Rel_XPos)); // get relative horizontal coordinate
    SmbWriteByteRaw (Engine, Sprite_X_Position + SmbGetY (Engine), SmbGetA (Engine)); // store as X in OAM data
    SmbWriteByteRaw (Engine, 0x06, SmbGetA (Engine)); // also save here
    SmbSetA (Engine, 0x01);
    SmbWriteByteRaw (Engine, 0x00, SmbGetA (Engine)); // set $01 value here (not necessary)
    JSR (Engine, FirebarCollision, 341); // draw fireball part and do collision detection
    SmbSetY (Engine, 0x05); // load value for short firebars by default
    SmbSetA (Engine, SmbPeek (Engine, Enemy_ID + SmbGetX (Engine)));
    SmbCompare (Engine, SmbGetA (Engine), 0x1f); // are we doing a long firebar?
    if (!Engine->c)
        goto SetMFbar; // no, branch then
    SmbSetY (Engine, 0x0b); // otherwise load value for long firebars

SetMFbar: // store maximum value for length of firebars
    SmbWriteByteRaw (Engine, 0xed, SmbGetY (Engine));
    SmbSetA (Engine, 0x00);
    SmbWriteByteRaw (Engine, 0x00, SmbGetA (Engine)); // initialize counter here

DrawFbar: // load high byte of spinstate
    SmbSetA (Engine, SmbPeek (Engine, 0xef));
    JSR (Engine, GetFirebarPosition, 342); // get fireball position data depending on firebar part
    JSR (Engine, DrawFirebar_Collision, 343); // position it properly, draw it and do collision detection
    SmbSetA (Engine, SmbPeek (Engine, 0x00)); // check which firebar part
    SmbCompare (Engine, SmbGetA (Engine), 0x04);
    if (!Engine->z)
        goto NextFbar;
    SmbSetY (Engine, SmbPeek (Engine, DuplicateObj_Offset)); // if we arrive at fifth firebar part,
    SmbSetA (Engine, SmbPeek (Engine, Enemy_SprDataOffset + SmbGetY (Engine))); // get offset from long firebar and load OAM data offset
    SmbWriteByteRaw (Engine, 0x06, SmbGetA (Engine)); // using long firebar offset, then store as new one here

NextFbar: // move onto the next firebar part
    SmbIncMem (Engine, 0x00);
    SmbSetA (Engine, SmbPeek (Engine, 0x00));
    SmbCompare (Engine, SmbGetA (Engine), M(0xed)); // if we end up at the maximum part, go on and leave
    if (!Engine->c)
        goto DrawFbar; // otherwise go back and do another

SkipFBar:
    goto Return;

//------------------------------------------------------------------------

DrawFirebar_Collision:
    SmbSetA (Engine, SmbPeek (Engine, 0x03)); // store mirror data elsewhere
    SmbWriteByteRaw (Engine, 0x05, SmbGetA (Engine));
    SmbSetY (Engine, SmbPeek (Engine, 0x06)); // load OAM data offset for firebar
    SmbSetA (Engine, SmbPeek (Engine, 0x01)); // load horizontal adder we got from position loader
    SmbShrMem (Engine, 0x05, 1); // shift LSB of mirror data
    if (Engine->c)
        goto AddHA; // if carry was set, skip this part
    SmbEorA (Engine, 0xff);
    SmbAdcA (Engine, 0x01); // otherwise get two's compliment of horizontal adder

AddHA: // add horizontal coordinate relative to screen to
    Engine->c = 0;
    SmbAdcA (Engine, M(Enemy_Rel_XPos)); // horizontal adder, modified or otherwise
    SmbWriteByteRaw (Engine, Sprite_X_Position + SmbGetY (Engine), SmbGetA (Engine)); // store as X coordinate here
    SmbWriteByteRaw (Engine, 0x06, SmbGetA (Engine)); // store here for now, note offset is saved in Y still
    SmbCompare (Engine, SmbGetA (Engine), M(Enemy_Rel_XPos)); // compare X coordinate of sprite to original X of firebar
    if (Engine->c)
        goto SubtR1; // if sprite coordinate => original coordinate, branch
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Rel_XPos));
    Engine->c = 1; // otherwise subtract sprite X from the
    SmbSbcA (Engine, M(0x06)); // original one and skip this part
    goto ChkFOfs;

SubtR1: // subtract original X from the
    Engine->c = 1;
    SmbSbcA (Engine, M(Enemy_Rel_XPos)); // current sprite X

ChkFOfs: // if difference of coordinates within a certain range,
    SmbCompare (Engine, SmbGetA (Engine), 0x59);
    if (!Engine->c)
        goto VAHandl; // continue by handling vertical adder
    SmbSetA (Engine, 0xf8); // otherwise, load offscreen Y coordinate
    if (!Engine->z)
        goto SetVFbr; // and unconditionally branch to move sprite offscreen

VAHandl: // if vertical relative coordinate offscreen,
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Rel_YPos));
    SmbCompare (Engine, SmbGetA (Engine), 0xf8); // skip ahead of this part and write into sprite Y coordinate
    if (Engine->z)
        goto SetVFbr;
    SmbSetA (Engine, SmbPeek (Engine, 0x02)); // load vertical adder we got from position loader
    SmbShrMem (Engine, 0x05, 1); // shift LSB of mirror data one more time
    if (Engine->c)
        goto AddVA; // if carry was set, skip this part
    SmbEorA (Engine, 0xff);
    SmbAdcA (Engine, 0x01); // otherwise get two's compliment of second part

AddVA: // add vertical coordinate relative to screen to 
    Engine->c = 0;
    SmbAdcA (Engine, M(Enemy_Rel_YPos)); // the second data, modified or otherwise

SetVFbr: // store as Y coordinate here
    SmbWriteByteRaw (Engine, Sprite_Y_Position + SmbGetY (Engine), SmbGetA (Engine));
    SmbWriteByteRaw (Engine, 0x07, SmbGetA (Engine)); // also store here for now

FirebarCollision:
    JSR (Engine, DrawFirebar, 344); // run sub here to draw current tile of firebar
    SmbSetA (Engine, SmbGetY (Engine)); // return OAM data offset and save
    SmbPha (Engine); // to the stack for now
    SmbSetA (Engine, SmbPeek (Engine, StarInvincibleTimer)); // if star mario invincibility timer
    SmbOraA (Engine, M(TimerControl)); // or master timer controls set
    if (!Engine->z)
        goto NoColFB; // then skip all of this
    SmbWriteByteRaw (Engine, 0x05, SmbGetA (Engine)); // otherwise initialize counter
    SmbSetY (Engine, SmbPeek (Engine, Player_Y_HighPos));
    SmbSetY (Engine, SmbGetY (Engine) - 1); // if player's vertical high byte offscreen,
    if (!Engine->z)
        goto NoColFB; // skip all of this
    SmbSetY (Engine, SmbPeek (Engine, Player_Y_Position)); // get player's vertical position
    SmbSetA (Engine, SmbPeek (Engine, PlayerSize)); // get player's size
    if (!Engine->z)
        goto AdjSm; // if player small, branch to alter variables
    SmbSetA (Engine, SmbPeek (Engine, CrouchingFlag));
    if (Engine->z)
        goto BigJp; // if player big and not crouching, jump ahead

AdjSm: // if small or big but crouching, execute this part
    SmbIncMem (Engine, 0x05);
    SmbIncMem (Engine, 0x05); // first increment our counter twice (setting $02 as flag)
    SmbSetA (Engine, SmbGetY (Engine));
    Engine->c = 0; // then add 24 pixels to the player's
    SmbAdcA (Engine, 0x18); // vertical coordinate
    SmbSetY (Engine, SmbGetA (Engine));

BigJp: // get vertical coordinate, altered or otherwise, from Y
    SmbSetA (Engine, SmbGetY (Engine));

FBCLoop: // subtract vertical position of firebar
    Engine->c = 1;
    SmbSbcA (Engine, M(0x07)); // from the vertical coordinate of the player
    if (!Engine->n)
        goto ChkVFBD; // if player lower on the screen than firebar, 
    SmbEorA (Engine, 0xff); // skip two's compliment part
    Engine->c = 0; // otherwise get two's compliment
    SmbAdcA (Engine, 0x01);

ChkVFBD: // if difference => 8 pixels, skip ahead of this part
    SmbCompare (Engine, SmbGetA (Engine), 0x08);
    if (Engine->c)
        goto Chk2Ofs;
    SmbSetA (Engine, SmbPeek (Engine, 0x06)); // if firebar on far right on the screen, skip this,
    SmbCompare (Engine, SmbGetA (Engine), 0xf0); // because, really, what's the point?
    if (Engine->c)
        goto Chk2Ofs;
    SmbSetA (Engine, SmbPeek (Engine, Sprite_X_Position + 4)); // get OAM X coordinate for sprite #1
    Engine->c = 0;
    SmbAdcA (Engine, 0x04); // add four pixels
    SmbWriteByteRaw (Engine, 0x04, SmbGetA (Engine)); // store here
    Engine->c = 1; // subtract horizontal coordinate of firebar
    SmbSbcA (Engine, M(0x06)); // from the X coordinate of player's sprite 1
    if (!Engine->n)
        goto ChkFBCl; // if modded X coordinate to the right of firebar
    SmbEorA (Engine, 0xff); // skip two's compliment part
    Engine->c = 0; // otherwise get two's compliment
    SmbAdcA (Engine, 0x01);

ChkFBCl: // if difference < 8 pixels, collision, thus branch
    SmbCompare (Engine, SmbGetA (Engine), 0x08);
    if (!Engine->c)
        goto ChgSDir; // to process

Chk2Ofs: // if value of $02 was set earlier for whatever reason,
    SmbSetA (Engine, SmbPeek (Engine, 0x05));
    SmbCompare (Engine, SmbGetA (Engine), 0x02); // branch to increment OAM offset and leave, no collision
    if (Engine->z)
        goto NoColFB;
    SmbSetY (Engine, SmbPeek (Engine, 0x05)); // otherwise get temp here and use as offset
    SmbSetA (Engine, SmbPeek (Engine, Player_Y_Position));
    Engine->c = 0;
    SmbAdcA (Engine, M(FirebarYPos + SmbGetY (Engine))); // add value loaded with offset to player's vertical coordinate
    SmbIncMem (Engine, 0x05); // then increment temp and jump back
    goto FBCLoop;

ChgSDir: // set movement direction by default
    SmbSetX (Engine, 0x01);
    SmbSetA (Engine, SmbPeek (Engine, 0x04)); // if OAM X coordinate of player's sprite 1
    SmbCompare (Engine, SmbGetA (Engine), M(0x06)); // is greater than horizontal coordinate of firebar
    if (Engine->c)
        goto SetSDir; // then do not alter movement direction
    SmbSetX (Engine, SmbGetX (Engine) + 1); // otherwise increment it

SetSDir: // store movement direction here
    SmbWriteByteRaw (Engine, Enemy_MovingDir, SmbGetX (Engine));
    SmbSetX (Engine, 0x00);
    SmbSetA (Engine, SmbPeek (Engine, 0x00)); // save value written to $00 to stack
    SmbPha (Engine);
    JSR (Engine, InjurePlayer, 345); // perform sub to hurt or kill player
    SmbPla (Engine);
    SmbWriteByteRaw (Engine, 0x00, SmbGetA (Engine)); // get value of $00 from stack

NoColFB: // get OAM data offset
    SmbPla (Engine);
    Engine->c = 0; // add four to it and save
    SmbAdcA (Engine, 0x04);
    SmbWriteByteRaw (Engine, 0x06, SmbGetA (Engine));
    SmbSetX (Engine, SmbPeek (Engine, ObjectOffset)); // get enemy object buffer offset and leave
    goto Return;

//------------------------------------------------------------------------

GetFirebarPosition:
    SmbPha (Engine); // save high byte of spinstate to the stack
    SmbAndA (Engine, 0xf); // mask out low nybble
    SmbCompare (Engine, SmbGetA (Engine), 0x09);
    if (!Engine->c)
        goto GetHAdder; // if lower than $09, branch ahead
    SmbEorA (Engine, 0xf); // otherwise get two's compliment to oscillate
    Engine->c = 0;
    SmbAdcA (Engine, 0x01);

GetHAdder: // store result, modified or not, here
    SmbWriteByteRaw (Engine, 0x01, SmbGetA (Engine));
    SmbSetY (Engine, SmbPeek (Engine, 0x00)); // load number of firebar ball where we're at
    SmbSetA (Engine, SmbPeek (Engine, FirebarTblOffsets + SmbGetY (Engine))); // load offset to firebar position data
    Engine->c = 0;
    SmbAdcA (Engine, M(0x01)); // add oscillated high byte of spinstate
    SmbSetY (Engine, SmbGetA (Engine)); // to offset here and use as new offset
    SmbSetA (Engine, SmbPeek (Engine, FirebarPosLookupTbl + SmbGetY (Engine))); // get data here and store as horizontal adder
    SmbWriteByteRaw (Engine, 0x01, SmbGetA (Engine));
    SmbPla (Engine); // pull whatever was in A from the stack
    SmbPha (Engine); // save it again because we still need it
    Engine->c = 0;
    SmbAdcA (Engine, 0x08); // add eight this time, to get vertical adder
    SmbAndA (Engine, 0xf); // mask out high nybble
    SmbCompare (Engine, SmbGetA (Engine), 0x09); // if lower than $09, branch ahead
    if (!Engine->c)
        goto GetVAdder;
    SmbEorA (Engine, 0xf); // otherwise get two's compliment
    Engine->c = 0;
    SmbAdcA (Engine, 0x01);

GetVAdder: // store result here
    SmbWriteByteRaw (Engine, 0x02, SmbGetA (Engine));
    SmbSetY (Engine, SmbPeek (Engine, 0x00));
    SmbSetA (Engine, SmbPeek (Engine, FirebarTblOffsets + SmbGetY (Engine))); // load offset to firebar position data again
    Engine->c = 0;
    SmbAdcA (Engine, M(0x02)); // this time add value in $02 to offset here and use as offset
    SmbSetY (Engine, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, FirebarPosLookupTbl + SmbGetY (Engine))); // get data here and store as vertica adder
    SmbWriteByteRaw (Engine, 0x02, SmbGetA (Engine));
    SmbPla (Engine); // pull out whatever was in A one last time
    SmbShrA (Engine, 1); // divide by eight or shift three to the right
    SmbShrA (Engine, 1);
    SmbShrA (Engine, 1);
    SmbSetY (Engine, SmbGetA (Engine)); // use as offset
    SmbSetA (Engine, SmbPeek (Engine, FirebarMirrorData + SmbGetY (Engine))); // load mirroring data here
    SmbWriteByteRaw (Engine, 0x03, SmbGetA (Engine)); // store
    goto Return;

//------------------------------------------------------------------------

MoveFlyingCheepCheep:
    SmbSetA (Engine, SmbPeek (Engine, Enemy_State + SmbGetX (Engine))); // check cheep-cheep's enemy state
    SmbAndA (Engine, 0x20); // for d5 set
    if (Engine->z)
        goto FlyCC; // branch to continue code if not set
    SmbSetA (Engine, 0x00);
    SmbWriteByteRaw (Engine, Enemy_SprAttrib + SmbGetX (Engine), SmbGetA (Engine)); // otherwise clear sprite attributes
    goto MoveJ_EnemyVertically; // and jump to move defeated cheep-cheep downwards

FlyCC: // move cheep-cheep horizontally based on speed and force
    JSR (Engine, MoveEnemyHorizontally, 346);
    SmbSetY (Engine, 0x0d); // set vertical movement amount
    SmbSetA (Engine, 0x05); // set maximum speed
    JSR (Engine, SetXMoveAmt, 347); // branch to impose gravity on flying cheep-cheep
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Y_MoveForce + SmbGetX (Engine)));
    SmbShrA (Engine, 1); // get vertical movement force and
    SmbShrA (Engine, 1); // move high nybble to low
    SmbShrA (Engine, 1);
    SmbShrA (Engine, 1);
    SmbSetY (Engine, SmbGetA (Engine)); // save as offset (note this tends to go into reach of code)
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Y_Position + SmbGetX (Engine))); // get vertical position
    Engine->c = 1; // subtract pseudorandom value based on offset from position
    SmbSbcA (Engine, M(PRandomSubtracter + SmbGetY (Engine)));
    if (!Engine->n)
        goto AddCCF; // if result within top half of screen, skip this part
    SmbEorA (Engine, 0xff);
    Engine->c = 0; // otherwise get two's compliment
    SmbAdcA (Engine, 0x01);

AddCCF: // if result or two's compliment greater than eight,
    SmbCompare (Engine, SmbGetA (Engine), 0x08);
    if (Engine->c)
        goto BPGet; // skip to the end without changing movement force
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Y_MoveForce + SmbGetX (Engine)));
    Engine->c = 0;
    SmbAdcA (Engine, 0x10); // otherwise add to it
    SmbWriteByteRaw (Engine, Enemy_Y_MoveForce + SmbGetX (Engine), SmbGetA (Engine));
    SmbShrA (Engine, 1); // move high nybble to low again
    SmbShrA (Engine, 1);
    SmbShrA (Engine, 1);
    SmbShrA (Engine, 1);
    SmbSetY (Engine, SmbGetA (Engine));

BPGet: // load bg priority data and store (this is very likely
    SmbSetA (Engine, SmbPeek (Engine, FlyCCBPriority + SmbGetY (Engine)));
    SmbWriteByteRaw (Engine, Enemy_SprAttrib + SmbGetX (Engine), SmbGetA (Engine)); // broken or residual code, value is overwritten before
    goto Return; // drawing it next frame), then leave

//------------------------------------------------------------------------

MoveLakitu:
    SmbSetA (Engine, SmbPeek (Engine, Enemy_State + SmbGetX (Engine))); // check lakitu's enemy state
    SmbAndA (Engine, 0x20); // for d5 set
    if (Engine->z)
        goto ChkLS; // if not set, continue with code
    goto MoveD_EnemyVertically; // otherwise jump to move defeated lakitu downwards

ChkLS: // if lakitu's enemy state not set at all,
    SmbSetA (Engine, SmbPeek (Engine, Enemy_State + SmbGetX (Engine)));
    if (Engine->z)
        goto Fr12S; // go ahead and continue with code
    SmbSetA (Engine, 0x00);
    SmbWriteByteRaw (Engine, LakituMoveDirection + SmbGetX (Engine), SmbGetA (Engine)); // otherwise initialize moving direction to move to left
    SmbWriteByteRaw (Engine, EnemyFrenzyBuffer, SmbGetA (Engine)); // initialize frenzy buffer
    SmbSetA (Engine, 0x10);
    if (!Engine->z)
        goto SetLSpd; // load horizontal speed and do unconditional branch

Fr12S:
    SmbSetA (Engine, Spiny);
    SmbWriteByteRaw (Engine, EnemyFrenzyBuffer, SmbGetA (Engine)); // set spiny identifier in frenzy buffer
    SmbSetY (Engine, 0x02);

LdLDa: // load values
    SmbSetA (Engine, SmbPeek (Engine, LakituDiffAdj + SmbGetY (Engine)));
    SmbWriteByteRaw (Engine, 0x0001 + SmbGetY (Engine), SmbGetA (Engine)); // store in zero page
    SmbSetY (Engine, SmbGetY (Engine) - 1);
    if (!Engine->n)
        goto LdLDa; // do this until all values are stired
    JSR (Engine, PlayerLakituDiff, 348); // execute sub to set speed and create spinys

SetLSpd: // set movement speed returned from sub
    SmbWriteByteRaw (Engine, LakituMoveSpeed + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetY (Engine, 0x01); // set moving direction to right by default
    SmbSetA (Engine, SmbPeek (Engine, LakituMoveDirection + SmbGetX (Engine)));
    SmbAndA (Engine, 0x01); // get LSB of moving direction
    if (!Engine->z)
        goto SetLMov; // if set, branch to the end to use moving direction
    SmbSetA (Engine, SmbPeek (Engine, LakituMoveSpeed + SmbGetX (Engine)));
    SmbEorA (Engine, 0xff); // get two's compliment of moving speed
    Engine->c = 0;
    SmbAdcA (Engine, 0x01);
    SmbWriteByteRaw (Engine, LakituMoveSpeed + SmbGetX (Engine), SmbGetA (Engine)); // store as new moving speed
    SmbSetY (Engine, SmbGetY (Engine) + 1); // increment moving direction to left

SetLMov: // store moving direction
    SmbWriteByteRaw (Engine, Enemy_MovingDir + SmbGetX (Engine), SmbGetY (Engine));
    goto MoveEnemyHorizontally; // move lakitu horizontally

PlayerLakituDiff:
    SmbSetY (Engine, 0x00); // set Y for default value
    JSR (Engine, PlayerEnemyDiff, 349); // get horizontal difference between enemy and player
    if (!Engine->n)
        goto ChkLakDif; // branch if enemy is to the right of the player
    SmbSetY (Engine, SmbGetY (Engine) + 1); // increment Y for left of player
    SmbSetA (Engine, SmbPeek (Engine, 0x00));
    SmbEorA (Engine, 0xff); // get two's compliment of low byte of horizontal difference
    Engine->c = 0;
    SmbAdcA (Engine, 0x01); // store two's compliment as horizontal difference
    SmbWriteByteRaw (Engine, 0x00, SmbGetA (Engine));

ChkLakDif: // get low byte of horizontal difference
    SmbSetA (Engine, SmbPeek (Engine, 0x00));
    SmbCompare (Engine, SmbGetA (Engine), 0x3c); // if within a certain distance of player, branch
    if (!Engine->c)
        goto ChkPSpeed;
    SmbSetA (Engine, 0x3c); // otherwise set maximum distance
    SmbWriteByteRaw (Engine, 0x00, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, Enemy_ID + SmbGetX (Engine))); // check if lakitu is in our current enemy slot
    SmbCompare (Engine, SmbGetA (Engine), Lakitu);
    if (!Engine->z)
        goto ChkPSpeed; // if not, branch elsewhere
    SmbSetA (Engine, SmbGetY (Engine)); // compare contents of Y, now in A
    SmbCompare (Engine, SmbGetA (Engine), M(LakituMoveDirection + SmbGetX (Engine))); // to what is being used as horizontal movement direction
    if (Engine->z)
        goto ChkPSpeed; // if moving toward the player, branch, do not alter
    SmbSetA (Engine, SmbPeek (Engine, LakituMoveDirection + SmbGetX (Engine))); // if moving to the left beyond maximum distance,
    if (Engine->z)
        goto SetLMovD; // branch and alter without delay
    SmbDecMem (Engine, LakituMoveSpeed + SmbGetX (Engine)); // decrement horizontal speed
    SmbSetA (Engine, SmbPeek (Engine, LakituMoveSpeed + SmbGetX (Engine))); // if horizontal speed not yet at zero, branch to leave
    if (!Engine->z)
        goto ExMoveLak;

SetLMovD: // set horizontal direction depending on horizontal
    SmbSetA (Engine, SmbGetY (Engine));
    SmbWriteByteRaw (Engine, LakituMoveDirection + SmbGetX (Engine), SmbGetA (Engine)); // difference between enemy and player if necessary

ChkPSpeed:
    SmbSetA (Engine, SmbPeek (Engine, 0x00));
    SmbAndA (Engine, 0x3c); // mask out all but four bits in the middle
    SmbShrA (Engine, 1); // divide masked difference by four
    SmbShrA (Engine, 1);
    SmbWriteByteRaw (Engine, 0x00, SmbGetA (Engine)); // store as new value
    SmbSetY (Engine, 0x00); // init offset
    SmbSetA (Engine, SmbPeek (Engine, Player_X_Speed));
    if (Engine->z)
        goto SubDifAdj; // if player not moving horizontally, branch
    SmbSetA (Engine, SmbPeek (Engine, ScrollAmount));
    if (Engine->z)
        goto SubDifAdj; // if scroll speed not set, branch to same place
    SmbSetY (Engine, SmbGetY (Engine) + 1); // otherwise increment offset
    SmbSetA (Engine, SmbPeek (Engine, Player_X_Speed));
    SmbCompare (Engine, SmbGetA (Engine), 0x19); // if player not running, branch
    if (!Engine->c)
        goto ChkSpinyO;
    SmbSetA (Engine, SmbPeek (Engine, ScrollAmount));
    SmbCompare (Engine, SmbGetA (Engine), 0x02); // if scroll speed below a certain amount, branch
    if (!Engine->c)
        goto ChkSpinyO; // to same place
    SmbSetY (Engine, SmbGetY (Engine) + 1); // otherwise increment once more

ChkSpinyO: // check for spiny object
    SmbSetA (Engine, SmbPeek (Engine, Enemy_ID + SmbGetX (Engine)));
    SmbCompare (Engine, SmbGetA (Engine), Spiny);
    if (!Engine->z)
        goto ChkEmySpd; // branch if not found
    SmbSetA (Engine, SmbPeek (Engine, Player_X_Speed)); // if player not moving, skip this part
    if (!Engine->z)
        goto SubDifAdj;

ChkEmySpd: // check vertical speed
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Y_Speed + SmbGetX (Engine)));
    if (!Engine->z)
        goto SubDifAdj; // branch if nonzero
    SmbSetY (Engine, 0x00); // otherwise reinit offset

SubDifAdj: // get one of three saved values from earlier
    SmbSetA (Engine, SmbPeek (Engine, 0x0001 + SmbGetY (Engine)));
    SmbSetY (Engine, SmbPeek (Engine, 0x00)); // get saved horizontal difference

SPixelLak: // subtract one for each pixel of horizontal difference
    Engine->c = 1;
    SmbSbcA (Engine, 0x01); // from one of three saved values
    SmbSetY (Engine, SmbGetY (Engine) - 1);
    if (!Engine->n)
        goto SPixelLak; // branch until all pixels are subtracted, to adjust difference

ExMoveLak: // leave!!!
    goto Return;

//------------------------------------------------------------------------

BridgeCollapse:
    SmbSetX (Engine, SmbPeek (Engine, BowserFront_Offset)); // get enemy offset for bowser
    SmbSetA (Engine, SmbPeek (Engine, Enemy_ID + SmbGetX (Engine))); // check enemy object identifier for bowser
    SmbCompare (Engine, SmbGetA (Engine), Bowser); // if not found, branch ahead,
    if (!Engine->z)
        goto SetM2; // metatile removal not necessary
    SmbWriteByteRaw (Engine, ObjectOffset, SmbGetX (Engine)); // store as enemy offset here
    SmbSetA (Engine, SmbPeek (Engine, Enemy_State + SmbGetX (Engine))); // if bowser in normal state, skip all of this
    if (Engine->z)
        goto RemoveBridge;
    SmbAndA (Engine, 0x40); // if bowser's state has d6 clear, skip to silence music
    if (Engine->z)
        goto SetM2;
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Y_Position + SmbGetX (Engine))); // check bowser's vertical coordinate
    SmbCompare (Engine, SmbGetA (Engine), 0xe0); // if bowser not yet low enough, skip this part ahead
    if (!Engine->c)
        goto MoveD_Bowser;

SetM2: // silence music
    SmbSetA (Engine, Silence);
    SmbWriteByteRaw (Engine, EventMusicQueue, SmbGetA (Engine));
    SmbIncMem (Engine, OperMode_Task); // move onto next secondary mode in autoctrl mode
    goto KillAllEnemies; // jump to empty all enemy slots and then leave  

MoveD_Bowser:
    JSR (Engine, MoveEnemySlowVert, 350); // do a sub to move bowser downwards
    goto BowserGfxHandler; // jump to draw bowser's front and rear, then leave

RemoveBridge:
    SmbDecMem (Engine, BowserFeetCounter); // decrement timer to control bowser's feet
    if (!Engine->z)
        goto NoBFall; // if not expired, skip all of this
    SmbSetA (Engine, 0x04);
    SmbWriteByteRaw (Engine, BowserFeetCounter, SmbGetA (Engine)); // otherwise, set timer now
    SmbSetA (Engine, SmbPeek (Engine, BowserBodyControls));
    SmbEorA (Engine, 0x01); // invert bit to control bowser's feet
    SmbWriteByteRaw (Engine, BowserBodyControls, SmbGetA (Engine));
    SmbSetA (Engine, 0x22); // put high byte of name table address here for now
    SmbWriteByteRaw (Engine, 0x05, SmbGetA (Engine));
    SmbSetY (Engine, SmbPeek (Engine, BridgeCollapseOffset)); // get bridge collapse offset here
    SmbSetA (Engine, SmbPeek (Engine, BridgeCollapseData + SmbGetY (Engine))); // load low byte of name table address and store here
    SmbWriteByteRaw (Engine, 0x04, SmbGetA (Engine));
    SmbSetY (Engine, SmbPeek (Engine, VRAM_Buffer1_Offset)); // increment vram buffer offset
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbSetX (Engine, 0x0c); // set offset for tile data for sub to draw blank metatile
    JSR (Engine, RemBridge, 351); // do sub here to remove bowser's bridge metatiles
    SmbSetX (Engine, SmbPeek (Engine, ObjectOffset)); // get enemy offset
    JSR (Engine, MoveVOffset, 352); // set new vram buffer offset
    SmbSetA (Engine, Sfx_Blast); // load the fireworks/gunfire sound into the square 2 sfx
    SmbWriteByteRaw (Engine, Square2SoundQueue, SmbGetA (Engine)); // queue while at the same time loading the brick
    SmbSetA (Engine, Sfx_BrickShatter); // shatter sound into the noise sfx queue thus
    SmbWriteByteRaw (Engine, NoiseSoundQueue, SmbGetA (Engine)); // producing the unique sound of the bridge collapsing 
    SmbIncMem (Engine, BridgeCollapseOffset); // increment bridge collapse offset
    SmbSetA (Engine, SmbPeek (Engine, BridgeCollapseOffset));
    SmbCompare (Engine, SmbGetA (Engine), 0x0f); // if bridge collapse offset has not yet reached
    if (!Engine->z)
        goto NoBFall; // the end, go ahead and skip this part
    JSR (Engine, InitVStf, 353); // initialize whatever vertical speed bowser has
    SmbSetA (Engine, 0x40);
    SmbWriteByteRaw (Engine, Enemy_State + SmbGetX (Engine), SmbGetA (Engine)); // set bowser's state to one of defeated states (d6 set)
    SmbSetA (Engine, Sfx_BowserFall);
    SmbWriteByteRaw (Engine, Square2SoundQueue, SmbGetA (Engine)); // play bowser defeat sound

NoBFall: // jump to code that draws bowser
    goto BowserGfxHandler;

RunBowser:
    SmbSetA (Engine, SmbPeek (Engine, Enemy_State + SmbGetX (Engine))); // if d5 in enemy state is not set
    SmbAndA (Engine, 0x20); // then branch elsewhere to run bowser
    if (Engine->z)
        goto BowserControl;
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Y_Position + SmbGetX (Engine))); // otherwise check vertical position
    SmbCompare (Engine, SmbGetA (Engine), 0xe0); // if above a certain point, branch to move defeated bowser
    if (!Engine->c)
        goto MoveD_Bowser; // otherwise proceed to KillAllEnemies

KillAllEnemies:
    SmbSetX (Engine, 0x04); // start with last enemy slot

KillLoop: // branch to kill enemy objects
    JSR (Engine, EraseEnemyObject, 354);
    SmbSetX (Engine, SmbGetX (Engine) - 1); // move onto next enemy slot
    if (!Engine->n)
        goto KillLoop; // do this until all slots are emptied
    SmbWriteByteRaw (Engine, EnemyFrenzyBuffer, SmbGetA (Engine)); // empty frenzy buffer
    SmbSetX (Engine, SmbPeek (Engine, ObjectOffset)); // get enemy object offset and leave
    goto Return;

//------------------------------------------------------------------------

BowserControl:
    SmbSetA (Engine, 0x00);
    SmbWriteByteRaw (Engine, EnemyFrenzyBuffer, SmbGetA (Engine)); // empty frenzy buffer
    SmbSetA (Engine, SmbPeek (Engine, TimerControl)); // if master timer control not set,
    if (Engine->z)
        goto ChkMouth; // skip jump and execute code here
    goto SkipToFB; // otherwise, jump over a bunch of code

ChkMouth: // check bowser's mouth
    SmbSetA (Engine, SmbPeek (Engine, BowserBodyControls));
    if (!Engine->n)
        goto FeetTmr; // if bit clear, go ahead with code here
    goto HammerChk; // otherwise skip a whole section starting here

FeetTmr: // decrement timer to control bowser's feet
    SmbDecMem (Engine, BowserFeetCounter);
    if (!Engine->z)
        goto ResetMDr; // if not expired, skip this part
    SmbSetA (Engine, 0x20); // otherwise, reset timer
    SmbWriteByteRaw (Engine, BowserFeetCounter, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, BowserBodyControls)); // and invert bit used
    SmbEorA (Engine, 0x1); // to control bowser's feet
    SmbWriteByteRaw (Engine, BowserBodyControls, SmbGetA (Engine));

ResetMDr: // check frame counter
    SmbSetA (Engine, SmbPeek (Engine, FrameCounter));
    SmbAndA (Engine, 0xf); // if not on every sixteenth frame, skip
    if (!Engine->z)
        goto B_FaceP; // ahead to continue code
    SmbSetA (Engine, 0x02); // otherwise reset moving/facing direction every
    SmbWriteByteRaw (Engine, Enemy_MovingDir + SmbGetX (Engine), SmbGetA (Engine)); // sixteen frames

B_FaceP: // if timer set here expired, SmbSetA (Engine, SmbPeek (Engine, EnemyFrameTimer + SmbGetX (Engine)));
    if (Engine->z)
        goto GetPRCmp; // branch to next section
    JSR (Engine, PlayerEnemyDiff, 355); // get horizontal difference between player and bowser,
    if (!Engine->n)
        goto GetPRCmp; // and branch if bowser to the right of the player
    SmbSetA (Engine, 0x01);
    SmbWriteByteRaw (Engine, Enemy_MovingDir + SmbGetX (Engine), SmbGetA (Engine)); // set bowser to move and face to the right
    SmbSetA (Engine, 0x02);
    SmbWriteByteRaw (Engine, BowserMovementSpeed, SmbGetA (Engine)); // set movement speed
    SmbSetA (Engine, 0x20);
    SmbWriteByteRaw (Engine, EnemyFrameTimer + SmbGetX (Engine), SmbGetA (Engine)); // set timer here
    SmbWriteByteRaw (Engine, BowserFireBreathTimer, SmbGetA (Engine)); // set timer used for bowser's flame
    SmbSetA (Engine, SmbPeek (Engine, Enemy_X_Position + SmbGetX (Engine)));
    SmbCompare (Engine, SmbGetA (Engine), 0xc8); // if bowser to the right past a certain point,
    if (Engine->c)
        goto HammerChk; // skip ahead to some other section

GetPRCmp: // get frame counter
    SmbSetA (Engine, SmbPeek (Engine, FrameCounter));
    SmbAndA (Engine, 0x3);
    if (!Engine->z)
        goto HammerChk; // execute this code every fourth frame, otherwise branch
    SmbSetA (Engine, SmbPeek (Engine, Enemy_X_Position + SmbGetX (Engine)));
    SmbCompare (Engine, SmbGetA (Engine), M(BowserOrigXPos)); // if bowser not at original horizontal position,
    if (!Engine->z)
        goto GetDToO; // branch to skip this part
    SmbSetA (Engine, SmbPeek (Engine, PseudoRandomBitReg + SmbGetX (Engine)));
    SmbAndA (Engine, 0x3); // get pseudorandom offset
    SmbSetY (Engine, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, PRandomRange + SmbGetY (Engine))); // load value using pseudorandom offset
    SmbWriteByteRaw (Engine, MaxRangeFromOrigin, SmbGetA (Engine)); // and store here

GetDToO:
    SmbSetA (Engine, SmbPeek (Engine, Enemy_X_Position + SmbGetX (Engine)));
    Engine->c = 0; // add movement speed to bowser's horizontal
    SmbAdcA (Engine, M(BowserMovementSpeed)); // coordinate and save as new horizontal position
    SmbWriteByteRaw (Engine, Enemy_X_Position + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetY (Engine, SmbPeek (Engine, Enemy_MovingDir + SmbGetX (Engine)));
    SmbCompare (Engine, SmbGetY (Engine), 0x01); // if bowser moving and facing to the right, skip ahead
    if (Engine->z)
        goto HammerChk;
    SmbSetY (Engine, 0xff); // set default movement speed here (move left)
    Engine->c = 1; // get difference of current vs. original
    SmbSbcA (Engine, M(BowserOrigXPos)); // horizontal position
    if (!Engine->n)
        goto CompDToO; // if current position to the right of original, skip ahead
    SmbEorA (Engine, 0xff);
    Engine->c = 0; // get two's compliment
    SmbAdcA (Engine, 0x01);
    SmbSetY (Engine, 0x01); // set alternate movement speed here (move right)

CompDToO: // compare difference with pseudorandom value
    SmbCompare (Engine, SmbGetA (Engine), M(MaxRangeFromOrigin));
    if (!Engine->c)
        goto HammerChk; // if difference < pseudorandom value, leave speed alone
    SmbWriteByteRaw (Engine, BowserMovementSpeed, SmbGetY (Engine)); // otherwise change bowser's movement speed

HammerChk: // if timer set here not expired yet, skip ahead to
    SmbSetA (Engine, SmbPeek (Engine, EnemyFrameTimer + SmbGetX (Engine)));
    if (!Engine->z)
        goto MakeBJump; // some other section of code
    JSR (Engine, MoveEnemySlowVert, 356); // otherwise start by moving bowser downwards
    SmbSetA (Engine, SmbPeek (Engine, WorldNumber)); // check world number
    SmbCompare (Engine, SmbGetA (Engine), World6);
    if (!Engine->c)
        goto SetHmrTmr; // if world 1-5, skip this part (not time to throw hammers yet)
    SmbSetA (Engine, SmbPeek (Engine, FrameCounter));
    SmbAndA (Engine, 0x3); // check to see if it's time to execute sub
    if (!Engine->z)
        goto SetHmrTmr; // if not, skip sub, otherwise
    JSR (Engine, SpawnHammerObj, 357); // execute sub on every fourth frame to spawn misc object (hammer)

SetHmrTmr: // get current vertical position
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Y_Position + SmbGetX (Engine)));
    SmbCompare (Engine, SmbGetA (Engine), 0x80); // if still above a certain point
    if (!Engine->c)
        goto ChkFireB; // then skip to world number check for flames
    SmbSetA (Engine, SmbPeek (Engine, PseudoRandomBitReg + SmbGetX (Engine)));
    SmbAndA (Engine, 0x3); // get pseudorandom offset
    SmbSetY (Engine, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, PRandomRange + SmbGetY (Engine))); // get value using pseudorandom offset
    SmbWriteByteRaw (Engine, EnemyFrameTimer + SmbGetX (Engine), SmbGetA (Engine)); // set for timer here

SkipToFB: // jump to execute flames code
    goto ChkFireB;

MakeBJump: // if timer not yet about to expire, SmbCompare (Engine, SmbGetA (Engine), 0x01);
    if (!Engine->z)
        goto ChkFireB; // skip ahead to next part
    SmbDecMem (Engine, Enemy_Y_Position + SmbGetX (Engine)); // otherwise decrement vertical coordinate
    JSR (Engine, InitVStf, 358); // initialize movement amount
    SmbSetA (Engine, 0xfe);
    SmbWriteByteRaw (Engine, Enemy_Y_Speed + SmbGetX (Engine), SmbGetA (Engine)); // set vertical speed to move bowser upwards

ChkFireB: // check world number here
    SmbSetA (Engine, SmbPeek (Engine, WorldNumber));
    SmbCompare (Engine, SmbGetA (Engine), World8); // world 8?
    if (Engine->z)
        goto SpawnFBr; // if so, execute this part here
    SmbCompare (Engine, SmbGetA (Engine), World6); // world 6-7?
    if (Engine->c)
        goto BowserGfxHandler; // if so, skip this part here

SpawnFBr: // check timer here
    SmbSetA (Engine, SmbPeek (Engine, BowserFireBreathTimer));
    if (!Engine->z)
        goto BowserGfxHandler; // if not expired yet, skip all of this
    SmbSetA (Engine, 0x20);
    SmbWriteByteRaw (Engine, BowserFireBreathTimer, SmbGetA (Engine)); // set timer here
    SmbSetA (Engine, SmbPeek (Engine, BowserBodyControls));
    SmbEorA (Engine, 0x80); // invert bowser's mouth bit to open
    SmbWriteByteRaw (Engine, BowserBodyControls, SmbGetA (Engine)); // and close bowser's mouth
    if (Engine->n)
        goto ChkFireB; // if bowser's mouth open, loop back
    JSR (Engine, SetFlameTimer, 359); // get timing for bowser's flame
    SmbSetY (Engine, SmbPeek (Engine, SecondaryHardMode));
    if (Engine->z)
        goto SetFBTmr; // if secondary hard mode flag not set, skip this
    Engine->c = 1;
    SmbSbcA (Engine, 0x10); // otherwise subtract from value in A

SetFBTmr: // set value as timer here
    SmbWriteByteRaw (Engine, BowserFireBreathTimer, SmbGetA (Engine));
    SmbSetA (Engine, BowserFlame); // put bowser's flame identifier
    SmbWriteByteRaw (Engine, EnemyFrenzyBuffer, SmbGetA (Engine)); // in enemy frenzy buffer

BowserGfxHandler:
    JSR (Engine, ProcessBowserHalf, 360); // do a sub here to process bowser's front
    SmbSetY (Engine, 0x10); // load default value here to position bowser's rear
    SmbSetA (Engine, SmbPeek (Engine, Enemy_MovingDir + SmbGetX (Engine))); // check moving direction
    SmbShrA (Engine, 1);
    if (!Engine->c)
        goto CopyFToR; // if moving left, use default
    SmbSetY (Engine, 0xf0); // otherwise load alternate positioning value here

CopyFToR: // move bowser's rear object position value to A
    SmbSetA (Engine, SmbGetY (Engine));
    Engine->c = 0;
    SmbAdcA (Engine, M(Enemy_X_Position + SmbGetX (Engine))); // add to bowser's front object horizontal coordinate
    SmbSetY (Engine, SmbPeek (Engine, DuplicateObj_Offset)); // get bowser's rear object offset
    SmbWriteByteRaw (Engine, Enemy_X_Position + SmbGetY (Engine), SmbGetA (Engine)); // store A as bowser's rear horizontal coordinate
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Y_Position + SmbGetX (Engine)));
    Engine->c = 0; // add eight pixels to bowser's front object
    SmbAdcA (Engine, 0x08); // vertical coordinate and store as vertical coordinate
    SmbWriteByteRaw (Engine, Enemy_Y_Position + SmbGetY (Engine), SmbGetA (Engine)); // for bowser's rear
    SmbSetA (Engine, SmbPeek (Engine, Enemy_State + SmbGetX (Engine)));
    SmbWriteByteRaw (Engine, Enemy_State + SmbGetY (Engine), SmbGetA (Engine)); // copy enemy state directly from front to rear
    SmbSetA (Engine, SmbPeek (Engine, Enemy_MovingDir + SmbGetX (Engine)));
    SmbWriteByteRaw (Engine, Enemy_MovingDir + SmbGetY (Engine), SmbGetA (Engine)); // copy moving direction also
    SmbSetA (Engine, SmbPeek (Engine, ObjectOffset)); // save enemy object offset of front to stack
    SmbPha (Engine);
    SmbSetX (Engine, SmbPeek (Engine, DuplicateObj_Offset)); // put enemy object offset of rear as current
    SmbWriteByteRaw (Engine, ObjectOffset, SmbGetX (Engine));
    SmbSetA (Engine, Bowser); // set bowser's enemy identifier
    SmbWriteByteRaw (Engine, Enemy_ID + SmbGetX (Engine), SmbGetA (Engine)); // store in bowser's rear object
    JSR (Engine, ProcessBowserHalf, 361); // do a sub here to process bowser's rear
    SmbPla (Engine);
    SmbWriteByteRaw (Engine, ObjectOffset, SmbGetA (Engine)); // get original enemy object offset
    SmbSetX (Engine, SmbGetA (Engine));
    SmbSetA (Engine, 0x00); // nullify bowser's front/rear graphics flag
    SmbWriteByteRaw (Engine, BowserGfxFlag, SmbGetA (Engine));

ExBGfxH: // leave!
    goto Return;

//------------------------------------------------------------------------

ProcessBowserHalf:
    SmbIncMem (Engine, BowserGfxFlag); // increment bowser's graphics flag, then run subroutines
    JSR (Engine, RunRetainerObj, 362); // to get offscreen bits, relative position and draw bowser (finally!)
    SmbSetA (Engine, SmbPeek (Engine, Enemy_State + SmbGetX (Engine)));
    if (!Engine->z)
        goto ExBGfxH; // if either enemy object not in normal state, branch to leave
    SmbSetA (Engine, 0x0a);
    SmbWriteByteRaw (Engine, Enemy_BoundBoxCtrl + SmbGetX (Engine), SmbGetA (Engine)); // set bounding box size control
    JSR (Engine, GetEnemyBoundBox, 363); // get bounding box coordinates
    goto PlayerEnemyCollision; // do player-to-enemy collision detection

SetFlameTimer:
    SmbSetY (Engine, SmbPeek (Engine, BowserFlameTimerCtrl)); // load counter as offset
    SmbIncMem (Engine, BowserFlameTimerCtrl); // increment
    SmbSetA (Engine, SmbPeek (Engine, BowserFlameTimerCtrl)); // mask out all but 3 LSB
    SmbAndA (Engine, 0x7); // to keep in range of 0-7
    SmbWriteByteRaw (Engine, BowserFlameTimerCtrl, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, FlameTimerData + SmbGetY (Engine))); // load value to be used then leave

ExFl:
    goto Return;

//------------------------------------------------------------------------

ProcBowserFlame:
    SmbSetA (Engine, SmbPeek (Engine, TimerControl)); // if master timer control flag set,
    if (!Engine->z)
        goto SetGfxF; // skip all of this
    SmbSetA (Engine, 0x40); // load default movement force
    SmbSetY (Engine, SmbPeek (Engine, SecondaryHardMode));
    if (Engine->z)
        goto SFlmX; // if secondary hard mode flag not set, use default
    SmbSetA (Engine, 0x60); // otherwise load alternate movement force to go faster

SFlmX: // store value here
    SmbWriteByteRaw (Engine, 0x00, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, Enemy_X_MoveForce + SmbGetX (Engine)));
    Engine->c = 1; // subtract value from movement force
    SmbSbcA (Engine, M(0x00));
    SmbWriteByteRaw (Engine, Enemy_X_MoveForce + SmbGetX (Engine), SmbGetA (Engine)); // save new value
    SmbSetA (Engine, SmbPeek (Engine, Enemy_X_Position + SmbGetX (Engine)));
    SmbSbcA (Engine, 0x01); // subtract one from horizontal position to move
    SmbWriteByteRaw (Engine, Enemy_X_Position + SmbGetX (Engine), SmbGetA (Engine)); // to the left
    SmbSetA (Engine, SmbPeek (Engine, Enemy_PageLoc + SmbGetX (Engine)));
    SmbSbcA (Engine, 0x00); // subtract borrow from page location
    SmbWriteByteRaw (Engine, Enemy_PageLoc + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetY (Engine, SmbPeek (Engine, BowserFlamePRandomOfs + SmbGetX (Engine))); // get some value here and use as offset
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Y_Position + SmbGetX (Engine))); // load vertical coordinate
    SmbCompare (Engine, SmbGetA (Engine), M(FlameYPosData + SmbGetY (Engine))); // compare against coordinate data using $0417,x as offset
    if (Engine->z)
        goto SetGfxF; // if equal, branch and do not modify coordinate
    Engine->c = 0;
    SmbAdcA (Engine, M(Enemy_Y_MoveForce + SmbGetX (Engine))); // otherwise add value here to coordinate and store
    SmbWriteByteRaw (Engine, Enemy_Y_Position + SmbGetX (Engine), SmbGetA (Engine)); // as new vertical coordinate

SetGfxF: // get new relative coordinates
    JSR (Engine, RelativeEnemyPosition, 364);
    SmbSetA (Engine, SmbPeek (Engine, Enemy_State + SmbGetX (Engine))); // if bowser's flame not in normal state,
    if (!Engine->z)
        goto ExFl; // branch to leave
    SmbSetA (Engine, 0x51); // otherwise, continue
    SmbWriteByteRaw (Engine, 0x00, SmbGetA (Engine)); // write first tile number
    SmbSetY (Engine, 0x02); // load attributes without vertical flip by default
    SmbSetA (Engine, SmbPeek (Engine, FrameCounter));
    SmbAndA (Engine, 0x2); // invert vertical flip bit every 2 frames
    if (Engine->z)
        goto FlmeAt; // if d1 not set, write default value
    SmbSetY (Engine, 0x82); // otherwise write value with vertical flip bit set

FlmeAt: // set bowser's flame sprite attributes here
    SmbWriteByteRaw (Engine, 0x01, SmbGetY (Engine));
    SmbSetY (Engine, SmbPeek (Engine, Enemy_SprDataOffset + SmbGetX (Engine))); // get OAM data offset
    SmbSetX (Engine, 0x00);

DrawFlameLoop:
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Rel_YPos)); // get Y relative coordinate of current enemy object
    SmbWriteByteRaw (Engine, Sprite_Y_Position + SmbGetY (Engine), SmbGetA (Engine)); // write into Y coordinate of OAM data
    SmbSetA (Engine, SmbPeek (Engine, 0x00));
    SmbWriteByteRaw (Engine, Sprite_Tilenumber + SmbGetY (Engine), SmbGetA (Engine)); // write current tile number into OAM data
    SmbIncMem (Engine, 0x00); // increment tile number to draw more bowser's flame
    SmbSetA (Engine, SmbPeek (Engine, 0x01));
    SmbWriteByteRaw (Engine, Sprite_Attributes + SmbGetY (Engine), SmbGetA (Engine)); // write saved attributes into OAM data
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Rel_XPos));
    SmbWriteByteRaw (Engine, Sprite_X_Position + SmbGetY (Engine), SmbGetA (Engine)); // write X relative coordinate of current enemy object
    Engine->c = 0;
    SmbAdcA (Engine, 0x08);
    SmbWriteByteRaw (Engine, Enemy_Rel_XPos, SmbGetA (Engine)); // then add eight to it and store
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbSetY (Engine, SmbGetY (Engine) + 1); // increment Y four times to move onto the next OAM
    SmbSetX (Engine, SmbGetX (Engine) + 1); // move onto the next OAM, and branch if three
    SmbCompare (Engine, SmbGetX (Engine), 0x03); // have not yet been done
    if (!Engine->c)
        goto DrawFlameLoop;
    SmbSetX (Engine, SmbPeek (Engine, ObjectOffset)); // reload original enemy offset
    JSR (Engine, GetEnemyOffscreenBits, 365); // get offscreen information
    SmbSetY (Engine, SmbPeek (Engine, Enemy_SprDataOffset + SmbGetX (Engine))); // get OAM data offset
    SmbSetA (Engine, SmbPeek (Engine, Enemy_OffscreenBits)); // get enemy object offscreen bits
    SmbShrA (Engine, 1); // move d0 to carry and result to stack
    SmbPha (Engine);
    if (!Engine->c)
        goto M3FOfs; // branch if carry not set
    SmbSetA (Engine, 0xf8); // otherwise move sprite offscreen, this part likely
    SmbWriteByteRaw (Engine, Sprite_Y_Position + 12 + SmbGetY (Engine), SmbGetA (Engine)); // residual since flame is only made of three sprites

M3FOfs: // get bits from stack
    SmbPla (Engine);
    SmbShrA (Engine, 1); // move d1 to carry and move bits back to stack
    SmbPha (Engine);
    if (!Engine->c)
        goto M2FOfs; // branch if carry not set again
    SmbSetA (Engine, 0xf8); // otherwise move third sprite offscreen
    SmbWriteByteRaw (Engine, Sprite_Y_Position + 8 + SmbGetY (Engine), SmbGetA (Engine));

M2FOfs: // get bits from stack again
    SmbPla (Engine);
    SmbShrA (Engine, 1); // move d2 to carry and move bits back to stack again
    SmbPha (Engine);
    if (!Engine->c)
        goto M1FOfs; // branch if carry not set yet again
    SmbSetA (Engine, 0xf8); // otherwise move second sprite offscreen
    SmbWriteByteRaw (Engine, Sprite_Y_Position + 4 + SmbGetY (Engine), SmbGetA (Engine));

M1FOfs: // get bits from stack one last time
    SmbPla (Engine);
    SmbShrA (Engine, 1); // move d3 to carry
    if (!Engine->c)
        goto ExFlmeD; // branch if carry not set one last time
    SmbSetA (Engine, 0xf8);
    SmbWriteByteRaw (Engine, Sprite_Y_Position + SmbGetY (Engine), SmbGetA (Engine)); // otherwise move first sprite offscreen

ExFlmeD: // leave
    goto Return;

//------------------------------------------------------------------------

RunFireworks:
    SmbDecMem (Engine, ExplosionTimerCounter + SmbGetX (Engine)); // decrement explosion timing counter here
    if (!Engine->z)
        goto SetupExpl; // if not expired, skip this part
    SmbSetA (Engine, 0x08);
    SmbWriteByteRaw (Engine, ExplosionTimerCounter + SmbGetX (Engine), SmbGetA (Engine)); // reset counter
    SmbIncMem (Engine, ExplosionGfxCounter + SmbGetX (Engine)); // increment explosion graphics counter
    SmbSetA (Engine, SmbPeek (Engine, ExplosionGfxCounter + SmbGetX (Engine)));
    SmbCompare (Engine, SmbGetA (Engine), 0x03); // check explosion graphics counter
    if (Engine->c)
        goto FireworksSoundScore; // if at a certain point, branch to kill this object

SetupExpl: // get relative coordinates of explosion
    JSR (Engine, RelativeEnemyPosition, 366);
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Rel_YPos)); // copy relative coordinates
    SmbWriteByteRaw (Engine, Fireball_Rel_YPos, SmbGetA (Engine)); // from the enemy object to the fireball object
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Rel_XPos)); // first vertical, then horizontal
    SmbWriteByteRaw (Engine, Fireball_Rel_XPos, SmbGetA (Engine));
    SmbSetY (Engine, SmbPeek (Engine, Enemy_SprDataOffset + SmbGetX (Engine))); // get OAM data offset
    SmbSetA (Engine, SmbPeek (Engine, ExplosionGfxCounter + SmbGetX (Engine))); // get explosion graphics counter
    JSR (Engine, DrawExplosion_Fireworks, 367); // do a sub to draw the explosion then leave
    goto Return;

//------------------------------------------------------------------------

FireworksSoundScore:
    SmbSetA (Engine, 0x00); // disable enemy buffer flag
    SmbWriteByteRaw (Engine, Enemy_Flag + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetA (Engine, Sfx_Blast); // play fireworks/gunfire sound
    SmbWriteByteRaw (Engine, Square2SoundQueue, SmbGetA (Engine));
    SmbSetA (Engine, 0x05); // set part of score modifier for 500 points
    SmbWriteByteRaw (Engine, DigitModifier + 4, SmbGetA (Engine));
    goto EndAreaPoints; // jump to award points accordingly then leave

RunStarFlagObj:
    SmbSetA (Engine, 0x00); // initialize enemy frenzy buffer
    SmbWriteByteRaw (Engine, EnemyFrenzyBuffer, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, StarFlagTaskControl)); // check star flag object task number here
    SmbCompare (Engine, SmbGetA (Engine), 0x05); // if greater than 5, branch to exit
    if (Engine->c)
        goto StarFlagExit;
    switch (SmbGetA (Engine))
    {
    case 0:
        goto StarFlagExit;
    case 1:
        goto GameTimerFireworks;
    case 2:
        goto AwardGameTimerPoints;
    case 3:
        goto RaiseFlagSetoffFWorks;
    case 4:
        goto DelayToAreaEnd;
    } // otherwise jump to appropriate sub

GameTimerFireworks:
    SmbSetY (Engine, 0x05); // set default state for star flag object
    SmbSetA (Engine, SmbPeek (Engine, GameTimerDisplay + 2)); // get game timer's last digit
    SmbCompare (Engine, SmbGetA (Engine), 0x01);
    if (Engine->z)
        goto SetFWC; // if last digit of game timer set to 1, skip ahead
    SmbSetY (Engine, 0x03); // otherwise load new value for state
    SmbCompare (Engine, SmbGetA (Engine), 0x03);
    if (Engine->z)
        goto SetFWC; // if last digit of game timer set to 3, skip ahead
    SmbSetY (Engine, 0x00); // otherwise load one more potential value for state
    SmbCompare (Engine, SmbGetA (Engine), 0x06);
    if (Engine->z)
        goto SetFWC; // if last digit of game timer set to 6, skip ahead
    SmbSetA (Engine, 0xff); // otherwise set value for no fireworks

SetFWC: // set fireworks counter here
    SmbWriteByteRaw (Engine, FireworksCounter, SmbGetA (Engine));
    SmbWriteByteRaw (Engine, Enemy_State + SmbGetX (Engine), SmbGetY (Engine)); // set whatever state we have in star flag object

IncrementSFTask1:
    SmbIncMem (Engine, StarFlagTaskControl); // increment star flag object task number

StarFlagExit:
    goto Return; // leave

//------------------------------------------------------------------------

AwardGameTimerPoints:
    SmbSetA (Engine, SmbPeek (Engine, GameTimerDisplay)); // check all game timer digits for any intervals left
    SmbOraA (Engine, M(GameTimerDisplay + 1));
    SmbOraA (Engine, M(GameTimerDisplay + 2));
    if (Engine->z)
        goto IncrementSFTask1; // if no time left on game timer at all, branch to next task
    SmbSetA (Engine, SmbPeek (Engine, FrameCounter));
    SmbAndA (Engine, 0x4); // check frame counter for d2 set (skip ahead
    if (Engine->z)
        goto NoTTick; // for four frames every four frames) branch if not set
    SmbSetA (Engine, Sfx_TimerTick);
    SmbWriteByteRaw (Engine, Square2SoundQueue, SmbGetA (Engine)); // load timer tick sound

NoTTick: // set offset here to subtract from game timer's last digit
    SmbSetY (Engine, 0x23);
    SmbSetA (Engine, 0xff); // set adder here to $ff, or -1, to subtract one
    SmbWriteByteRaw (Engine, DigitModifier + 5, SmbGetA (Engine)); // from the last digit of the game timer
    JSR (Engine, DigitsMathRoutine, 368); // subtract digit
    SmbSetA (Engine, 0x05); // set now to add 50 points
    SmbWriteByteRaw (Engine, DigitModifier + 5, SmbGetA (Engine)); // per game timer interval subtracted

EndAreaPoints:
    SmbSetY (Engine, 0x0b); // load offset for mario's score by default
    SmbSetA (Engine, SmbPeek (Engine, CurrentPlayer)); // check player on the screen
    if (Engine->z)
        goto ELPGive; // if mario, do not change
    SmbSetY (Engine, 0x11); // otherwise load offset for luigi's score

ELPGive: // award 50 points per game timer interval
    JSR (Engine, DigitsMathRoutine, 369);
    SmbSetA (Engine, SmbPeek (Engine, CurrentPlayer)); // get player on the screen (or 500 points per
    SmbShlA (Engine, 1); // fireworks explosion if branched here from there)
    SmbShlA (Engine, 1); // shift to high nybble
    SmbShlA (Engine, 1);
    SmbShlA (Engine, 1);
    SmbOraA (Engine, 0x4); // add four to set nybble for game timer
    goto UpdateNumber; // jump to print the new score and game timer

RaiseFlagSetoffFWorks:
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Y_Position + SmbGetX (Engine))); // check star flag's vertical position
    SmbCompare (Engine, SmbGetA (Engine), 0x72); // against preset value
    if (!Engine->c)
        goto SetoffF; // if star flag higher vertically, branch to other code
    SmbDecMem (Engine, Enemy_Y_Position + SmbGetX (Engine)); // otherwise, raise star flag by one pixel
    goto DrawStarFlag; // and skip this part here

SetoffF: // check fireworks counter
    SmbSetA (Engine, SmbPeek (Engine, FireworksCounter));
    if (Engine->z)
        goto DrawFlagSetTimer; // if no fireworks left to go off, skip this part
    if (Engine->n)
        goto DrawFlagSetTimer; // if no fireworks set to go off, skip this part
    SmbSetA (Engine, Fireworks);
    SmbWriteByteRaw (Engine, EnemyFrenzyBuffer, SmbGetA (Engine)); // otherwise set fireworks object in frenzy queue

DrawStarFlag:
    JSR (Engine, RelativeEnemyPosition, 370); // get relative coordinates of star flag
    SmbSetY (Engine, SmbPeek (Engine, Enemy_SprDataOffset + SmbGetX (Engine))); // get OAM data offset
    SmbSetX (Engine, 0x03); // do four sprites

DSFLoop: // get relative vertical coordinate
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Rel_YPos));
    Engine->c = 0;
    SmbAdcA (Engine, M(StarFlagYPosAdder + SmbGetX (Engine))); // add Y coordinate adder data
    SmbWriteByteRaw (Engine, Sprite_Y_Position + SmbGetY (Engine), SmbGetA (Engine)); // store as Y coordinate
    SmbSetA (Engine, SmbPeek (Engine, StarFlagTileData + SmbGetX (Engine))); // get tile number
    SmbWriteByteRaw (Engine, Sprite_Tilenumber + SmbGetY (Engine), SmbGetA (Engine)); // store as tile number
    SmbSetA (Engine, 0x22); // set palette and background priority bits
    SmbWriteByteRaw (Engine, Sprite_Attributes + SmbGetY (Engine), SmbGetA (Engine)); // store as attributes
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Rel_XPos)); // get relative horizontal coordinate
    Engine->c = 0;
    SmbAdcA (Engine, M(StarFlagXPosAdder + SmbGetX (Engine))); // add X coordinate adder data
    SmbWriteByteRaw (Engine, Sprite_X_Position + SmbGetY (Engine), SmbGetA (Engine)); // store as X coordinate
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbSetY (Engine, SmbGetY (Engine) + 1); // increment OAM data offset four bytes
    SmbSetY (Engine, SmbGetY (Engine) + 1); // for next sprite
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbSetX (Engine, SmbGetX (Engine) - 1); // move onto next sprite
    if (!Engine->n)
        goto DSFLoop; // do this until all sprites are done
    SmbSetX (Engine, SmbPeek (Engine, ObjectOffset)); // get enemy object offset and leave
    goto Return;

//------------------------------------------------------------------------

DrawFlagSetTimer:
    JSR (Engine, DrawStarFlag, 371); // do sub to draw star flag
    SmbSetA (Engine, 0x06);
    SmbWriteByteRaw (Engine, EnemyIntervalTimer + SmbGetX (Engine), SmbGetA (Engine)); // set interval timer here

IncrementSFTask2:
    SmbIncMem (Engine, StarFlagTaskControl); // move onto next task
    goto Return;

//------------------------------------------------------------------------

DelayToAreaEnd:
    JSR (Engine, DrawStarFlag, 372); // do sub to draw star flag
    SmbSetA (Engine, SmbPeek (Engine, EnemyIntervalTimer + SmbGetX (Engine))); // if interval timer set in previous task
    if (!Engine->z)
        goto StarFlagExit2; // not yet expired, branch to leave
    SmbSetA (Engine, SmbPeek (Engine, EventMusicBuffer)); // if event music buffer empty,
    if (Engine->z)
        goto IncrementSFTask2; // branch to increment task

StarFlagExit2:
    goto Return; // otherwise leave

//------------------------------------------------------------------------

MovePiranhaPlant:
    SmbSetA (Engine, SmbPeek (Engine, Enemy_State + SmbGetX (Engine))); // check enemy state
    if (!Engine->z)
        goto PutinPipe; // if set at all, branch to leave
    SmbSetA (Engine, SmbPeek (Engine, EnemyFrameTimer + SmbGetX (Engine))); // check enemy's timer here
    if (!Engine->z)
        goto PutinPipe; // branch to end if not yet expired
    SmbSetA (Engine, SmbPeek (Engine, PiranhaPlant_MoveFlag + SmbGetX (Engine))); // check movement flag
    if (!Engine->z)
        goto SetupToMovePPlant; // if moving, skip to part ahead
    SmbSetA (Engine, SmbPeek (Engine, PiranhaPlant_Y_Speed + SmbGetX (Engine))); // if currently rising, branch 
    if (Engine->n)
        goto ReversePlantSpeed; // to move enemy upwards out of pipe
    JSR (Engine, PlayerEnemyDiff, 373); // get horizontal difference between player and
    if (!Engine->n)
        goto ChkPlayerNearPipe; // piranha plant, and branch if enemy to right of player
    SmbSetA (Engine, SmbPeek (Engine, 0x00)); // otherwise get saved horizontal difference
    SmbEorA (Engine, 0xff);
    Engine->c = 0; // and change to two's compliment
    SmbAdcA (Engine, 0x01);
    SmbWriteByteRaw (Engine, 0x00, SmbGetA (Engine)); // save as new horizontal difference

ChkPlayerNearPipe:
    SmbSetA (Engine, SmbPeek (Engine, 0x00)); // get saved horizontal difference
    SmbCompare (Engine, SmbGetA (Engine), 0x21);
    if (!Engine->c)
        goto PutinPipe; // if player within a certain distance, branch to leave

ReversePlantSpeed:
    SmbSetA (Engine, SmbPeek (Engine, PiranhaPlant_Y_Speed + SmbGetX (Engine))); // get vertical speed
    SmbEorA (Engine, 0xff);
    Engine->c = 0; // change to two's compliment
    SmbAdcA (Engine, 0x01);
    SmbWriteByteRaw (Engine, PiranhaPlant_Y_Speed + SmbGetX (Engine), SmbGetA (Engine)); // save as new vertical speed
    SmbIncMem (Engine, PiranhaPlant_MoveFlag + SmbGetX (Engine)); // increment to set movement flag

SetupToMovePPlant:
    SmbSetA (Engine, SmbPeek (Engine, PiranhaPlantDownYPos + SmbGetX (Engine))); // get original vertical coordinate (lowest point)
    SmbSetY (Engine, SmbPeek (Engine, PiranhaPlant_Y_Speed + SmbGetX (Engine))); // get vertical speed
    if (!Engine->n)
        goto RiseFallPiranhaPlant; // branch if moving downwards
    SmbSetA (Engine, SmbPeek (Engine, PiranhaPlantUpYPos + SmbGetX (Engine))); // otherwise get other vertical coordinate (highest point)

RiseFallPiranhaPlant:
    SmbWriteByteRaw (Engine, 0x00, SmbGetA (Engine)); // save vertical coordinate here
    SmbSetA (Engine, SmbPeek (Engine, FrameCounter)); // get frame counter
    SmbShrA (Engine, 1);
    if (!Engine->c)
        goto PutinPipe; // branch to leave if d0 set (execute code every other frame)
    SmbSetA (Engine, SmbPeek (Engine, TimerControl)); // get master timer control
    if (!Engine->z)
        goto PutinPipe; // branch to leave if set (likely not necessary)
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Y_Position + SmbGetX (Engine))); // get current vertical coordinate
    Engine->c = 0;
    SmbAdcA (Engine, M(PiranhaPlant_Y_Speed + SmbGetX (Engine))); // add vertical speed to move up or down
    SmbWriteByteRaw (Engine, Enemy_Y_Position + SmbGetX (Engine), SmbGetA (Engine)); // save as new vertical coordinate
    SmbCompare (Engine, SmbGetA (Engine), M(0x00)); // compare against low or high coordinate
    if (!Engine->z)
        goto PutinPipe; // branch to leave if not yet reached
    SmbSetA (Engine, 0x00);
    SmbWriteByteRaw (Engine, PiranhaPlant_MoveFlag + SmbGetX (Engine), SmbGetA (Engine)); // otherwise clear movement flag
    SmbSetA (Engine, 0x40);
    SmbWriteByteRaw (Engine, EnemyFrameTimer + SmbGetX (Engine), SmbGetA (Engine)); // set timer to delay piranha plant movement

PutinPipe:
    SmbSetA (Engine, 0x20); // set background priority bit in sprite
    SmbWriteByteRaw (Engine, Enemy_SprAttrib + SmbGetX (Engine), SmbGetA (Engine)); // attributes to give illusion of being inside pipe
    goto Return; // then leave

//------------------------------------------------------------------------

FirebarSpin:
    SmbWriteByteRaw (Engine, 0x07, SmbGetA (Engine)); // save spinning speed here
    SmbSetA (Engine, SmbPeek (Engine, FirebarSpinDirection + SmbGetX (Engine))); // check spinning direction
    if (!Engine->z)
        goto SpinCounterClockwise; // if moving counter-clockwise, branch to other part
    SmbSetY (Engine, 0x18); // possibly residual ldy
    SmbSetA (Engine, SmbPeek (Engine, FirebarSpinState_Low + SmbGetX (Engine)));
    Engine->c = 0; // add spinning speed to what would normally be
    SmbAdcA (Engine, M(0x07)); // the horizontal speed
    SmbWriteByteRaw (Engine, FirebarSpinState_Low + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, FirebarSpinState_High + SmbGetX (Engine))); // add carry to what would normally be the vertical speed
    SmbAdcA (Engine, 0x00);
    goto Return;

//------------------------------------------------------------------------

SpinCounterClockwise:
    SmbSetY (Engine, 0x08); // possibly residual ldy
    SmbSetA (Engine, SmbPeek (Engine, FirebarSpinState_Low + SmbGetX (Engine)));
    Engine->c = 1; // subtract spinning speed to what would normally be
    SmbSbcA (Engine, M(0x07)); // the horizontal speed
    SmbWriteByteRaw (Engine, FirebarSpinState_Low + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, FirebarSpinState_High + SmbGetX (Engine))); // add carry to what would normally be the vertical speed
    SmbSbcA (Engine, 0x00);
    goto Return;

//------------------------------------------------------------------------

BalancePlatform:
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Y_HighPos + SmbGetX (Engine))); // check high byte of vertical position
    SmbCompare (Engine, SmbGetA (Engine), 0x03);
    if (!Engine->z)
        goto DoBPl;
    goto EraseEnemyObject; // if far below screen, kill the object

DoBPl: // get object's state (set to $ff or other platform offset)
    SmbSetA (Engine, SmbPeek (Engine, Enemy_State + SmbGetX (Engine)));
    if (!Engine->n)
        goto CheckBalPlatform; // if doing other balance platform, branch to leave
    goto Return;

//------------------------------------------------------------------------

CheckBalPlatform:
    SmbSetY (Engine, SmbGetA (Engine)); // save offset from state as Y
    SmbSetA (Engine, SmbPeek (Engine, PlatformCollisionFlag + SmbGetX (Engine))); // get collision flag of platform
    SmbWriteByteRaw (Engine, 0x00, SmbGetA (Engine)); // store here
    SmbSetA (Engine, SmbPeek (Engine, Enemy_MovingDir + SmbGetX (Engine))); // get moving direction
    if (Engine->z)
        goto ChkForFall;
    goto PlatformFall; // if set, jump here

ChkForFall:
    SmbSetA (Engine, 0x2d); // check if platform is above a certain point
    SmbCompare (Engine, SmbGetA (Engine), M(Enemy_Y_Position + SmbGetX (Engine)));
    if (!Engine->c)
        goto ChkOtherForFall; // if not, branch elsewhere
    SmbCompare (Engine, SmbGetY (Engine), M(0x00)); // if collision flag is set to same value as
    if (Engine->z)
        goto MakePlatformFall; // enemy state, branch to make platforms fall
    Engine->c = 0;
    SmbAdcA (Engine, 0x02); // otherwise add 2 pixels to vertical position
    SmbWriteByteRaw (Engine, Enemy_Y_Position + SmbGetX (Engine), SmbGetA (Engine)); // of current platform and branch elsewhere
    goto StopPlatforms; // to make platforms stop

MakePlatformFall:
    goto InitPlatformFall; // make platforms fall

ChkOtherForFall:
    SmbCompare (Engine, SmbGetA (Engine), M(Enemy_Y_Position + SmbGetY (Engine))); // check if other platform is above a certain point
    if (!Engine->c)
        goto ChkToMoveBalPlat; // if not, branch elsewhere
    SmbCompare (Engine, SmbGetX (Engine), M(0x00)); // if collision flag is set to same value as
    if (Engine->z)
        goto MakePlatformFall; // enemy state, branch to make platforms fall
    Engine->c = 0;
    SmbAdcA (Engine, 0x02); // otherwise add 2 pixels to vertical position
    SmbWriteByteRaw (Engine, Enemy_Y_Position + SmbGetY (Engine), SmbGetA (Engine)); // of other platform and branch elsewhere
    goto StopPlatforms; // jump to stop movement and do not return

ChkToMoveBalPlat:
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Y_Position + SmbGetX (Engine))); // save vertical position to stack
    SmbPha (Engine);
    SmbSetA (Engine, SmbPeek (Engine, PlatformCollisionFlag + SmbGetX (Engine))); // get collision flag
    if (!Engine->n)
        goto ColFlg; // branch if collision
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Y_MoveForce + SmbGetX (Engine)));
    Engine->c = 0; // add $05 to contents of moveforce, whatever they be
    SmbAdcA (Engine, 0x05);
    SmbWriteByteRaw (Engine, 0x00, SmbGetA (Engine)); // store here
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Y_Speed + SmbGetX (Engine)));
    SmbAdcA (Engine, 0x00); // add carry to vertical speed
    if (Engine->n)
        goto PlatDn; // branch if moving downwards
    if (!Engine->z)
        goto PlatUp; // branch elsewhere if moving upwards
    SmbSetA (Engine, SmbPeek (Engine, 0x00));
    SmbCompare (Engine, SmbGetA (Engine), 0x0b); // check if there's still a little force left
    if (!Engine->c)
        goto PlatSt; // if not enough, branch to stop movement
    if (Engine->c)
        goto PlatUp; // otherwise keep branch to move upwards

ColFlg: // if collision flag matches
    SmbCompare (Engine, SmbGetA (Engine), M(ObjectOffset));
    if (Engine->z)
        goto PlatDn; // current enemy object offset, branch

PlatUp: // do a sub to move upwards
    JSR (Engine, MovePlatformUp, 374);
    goto DoOtherPlatform; // jump ahead to remaining code

PlatSt: // do a sub to stop movement
    JSR (Engine, StopPlatforms, 375);
    goto DoOtherPlatform; // jump ahead to remaining code

PlatDn: // do a sub to move downwards
    JSR (Engine, MovePlatformDown, 376);

DoOtherPlatform:
    SmbSetY (Engine, SmbPeek (Engine, Enemy_State + SmbGetX (Engine))); // get offset of other platform
    SmbPla (Engine); // get old vertical coordinate from stack
    Engine->c = 1;
    SmbSbcA (Engine, M(Enemy_Y_Position + SmbGetX (Engine))); // get difference of old vs. new coordinate
    Engine->c = 0;
    SmbAdcA (Engine, M(Enemy_Y_Position + SmbGetY (Engine))); // add difference to vertical coordinate of other
    SmbWriteByteRaw (Engine, Enemy_Y_Position + SmbGetY (Engine), SmbGetA (Engine)); // platform to move it in the opposite direction
    SmbSetA (Engine, SmbPeek (Engine, PlatformCollisionFlag + SmbGetX (Engine))); // if no collision, skip this part here
    if (Engine->n)
        goto DrawEraseRope;
    SmbSetX (Engine, SmbGetA (Engine)); // put offset which collision occurred here
    JSR (Engine, PositionPlayerOnVPlat, 377); // and use it to position player accordingly

DrawEraseRope:
    SmbSetY (Engine, SmbPeek (Engine, ObjectOffset)); // get enemy object offset
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Y_Speed + SmbGetY (Engine))); // check to see if current platform is
    SmbOraA (Engine, M(Enemy_Y_MoveForce + SmbGetY (Engine))); // moving at all
    if (Engine->z)
        goto ExitRp; // if not, skip all of this and branch to leave
    SmbSetX (Engine, SmbPeek (Engine, VRAM_Buffer1_Offset)); // get vram buffer offset
    SmbCompare (Engine, SmbGetX (Engine), 0x20); // if offset beyond a certain point, go ahead
    if (Engine->c)
        goto ExitRp; // and skip this, branch to leave
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Y_Speed + SmbGetY (Engine)));
    SmbPha (Engine); // save two copies of vertical speed to stack
    SmbPha (Engine);
    JSR (Engine, SetupPlatformRope, 378); // do a sub to figure out where to put new bg tiles
    SmbSetA (Engine, SmbPeek (Engine, 0x01)); // write name table address to vram buffer
    SmbWriteByteRaw (Engine, VRAM_Buffer1 + SmbGetX (Engine), SmbGetA (Engine)); // first the high byte, then the low
    SmbSetA (Engine, SmbPeek (Engine, 0x00));
    SmbWriteByteRaw (Engine, VRAM_Buffer1 + 1 + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetA (Engine, 0x02); // set length for 2 bytes
    SmbWriteByteRaw (Engine, VRAM_Buffer1 + 2 + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Y_Speed + SmbGetY (Engine))); // if platform moving upwards, branch 
    if (Engine->n)
        goto EraseR1; // to do something else
    SmbSetA (Engine, 0xa2);
    SmbWriteByteRaw (Engine, VRAM_Buffer1 + 3 + SmbGetX (Engine), SmbGetA (Engine)); // otherwise put tile numbers for left
    SmbSetA (Engine, 0xa3); // and right sides of rope in vram buffer
    SmbWriteByteRaw (Engine, VRAM_Buffer1 + 4 + SmbGetX (Engine), SmbGetA (Engine));
    goto OtherRope; // jump to skip this part

EraseR1: // put blank tiles in vram buffer
    SmbSetA (Engine, 0x24);
    SmbWriteByteRaw (Engine, VRAM_Buffer1 + 3 + SmbGetX (Engine), SmbGetA (Engine)); // to erase rope
    SmbWriteByteRaw (Engine, VRAM_Buffer1 + 4 + SmbGetX (Engine), SmbGetA (Engine));

OtherRope:
    SmbSetA (Engine, SmbPeek (Engine, Enemy_State + SmbGetY (Engine))); // get offset of other platform from state
    SmbSetY (Engine, SmbGetA (Engine)); // use as Y here
    SmbPla (Engine); // pull second copy of vertical speed from stack
    SmbEorA (Engine, 0xff); // invert bits to reverse speed
    JSR (Engine, SetupPlatformRope, 379); // do sub again to figure out where to put bg tiles  
    SmbSetA (Engine, SmbPeek (Engine, 0x01)); // write name table address to vram buffer
    SmbWriteByteRaw (Engine, VRAM_Buffer1 + 5 + SmbGetX (Engine), SmbGetA (Engine)); // this time we're doing putting tiles for
    SmbSetA (Engine, SmbPeek (Engine, 0x00)); // the other platform
    SmbWriteByteRaw (Engine, VRAM_Buffer1 + 6 + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetA (Engine, 0x02);
    SmbWriteByteRaw (Engine, VRAM_Buffer1 + 7 + SmbGetX (Engine), SmbGetA (Engine)); // set length again for 2 bytes
    SmbPla (Engine); // pull first copy of vertical speed from stack
    if (!Engine->n)
        goto EraseR2; // if moving upwards (note inversion earlier), skip this
    SmbSetA (Engine, 0xa2);
    SmbWriteByteRaw (Engine, VRAM_Buffer1 + 8 + SmbGetX (Engine), SmbGetA (Engine)); // otherwise put tile numbers for left
    SmbSetA (Engine, 0xa3); // and right sides of rope in vram
    SmbWriteByteRaw (Engine, VRAM_Buffer1 + 9 + SmbGetX (Engine), SmbGetA (Engine)); // transfer buffer
    goto EndRp; // jump to skip this part

EraseR2: // put blank tiles in vram buffer
    SmbSetA (Engine, 0x24);
    SmbWriteByteRaw (Engine, VRAM_Buffer1 + 8 + SmbGetX (Engine), SmbGetA (Engine)); // to erase rope
    SmbWriteByteRaw (Engine, VRAM_Buffer1 + 9 + SmbGetX (Engine), SmbGetA (Engine));

EndRp: // put null terminator at the end
    SmbSetA (Engine, 0x00);
    SmbWriteByteRaw (Engine, VRAM_Buffer1 + 10 + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, VRAM_Buffer1_Offset)); // add ten bytes to the vram buffer offset
    Engine->c = 0; // and store
    SmbAdcA (Engine, 10);
    SmbWriteByteRaw (Engine, VRAM_Buffer1_Offset, SmbGetA (Engine));

ExitRp: // get enemy object buffer offset and leave
    SmbSetX (Engine, SmbPeek (Engine, ObjectOffset));
    goto Return;

//------------------------------------------------------------------------

SetupPlatformRope:
    SmbPha (Engine); // save second/third copy to stack
    SmbSetA (Engine, SmbPeek (Engine, Enemy_X_Position + SmbGetY (Engine))); // get horizontal coordinate
    Engine->c = 0;
    SmbAdcA (Engine, 0x08); // add eight pixels
    SmbSetX (Engine, SmbPeek (Engine, SecondaryHardMode)); // if secondary hard mode flag set,
    if (!Engine->z)
        goto GetLRp; // use coordinate as-is
    Engine->c = 0;
    SmbAdcA (Engine, 0x10); // otherwise add sixteen more pixels

GetLRp: // save modified horizontal coordinate to stack
    SmbPha (Engine);
    SmbSetA (Engine, SmbPeek (Engine, Enemy_PageLoc + SmbGetY (Engine)));
    SmbAdcA (Engine, 0x00); // add carry to page location
    SmbWriteByteRaw (Engine, 0x02, SmbGetA (Engine)); // and save here
    SmbPla (Engine); // pull modified horizontal coordinate
    SmbAndA (Engine, 0xf0); // from the stack, mask out low nybble
    SmbShrA (Engine, 1); // and shift three bits to the right
    SmbShrA (Engine, 1);
    SmbShrA (Engine, 1);
    SmbWriteByteRaw (Engine, 0x00, SmbGetA (Engine)); // store result here as part of name table low byte
    SmbSetX (Engine, SmbPeek (Engine, Enemy_Y_Position + SmbGetY (Engine))); // get vertical coordinate
    SmbPla (Engine); // get second/third copy of vertical speed from stack
    if (!Engine->n)
        goto GetHRp; // skip this part if moving downwards or not at all
    SmbSetA (Engine, SmbGetX (Engine));
    Engine->c = 0;
    SmbAdcA (Engine, 0x08); // add eight to vertical coordinate and
    SmbSetX (Engine, SmbGetA (Engine)); // save as X

GetHRp: // move vertical coordinate to A
    SmbSetA (Engine, SmbGetX (Engine));
    SmbSetX (Engine, SmbPeek (Engine, VRAM_Buffer1_Offset)); // get vram buffer offset
    SmbShlA (Engine, 1);
    SmbRolA (Engine); // rotate d7 to d0 and d6 into carry
    SmbPha (Engine); // save modified vertical coordinate to stack
    SmbRolA (Engine); // rotate carry to d0, thus d7 and d6 are at 2 LSB
    SmbAndA (Engine, 0x3); // mask out all bits but d7 and d6, then set
    SmbOraA (Engine, 0x20); // d5 to get appropriate high byte of name table
    SmbWriteByteRaw (Engine, 0x01, SmbGetA (Engine)); // address, then store
    SmbSetA (Engine, SmbPeek (Engine, 0x02)); // get saved page location from earlier
    SmbAndA (Engine, 0x01); // mask out all but LSB
    SmbShlA (Engine, 1);
    SmbShlA (Engine, 1); // shift twice to the left and save with the
    SmbOraA (Engine, M(0x01)); // rest of the bits of the high byte, to get
    SmbWriteByteRaw (Engine, 0x01, SmbGetA (Engine)); // the proper name table and the right place on it
    SmbPla (Engine); // get modified vertical coordinate from stack
    SmbAndA (Engine, 0xe0); // mask out low nybble and LSB of high nybble
    Engine->c = 0;
    SmbAdcA (Engine, M(0x00)); // add to horizontal part saved here
    SmbWriteByteRaw (Engine, 0x00, SmbGetA (Engine)); // save as name table low byte
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Y_Position + SmbGetY (Engine)));
    SmbCompare (Engine, SmbGetA (Engine), 0xe8); // if vertical position not below the
    if (!Engine->c)
        goto ExPRp; // bottom of the screen, we're done, branch to leave
    SmbSetA (Engine, SmbPeek (Engine, 0x00));
    SmbAndA (Engine, 0xbf); // mask out d6 of low byte of name table address
    SmbWriteByteRaw (Engine, 0x00, SmbGetA (Engine));

ExPRp: // leave!
    goto Return;

//------------------------------------------------------------------------

InitPlatformFall:
    SmbSetA (Engine, SmbGetY (Engine)); // move offset of other platform from Y to X
    SmbSetX (Engine, SmbGetA (Engine));
    JSR (Engine, GetEnemyOffscreenBits, 380); // get offscreen bits
    SmbSetA (Engine, 0x06);
    JSR (Engine, SetupFloateyNumber, 381); // award 1000 points to player
    SmbSetA (Engine, SmbPeek (Engine, Player_Rel_XPos));
    SmbWriteByteRaw (Engine, FloateyNum_X_Pos + SmbGetX (Engine), SmbGetA (Engine)); // put floatey number coordinates where player is
    SmbSetA (Engine, SmbPeek (Engine, Player_Y_Position));
    SmbWriteByteRaw (Engine, FloateyNum_Y_Pos + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetA (Engine, 0x01); // set moving direction as flag for
    SmbWriteByteRaw (Engine, Enemy_MovingDir + SmbGetX (Engine), SmbGetA (Engine)); // falling platforms

StopPlatforms:
    JSR (Engine, InitVStf, 382); // initialize vertical speed and low byte
    SmbWriteByteRaw (Engine, Enemy_Y_Speed + SmbGetY (Engine), SmbGetA (Engine)); // for both platforms and leave
    SmbWriteByteRaw (Engine, Enemy_Y_MoveForce + SmbGetY (Engine), SmbGetA (Engine));
    goto Return;

//------------------------------------------------------------------------

PlatformFall:
    SmbSetA (Engine, SmbGetY (Engine)); // save offset for other platform to stack
    SmbPha (Engine);
    JSR (Engine, MoveFallingPlatform, 383); // make current platform fall
    SmbPla (Engine);
    SmbSetX (Engine, SmbGetA (Engine)); // pull offset from stack and save to X
    JSR (Engine, MoveFallingPlatform, 384); // make other platform fall
    SmbSetX (Engine, SmbPeek (Engine, ObjectOffset));
    SmbSetA (Engine, SmbPeek (Engine, PlatformCollisionFlag + SmbGetX (Engine))); // if player not standing on either platform,
    if (Engine->n)
        goto ExPF; // skip this part
    SmbSetX (Engine, SmbGetA (Engine)); // transfer collision flag offset as offset to X
    JSR (Engine, PositionPlayerOnVPlat, 385); // and position player appropriately

ExPF: // get enemy object buffer offset and leave
    SmbSetX (Engine, SmbPeek (Engine, ObjectOffset));
    goto Return;

//------------------------------------------------------------------------

YMovingPlatform:
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Y_Speed + SmbGetX (Engine))); // if platform moving up or down, skip ahead to
    SmbOraA (Engine, M(Enemy_Y_MoveForce + SmbGetX (Engine))); // check on other position
    if (!Engine->z)
        goto ChkYCenterPos;
    SmbWriteByteRaw (Engine, Enemy_YMF_Dummy + SmbGetX (Engine), SmbGetA (Engine)); // initialize dummy variable
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Y_Position + SmbGetX (Engine)));
    SmbCompare (Engine, SmbGetA (Engine), M(YPlatformTopYPos + SmbGetX (Engine))); // if current vertical position => top position, branch
    if (Engine->c)
        goto ChkYCenterPos; // ahead of all this
    SmbSetA (Engine, SmbPeek (Engine, FrameCounter));
    SmbAndA (Engine, 0x7); // check for every eighth frame
    if (!Engine->z)
        goto SkipIY;
    SmbIncMem (Engine, Enemy_Y_Position + SmbGetX (Engine)); // increase vertical position every eighth frame

SkipIY: // skip ahead to last part
    goto ChkYPCollision;

ChkYCenterPos:
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Y_Position + SmbGetX (Engine))); // if current vertical position < central position, branch
    SmbCompare (Engine, SmbGetA (Engine), M(YPlatformCenterYPos + SmbGetX (Engine))); // to slow ascent/move downwards
    if (!Engine->c)
        goto YMDown;
    JSR (Engine, MovePlatformUp, 386); // otherwise start slowing descent/moving upwards
    goto ChkYPCollision;

YMDown: // start slowing ascent/moving downwards
    JSR (Engine, MovePlatformDown, 387);

ChkYPCollision:
    SmbSetA (Engine, SmbPeek (Engine, PlatformCollisionFlag + SmbGetX (Engine))); // if collision flag not set here, branch
    if (Engine->n)
        goto ExYPl; // to leave
    JSR (Engine, PositionPlayerOnVPlat, 388); // otherwise position player appropriately

ExYPl: // leave
    goto Return;

//------------------------------------------------------------------------

XMovingPlatform:
    SmbSetA (Engine, 0x0e); // load preset maximum value for secondary counter
    JSR (Engine, XMoveCntr_Platform, 389); // do a sub to increment counters for movement
    JSR (Engine, MoveWithXMCntrs, 390); // do a sub to move platform accordingly, and return value
    SmbSetA (Engine, SmbPeek (Engine, PlatformCollisionFlag + SmbGetX (Engine))); // if no collision with player,
    if (Engine->n)
        goto ExXMP; // branch ahead to leave

PositionPlayerOnHPlat:
    SmbSetA (Engine, SmbPeek (Engine, Player_X_Position));
    Engine->c = 0; // add saved value from second subroutine to
    SmbAdcA (Engine, M(0x00)); // current player's position to position
    SmbWriteByteRaw (Engine, Player_X_Position, SmbGetA (Engine)); // player accordingly in horizontal position
    SmbSetA (Engine, SmbPeek (Engine, Player_PageLoc)); // get player's page location
    SmbSetY (Engine, SmbPeek (Engine, 0x00)); // check to see if saved value here is positive or negative
    if (Engine->n)
        goto PPHSubt; // if negative, branch to subtract
    SmbAdcA (Engine, 0x00); // otherwise add carry to page location
    goto SetPVar; // jump to skip subtraction

PPHSubt: // subtract borrow from page location
    SmbSbcA (Engine, 0x00);

SetPVar: // save result to player's page location
    SmbWriteByteRaw (Engine, Player_PageLoc, SmbGetA (Engine));
    SmbWriteByteRaw (Engine, Platform_X_Scroll, SmbGetY (Engine)); // put saved value from second sub here to be used later
    JSR (Engine, PositionPlayerOnVPlat, 391); // position player vertically and appropriately

ExXMP: // and we are done here
    goto Return;

//------------------------------------------------------------------------

DropPlatform:
    SmbSetA (Engine, SmbPeek (Engine, PlatformCollisionFlag + SmbGetX (Engine))); // if no collision between platform and player
    if (Engine->n)
        goto ExDPl; // occurred, just leave without moving anything
    JSR (Engine, MoveDropPlatform, 392); // otherwise do a sub to move platform down very quickly
    JSR (Engine, PositionPlayerOnVPlat, 393); // do a sub to position player appropriately

ExDPl: // leave
    goto Return;

//------------------------------------------------------------------------

RightPlatform:
    JSR (Engine, MoveEnemyHorizontally, 394); // move platform with current horizontal speed, if any
    SmbWriteByteRaw (Engine, 0x00, SmbGetA (Engine)); // store saved value here (residual code)
    SmbSetA (Engine, SmbPeek (Engine, PlatformCollisionFlag + SmbGetX (Engine))); // check collision flag, if no collision between player
    if (Engine->n)
        goto ExRPl; // and platform, branch ahead, leave speed unaltered
    SmbSetA (Engine, 0x10);
    SmbWriteByteRaw (Engine, Enemy_X_Speed + SmbGetX (Engine), SmbGetA (Engine)); // otherwise set new speed (gets moving if motionless)
    JSR (Engine, PositionPlayerOnHPlat, 395); // use saved value from earlier sub to position player

ExRPl: // then leave
    goto Return;

//------------------------------------------------------------------------

MoveLargeLiftPlat:
    JSR (Engine, MoveLiftPlatforms, 396); // execute common to all large and small lift platforms
    goto ChkYPCollision; // branch to position player correctly

MoveSmallPlatform:
    JSR (Engine, MoveLiftPlatforms, 397); // execute common to all large and small lift platforms
    goto ChkSmallPlatCollision; // branch to position player correctly

MoveLiftPlatforms:
    SmbSetA (Engine, SmbPeek (Engine, TimerControl)); // if master timer control set, skip all of this
    if (!Engine->z)
        goto ExLiftP; // and branch to leave
    SmbSetA (Engine, SmbPeek (Engine, Enemy_YMF_Dummy + SmbGetX (Engine)));
    Engine->c = 0; // add contents of movement amount to whatever's here
    SmbAdcA (Engine, M(Enemy_Y_MoveForce + SmbGetX (Engine)));
    SmbWriteByteRaw (Engine, Enemy_YMF_Dummy + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Y_Position + SmbGetX (Engine))); // add whatever vertical speed is set to current
    SmbAdcA (Engine, M(Enemy_Y_Speed + SmbGetX (Engine))); // vertical position plus carry to move up or down
    SmbWriteByteRaw (Engine, Enemy_Y_Position + SmbGetX (Engine), SmbGetA (Engine)); // and then leave
    goto Return;

//------------------------------------------------------------------------

ChkSmallPlatCollision:
    SmbSetA (Engine, SmbPeek (Engine, PlatformCollisionFlag + SmbGetX (Engine))); // get bounding box counter saved in collision flag
    if (Engine->z)
        goto ExLiftP; // if none found, leave player position alone
    JSR (Engine, PositionPlayerOnS_Plat, 398); // use to position player correctly

ExLiftP: // then leave
    goto Return;

//------------------------------------------------------------------------

OffscreenBoundsCheck:
    SmbSetA (Engine, SmbPeek (Engine, Enemy_ID + SmbGetX (Engine))); // check for cheep-cheep object
    SmbCompare (Engine, SmbGetA (Engine), FlyingCheepCheep); // branch to leave if found
    if (Engine->z)
        goto ExScrnBd;
    SmbSetA (Engine, SmbPeek (Engine, ScreenLeft_X_Pos)); // get horizontal coordinate for left side of screen
    SmbSetY (Engine, SmbPeek (Engine, Enemy_ID + SmbGetX (Engine)));
    SmbCompare (Engine, SmbGetY (Engine), HammerBro); // check for hammer bro object
    if (Engine->z)
        goto LimitB;
    SmbCompare (Engine, SmbGetY (Engine), PiranhaPlant); // check for piranha plant object
    if (!Engine->z)
        goto ExtendLB; // these two will be erased sooner than others if too far left

LimitB: // add 56 pixels to coordinate if hammer bro or piranha plant
    SmbAdcA (Engine, 0x38);

ExtendLB: // subtract 72 pixels regardless of enemy object
    SmbSbcA (Engine, 0x48);
    SmbWriteByteRaw (Engine, 0x01, SmbGetA (Engine)); // store result here
    SmbSetA (Engine, SmbPeek (Engine, ScreenLeft_PageLoc));
    SmbSbcA (Engine, 0x00); // subtract borrow from page location of left side
    SmbWriteByteRaw (Engine, 0x00, SmbGetA (Engine)); // store result here
    SmbSetA (Engine, SmbPeek (Engine, ScreenRight_X_Pos)); // add 72 pixels to the right side horizontal coordinate
    SmbAdcA (Engine, 0x48);
    SmbWriteByteRaw (Engine, 0x03, SmbGetA (Engine)); // store result here
    SmbSetA (Engine, SmbPeek (Engine, ScreenRight_PageLoc));
    SmbAdcA (Engine, 0x00); // then add the carry to the page location
    SmbWriteByteRaw (Engine, 0x02, SmbGetA (Engine)); // and store result here
    SmbSetA (Engine, SmbPeek (Engine, Enemy_X_Position + SmbGetX (Engine))); // compare horizontal coordinate of the enemy object
    SmbCompare (Engine, SmbGetA (Engine), M(0x01)); // to modified horizontal left edge coordinate to get carry
    SmbSetA (Engine, SmbPeek (Engine, Enemy_PageLoc + SmbGetX (Engine)));
    SmbSbcA (Engine, M(0x00)); // then subtract it from the page coordinate of the enemy object
    if (Engine->n)
        goto TooFar; // if enemy object is too far left, branch to erase it
    SmbSetA (Engine, SmbPeek (Engine, Enemy_X_Position + SmbGetX (Engine))); // compare horizontal coordinate of the enemy object
    SmbCompare (Engine, SmbGetA (Engine), M(0x03)); // to modified horizontal right edge coordinate to get carry
    SmbSetA (Engine, SmbPeek (Engine, Enemy_PageLoc + SmbGetX (Engine)));
    SmbSbcA (Engine, M(0x02)); // then subtract it from the page coordinate of the enemy object
    if (Engine->n)
        goto ExScrnBd; // if enemy object is on the screen, leave, do not erase enemy
    SmbSetA (Engine, SmbPeek (Engine, Enemy_State + SmbGetX (Engine))); // if at this point, enemy is offscreen to the right, so check
    SmbCompare (Engine, SmbGetA (Engine), HammerBro); // if in state used by spiny's egg, do not erase
    if (Engine->z)
        goto ExScrnBd;
    SmbCompare (Engine, SmbGetY (Engine), PiranhaPlant); // if piranha plant, do not erase
    if (Engine->z)
        goto ExScrnBd;
    SmbCompare (Engine, SmbGetY (Engine), FlagpoleFlagObject); // if flagpole flag, do not erase
    if (Engine->z)
        goto ExScrnBd;
    SmbCompare (Engine, SmbGetY (Engine), StarFlagObject); // if star flag, do not erase
    if (Engine->z)
        goto ExScrnBd;
    SmbCompare (Engine, SmbGetY (Engine), JumpspringObject); // if jumpspring, do not erase
    if (Engine->z)
        goto ExScrnBd; // erase all others too far to the right

TooFar: // erase object if necessary
    JSR (Engine, EraseEnemyObject, 399);

ExScrnBd: // leave
    goto Return;

//------------------------------------------------------------------------

FireballEnemyCollision:
    SmbSetA (Engine, SmbPeek (Engine, Fireball_State + SmbGetX (Engine))); // check to see if fireball state is set at all
    if (Engine->z)
        goto ExitFBallEnemy; // branch to leave if not
    SmbShlA (Engine, 1);
    if (Engine->c)
        goto ExitFBallEnemy; // branch to leave also if d7 in state is set
    SmbSetA (Engine, SmbPeek (Engine, FrameCounter));
    SmbShrA (Engine, 1); // get LSB of frame counter
    if (Engine->c)
        goto ExitFBallEnemy; // branch to leave if set (do routine every other frame)
    SmbSetA (Engine, SmbGetX (Engine));
    SmbShlA (Engine, 1); // multiply fireball offset by four
    SmbShlA (Engine, 1);
    Engine->c = 0;
    SmbAdcA (Engine, 0x1c); // then add $1c or 28 bytes to it
    SmbSetY (Engine, SmbGetA (Engine)); // to use fireball's bounding box coordinates 
    SmbSetX (Engine, 0x04);

FireballEnemyCDLoop:
    SmbWriteByteRaw (Engine, 0x01, SmbGetX (Engine)); // store enemy object offset here
    SmbSetA (Engine, SmbGetY (Engine));
    SmbPha (Engine); // push fireball offset to the stack
    SmbSetA (Engine, SmbPeek (Engine, Enemy_State + SmbGetX (Engine)));
    SmbAndA (Engine, 0x20); // check to see if d5 is set in enemy state
    if (!Engine->z)
        goto NoFToECol; // if so, skip to next enemy slot
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Flag + SmbGetX (Engine))); // check to see if buffer flag is set
    if (Engine->z)
        goto NoFToECol; // if not, skip to next enemy slot
    SmbSetA (Engine, SmbPeek (Engine, Enemy_ID + SmbGetX (Engine))); // check enemy identifier
    SmbCompare (Engine, SmbGetA (Engine), 0x24);
    if (!Engine->c)
        goto GoombaDie; // if < $24, branch to check further
    SmbCompare (Engine, SmbGetA (Engine), 0x2b);
    if (!Engine->c)
        goto NoFToECol; // if in range $24-$2a, skip to next enemy slot

GoombaDie: // check for goomba identifier
    SmbCompare (Engine, SmbGetA (Engine), Goomba);
    if (!Engine->z)
        goto NotGoomba; // if not found, continue with code
    SmbSetA (Engine, SmbPeek (Engine, Enemy_State + SmbGetX (Engine))); // otherwise check for defeated state
    SmbCompare (Engine, SmbGetA (Engine), 0x02); // if stomped or otherwise defeated,
    if (Engine->c)
        goto NoFToECol; // skip to next enemy slot

NotGoomba: // if any masked offscreen bits set,
    SmbSetA (Engine, SmbPeek (Engine, EnemyOffscrBitsMasked + SmbGetX (Engine)));
    if (!Engine->z)
        goto NoFToECol; // skip to next enemy slot
    SmbSetA (Engine, SmbGetX (Engine));
    SmbShlA (Engine, 1); // otherwise multiply enemy offset by four
    SmbShlA (Engine, 1);
    Engine->c = 0;
    SmbAdcA (Engine, 0x04); // add 4 bytes to it
    SmbSetX (Engine, SmbGetA (Engine)); // to use enemy's bounding box coordinates
    JSR (Engine, SprObjectCollisionCore, 400); // do fireball-to-enemy collision detection
    SmbSetX (Engine, SmbPeek (Engine, ObjectOffset)); // return fireball's original offset
    if (!Engine->c)
        goto NoFToECol; // if carry clear, no collision, thus do next enemy slot
    SmbSetA (Engine, 0x80);
    SmbWriteByteRaw (Engine, Fireball_State + SmbGetX (Engine), SmbGetA (Engine)); // set d7 in enemy state
    SmbSetX (Engine, SmbPeek (Engine, 0x01)); // get enemy offset
    JSR (Engine, HandleEnemyFBallCol, 401); // jump to handle fireball to enemy collision

NoFToECol: // pull fireball offset from stack
    SmbPla (Engine);
    SmbSetY (Engine, SmbGetA (Engine)); // put it in Y
    SmbSetX (Engine, SmbPeek (Engine, 0x01)); // get enemy object offset
    SmbSetX (Engine, SmbGetX (Engine) - 1); // decrement it
    if (!Engine->n)
        goto FireballEnemyCDLoop; // loop back until collision detection done on all enemies

ExitFBallEnemy:
    SmbSetX (Engine, SmbPeek (Engine, ObjectOffset)); // get original fireball offset and leave
    goto Return;

//------------------------------------------------------------------------

HandleEnemyFBallCol:
    JSR (Engine, RelativeEnemyPosition, 402); // get relative coordinate of enemy
    SmbSetX (Engine, SmbPeek (Engine, 0x01)); // get current enemy object offset
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Flag + SmbGetX (Engine))); // check buffer flag for d7 set
    if (!Engine->n)
        goto ChkBuzzyBeetle; // branch if not set to continue
    SmbAndA (Engine, 0xf); // otherwise mask out high nybble and
    SmbSetX (Engine, SmbGetA (Engine)); // use low nybble as enemy offset
    SmbSetA (Engine, SmbPeek (Engine, Enemy_ID + SmbGetX (Engine)));
    SmbCompare (Engine, SmbGetA (Engine), Bowser); // check enemy identifier for bowser
    if (Engine->z)
        goto HurtBowser; // branch if found
    SmbSetX (Engine, SmbPeek (Engine, 0x01)); // otherwise retrieve current enemy offset

ChkBuzzyBeetle:
    SmbSetA (Engine, SmbPeek (Engine, Enemy_ID + SmbGetX (Engine)));
    SmbCompare (Engine, SmbGetA (Engine), BuzzyBeetle); // check for buzzy beetle
    if (Engine->z)
        goto ExHCF; // branch if found to leave (buzzy beetles fireproof)
    SmbCompare (Engine, SmbGetA (Engine), Bowser); // check for bowser one more time (necessary if d7 of flag was clear)
    if (!Engine->z)
        goto ChkOtherEnemies; // if not found, branch to check other enemies

HurtBowser:
    SmbDecMem (Engine, BowserHitPoints); // decrement bowser's hit points
    if (!Engine->z)
        goto ExHCF; // if bowser still has hit points, branch to leave
    JSR (Engine, InitVStf, 403); // otherwise do sub to init vertical speed and movement force
    SmbWriteByteRaw (Engine, Enemy_X_Speed + SmbGetX (Engine), SmbGetA (Engine)); // initialize horizontal speed
    SmbWriteByteRaw (Engine, EnemyFrenzyBuffer, SmbGetA (Engine)); // init enemy frenzy buffer
    SmbSetA (Engine, 0xfe);
    SmbWriteByteRaw (Engine, Enemy_Y_Speed + SmbGetX (Engine), SmbGetA (Engine)); // set vertical speed to make defeated bowser jump a little
    SmbSetY (Engine, SmbPeek (Engine, WorldNumber)); // use world number as offset
    SmbSetA (Engine, SmbPeek (Engine, BowserIdentities + SmbGetY (Engine))); // get enemy identifier to replace bowser with
    SmbWriteByteRaw (Engine, Enemy_ID + SmbGetX (Engine), SmbGetA (Engine)); // set as new enemy identifier
    SmbSetA (Engine, 0x20); // set A to use starting value for state
    SmbCompare (Engine, SmbGetY (Engine), 0x03); // check to see if using offset of 3 or more
    if (Engine->c)
        goto SetDBSte; // branch if so
    SmbOraA (Engine, 0x03); // otherwise add 3 to enemy state

SetDBSte: // set defeated enemy state
    SmbWriteByteRaw (Engine, Enemy_State + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetA (Engine, Sfx_BowserFall);
    SmbWriteByteRaw (Engine, Square2SoundQueue, SmbGetA (Engine)); // load bowser defeat sound
    SmbSetX (Engine, SmbPeek (Engine, 0x01)); // get enemy offset
    SmbSetA (Engine, 0x09); // award 5000 points to player for defeating bowser
    if (!Engine->z)
        goto EnemySmackScore; // unconditional branch to award points

ChkOtherEnemies:
    SmbCompare (Engine, SmbGetA (Engine), BulletBill_FrenzyVar);
    if (Engine->z)
        goto ExHCF; // branch to leave if bullet bill (frenzy variant) 
    SmbCompare (Engine, SmbGetA (Engine), Podoboo);
    if (Engine->z)
        goto ExHCF; // branch to leave if podoboo
    SmbCompare (Engine, SmbGetA (Engine), 0x15);
    if (Engine->c)
        goto ExHCF; // branch to leave if identifier => $15

ShellOrBlockDefeat:
    SmbSetA (Engine, SmbPeek (Engine, Enemy_ID + SmbGetX (Engine))); // check for piranha plant
    SmbCompare (Engine, SmbGetA (Engine), PiranhaPlant);
    if (!Engine->z)
        goto StnE; // branch if not found
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Y_Position + SmbGetX (Engine)));
    SmbAdcA (Engine, 0x18); // add 24 pixels to enemy object's vertical position
    SmbWriteByteRaw (Engine, Enemy_Y_Position + SmbGetX (Engine), SmbGetA (Engine));

StnE: // do yet another sub
    JSR (Engine, ChkToStunEnemies, 404);
    SmbSetA (Engine, SmbPeek (Engine, Enemy_State + SmbGetX (Engine)));
    SmbAndA (Engine, 0x1f); // mask out 2 MSB of enemy object's state
    SmbOraA (Engine, 0x20); // set d5 to defeat enemy and save as new state
    SmbWriteByteRaw (Engine, Enemy_State + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetA (Engine, 0x02); // award 200 points by default
    SmbSetY (Engine, SmbPeek (Engine, Enemy_ID + SmbGetX (Engine))); // check for hammer bro
    SmbCompare (Engine, SmbGetY (Engine), HammerBro);
    if (!Engine->z)
        goto GoombaPoints; // branch if not found
    SmbSetA (Engine, 0x06); // award 1000 points for hammer bro

GoombaPoints:
    SmbCompare (Engine, SmbGetY (Engine), Goomba); // check for goomba
    if (!Engine->z)
        goto EnemySmackScore; // branch if not found
    SmbSetA (Engine, 0x01); // award 100 points for goomba

EnemySmackScore:
    JSR (Engine, SetupFloateyNumber, 405); // update necessary score variables
    SmbSetA (Engine, Sfx_EnemySmack); // play smack enemy sound
    SmbWriteByteRaw (Engine, Square1SoundQueue, SmbGetA (Engine));

ExHCF: // and now let's leave
    goto Return;

//------------------------------------------------------------------------

PlayerHammerCollision:
    SmbSetA (Engine, SmbPeek (Engine, FrameCounter)); // get frame counter
    SmbShrA (Engine, 1); // shift d0 into carry
    if (!Engine->c)
        goto ExPHC; // branch to leave if d0 not set to execute every other frame
    SmbSetA (Engine, SmbPeek (Engine, TimerControl)); // if either master timer control
    SmbOraA (Engine, M(Misc_OffscreenBits)); // or any offscreen bits for hammer are set,
    if (!Engine->z)
        goto ExPHC; // branch to leave
    SmbSetA (Engine, SmbGetX (Engine));
    SmbShlA (Engine, 1); // multiply misc object offset by four
    SmbShlA (Engine, 1);
    Engine->c = 0;
    SmbAdcA (Engine, 0x24); // add 36 or $24 bytes to get proper offset
    SmbSetY (Engine, SmbGetA (Engine)); // for misc object bounding box coordinates
    JSR (Engine, PlayerCollisionCore, 406); // do player-to-hammer collision detection
    SmbSetX (Engine, SmbPeek (Engine, ObjectOffset)); // get misc object offset
    if (!Engine->c)
        goto ClHCol; // if no collision, then branch
    SmbSetA (Engine, SmbPeek (Engine, Misc_Collision_Flag + SmbGetX (Engine))); // otherwise read collision flag
    if (!Engine->z)
        goto ExPHC; // if collision flag already set, branch to leave
    SmbSetA (Engine, 0x01);
    SmbWriteByteRaw (Engine, Misc_Collision_Flag + SmbGetX (Engine), SmbGetA (Engine)); // otherwise set collision flag now
    SmbSetA (Engine, SmbPeek (Engine, Misc_X_Speed + SmbGetX (Engine)));
    SmbEorA (Engine, 0xff); // get two's compliment of
    Engine->c = 0; // hammer's horizontal speed
    SmbAdcA (Engine, 0x01);
    SmbWriteByteRaw (Engine, Misc_X_Speed + SmbGetX (Engine), SmbGetA (Engine)); // set to send hammer flying the opposite direction
    SmbSetA (Engine, SmbPeek (Engine, StarInvincibleTimer)); // if star mario invincibility timer set,
    if (!Engine->z)
        goto ExPHC; // branch to leave
    goto InjurePlayer; // otherwise jump to hurt player, do not return

ClHCol: // clear collision flag
    SmbSetA (Engine, 0x00);
    SmbWriteByteRaw (Engine, Misc_Collision_Flag + SmbGetX (Engine), SmbGetA (Engine));

ExPHC:
    goto Return;

//------------------------------------------------------------------------

HandlePowerUpCollision:
    JSR (Engine, EraseEnemyObject, 407); // erase the power-up object
    SmbSetA (Engine, 0x06);
    JSR (Engine, SetupFloateyNumber, 408); // award 1000 points to player by default
    SmbSetA (Engine, Sfx_PowerUpGrab);
    SmbWriteByteRaw (Engine, Square2SoundQueue, SmbGetA (Engine)); // play the power-up sound
    SmbSetA (Engine, SmbPeek (Engine, PowerUpType)); // check power-up type
    SmbCompare (Engine, SmbGetA (Engine), 0x02);
    if (!Engine->c)
        goto Shroom_Flower_PUp; // if mushroom or fire flower, branch
    SmbCompare (Engine, SmbGetA (Engine), 0x03);
    if (Engine->z)
        goto SetFor1Up; // if 1-up mushroom, branch
    SmbSetA (Engine, 0x23); // otherwise set star mario invincibility
    SmbWriteByteRaw (Engine, StarInvincibleTimer, SmbGetA (Engine)); // timer, and load the star mario music
    SmbSetA (Engine, StarPowerMusic); // into the area music queue, then leave
    SmbWriteByteRaw (Engine, AreaMusicQueue, SmbGetA (Engine));
    goto Return;

//------------------------------------------------------------------------

Shroom_Flower_PUp:
    SmbSetA (Engine, SmbPeek (Engine, PlayerStatus)); // if player status = small, branch
    if (Engine->z)
        goto UpToSuper;
    SmbCompare (Engine, SmbGetA (Engine), 0x01); // if player status not super, leave
    if (!Engine->z)
        goto NoPUp;
    SmbSetX (Engine, SmbPeek (Engine, ObjectOffset)); // get enemy offset, not necessary
    SmbSetA (Engine, 0x02); // set player status to fiery
    SmbWriteByteRaw (Engine, PlayerStatus, SmbGetA (Engine));
    JSR (Engine, GetPlayerColors, 409); // run sub to change colors of player
    SmbSetX (Engine, SmbPeek (Engine, ObjectOffset)); // get enemy offset again, and again not necessary
    SmbSetA (Engine, 0x0c); // set value to be used by subroutine tree (fiery)
    goto UpToFiery; // jump to set values accordingly

SetFor1Up:
    SmbSetA (Engine, 0x0b); // change 1000 points into 1-up instead
    SmbWriteByteRaw (Engine, FloateyNum_Control + SmbGetX (Engine), SmbGetA (Engine)); // and then leave
    goto Return;

//------------------------------------------------------------------------

UpToSuper:
    SmbSetA (Engine, 0x01); // set player status to super
    SmbWriteByteRaw (Engine, PlayerStatus, SmbGetA (Engine));
    SmbSetA (Engine, 0x09); // set value to be used by subroutine tree (super)

UpToFiery:
    SmbSetY (Engine, 0x00); // set value to be used as new player state
    JSR (Engine, SetPRout, 410); // set values to stop certain things in motion

NoPUp:
    goto Return;

//------------------------------------------------------------------------

PlayerEnemyCollision:
    SmbSetA (Engine, SmbPeek (Engine, FrameCounter)); // check counter for d0 set
    SmbShrA (Engine, 1);
    if (Engine->c)
        goto NoPUp; // if set, branch to leave
    JSR (Engine, CheckPlayerVertical, 411); // if player object is completely offscreen or
    if (Engine->c)
        goto NoPECol; // if down past 224th pixel row, branch to leave
    SmbSetA (Engine, SmbPeek (Engine, EnemyOffscrBitsMasked + SmbGetX (Engine))); // if current enemy is offscreen by any amount,
    if (!Engine->z)
        goto NoPECol; // go ahead and branch to leave
    SmbSetA (Engine, SmbPeek (Engine, GameEngineSubroutine));
    SmbCompare (Engine, SmbGetA (Engine), 0x08); // if not set to run player control routine
    if (!Engine->z)
        goto NoPECol; // on next frame, branch to leave
    SmbSetA (Engine, SmbPeek (Engine, Enemy_State + SmbGetX (Engine)));
    SmbAndA (Engine, 0x20); // if enemy state has d5 set, branch to leave
    if (!Engine->z)
        goto NoPECol;
    JSR (Engine, GetEnemyBoundBoxOfs, 412); // get bounding box offset for current enemy object
    JSR (Engine, PlayerCollisionCore, 413); // do collision detection on player vs. enemy
    SmbSetX (Engine, SmbPeek (Engine, ObjectOffset)); // get enemy object buffer offset
    if (Engine->c)
        goto CheckForPUpCollision; // if collision, branch past this part here
    SmbSetA (Engine, SmbPeek (Engine, Enemy_CollisionBits + SmbGetX (Engine)));
    SmbAndA (Engine, 0xfe); // otherwise, clear d0 of current enemy object's
    SmbWriteByteRaw (Engine, Enemy_CollisionBits + SmbGetX (Engine), SmbGetA (Engine)); // collision bit

NoPECol:
    goto Return;

//------------------------------------------------------------------------

CheckForPUpCollision:
    SmbSetY (Engine, SmbPeek (Engine, Enemy_ID + SmbGetX (Engine)));
    SmbCompare (Engine, SmbGetY (Engine), PowerUpObject); // check for power-up object
    if (!Engine->z)
        goto EColl; // if not found, branch to next part
    goto HandlePowerUpCollision; // otherwise, unconditional jump backwards

EColl: // if star mario invincibility timer expired,
    SmbSetA (Engine, SmbPeek (Engine, StarInvincibleTimer));
    if (Engine->z)
        goto HandlePECollisions; // perform task here, otherwise kill enemy like
    goto ShellOrBlockDefeat; // hit with a shell, or from beneath

HandlePECollisions:
    SmbSetA (Engine, SmbPeek (Engine, Enemy_CollisionBits + SmbGetX (Engine))); // check enemy collision bits for d0 set
    SmbAndA (Engine, 0x1); // or for being offscreen at all
    SmbOraA (Engine, M(EnemyOffscrBitsMasked + SmbGetX (Engine)));
    if (!Engine->z)
        goto ExPEC; // branch to leave if either is TRUE
    SmbSetA (Engine, 0x01);
    SmbOraA (Engine, M(Enemy_CollisionBits + SmbGetX (Engine))); // otherwise set d0 now
    SmbWriteByteRaw (Engine, Enemy_CollisionBits + SmbGetX (Engine), SmbGetA (Engine));
    SmbCompare (Engine, SmbGetY (Engine), Spiny); // branch if spiny
    if (Engine->z)
        goto ChkForPlayerInjury;
    SmbCompare (Engine, SmbGetY (Engine), PiranhaPlant); // branch if piranha plant
    if (Engine->z)
        goto InjurePlayer;
    SmbCompare (Engine, SmbGetY (Engine), Podoboo); // branch if podoboo
    if (Engine->z)
        goto InjurePlayer;
    SmbCompare (Engine, SmbGetY (Engine), BulletBill_CannonVar); // branch if bullet bill
    if (Engine->z)
        goto ChkForPlayerInjury;
    SmbCompare (Engine, SmbGetY (Engine), 0x15); // branch if object => $15
    if (Engine->c)
        goto InjurePlayer;
    SmbSetA (Engine, SmbPeek (Engine, AreaType)); // branch if water type level
    if (Engine->z)
        goto InjurePlayer;
    SmbSetA (Engine, SmbPeek (Engine, Enemy_State + SmbGetX (Engine))); // branch if d7 of enemy state was set
    SmbShlA (Engine, 1);
    if (Engine->c)
        goto ChkForPlayerInjury;
    SmbSetA (Engine, SmbPeek (Engine, Enemy_State + SmbGetX (Engine))); // mask out all but 3 LSB of enemy state
    SmbAndA (Engine, 0x7);
    SmbCompare (Engine, SmbGetA (Engine), 0x02); // branch if enemy is in normal or falling state
    if (!Engine->c)
        goto ChkForPlayerInjury;
    SmbSetA (Engine, SmbPeek (Engine, Enemy_ID + SmbGetX (Engine))); // branch to leave if goomba in defeated state
    SmbCompare (Engine, SmbGetA (Engine), Goomba);
    if (Engine->z)
        goto ExPEC;
    SmbSetA (Engine, Sfx_EnemySmack); // play smack enemy sound
    SmbWriteByteRaw (Engine, Square1SoundQueue, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, Enemy_State + SmbGetX (Engine))); // set d7 in enemy state, thus become moving shell
    SmbOraA (Engine, 0x80);
    SmbWriteByteRaw (Engine, Enemy_State + SmbGetX (Engine), SmbGetA (Engine));
    JSR (Engine, EnemyFacePlayer, 414); // set moving direction and get offset
    SmbSetA (Engine, SmbPeek (Engine, KickedShellXSpdData + SmbGetY (Engine))); // load and set horizontal speed data with offset
    SmbWriteByteRaw (Engine, Enemy_X_Speed + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetA (Engine, 0x03); // add three to whatever the stomp counter contains
    Engine->c = 0; // to give points for kicking the shell
    SmbAdcA (Engine, M(StompChainCounter));
    SmbSetY (Engine, SmbPeek (Engine, EnemyIntervalTimer + SmbGetX (Engine))); // check shell enemy's timer
    SmbCompare (Engine, SmbGetY (Engine), 0x03); // if above a certain point, branch using the points
    if (Engine->c)
        goto KSPts; // data obtained from the stomp counter + 3
    SmbSetA (Engine, SmbPeek (Engine, KickedShellPtsData + SmbGetY (Engine))); // otherwise, set points based on proximity to timer expiration

KSPts: // set values for floatey number now
    JSR (Engine, SetupFloateyNumber, 415);

ExPEC: // leave!!!
    goto Return;

//------------------------------------------------------------------------

ChkForPlayerInjury:
    SmbSetA (Engine, SmbPeek (Engine, Player_Y_Speed)); // check player's vertical speed
    if (Engine->n)
        goto ChkInj; // perform procedure below if player moving upwards
    if (!Engine->z)
        goto EnemyStomped; // or not at all, and branch elsewhere if moving downwards

ChkInj: // branch if enemy object < $07
    SmbSetA (Engine, SmbPeek (Engine, Enemy_ID + SmbGetX (Engine)));
    SmbCompare (Engine, SmbGetA (Engine), Bloober);
    if (!Engine->c)
        goto ChkETmrs;
    SmbSetA (Engine, SmbPeek (Engine, Player_Y_Position)); // add 12 pixels to player's vertical position
    Engine->c = 0;
    SmbAdcA (Engine, 0x0c);
    SmbCompare (Engine, SmbGetA (Engine), M(Enemy_Y_Position + SmbGetX (Engine))); // compare modified player's position to enemy's position
    if (!Engine->c)
        goto EnemyStomped; // branch if this player's position above (less than) enemy's

ChkETmrs: // check stomp timer
    SmbSetA (Engine, SmbPeek (Engine, StompTimer));
    if (!Engine->z)
        goto EnemyStomped; // branch if set
    SmbSetA (Engine, SmbPeek (Engine, InjuryTimer)); // check to see if injured invincibility timer still
    if (!Engine->z)
        goto ExInjColRoutines; // counting down, and branch elsewhere to leave if so
    SmbSetA (Engine, SmbPeek (Engine, Player_Rel_XPos));
    SmbCompare (Engine, SmbGetA (Engine), M(Enemy_Rel_XPos)); // if player's relative position to the left of enemy's
    if (!Engine->c)
        goto TInjE; // relative position, branch here
    goto ChkEnemyFaceRight; // otherwise do a jump here

TInjE: // if enemy moving towards the left,
    SmbSetA (Engine, SmbPeek (Engine, Enemy_MovingDir + SmbGetX (Engine)));
    SmbCompare (Engine, SmbGetA (Engine), 0x01); // branch, otherwise do a jump here
    if (!Engine->z)
        goto InjurePlayer; // to turn the enemy around
    goto LInj;

InjurePlayer:
    SmbSetA (Engine, SmbPeek (Engine, InjuryTimer)); // check again to see if injured invincibility timer is
    if (!Engine->z)
        goto ExInjColRoutines; // at zero, and branch to leave if so

ForceInjury:
    SmbSetX (Engine, SmbPeek (Engine, PlayerStatus)); // check player's status
    if (Engine->z)
        goto KillPlayer; // branch if small
    SmbWriteByteRaw (Engine, PlayerStatus, SmbGetA (Engine)); // otherwise set player's status to small
    SmbSetA (Engine, 0x08);
    SmbWriteByteRaw (Engine, InjuryTimer, SmbGetA (Engine)); // set injured invincibility timer
    SmbShlA (Engine, 1);
    SmbWriteByteRaw (Engine, Square1SoundQueue, SmbGetA (Engine)); // play pipedown/injury sound
    JSR (Engine, GetPlayerColors, 416); // change player's palette if necessary
    SmbSetA (Engine, 0x0a); // set subroutine to run on next frame

SetKRout: // set new player state
    SmbSetY (Engine, 0x01);

SetPRout: // load new value to run subroutine on next frame
    SmbWriteByteRaw (Engine, GameEngineSubroutine, SmbGetA (Engine));
    SmbWriteByteRaw (Engine, Player_State, SmbGetY (Engine)); // store new player state
    SmbSetY (Engine, 0xff);
    SmbWriteByteRaw (Engine, TimerControl, SmbGetY (Engine)); // set master timer control flag to halt timers
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbWriteByteRaw (Engine, ScrollAmount, SmbGetY (Engine)); // initialize scroll speed

ExInjColRoutines:
    SmbSetX (Engine, SmbPeek (Engine, ObjectOffset)); // get enemy offset and leave
    goto Return;

//------------------------------------------------------------------------

KillPlayer:
    SmbWriteByteRaw (Engine, Player_X_Speed, SmbGetX (Engine)); // halt player's horizontal movement by initializing speed
    SmbSetX (Engine, SmbGetX (Engine) + 1);
    SmbWriteByteRaw (Engine, EventMusicQueue, SmbGetX (Engine)); // set event music queue to death music
    SmbSetA (Engine, 0xfc);
    SmbWriteByteRaw (Engine, Player_Y_Speed, SmbGetA (Engine)); // set new vertical speed
    SmbSetA (Engine, 0x0b); // set subroutine to run on next frame
    if (!Engine->z)
        goto SetKRout; // branch to set player's state and other things

EnemyStomped:
    SmbSetA (Engine, SmbPeek (Engine, Enemy_ID + SmbGetX (Engine))); // check for spiny, branch to hurt player
    SmbCompare (Engine, SmbGetA (Engine), Spiny); // if found
    if (Engine->z)
        goto InjurePlayer;
    SmbSetA (Engine, Sfx_EnemyStomp); // otherwise play stomp/swim sound
    SmbWriteByteRaw (Engine, Square1SoundQueue, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, Enemy_ID + SmbGetX (Engine)));
    SmbSetY (Engine, 0x00); // initialize points data offset for stomped enemies
    SmbCompare (Engine, SmbGetA (Engine), FlyingCheepCheep); // branch for cheep-cheep
    if (Engine->z)
        goto EnemyStompedPts;
    SmbCompare (Engine, SmbGetA (Engine), BulletBill_FrenzyVar); // branch for either bullet bill object
    if (Engine->z)
        goto EnemyStompedPts;
    SmbCompare (Engine, SmbGetA (Engine), BulletBill_CannonVar);
    if (Engine->z)
        goto EnemyStompedPts;
    SmbCompare (Engine, SmbGetA (Engine), Podoboo); // branch for podoboo (this branch is logically impossible
    if (Engine->z)
        goto EnemyStompedPts; // for cpu to take due to earlier checking of podoboo)
    SmbSetY (Engine, SmbGetY (Engine) + 1); // increment points data offset
    SmbCompare (Engine, SmbGetA (Engine), HammerBro); // branch for hammer bro
    if (Engine->z)
        goto EnemyStompedPts;
    SmbSetY (Engine, SmbGetY (Engine) + 1); // increment points data offset
    SmbCompare (Engine, SmbGetA (Engine), Lakitu); // branch for lakitu
    if (Engine->z)
        goto EnemyStompedPts;
    SmbSetY (Engine, SmbGetY (Engine) + 1); // increment points data offset
    SmbCompare (Engine, SmbGetA (Engine), Bloober); // branch if NOT bloober
    if (!Engine->z)
        goto ChkForDemoteKoopa;

EnemyStompedPts:
    SmbSetA (Engine, SmbPeek (Engine, StompedEnemyPtsData + SmbGetY (Engine))); // load points data using offset in Y
    JSR (Engine, SetupFloateyNumber, 417); // run sub to set floatey number controls
    SmbSetA (Engine, SmbPeek (Engine, Enemy_MovingDir + SmbGetX (Engine)));
    SmbPha (Engine); // save enemy movement direction to stack
    JSR (Engine, SetStun, 418); // run sub to kill enemy
    SmbPla (Engine);
    SmbWriteByteRaw (Engine, Enemy_MovingDir + SmbGetX (Engine), SmbGetA (Engine)); // return enemy movement direction from stack
    SmbSetA (Engine, 0x20);
    SmbWriteByteRaw (Engine, Enemy_State + SmbGetX (Engine), SmbGetA (Engine)); // set d5 in enemy state
    JSR (Engine, InitVStf, 419); // nullify vertical speed, physics-related thing,
    SmbWriteByteRaw (Engine, Enemy_X_Speed + SmbGetX (Engine), SmbGetA (Engine)); // and horizontal speed
    SmbSetA (Engine, 0xfd); // set player's vertical speed, to give bounce
    SmbWriteByteRaw (Engine, Player_Y_Speed, SmbGetA (Engine));
    goto Return;

//------------------------------------------------------------------------

ChkForDemoteKoopa:
    SmbCompare (Engine, SmbGetA (Engine), 0x09); // branch elsewhere if enemy object < $09
    if (!Engine->c)
        goto HandleStompedShellE;
    SmbAndA (Engine, 0x1); // demote koopa paratroopas to ordinary troopas
    SmbWriteByteRaw (Engine, Enemy_ID + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetY (Engine, 0x00); // return enemy to normal state
    SmbWriteByteRaw (Engine, Enemy_State + SmbGetX (Engine), SmbGetY (Engine));
    SmbSetA (Engine, 0x03); // award 400 points to the player
    JSR (Engine, SetupFloateyNumber, 420);
    JSR (Engine, InitVStf, 421); // nullify physics-related thing and vertical speed
    JSR (Engine, EnemyFacePlayer, 422); // turn enemy around if necessary
    SmbSetA (Engine, SmbPeek (Engine, DemotedKoopaXSpdData + SmbGetY (Engine)));
    SmbWriteByteRaw (Engine, Enemy_X_Speed + SmbGetX (Engine), SmbGetA (Engine)); // set appropriate moving speed based on direction
    goto SBnce; // then move onto something else

HandleStompedShellE:
    SmbSetA (Engine, 0x04); // set defeated state for enemy
    SmbWriteByteRaw (Engine, Enemy_State + SmbGetX (Engine), SmbGetA (Engine));
    SmbIncMem (Engine, StompChainCounter); // increment the stomp counter
    SmbSetA (Engine, SmbPeek (Engine, StompChainCounter)); // add whatever is in the stomp counter
    Engine->c = 0; // to whatever is in the stomp timer
    SmbAdcA (Engine, M(StompTimer));
    JSR (Engine, SetupFloateyNumber, 423); // award points accordingly
    SmbIncMem (Engine, StompTimer); // increment stomp timer of some sort
    SmbSetY (Engine, SmbPeek (Engine, PrimaryHardMode)); // check primary hard mode flag
    SmbSetA (Engine, SmbPeek (Engine, RevivalRateData + SmbGetY (Engine))); // load timer setting according to flag
    SmbWriteByteRaw (Engine, EnemyIntervalTimer + SmbGetX (Engine), SmbGetA (Engine)); // set as enemy timer to revive stomped enemy

SBnce: // set player's vertical speed for bounce
    SmbSetA (Engine, 0xfc);
    SmbWriteByteRaw (Engine, Player_Y_Speed, SmbGetA (Engine)); // and then leave!!!
    goto Return;

//------------------------------------------------------------------------

ChkEnemyFaceRight:
    SmbSetA (Engine, SmbPeek (Engine, Enemy_MovingDir + SmbGetX (Engine))); // check to see if enemy is moving to the right
    SmbCompare (Engine, SmbGetA (Engine), 0x01);
    if (!Engine->z)
        goto LInj; // if not, branch
    goto InjurePlayer; // otherwise go back to hurt player

LInj: // turn the enemy around, if necessary
    JSR (Engine, EnemyTurnAround, 424);
    goto InjurePlayer; // go back to hurt player

EnemyFacePlayer:
    SmbSetY (Engine, 0x01); // set to move right by default
    JSR (Engine, PlayerEnemyDiff, 425); // get horizontal difference between player and enemy
    if (!Engine->n)
        goto SFcRt; // if enemy is to the right of player, do not increment
    SmbSetY (Engine, SmbGetY (Engine) + 1); // otherwise, increment to set to move to the left

SFcRt: // set moving direction here
    SmbWriteByteRaw (Engine, Enemy_MovingDir + SmbGetX (Engine), SmbGetY (Engine));
    SmbSetY (Engine, SmbGetY (Engine) - 1); // then decrement to use as a proper offset
    goto Return;

//------------------------------------------------------------------------

SetupFloateyNumber:
    SmbWriteByteRaw (Engine, FloateyNum_Control + SmbGetX (Engine), SmbGetA (Engine)); // set number of points control for floatey numbers
    SmbSetA (Engine, 0x30);
    SmbWriteByteRaw (Engine, FloateyNum_Timer + SmbGetX (Engine), SmbGetA (Engine)); // set timer for floatey numbers
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Y_Position + SmbGetX (Engine)));
    SmbWriteByteRaw (Engine, FloateyNum_Y_Pos + SmbGetX (Engine), SmbGetA (Engine)); // set vertical coordinate
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Rel_XPos));
    SmbWriteByteRaw (Engine, FloateyNum_X_Pos + SmbGetX (Engine), SmbGetA (Engine)); // set horizontal coordinate and leave

ExSFN:
    goto Return;

//------------------------------------------------------------------------

EnemiesCollision:
    SmbSetA (Engine, SmbPeek (Engine, FrameCounter)); // check counter for d0 set
    SmbShrA (Engine, 1);
    if (!Engine->c)
        goto ExSFN; // if d0 not set, leave
    SmbSetA (Engine, SmbPeek (Engine, AreaType));
    if (Engine->z)
        goto ExSFN; // if water area type, leave
    SmbSetA (Engine, SmbPeek (Engine, Enemy_ID + SmbGetX (Engine)));
    SmbCompare (Engine, SmbGetA (Engine), 0x15); // if enemy object => $15, branch to leave
    if (Engine->c)
        goto ExitECRoutine;
    SmbCompare (Engine, SmbGetA (Engine), Lakitu); // if lakitu, branch to leave
    if (Engine->z)
        goto ExitECRoutine;
    SmbCompare (Engine, SmbGetA (Engine), PiranhaPlant); // if piranha plant, branch to leave
    if (Engine->z)
        goto ExitECRoutine;
    SmbSetA (Engine, SmbPeek (Engine, EnemyOffscrBitsMasked + SmbGetX (Engine))); // if masked offscreen bits nonzero, branch to leave
    if (!Engine->z)
        goto ExitECRoutine;
    JSR (Engine, GetEnemyBoundBoxOfs, 426); // otherwise, do sub, get appropriate bounding box offset for
    SmbSetX (Engine, SmbGetX (Engine) - 1); // first enemy we're going to compare, then decrement for second
    if (Engine->n)
        goto ExitECRoutine; // branch to leave if there are no other enemies

ECLoop: // save enemy object buffer offset for second enemy here
    SmbWriteByteRaw (Engine, 0x01, SmbGetX (Engine));
    SmbSetA (Engine, SmbGetY (Engine)); // save first enemy's bounding box offset to stack
    SmbPha (Engine);
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Flag + SmbGetX (Engine))); // check enemy object enable flag
    if (Engine->z)
        goto ReadyNextEnemy; // branch if flag not set
    SmbSetA (Engine, SmbPeek (Engine, Enemy_ID + SmbGetX (Engine)));
    SmbCompare (Engine, SmbGetA (Engine), 0x15); // check for enemy object => $15
    if (Engine->c)
        goto ReadyNextEnemy; // branch if TRUE
    SmbCompare (Engine, SmbGetA (Engine), Lakitu);
    if (Engine->z)
        goto ReadyNextEnemy; // branch if enemy object is lakitu
    SmbCompare (Engine, SmbGetA (Engine), PiranhaPlant);
    if (Engine->z)
        goto ReadyNextEnemy; // branch if enemy object is piranha plant
    SmbSetA (Engine, SmbPeek (Engine, EnemyOffscrBitsMasked + SmbGetX (Engine)));
    if (!Engine->z)
        goto ReadyNextEnemy; // branch if masked offscreen bits set
    SmbSetA (Engine, SmbGetX (Engine)); // get second enemy object's bounding box offset
    SmbShlA (Engine, 1); // multiply by four, then add four
    SmbShlA (Engine, 1);
    Engine->c = 0;
    SmbAdcA (Engine, 0x04);
    SmbSetX (Engine, SmbGetA (Engine)); // use as new contents of X
    JSR (Engine, SprObjectCollisionCore, 427); // do collision detection using the two enemies here
    SmbSetX (Engine, SmbPeek (Engine, ObjectOffset)); // use first enemy offset for X
    SmbSetY (Engine, SmbPeek (Engine, 0x01)); // use second enemy offset for Y
    if (!Engine->c)
        goto NoEnemyCollision; // if carry clear, no collision, branch ahead of this
    SmbSetA (Engine, SmbPeek (Engine, Enemy_State + SmbGetX (Engine)));
    SmbOraA (Engine, M(Enemy_State + SmbGetY (Engine))); // check both enemy states for d7 set
    SmbAndA (Engine, 0x80);
    if (!Engine->z)
        goto YesEC; // branch if at least one of them is set
    SmbSetA (Engine, SmbPeek (Engine, Enemy_CollisionBits + SmbGetY (Engine))); // load first enemy's collision-related bits
    SmbAndA (Engine, M(SetBitsMask + SmbGetX (Engine))); // check to see if bit connected to second enemy is
    if (!Engine->z)
        goto ReadyNextEnemy; // already set, and move onto next enemy slot if set
    SmbSetA (Engine, SmbPeek (Engine, Enemy_CollisionBits + SmbGetY (Engine)));
    SmbOraA (Engine, M(SetBitsMask + SmbGetX (Engine))); // if the bit is not set, set it now
    SmbWriteByteRaw (Engine, Enemy_CollisionBits + SmbGetY (Engine), SmbGetA (Engine));

YesEC: // react according to the nature of collision
    JSR (Engine, ProcEnemyCollisions, 428);
    goto ReadyNextEnemy; // move onto next enemy slot

NoEnemyCollision:
    SmbSetA (Engine, SmbPeek (Engine, Enemy_CollisionBits + SmbGetY (Engine))); // load first enemy's collision-related bits
    SmbAndA (Engine, M(ClearBitsMask + SmbGetX (Engine))); // clear bit connected to second enemy
    SmbWriteByteRaw (Engine, Enemy_CollisionBits + SmbGetY (Engine), SmbGetA (Engine)); // then move onto next enemy slot

ReadyNextEnemy:
    SmbPla (Engine); // get first enemy's bounding box offset from the stack
    SmbSetY (Engine, SmbGetA (Engine)); // use as Y again
    SmbSetX (Engine, SmbPeek (Engine, 0x01)); // get and decrement second enemy's object buffer offset
    SmbSetX (Engine, SmbGetX (Engine) - 1);
    if (!Engine->n)
        goto ECLoop; // loop until all enemy slots have been checked

ExitECRoutine:
    SmbSetX (Engine, SmbPeek (Engine, ObjectOffset)); // get enemy object buffer offset
    goto Return; // leave

//------------------------------------------------------------------------

ProcEnemyCollisions:
    SmbSetA (Engine, SmbPeek (Engine, Enemy_State + SmbGetY (Engine))); // check both enemy states for d5 set
    SmbOraA (Engine, M(Enemy_State + SmbGetX (Engine)));
    SmbAndA (Engine, 0x20); // if d5 is set in either state, or both, branch
    if (!Engine->z)
        goto ExitProcessEColl; // to leave and do nothing else at this point
    SmbSetA (Engine, SmbPeek (Engine, Enemy_State + SmbGetX (Engine)));
    SmbCompare (Engine, SmbGetA (Engine), 0x06); // if second enemy state < $06, branch elsewhere
    if (!Engine->c)
        goto ProcSecondEnemyColl;
    SmbSetA (Engine, SmbPeek (Engine, Enemy_ID + SmbGetX (Engine))); // check second enemy identifier for hammer bro
    SmbCompare (Engine, SmbGetA (Engine), HammerBro); // if hammer bro found in alt state, branch to leave
    if (Engine->z)
        goto ExitProcessEColl;
    SmbSetA (Engine, SmbPeek (Engine, Enemy_State + SmbGetY (Engine))); // check first enemy state for d7 set
    SmbShlA (Engine, 1);
    if (!Engine->c)
        goto ShellCollisions; // branch if d7 is clear
    SmbSetA (Engine, 0x06);
    JSR (Engine, SetupFloateyNumber, 429); // award 1000 points for killing enemy
    JSR (Engine, ShellOrBlockDefeat, 430); // then kill enemy, then load
    SmbSetY (Engine, SmbPeek (Engine, 0x01)); // original offset of second enemy

ShellCollisions:
    SmbSetA (Engine, SmbGetY (Engine)); // move Y to X
    SmbSetX (Engine, SmbGetA (Engine));
    JSR (Engine, ShellOrBlockDefeat, 431); // kill second enemy
    SmbSetX (Engine, SmbPeek (Engine, ObjectOffset));
    SmbSetA (Engine, SmbPeek (Engine, ShellChainCounter + SmbGetX (Engine))); // get chain counter for shell
    Engine->c = 0;
    SmbAdcA (Engine, 0x04); // add four to get appropriate point offset
    SmbSetX (Engine, SmbPeek (Engine, 0x01));
    JSR (Engine, SetupFloateyNumber, 432); // award appropriate number of points for second enemy
    SmbSetX (Engine, SmbPeek (Engine, ObjectOffset)); // load original offset of first enemy
    SmbIncMem (Engine, ShellChainCounter + SmbGetX (Engine)); // increment chain counter for additional enemies

ExitProcessEColl:
    goto Return; // leave!!!

//------------------------------------------------------------------------

ProcSecondEnemyColl:
    SmbSetA (Engine, SmbPeek (Engine, Enemy_State + SmbGetY (Engine))); // if first enemy state < $06, branch elsewhere
    SmbCompare (Engine, SmbGetA (Engine), 0x06);
    if (!Engine->c)
        goto MoveEOfs;
    SmbSetA (Engine, SmbPeek (Engine, Enemy_ID + SmbGetY (Engine))); // check first enemy identifier for hammer bro
    SmbCompare (Engine, SmbGetA (Engine), HammerBro); // if hammer bro found in alt state, branch to leave
    if (Engine->z)
        goto ExitProcessEColl;
    JSR (Engine, ShellOrBlockDefeat, 433); // otherwise, kill first enemy
    SmbSetY (Engine, SmbPeek (Engine, 0x01));
    SmbSetA (Engine, SmbPeek (Engine, ShellChainCounter + SmbGetY (Engine))); // get chain counter for shell
    Engine->c = 0;
    SmbAdcA (Engine, 0x04); // add four to get appropriate point offset
    SmbSetX (Engine, SmbPeek (Engine, ObjectOffset));
    JSR (Engine, SetupFloateyNumber, 434); // award appropriate number of points for first enemy
    SmbSetX (Engine, SmbPeek (Engine, 0x01)); // load original offset of second enemy
    SmbIncMem (Engine, ShellChainCounter + SmbGetX (Engine)); // increment chain counter for additional enemies
    goto Return; // leave!!!

//------------------------------------------------------------------------

MoveEOfs:
    SmbSetA (Engine, SmbGetY (Engine)); // move Y ($01) to X
    SmbSetX (Engine, SmbGetA (Engine));
    JSR (Engine, EnemyTurnAround, 435); // do the sub here using value from $01
    SmbSetX (Engine, SmbPeek (Engine, ObjectOffset)); // then do it again using value from $08

EnemyTurnAround:
    SmbSetA (Engine, SmbPeek (Engine, Enemy_ID + SmbGetX (Engine))); // check for specific enemies
    SmbCompare (Engine, SmbGetA (Engine), PiranhaPlant);
    if (Engine->z)
        goto ExTA; // if piranha plant, leave
    SmbCompare (Engine, SmbGetA (Engine), Lakitu);
    if (Engine->z)
        goto ExTA; // if lakitu, leave
    SmbCompare (Engine, SmbGetA (Engine), HammerBro);
    if (Engine->z)
        goto ExTA; // if hammer bro, leave
    SmbCompare (Engine, SmbGetA (Engine), Spiny);
    if (Engine->z)
        goto RXSpd; // if spiny, turn it around
    SmbCompare (Engine, SmbGetA (Engine), GreenParatroopaJump);
    if (Engine->z)
        goto RXSpd; // if green paratroopa, turn it around
    SmbCompare (Engine, SmbGetA (Engine), 0x07);
    if (Engine->c)
        goto ExTA; // if any OTHER enemy object => $07, leave

RXSpd: // load horizontal speed
    SmbSetA (Engine, SmbPeek (Engine, Enemy_X_Speed + SmbGetX (Engine)));
    SmbEorA (Engine, 0xff); // get two's compliment for horizontal speed
    SmbSetY (Engine, SmbGetA (Engine));
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbWriteByteRaw (Engine, Enemy_X_Speed + SmbGetX (Engine), SmbGetY (Engine)); // store as new horizontal speed
    SmbSetA (Engine, SmbPeek (Engine, Enemy_MovingDir + SmbGetX (Engine)));
    SmbEorA (Engine, 0x3); // invert moving direction and store, then leave
    SmbWriteByteRaw (Engine, Enemy_MovingDir + SmbGetX (Engine), SmbGetA (Engine)); // thus effectively turning the enemy around

ExTA: // leave!!!
    goto Return;

//------------------------------------------------------------------------

LargePlatformCollision:
    SmbSetA (Engine, 0xff); // save value here
    SmbWriteByteRaw (Engine, PlatformCollisionFlag + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, TimerControl)); // check master timer control
    if (!Engine->z)
        goto ExLPC; // if set, branch to leave
    SmbSetA (Engine, SmbPeek (Engine, Enemy_State + SmbGetX (Engine))); // if d7 set in object state,
    if (Engine->n)
        goto ExLPC; // branch to leave
    SmbSetA (Engine, SmbPeek (Engine, Enemy_ID + SmbGetX (Engine)));
    SmbCompare (Engine, SmbGetA (Engine), 0x24); // check enemy object identifier for
    if (!Engine->z)
        goto ChkForPlayerC_LargeP; // balance platform, branch if not found
    SmbSetA (Engine, SmbPeek (Engine, Enemy_State + SmbGetX (Engine)));
    SmbSetX (Engine, SmbGetA (Engine)); // set state as enemy offset here
    JSR (Engine, ChkForPlayerC_LargeP, 436); // perform code with state offset, then original offset, in X

ChkForPlayerC_LargeP:
    JSR (Engine, CheckPlayerVertical, 437); // figure out if player is below a certain point
    if (Engine->c)
        goto ExLPC; // or offscreen, branch to leave if TRUE
    SmbSetA (Engine, SmbGetX (Engine));
    JSR (Engine, GetEnemyBoundBoxOfsArg, 438); // get bounding box offset in Y
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Y_Position + SmbGetX (Engine))); // store vertical coordinate in
    SmbWriteByteRaw (Engine, 0x00, SmbGetA (Engine)); // temp variable for now
    SmbSetA (Engine, SmbGetX (Engine)); // send offset we're on to the stack
    SmbPha (Engine);
    JSR (Engine, PlayerCollisionCore, 439); // do player-to-platform collision detection
    SmbPla (Engine); // retrieve offset from the stack
    SmbSetX (Engine, SmbGetA (Engine));
    if (!Engine->c)
        goto ExLPC; // if no collision, branch to leave
    JSR (Engine, ProcLPlatCollisions, 440); // otherwise collision, perform sub

ExLPC: // get enemy object buffer offset and leave
    SmbSetX (Engine, SmbPeek (Engine, ObjectOffset));
    goto Return;

//------------------------------------------------------------------------

SmallPlatformCollision:
    SmbSetA (Engine, SmbPeek (Engine, TimerControl)); // if master timer control set,
    if (!Engine->z)
        goto ExSPC; // branch to leave
    SmbWriteByteRaw (Engine, PlatformCollisionFlag + SmbGetX (Engine), SmbGetA (Engine)); // otherwise initialize collision flag
    JSR (Engine, CheckPlayerVertical, 441); // do a sub to see if player is below a certain point
    if (Engine->c)
        goto ExSPC; // or entirely offscreen, and branch to leave if TRUE
    SmbSetA (Engine, 0x02);
    SmbWriteByteRaw (Engine, 0x00, SmbGetA (Engine)); // load counter here for 2 bounding boxes

ChkSmallPlatLoop:
    SmbSetX (Engine, SmbPeek (Engine, ObjectOffset)); // get enemy object offset
    JSR (Engine, GetEnemyBoundBoxOfs, 442); // get bounding box offset in Y
    SmbAndA (Engine, 0x2); // if d1 of offscreen lower nybble bits was set
    if (!Engine->z)
        goto ExSPC; // then branch to leave
    SmbSetA (Engine, SmbPeek (Engine, BoundingBox_UL_YPos + SmbGetY (Engine))); // check top of platform's bounding box for being
    SmbCompare (Engine, SmbGetA (Engine), 0x20); // above a specific point
    if (!Engine->c)
        goto MoveBoundBox; // if so, branch, don't do collision detection
    JSR (Engine, PlayerCollisionCore, 443); // otherwise, perform player-to-platform collision detection
    if (Engine->c)
        goto ProcSPlatCollisions; // skip ahead if collision

MoveBoundBox:
    SmbSetA (Engine, SmbPeek (Engine, BoundingBox_UL_YPos + SmbGetY (Engine))); // move bounding box vertical coordinates
    Engine->c = 0; // 128 pixels downwards
    SmbAdcA (Engine, 0x80);
    SmbWriteByteRaw (Engine, BoundingBox_UL_YPos + SmbGetY (Engine), SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, BoundingBox_DR_YPos + SmbGetY (Engine)));
    Engine->c = 0;
    SmbAdcA (Engine, 0x80);
    SmbWriteByteRaw (Engine, BoundingBox_DR_YPos + SmbGetY (Engine), SmbGetA (Engine));
    SmbDecMem (Engine, 0x00); // decrement counter we set earlier
    if (!Engine->z)
        goto ChkSmallPlatLoop; // loop back until both bounding boxes are checked

ExSPC: // get enemy object buffer offset, then leave
    SmbSetX (Engine, SmbPeek (Engine, ObjectOffset));
    goto Return;

//------------------------------------------------------------------------

ProcSPlatCollisions:
    SmbSetX (Engine, SmbPeek (Engine, ObjectOffset)); // return enemy object buffer offset to X, then continue

ProcLPlatCollisions:
    SmbSetA (Engine, SmbPeek (Engine, BoundingBox_DR_YPos + SmbGetY (Engine))); // get difference by subtracting the top
    Engine->c = 1; // of the player's bounding box from the bottom
    SmbSbcA (Engine, M(BoundingBox_UL_YPos)); // of the platform's bounding box
    SmbCompare (Engine, SmbGetA (Engine), 0x04); // if difference too large or negative,
    if (Engine->c)
        goto ChkForTopCollision; // branch, do not alter vertical speed of player
    SmbSetA (Engine, SmbPeek (Engine, Player_Y_Speed)); // check to see if player's vertical speed is moving down
    if (!Engine->n)
        goto ChkForTopCollision; // if so, don't mess with it
    SmbSetA (Engine, 0x01); // otherwise, set vertical
    SmbWriteByteRaw (Engine, Player_Y_Speed, SmbGetA (Engine)); // speed of player to kill jump

ChkForTopCollision:
    SmbSetA (Engine, SmbPeek (Engine, BoundingBox_DR_YPos)); // get difference by subtracting the top
    Engine->c = 1; // of the platform's bounding box from the bottom
    SmbSbcA (Engine, M(BoundingBox_UL_YPos + SmbGetY (Engine))); // of the player's bounding box
    SmbCompare (Engine, SmbGetA (Engine), 0x06);
    if (Engine->c)
        goto PlatformSideCollisions; // if difference not close enough, skip all of this
    SmbSetA (Engine, SmbPeek (Engine, Player_Y_Speed));
    if (Engine->n)
        goto PlatformSideCollisions; // if player's vertical speed moving upwards, skip this
    SmbSetA (Engine, SmbPeek (Engine, 0x00)); // get saved bounding box counter from earlier
    SmbSetY (Engine, SmbPeek (Engine, Enemy_ID + SmbGetX (Engine)));
    SmbCompare (Engine, SmbGetY (Engine), 0x2b); // if either of the two small platform objects are found,
    if (Engine->z)
        goto SetCollisionFlag; // regardless of which one, branch to use bounding box counter
    SmbCompare (Engine, SmbGetY (Engine), 0x2c); // as contents of collision flag
    if (Engine->z)
        goto SetCollisionFlag;
    SmbSetA (Engine, SmbGetX (Engine)); // otherwise use enemy object buffer offset

SetCollisionFlag:
    SmbSetX (Engine, SmbPeek (Engine, ObjectOffset)); // get enemy object buffer offset
    SmbWriteByteRaw (Engine, PlatformCollisionFlag + SmbGetX (Engine), SmbGetA (Engine)); // save either bounding box counter or enemy offset here
    SmbSetA (Engine, 0x00);
    SmbWriteByteRaw (Engine, Player_State, SmbGetA (Engine)); // set player state to normal then leave
    goto Return;

//------------------------------------------------------------------------

PlatformSideCollisions:
    SmbSetA (Engine, 0x01); // set value here to indicate possible horizontal
    SmbWriteByteRaw (Engine, 0x00, SmbGetA (Engine)); // collision on left side of platform
    SmbSetA (Engine, SmbPeek (Engine, BoundingBox_DR_XPos)); // get difference by subtracting platform's left edge
    Engine->c = 1; // from player's right edge
    SmbSbcA (Engine, M(BoundingBox_UL_XPos + SmbGetY (Engine)));
    SmbCompare (Engine, SmbGetA (Engine), 0x08); // if difference close enough, skip all of this
    if (!Engine->c)
        goto SideC;
    SmbIncMem (Engine, 0x00); // otherwise increment value set here for right side collision
    SmbSetA (Engine, SmbPeek (Engine, BoundingBox_DR_XPos + SmbGetY (Engine))); // get difference by subtracting player's left edge
    Engine->c = 0; // from platform's right edge
    SmbSbcA (Engine, M(BoundingBox_UL_XPos));
    SmbCompare (Engine, SmbGetA (Engine), 0x09); // if difference not close enough, skip subroutine
    if (Engine->c)
        goto NoSideC; // and instead branch to leave (no collision)

SideC: // deal with horizontal collision
    JSR (Engine, ImpedePlayerMove, 444);

NoSideC: // return with enemy object buffer offset
    SmbSetX (Engine, SmbPeek (Engine, ObjectOffset));
    goto Return;

//------------------------------------------------------------------------

PositionPlayerOnS_Plat:
    SmbSetY (Engine, SmbGetA (Engine)); // use bounding box counter saved in collision flag
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Y_Position + SmbGetX (Engine))); // for offset
    Engine->c = 0; // add positioning data using offset to the vertical
    SmbAdcA (Engine, M(PlayerPosSPlatData - 1 + SmbGetY (Engine))); // coordinate
    goto Skip_8;

PositionPlayerOnVPlat:
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Y_Position + SmbGetX (Engine))); // get vertical coordinate
Skip_8:
    SmbSetY (Engine, SmbPeek (Engine, GameEngineSubroutine));
    SmbCompare (Engine, SmbGetY (Engine), 0x0b); // if certain routine being executed on this frame,
    if (Engine->z)
        goto ExPlPos; // skip all of this
    SmbSetY (Engine, SmbPeek (Engine, Enemy_Y_HighPos + SmbGetX (Engine)));
    SmbCompare (Engine, SmbGetY (Engine), 0x01); // if vertical high byte offscreen, skip this
    if (!Engine->z)
        goto ExPlPos;
    Engine->c = 1; // subtract 32 pixels from vertical coordinate
    SmbSbcA (Engine, 0x20); // for the player object's height
    SmbWriteByteRaw (Engine, Player_Y_Position, SmbGetA (Engine)); // save as player's new vertical coordinate
    SmbSetA (Engine, SmbGetY (Engine));
    SmbSbcA (Engine, 0x00); // subtract borrow and store as player's
    SmbWriteByteRaw (Engine, Player_Y_HighPos, SmbGetA (Engine)); // new vertical high byte
    SmbSetA (Engine, 0x00);
    SmbWriteByteRaw (Engine, Player_Y_Speed, SmbGetA (Engine)); // initialize vertical speed and low byte of force
    SmbWriteByteRaw (Engine, Player_Y_MoveForce, SmbGetA (Engine)); // and then leave

ExPlPos:
    goto Return;

//------------------------------------------------------------------------

CheckPlayerVertical:
    SmbSetA (Engine, SmbPeek (Engine, Player_OffscreenBits)); // if player object is completely offscreen
    SmbCompare (Engine, SmbGetA (Engine), 0xf0); // vertically, leave this routine
    if (Engine->c)
        goto ExCPV;
    SmbSetY (Engine, SmbPeek (Engine, Player_Y_HighPos)); // if player high vertical byte is not
    SmbSetY (Engine, SmbGetY (Engine) - 1); // within the screen, leave this routine
    if (!Engine->z)
        goto ExCPV;
    SmbSetA (Engine, SmbPeek (Engine, Player_Y_Position)); // if on the screen, check to see how far down
    SmbCompare (Engine, SmbGetA (Engine), 0xd0); // the player is vertically

ExCPV:
    goto Return;

//------------------------------------------------------------------------

GetEnemyBoundBoxOfs:
    SmbSetA (Engine, SmbPeek (Engine, ObjectOffset)); // get enemy object buffer offset

GetEnemyBoundBoxOfsArg:
    SmbShlA (Engine, 1); // multiply A by four, then add four
    SmbShlA (Engine, 1); // to skip player's bounding box
    Engine->c = 0;
    SmbAdcA (Engine, 0x04);
    SmbSetY (Engine, SmbGetA (Engine)); // send to Y
    SmbSetA (Engine, SmbPeek (Engine, Enemy_OffscreenBits)); // get offscreen bits for enemy object
    SmbAndA (Engine, 0xf); // save low nybble
    SmbCompare (Engine, SmbGetA (Engine), 0xf); // check for all bits set
    goto Return;

//------------------------------------------------------------------------

PlayerBGCollision:
    SmbSetA (Engine, SmbPeek (Engine, DisableCollisionDet)); // if collision detection disabled flag set,
    if (!Engine->z)
        goto ExPBGCol; // branch to leave
    SmbSetA (Engine, SmbPeek (Engine, GameEngineSubroutine));
    SmbCompare (Engine, SmbGetA (Engine), 0x0b); // if running routine #11 or $0b
    if (Engine->z)
        goto ExPBGCol; // branch to leave
    SmbCompare (Engine, SmbGetA (Engine), 0x04);
    if (!Engine->c)
        goto ExPBGCol; // if running routines $00-$03 branch to leave
    SmbSetA (Engine, 0x01); // load default player state for swimming
    SmbSetY (Engine, SmbPeek (Engine, SwimmingFlag)); // if swimming flag set,
    if (!Engine->z)
        goto SetPSte; // branch ahead to set default state
    SmbSetA (Engine, SmbPeek (Engine, Player_State)); // if player in normal state,
    if (Engine->z)
        goto SetFallS; // branch to set default state for falling
    SmbCompare (Engine, SmbGetA (Engine), 0x03);
    if (!Engine->z)
        goto ChkOnScr; // if in any other state besides climbing, skip to next part

SetFallS: // load default player state for falling
    SmbSetA (Engine, 0x02);

SetPSte: // set whatever player state is appropriate
    SmbWriteByteRaw (Engine, Player_State, SmbGetA (Engine));

ChkOnScr:
    SmbSetA (Engine, SmbPeek (Engine, Player_Y_HighPos));
    SmbCompare (Engine, SmbGetA (Engine), 0x01); // check player's vertical high byte for still on the screen
    if (!Engine->z)
        goto ExPBGCol; // branch to leave if not
    SmbSetA (Engine, 0xff);
    SmbWriteByteRaw (Engine, Player_CollisionBits, SmbGetA (Engine)); // initialize player's collision flag
    SmbSetA (Engine, SmbPeek (Engine, Player_Y_Position));
    SmbCompare (Engine, SmbGetA (Engine), 0xcf); // check player's vertical coordinate
    if (!Engine->c)
        goto ChkCollSize; // if not too close to the bottom of screen, continue

ExPBGCol: // otherwise leave
    goto Return;

//------------------------------------------------------------------------

ChkCollSize:
    SmbSetY (Engine, 0x02); // load default offset
    SmbSetA (Engine, SmbPeek (Engine, CrouchingFlag));
    if (!Engine->z)
        goto GBBAdr; // if player crouching, skip ahead
    SmbSetA (Engine, SmbPeek (Engine, PlayerSize));
    if (!Engine->z)
        goto GBBAdr; // if player small, skip ahead
    SmbSetY (Engine, SmbGetY (Engine) - 1); // otherwise decrement offset for big player not crouching
    SmbSetA (Engine, SmbPeek (Engine, SwimmingFlag));
    if (!Engine->z)
        goto GBBAdr; // if swimming flag set, skip ahead
    SmbSetY (Engine, SmbGetY (Engine) - 1); // otherwise decrement offset

GBBAdr: // get value using offset
    SmbSetA (Engine, SmbPeek (Engine, BlockBufferAdderData + SmbGetY (Engine)));
    SmbWriteByteRaw (Engine, 0xeb, SmbGetA (Engine)); // store value here
    SmbSetY (Engine, SmbGetA (Engine)); // put value into Y, as offset for block buffer routine
    SmbSetX (Engine, SmbPeek (Engine, PlayerSize)); // get player's size as offset
    SmbSetA (Engine, SmbPeek (Engine, CrouchingFlag));
    if (Engine->z)
        goto HeadChk; // if player not crouching, branch ahead
    SmbSetX (Engine, SmbGetX (Engine) + 1); // otherwise increment size as offset

HeadChk: // get player's vertical coordinate
    SmbSetA (Engine, SmbPeek (Engine, Player_Y_Position));
    SmbCompare (Engine, SmbGetA (Engine), M(PlayerBGUpperExtent + SmbGetX (Engine))); // compare with upper extent value based on offset
    if (!Engine->c)
        goto DoFootCheck; // if player is too high, skip this part
    JSR (Engine, BlockBufferColli_Head, 445); // do player-to-bg collision detection on top of
    if (Engine->z)
        goto DoFootCheck; // player, and branch if nothing above player's head
    JSR (Engine, CheckForCoinMTiles, 446); // check to see if player touched coin with their head
    if (Engine->c)
        goto AwardTouchedCoin; // if so, branch to some other part of code
    SmbSetY (Engine, SmbPeek (Engine, Player_Y_Speed)); // check player's vertical speed
    if (!Engine->n)
        goto DoFootCheck; // if player not moving upwards, branch elsewhere
    SmbSetY (Engine, SmbPeek (Engine, 0x04)); // check lower nybble of vertical coordinate returned
    SmbCompare (Engine, SmbGetY (Engine), 0x04); // from collision detection routine
    if (!Engine->c)
        goto DoFootCheck; // if low nybble < 4, branch
    JSR (Engine, CheckForSolidMTiles, 447); // check to see what player's head bumped on
    if (Engine->c)
        goto SolidOrClimb; // if player collided with solid metatile, branch
    SmbSetY (Engine, SmbPeek (Engine, AreaType)); // otherwise check area type
    if (Engine->z)
        goto NYSpd; // if water level, branch ahead
    SmbSetY (Engine, SmbPeek (Engine, BlockBounceTimer)); // if block bounce timer not expired,
    if (!Engine->z)
        goto NYSpd; // branch ahead, do not process collision
    JSR (Engine, PlayerHeadCollision, 448); // otherwise do a sub to process collision
    goto DoFootCheck; // jump ahead to skip these other parts here

SolidOrClimb:
    SmbCompare (Engine, SmbGetA (Engine), 0x26); // if climbing metatile,
    if (Engine->z)
        goto NYSpd; // branch ahead and do not play sound
    SmbSetA (Engine, Sfx_Bump);
    SmbWriteByteRaw (Engine, Square1SoundQueue, SmbGetA (Engine)); // otherwise load bump sound

NYSpd: // set player's vertical speed to nullify
    SmbSetA (Engine, 0x01);
    SmbWriteByteRaw (Engine, Player_Y_Speed, SmbGetA (Engine)); // jump or swim

DoFootCheck:
    SmbSetY (Engine, SmbPeek (Engine, 0xeb)); // get block buffer adder offset
    SmbSetA (Engine, SmbPeek (Engine, Player_Y_Position));
    SmbCompare (Engine, SmbGetA (Engine), 0xcf); // check to see how low player is
    if (Engine->c)
        goto DoPlayerSideCheck; // if player is too far down on screen, skip all of this
    JSR (Engine, BlockBufferColli_Feet, 449); // do player-to-bg collision detection on bottom left of player
    JSR (Engine, CheckForCoinMTiles, 450); // check to see if player touched coin with their left foot
    if (Engine->c)
        goto AwardTouchedCoin; // if so, branch to some other part of code
    SmbPha (Engine); // save bottom left metatile to stack
    JSR (Engine, BlockBufferColli_Feet, 451); // do player-to-bg collision detection on bottom right of player
    SmbWriteByteRaw (Engine, 0x00, SmbGetA (Engine)); // save bottom right metatile here
    SmbPla (Engine);
    SmbWriteByteRaw (Engine, 0x01, SmbGetA (Engine)); // pull bottom left metatile and save here
    if (!Engine->z)
        goto ChkFootMTile; // if anything here, skip this part
    SmbSetA (Engine, SmbPeek (Engine, 0x00)); // otherwise check for anything in bottom right metatile
    if (Engine->z)
        goto DoPlayerSideCheck; // and skip ahead if not
    JSR (Engine, CheckForCoinMTiles, 452); // check to see if player touched coin with their right foot
    if (!Engine->c)
        goto ChkFootMTile; // if not, skip unconditional jump and continue code

AwardTouchedCoin:
    goto HandleCoinMetatile; // follow the code to erase coin and award to player 1 coin

ChkFootMTile:
    JSR (Engine, CheckForClimbMTiles, 453); // check to see if player landed on climbable metatiles
    if (Engine->c)
        goto DoPlayerSideCheck; // if so, branch
    SmbSetY (Engine, SmbPeek (Engine, Player_Y_Speed)); // check player's vertical speed
    if (Engine->n)
        goto DoPlayerSideCheck; // if player moving upwards, branch
    SmbCompare (Engine, SmbGetA (Engine), 0xc5);
    if (!Engine->z)
        goto ContChk; // if player did not touch axe, skip ahead
    goto HandleAxeMetatile; // otherwise jump to set modes of operation

ContChk: // do sub to check for hidden coin or 1-up blocks
    JSR (Engine, ChkInvisibleMTiles, 454);
    if (Engine->z)
        goto DoPlayerSideCheck; // if either found, branch
    SmbSetY (Engine, SmbPeek (Engine, JumpspringAnimCtrl)); // if jumpspring animating right now,
    if (!Engine->z)
        goto InitSteP; // branch ahead
    SmbSetY (Engine, SmbPeek (Engine, 0x04)); // check lower nybble of vertical coordinate returned
    SmbCompare (Engine, SmbGetY (Engine), 0x05); // from collision detection routine
    if (!Engine->c)
        goto LandPlyr; // if lower nybble < 5, branch
    SmbSetA (Engine, SmbPeek (Engine, Player_MovingDir));
    SmbWriteByteRaw (Engine, 0x00, SmbGetA (Engine)); // use player's moving direction as temp variable
    goto ImpedePlayerMove; // jump to impede player's movement in that direction

LandPlyr: // do sub to check for jumpspring metatiles and deal with it
    JSR (Engine, ChkForLandJumpSpring, 455);
    SmbSetA (Engine, 0xf0);
    SmbAndA (Engine, M(Player_Y_Position)); // mask out lower nybble of player's vertical position
    SmbWriteByteRaw (Engine, Player_Y_Position, SmbGetA (Engine)); // and store as new vertical position to land player properly
    JSR (Engine, HandlePipeEntry, 456); // do sub to process potential pipe entry
    SmbSetA (Engine, 0x00);
    SmbWriteByteRaw (Engine, Player_Y_Speed, SmbGetA (Engine)); // initialize vertical speed and fractional
    SmbWriteByteRaw (Engine, Player_Y_MoveForce, SmbGetA (Engine)); // movement force to stop player's vertical movement
    SmbWriteByteRaw (Engine, StompChainCounter, SmbGetA (Engine)); // initialize enemy stomp counter

InitSteP:
    SmbSetA (Engine, 0x00);
    SmbWriteByteRaw (Engine, Player_State, SmbGetA (Engine)); // set player's state to normal

DoPlayerSideCheck:
    SmbSetY (Engine, SmbPeek (Engine, 0xeb)); // get block buffer adder offset
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbSetY (Engine, SmbGetY (Engine) + 1); // increment offset 2 bytes to use adders for side collisions
    SmbSetA (Engine, 0x02); // set value here to be used as counter
    SmbWriteByteRaw (Engine, 0x00, SmbGetA (Engine));

SideCheckLoop:
    SmbSetY (Engine, SmbGetY (Engine) + 1); // move onto the next one
    SmbWriteByteRaw (Engine, 0xeb, SmbGetY (Engine)); // store it
    SmbSetA (Engine, SmbPeek (Engine, Player_Y_Position));
    SmbCompare (Engine, SmbGetA (Engine), 0x20); // check player's vertical position
    if (!Engine->c)
        goto BHalf; // if player is in status bar area, branch ahead to skip this part
    SmbCompare (Engine, SmbGetA (Engine), 0xe4);
    if (Engine->c)
        goto ExSCH; // branch to leave if player is too far down
    JSR (Engine, BlockBufferColli_Side, 457); // do player-to-bg collision detection on one half of player
    if (Engine->z)
        goto BHalf; // branch ahead if nothing found
    SmbCompare (Engine, SmbGetA (Engine), 0x1c); // otherwise check for pipe metatiles
    if (Engine->z)
        goto BHalf; // if collided with sideways pipe (top), branch ahead
    SmbCompare (Engine, SmbGetA (Engine), 0x6b);
    if (Engine->z)
        goto BHalf; // if collided with water pipe (top), branch ahead
    JSR (Engine, CheckForClimbMTiles, 458); // do sub to see if player bumped into anything climbable
    if (!Engine->c)
        goto CheckSideMTiles; // if not, branch to alternate section of code

BHalf: // load block adder offset
    SmbSetY (Engine, SmbPeek (Engine, 0xeb));
    SmbSetY (Engine, SmbGetY (Engine) + 1); // increment it
    SmbSetA (Engine, SmbPeek (Engine, Player_Y_Position)); // get player's vertical position
    SmbCompare (Engine, SmbGetA (Engine), 0x08);
    if (!Engine->c)
        goto ExSCH; // if too high, branch to leave
    SmbCompare (Engine, SmbGetA (Engine), 0xd0);
    if (Engine->c)
        goto ExSCH; // if too low, branch to leave
    JSR (Engine, BlockBufferColli_Side, 459); // do player-to-bg collision detection on other half of player
    if (!Engine->z)
        goto CheckSideMTiles; // if something found, branch
    SmbDecMem (Engine, 0x00); // otherwise decrement counter
    if (!Engine->z)
        goto SideCheckLoop; // run code until both sides of player are checked

ExSCH: // leave
    goto Return;

//------------------------------------------------------------------------

CheckSideMTiles:
    JSR (Engine, ChkInvisibleMTiles, 460); // check for hidden or coin 1-up blocks
    if (Engine->z)
        goto ExCSM; // branch to leave if either found
    JSR (Engine, CheckForClimbMTiles, 461); // check for climbable metatiles
    if (!Engine->c)
        goto ContSChk; // if not found, skip and continue with code
    goto HandleClimbing; // otherwise jump to handle climbing

ContSChk: // check to see if player touched coin
    JSR (Engine, CheckForCoinMTiles, 462);
    if (Engine->c)
        goto HandleCoinMetatile; // if so, execute code to erase coin and award to player 1 coin
    JSR (Engine, ChkJumpspringMetatiles, 463); // check for jumpspring metatiles
    if (!Engine->c)
        goto ChkPBtm; // if not found, branch ahead to continue cude
    SmbSetA (Engine, SmbPeek (Engine, JumpspringAnimCtrl)); // otherwise check jumpspring animation control
    if (!Engine->z)
        goto ExCSM; // branch to leave if set
    goto StopPlayerMove; // otherwise jump to impede player's movement

ChkPBtm: // get player's state
    SmbSetY (Engine, SmbPeek (Engine, Player_State));
    SmbCompare (Engine, SmbGetY (Engine), 0x00); // check for player's state set to normal
    if (!Engine->z)
        goto StopPlayerMove; // if not, branch to impede player's movement
    SmbSetY (Engine, SmbPeek (Engine, PlayerFacingDir)); // get player's facing direction
    SmbSetY (Engine, SmbGetY (Engine) - 1);
    if (!Engine->z)
        goto StopPlayerMove; // if facing left, branch to impede movement
    SmbCompare (Engine, SmbGetA (Engine), 0x6c); // otherwise check for pipe metatiles
    if (Engine->z)
        goto PipeDwnS; // if collided with sideways pipe (bottom), branch
    SmbCompare (Engine, SmbGetA (Engine), 0x1f); // if collided with water pipe (bottom), continue
    if (!Engine->z)
        goto StopPlayerMove; // otherwise branch to impede player's movement

PipeDwnS: // check player's attributes
    SmbSetA (Engine, SmbPeek (Engine, Player_SprAttrib));
    if (!Engine->z)
        goto PlyrPipe; // if already set, branch, do not play sound again
    SmbSetY (Engine, Sfx_PipeDown_Injury);
    SmbWriteByteRaw (Engine, Square1SoundQueue, SmbGetY (Engine)); // otherwise load pipedown/injury sound

PlyrPipe:
    SmbOraA (Engine, 0x20);
    SmbWriteByteRaw (Engine, Player_SprAttrib, SmbGetA (Engine)); // set background priority bit in player attributes
    SmbSetA (Engine, SmbPeek (Engine, Player_X_Position));
    SmbAndA (Engine, 0xf); // get lower nybble of player's horizontal coordinate
    if (Engine->z)
        goto ChkGERtn; // if at zero, branch ahead to skip this part
    SmbSetY (Engine, 0x00); // set default offset for timer setting data
    SmbSetA (Engine, SmbPeek (Engine, ScreenLeft_PageLoc)); // load page location for left side of screen
    if (Engine->z)
        goto SetCATmr; // if at page zero, use default offset
    SmbSetY (Engine, SmbGetY (Engine) + 1); // otherwise increment offset

SetCATmr: // set timer for change of area as appropriate
    SmbSetA (Engine, SmbPeek (Engine, AreaChangeTimerData + SmbGetY (Engine)));
    SmbWriteByteRaw (Engine, ChangeAreaTimer, SmbGetA (Engine));

ChkGERtn: // get number of game engine routine running
    SmbSetA (Engine, SmbPeek (Engine, GameEngineSubroutine));
    SmbCompare (Engine, SmbGetA (Engine), 0x07);
    if (Engine->z)
        goto ExCSM; // if running player entrance routine or
    SmbCompare (Engine, SmbGetA (Engine), 0x08); // player control routine, go ahead and branch to leave
    if (!Engine->z)
        goto ExCSM;
    SmbSetA (Engine, 0x02);
    SmbWriteByteRaw (Engine, GameEngineSubroutine, SmbGetA (Engine)); // otherwise set sideways pipe entry routine to run
    goto Return; // and leave

//------------------------------------------------------------------------

StopPlayerMove:
    JSR (Engine, ImpedePlayerMove, 464); // stop player's movement

ExCSM: // leave
    goto Return;

//------------------------------------------------------------------------

HandleCoinMetatile:
    JSR (Engine, ErACM, 465); // do sub to erase coin metatile from block buffer
    SmbIncMem (Engine, CoinTallyFor1Ups); // increment coin tally used for 1-up blocks
    goto GiveOneCoin; // update coin amount and tally on the screen

HandleAxeMetatile:
    SmbSetA (Engine, 0x00);
    SmbWriteByteRaw (Engine, OperMode_Task, SmbGetA (Engine)); // reset secondary mode
    SmbSetA (Engine, 0x02);
    SmbWriteByteRaw (Engine, OperMode, SmbGetA (Engine)); // set primary mode to autoctrl mode
    SmbSetA (Engine, 0x18);
    SmbWriteByteRaw (Engine, Player_X_Speed, SmbGetA (Engine)); // set horizontal speed and continue to erase axe metatile

ErACM: // load vertical high nybble offset for block buffer
    SmbSetY (Engine, SmbPeek (Engine, 0x02));
    SmbSetA (Engine, 0x00); // load blank metatile
    SmbWriteByteRaw (Engine, W(0x06) + SmbGetY (Engine), SmbGetA (Engine)); // store to remove old contents from block buffer
    goto RemoveCoin_Axe; // update the screen accordingly

HandleClimbing:
    SmbSetY (Engine, SmbPeek (Engine, 0x04)); // check low nybble of horizontal coordinate returned from
    SmbCompare (Engine, SmbGetY (Engine), 0x06); // collision detection routine against certain values, this
    if (!Engine->c)
        goto ExHC; // makes actual physical part of vine or flagpole thinner
    SmbCompare (Engine, SmbGetY (Engine), 0x0a); // than 16 pixels
    if (!Engine->c)
        goto ChkForFlagpole;

ExHC: // leave if too far left or too far right
    goto Return;

//------------------------------------------------------------------------

ChkForFlagpole:
    SmbCompare (Engine, SmbGetA (Engine), 0x24); // check climbing metatiles
    if (Engine->z)
        goto FlagpoleCollision; // branch if flagpole ball found
    SmbCompare (Engine, SmbGetA (Engine), 0x25);
    if (!Engine->z)
        goto VineCollision; // branch to alternate code if flagpole shaft not found

FlagpoleCollision:
    SmbSetA (Engine, SmbPeek (Engine, GameEngineSubroutine));
    SmbCompare (Engine, SmbGetA (Engine), 0x05); // check for end-of-level routine running
    if (Engine->z)
        goto PutPlayerOnVine; // if running, branch to end of climbing code
    SmbSetA (Engine, 0x01);
    SmbWriteByteRaw (Engine, PlayerFacingDir, SmbGetA (Engine)); // set player's facing direction to right
    SmbIncMem (Engine, ScrollLock); // set scroll lock flag
    SmbSetA (Engine, SmbPeek (Engine, GameEngineSubroutine));
    SmbCompare (Engine, SmbGetA (Engine), 0x04); // check for flagpole slide routine running
    if (Engine->z)
        goto RunFR; // if running, branch to end of flagpole code here
    SmbSetA (Engine, BulletBill_CannonVar); // load identifier for bullet bills (cannon variant)
    JSR (Engine, KillEnemies, 466); // get rid of them
    SmbSetA (Engine, Silence);
    SmbWriteByteRaw (Engine, EventMusicQueue, SmbGetA (Engine)); // silence music
    SmbShrA (Engine, 1);
    SmbWriteByteRaw (Engine, FlagpoleSoundQueue, SmbGetA (Engine)); // load flagpole sound into flagpole sound queue
    SmbSetX (Engine, 0x04); // start at end of vertical coordinate data
    SmbSetA (Engine, SmbPeek (Engine, Player_Y_Position));
    SmbWriteByteRaw (Engine, FlagpoleCollisionYPos, SmbGetA (Engine)); // store player's vertical coordinate here to be used later

ChkFlagpoleYPosLoop:
    SmbCompare (Engine, SmbGetA (Engine), M(FlagpoleYPosData + SmbGetX (Engine))); // compare with current vertical coordinate data
    if (Engine->c)
        goto MtchF; // if player's >= current, branch to use current offset
        SmbSetX (Engine, SmbGetX (Engine) - 1); // otherwise decrement offset to use
    if (!Engine->z)
        goto ChkFlagpoleYPosLoop; // do this until all data is checked (use last one if all checked)

MtchF: // store offset here to be used later
    SmbWriteByteRaw (Engine, FlagpoleScore, SmbGetX (Engine));

RunFR:
    SmbSetA (Engine, 0x04);
    SmbWriteByteRaw (Engine, GameEngineSubroutine, SmbGetA (Engine)); // set value to run flagpole slide routine
    goto PutPlayerOnVine; // jump to end of climbing code

VineCollision:
    SmbCompare (Engine, SmbGetA (Engine), 0x26); // check for climbing metatile used on vines
    if (!Engine->z)
        goto PutPlayerOnVine;
    SmbSetA (Engine, SmbPeek (Engine, Player_Y_Position)); // check player's vertical coordinate
    SmbCompare (Engine, SmbGetA (Engine), 0x20); // for being in status bar area
    if (Engine->c)
        goto PutPlayerOnVine; // branch if not that far up
    SmbSetA (Engine, 0x01);
    SmbWriteByteRaw (Engine, GameEngineSubroutine, SmbGetA (Engine)); // otherwise set to run autoclimb routine next frame

PutPlayerOnVine:
    SmbSetA (Engine, 0x03); // set player state to climbing
    SmbWriteByteRaw (Engine, Player_State, SmbGetA (Engine));
    SmbSetA (Engine, 0x00); // nullify player's horizontal speed
    SmbWriteByteRaw (Engine, Player_X_Speed, SmbGetA (Engine)); // and fractional horizontal movement force
    SmbWriteByteRaw (Engine, Player_X_MoveForce, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, Player_X_Position)); // get player's horizontal coordinate
    Engine->c = 1;
    SmbSbcA (Engine, M(ScreenLeft_X_Pos)); // subtract from left side horizontal coordinate
    SmbCompare (Engine, SmbGetA (Engine), 0x10);
    if (Engine->c)
        goto SetVXPl; // if 16 or more pixels difference, do not alter facing direction
    SmbSetA (Engine, 0x02);
    SmbWriteByteRaw (Engine, PlayerFacingDir, SmbGetA (Engine)); // otherwise force player to face left

SetVXPl: // get current facing direction, use as offset
    SmbSetY (Engine, SmbPeek (Engine, PlayerFacingDir));
    SmbSetA (Engine, SmbPeek (Engine, 0x06)); // get low byte of block buffer address
    SmbShlA (Engine, 1);
    SmbShlA (Engine, 1); // move low nybble to high
    SmbShlA (Engine, 1);
    SmbShlA (Engine, 1);
    Engine->c = 0;
    SmbAdcA (Engine, M(ClimbXPosAdder - 1 + SmbGetY (Engine))); // add pixels depending on facing direction
    SmbWriteByteRaw (Engine, Player_X_Position, SmbGetA (Engine)); // store as player's horizontal coordinate
    SmbSetA (Engine, SmbPeek (Engine, 0x06)); // get low byte of block buffer address again
    if (!Engine->z)
        goto ExPVne; // if not zero, branch
    SmbSetA (Engine, SmbPeek (Engine, ScreenRight_PageLoc)); // load page location of right side of screen
    Engine->c = 0;
    SmbAdcA (Engine, M(ClimbPLocAdder - 1 + SmbGetY (Engine))); // add depending on facing location
    SmbWriteByteRaw (Engine, Player_PageLoc, SmbGetA (Engine)); // store as player's page location

ExPVne: // finally, we're done!
    goto Return;

//------------------------------------------------------------------------

ChkInvisibleMTiles:
    SmbCompare (Engine, SmbGetA (Engine), 0x5f); // check for hidden coin block
    if (Engine->z)
        goto ExCInvT; // branch to leave if found
    SmbCompare (Engine, SmbGetA (Engine), 0x60); // check for hidden 1-up block

ExCInvT: // leave with zero flag set if either found
    goto Return;

//------------------------------------------------------------------------

ChkForLandJumpSpring:
    JSR (Engine, ChkJumpspringMetatiles, 467); // do sub to check if player landed on jumpspring
    if (!Engine->c)
        goto ExCJSp; // if carry not set, jumpspring not found, therefore leave
    SmbSetA (Engine, 0x70);
    SmbWriteByteRaw (Engine, VerticalForce, SmbGetA (Engine)); // otherwise set vertical movement force for player
    SmbSetA (Engine, 0xf9);
    SmbWriteByteRaw (Engine, JumpspringForce, SmbGetA (Engine)); // set default jumpspring force
    SmbSetA (Engine, 0x03);
    SmbWriteByteRaw (Engine, JumpspringTimer, SmbGetA (Engine)); // set jumpspring timer to be used later
    SmbShrA (Engine, 1);
    SmbWriteByteRaw (Engine, JumpspringAnimCtrl, SmbGetA (Engine)); // set jumpspring animation control to start animating

ExCJSp: // and leave
    goto Return;

//------------------------------------------------------------------------

ChkJumpspringMetatiles:
    SmbCompare (Engine, SmbGetA (Engine), 0x67); // check for top jumpspring metatile
    if (Engine->z)
        goto JSFnd; // branch to set carry if found
    SmbCompare (Engine, SmbGetA (Engine), 0x68); // check for bottom jumpspring metatile
    Engine->c = 0; // clear carry flag
    if (!Engine->z)
        goto NoJSFnd; // branch to use cleared carry if not found

JSFnd: // set carry if found
    Engine->c = 1;

NoJSFnd: // leave
    goto Return;

//------------------------------------------------------------------------

HandlePipeEntry:
    SmbSetA (Engine, SmbPeek (Engine, Up_Down_Buttons)); // check saved controller bits from earlier
    SmbAndA (Engine, 0x4); // for pressing down
    if (Engine->z)
        goto ExPipeE; // if not pressing down, branch to leave
    SmbSetA (Engine, SmbPeek (Engine, 0x00));
    SmbCompare (Engine, SmbGetA (Engine), 0x11); // check right foot metatile for warp pipe right metatile
    if (!Engine->z)
        goto ExPipeE; // branch to leave if not found
    SmbSetA (Engine, SmbPeek (Engine, 0x01));
    SmbCompare (Engine, SmbGetA (Engine), 0x10); // check left foot metatile for warp pipe left metatile
    if (!Engine->z)
        goto ExPipeE; // branch to leave if not found
    SmbSetA (Engine, 0x30);
    SmbWriteByteRaw (Engine, ChangeAreaTimer, SmbGetA (Engine)); // set timer for change of area
    SmbSetA (Engine, 0x03);
    SmbWriteByteRaw (Engine, GameEngineSubroutine, SmbGetA (Engine)); // set to run vertical pipe entry routine on next frame
    SmbSetA (Engine, Sfx_PipeDown_Injury);
    SmbWriteByteRaw (Engine, Square1SoundQueue, SmbGetA (Engine)); // load pipedown/injury sound
    SmbSetA (Engine, 0x20);
    SmbWriteByteRaw (Engine, Player_SprAttrib, SmbGetA (Engine)); // set background priority bit in player's attributes
    SmbSetA (Engine, SmbPeek (Engine, WarpZoneControl)); // check warp zone control
    if (Engine->z)
        goto ExPipeE; // branch to leave if none found
    SmbAndA (Engine, 0x3); // mask out all but 2 LSB
    SmbShlA (Engine, 1);
    SmbShlA (Engine, 1); // multiply by four
    SmbSetX (Engine, SmbGetA (Engine)); // save as offset to warp zone numbers (starts at left pipe)
    SmbSetA (Engine, SmbPeek (Engine, Player_X_Position)); // get player's horizontal position
    SmbCompare (Engine, SmbGetA (Engine), 0x60);
    if (!Engine->c)
        goto GetWNum; // if player at left, not near middle, use offset and skip ahead
    SmbSetX (Engine, SmbGetX (Engine) + 1); // otherwise increment for middle pipe
    SmbCompare (Engine, SmbGetA (Engine), 0xa0);
    if (!Engine->c)
        goto GetWNum; // if player at middle, but not too far right, use offset and skip
    SmbSetX (Engine, SmbGetX (Engine) + 1); // otherwise increment for last pipe

GetWNum: // get warp zone numbers
    SmbSetY (Engine, SmbPeek (Engine, WarpZoneNumbers + SmbGetX (Engine)));
    SmbSetY (Engine, SmbGetY (Engine) - 1); // decrement for use as world number
    SmbWriteByteRaw (Engine, WorldNumber, SmbGetY (Engine)); // store as world number and offset
    SmbSetX (Engine, SmbPeek (Engine, WorldAddrOffsets + SmbGetY (Engine))); // get offset to where this world's area offsets are
    SmbSetA (Engine, SmbPeek (Engine, AreaAddrOffsets + SmbGetX (Engine))); // get area offset based on world offset
    SmbWriteByteRaw (Engine, AreaPointer, SmbGetA (Engine)); // store area offset here to be used to change areas
    SmbSetA (Engine, Silence);
    SmbWriteByteRaw (Engine, EventMusicQueue, SmbGetA (Engine)); // silence music
    SmbSetA (Engine, 0x00);
    SmbWriteByteRaw (Engine, EntrancePage, SmbGetA (Engine)); // initialize starting page number
    SmbWriteByteRaw (Engine, AreaNumber, SmbGetA (Engine)); // initialize area number used for area address offset
    SmbWriteByteRaw (Engine, LevelNumber, SmbGetA (Engine)); // initialize level number used for world display
    SmbWriteByteRaw (Engine, AltEntranceControl, SmbGetA (Engine)); // initialize mode of entry
    SmbIncMem (Engine, Hidden1UpFlag); // set flag for hidden 1-up blocks
    SmbIncMem (Engine, FetchNewGameTimerFlag); // set flag to load new game timer

ExPipeE: // leave!!!
    goto Return;

//------------------------------------------------------------------------

ImpedePlayerMove:
    SmbSetA (Engine, 0x00); // initialize value here
    SmbSetY (Engine, SmbPeek (Engine, Player_X_Speed)); // get player's horizontal speed
    SmbSetX (Engine, SmbPeek (Engine, 0x00)); // check value set earlier for
    SmbSetX (Engine, SmbGetX (Engine) - 1); // left side collision
    if (!Engine->z)
        goto RImpd; // if right side collision, skip this part
    SmbSetX (Engine, SmbGetX (Engine) + 1); // return value to X
    SmbCompare (Engine, SmbGetY (Engine), 0x00); // if player moving to the left,
    if (Engine->n)
        goto ExIPM; // branch to invert bit and leave
    SmbSetA (Engine, 0xff); // otherwise load A with value to be used later
    goto NXSpd; // and jump to affect movement

RImpd: // return $02 to X
    SmbSetX (Engine, 0x02);
    SmbCompare (Engine, SmbGetY (Engine), 0x01); // if player moving to the right,
    if (!Engine->n)
        goto ExIPM; // branch to invert bit and leave
    SmbSetA (Engine, 0x01); // otherwise load A with value to be used here

NXSpd:
    SmbSetY (Engine, 0x10);
    SmbWriteByteRaw (Engine, SideCollisionTimer, SmbGetY (Engine)); // set timer of some sort
    SmbSetY (Engine, 0x00);
    SmbWriteByteRaw (Engine, Player_X_Speed, SmbGetY (Engine)); // nullify player's horizontal speed
    SmbCompare (Engine, SmbGetA (Engine), 0x00); // if value set in A not set to $ff,
    if (!Engine->n)
        goto PlatF; // branch ahead, do not decrement Y
    SmbSetY (Engine, SmbGetY (Engine) - 1); // otherwise decrement Y now

PlatF: // store Y as high bits of horizontal adder
    SmbWriteByteRaw (Engine, 0x00, SmbGetY (Engine));
    Engine->c = 0;
    SmbAdcA (Engine, M(Player_X_Position)); // add contents of A to player's horizontal
    SmbWriteByteRaw (Engine, Player_X_Position, SmbGetA (Engine)); // position to move player left or right
    SmbSetA (Engine, SmbPeek (Engine, Player_PageLoc));
    SmbAdcA (Engine, M(0x00)); // add high bits and carry to
    SmbWriteByteRaw (Engine, Player_PageLoc, SmbGetA (Engine)); // page location if necessary

ExIPM: // invert contents of X
    SmbSetA (Engine, SmbGetX (Engine));
    SmbEorA (Engine, 0xff);
    SmbAndA (Engine, M(Player_CollisionBits)); // mask out bit that was set here
    SmbWriteByteRaw (Engine, Player_CollisionBits, SmbGetA (Engine)); // store to clear bit
    goto Return;

//------------------------------------------------------------------------

CheckForSolidMTiles:
    JSR (Engine, GetMTileAttrib, 468); // find appropriate offset based on metatile's 2 MSB
    SmbCompare (Engine, SmbGetA (Engine), M(SolidMTileUpperExt + SmbGetX (Engine))); // compare current metatile with solid metatiles
    goto Return;

//------------------------------------------------------------------------

CheckForClimbMTiles:
    JSR (Engine, GetMTileAttrib, 469); // find appropriate offset based on metatile's 2 MSB
    SmbCompare (Engine, SmbGetA (Engine), M(ClimbMTileUpperExt + SmbGetX (Engine))); // compare current metatile with climbable metatiles
    goto Return;

//------------------------------------------------------------------------

CheckForCoinMTiles:
    SmbCompare (Engine, SmbGetA (Engine), 0xc2); // check for regular coin
    if (Engine->z)
        goto CoinSd; // branch if found
    SmbCompare (Engine, SmbGetA (Engine), 0xc3); // check for underwater coin
    if (Engine->z)
        goto CoinSd; // branch if found
    Engine->c = 0; // otherwise clear carry and leave
    goto Return;

//------------------------------------------------------------------------

CoinSd:
    SmbSetA (Engine, Sfx_CoinGrab);
    SmbWriteByteRaw (Engine, Square2SoundQueue, SmbGetA (Engine)); // load coin grab sound and leave
    goto Return;

//------------------------------------------------------------------------

GetMTileAttrib:
    SmbSetY (Engine, SmbGetA (Engine)); // save metatile value into Y
    SmbAndA (Engine, 0xc0); // mask out all but 2 MSB
    SmbShlA (Engine, 1);
    SmbRolA (Engine); // shift and rotate d7-d6 to d1-d0
    SmbRolA (Engine);
    SmbSetX (Engine, SmbGetA (Engine)); // use as offset for metatile data
    SmbSetA (Engine, SmbGetY (Engine)); // get original metatile value back

ExEBG: // leave
    goto Return;

//------------------------------------------------------------------------

EnemyToBGCollisionDet:
    SmbSetA (Engine, SmbPeek (Engine, Enemy_State + SmbGetX (Engine))); // check enemy state for d6 set
    SmbAndA (Engine, 0x20);
    if (!Engine->z)
        goto ExEBG; // if set, branch to leave
    JSR (Engine, SubtEnemyYPos, 470); // otherwise, do a subroutine here
    if (!Engine->c)
        goto ExEBG; // if enemy vertical coord + 62 < 68, branch to leave
    SmbSetY (Engine, SmbPeek (Engine, Enemy_ID + SmbGetX (Engine)));
    SmbCompare (Engine, SmbGetY (Engine), Spiny); // if enemy object is not spiny, branch elsewhere
    if (!Engine->z)
        goto DoIDCheckBGColl;
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Y_Position + SmbGetX (Engine)));
    SmbCompare (Engine, SmbGetA (Engine), 0x25); // if enemy vertical coordinate < 36 branch to leave
    if (!Engine->c)
        goto ExEBG;

DoIDCheckBGColl:
    SmbCompare (Engine, SmbGetY (Engine), GreenParatroopaJump); // check for some other enemy object
    if (!Engine->z)
        goto HBChk; // branch if not found
    goto EnemyJump; // otherwise jump elsewhere

HBChk: // check for hammer bro
    SmbCompare (Engine, SmbGetY (Engine), HammerBro);
    if (!Engine->z)
        goto CInvu; // branch if not found
    goto HammerBroBGColl; // otherwise jump elsewhere

CInvu: // if enemy object is spiny, branch
    SmbCompare (Engine, SmbGetY (Engine), Spiny);
    if (Engine->z)
        goto YesIn;
    SmbCompare (Engine, SmbGetY (Engine), PowerUpObject); // if special power-up object, branch
    if (Engine->z)
        goto YesIn;
    SmbCompare (Engine, SmbGetY (Engine), 0x07); // if enemy object =>$07, branch to leave
    if (Engine->c)
        goto ExEBGChk;

YesIn: // if enemy object < $07, or = $12 or $2e, do this sub
    JSR (Engine, ChkUnderEnemy, 471);
    if (!Engine->z)
        goto HandleEToBGCollision; // if block underneath enemy, branch

NoEToBGCollision:
    goto ChkForRedKoopa; // otherwise skip and do something else

HandleEToBGCollision:
    JSR (Engine, ChkForNonSolids, 472); // if something is underneath enemy, find out what
    if (Engine->z)
        goto NoEToBGCollision; // if blank $26, coins, or hidden blocks, jump, enemy falls through
    SmbCompare (Engine, SmbGetA (Engine), 0x23);
    if (!Engine->z)
        goto LandEnemyProperly; // check for blank metatile $23 and branch if not found
    SmbSetY (Engine, SmbPeek (Engine, 0x02)); // get vertical coordinate used to find block
    SmbSetA (Engine, 0x00); // store default blank metatile in that spot so we won't
    SmbWriteByteRaw (Engine, W(0x06) + SmbGetY (Engine), SmbGetA (Engine)); // trigger this routine accidentally again
    SmbSetA (Engine, SmbPeek (Engine, Enemy_ID + SmbGetX (Engine)));
    SmbCompare (Engine, SmbGetA (Engine), 0x15); // if enemy object => $15, branch ahead
    if (Engine->c)
        goto ChkToStunEnemies;
    SmbCompare (Engine, SmbGetA (Engine), Goomba); // if enemy object not goomba, branch ahead of this routine
    if (!Engine->z)
        goto GiveOEPoints;
    JSR (Engine, KillEnemyAboveBlock, 473); // if enemy object IS goomba, do this sub

GiveOEPoints:
    SmbSetA (Engine, 0x01); // award 100 points for hitting block beneath enemy
    JSR (Engine, SetupFloateyNumber, 474);

ChkToStunEnemies:
    SmbCompare (Engine, SmbGetA (Engine), 0x09); // perform many comparisons on enemy object identifier
    if (!Engine->c)
        goto SetStun;
    SmbCompare (Engine, SmbGetA (Engine), 0x11); // if the enemy object identifier is equal to the values
    if (Engine->c)
        goto SetStun; // $09, $0e, $0f or $10, it will be modified, and not
    SmbCompare (Engine, SmbGetA (Engine), 0x0a); // modified if not any of those values, note that piranha plant will
    if (!Engine->c)
        goto Demote; // always fail this test because A will still have vertical
    SmbCompare (Engine, SmbGetA (Engine), PiranhaPlant); // coordinate from previous addition, also these comparisons
    if (!Engine->c)
        goto SetStun; // are only necessary if branching from $d7a1

Demote: // erase all but LSB, essentially turning enemy object
    SmbAndA (Engine, 0x1);
    SmbWriteByteRaw (Engine, Enemy_ID + SmbGetX (Engine), SmbGetA (Engine)); // into green or red koopa troopa to demote them

SetStun: // load enemy state
    SmbSetA (Engine, SmbPeek (Engine, Enemy_State + SmbGetX (Engine)));
    SmbAndA (Engine, 0xf0); // save high nybble
    SmbOraA (Engine, 0x2);
    SmbWriteByteRaw (Engine, Enemy_State + SmbGetX (Engine), SmbGetA (Engine)); // set d1 of enemy state
    SmbDecMem (Engine, Enemy_Y_Position + SmbGetX (Engine));
    SmbDecMem (Engine, Enemy_Y_Position + SmbGetX (Engine)); // subtract two pixels from enemy's vertical position
    SmbSetA (Engine, SmbPeek (Engine, Enemy_ID + SmbGetX (Engine)));
    SmbCompare (Engine, SmbGetA (Engine), Bloober); // check for bloober object
    if (Engine->z)
        goto SetWYSpd;
    SmbSetA (Engine, 0xfd); // set default vertical speed
    SmbSetY (Engine, SmbPeek (Engine, AreaType));
    if (!Engine->z)
        goto SetNotW; // if area type not water, set as speed, otherwise

SetWYSpd: // change the vertical speed
    SmbSetA (Engine, 0xff);

SetNotW: // set vertical speed now
    SmbWriteByteRaw (Engine, Enemy_Y_Speed + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetY (Engine, 0x01);
    JSR (Engine, PlayerEnemyDiff, 475); // get horizontal difference between player and enemy object
    if (!Engine->n)
        goto ChkBBill; // branch if enemy is to the right of player
    SmbSetY (Engine, SmbGetY (Engine) + 1); // increment Y if not

ChkBBill:
    SmbSetA (Engine, SmbPeek (Engine, Enemy_ID + SmbGetX (Engine)));
    SmbCompare (Engine, SmbGetA (Engine), BulletBill_CannonVar); // check for bullet bill (cannon variant)
    if (Engine->z)
        goto NoCDirF;
    SmbCompare (Engine, SmbGetA (Engine), BulletBill_FrenzyVar); // check for bullet bill (frenzy variant)
    if (Engine->z)
        goto NoCDirF; // branch if either found, direction does not change
    SmbWriteByteRaw (Engine, Enemy_MovingDir + SmbGetX (Engine), SmbGetY (Engine)); // store as moving direction

NoCDirF: // decrement and use as offset
    SmbSetY (Engine, SmbGetY (Engine) - 1);
    SmbSetA (Engine, SmbPeek (Engine, EnemyBGCXSpdData + SmbGetY (Engine))); // get proper horizontal speed
    SmbWriteByteRaw (Engine, Enemy_X_Speed + SmbGetX (Engine), SmbGetA (Engine)); // and store, then leave

ExEBGChk:
    goto Return;

//------------------------------------------------------------------------

LandEnemyProperly:
    SmbSetA (Engine, SmbPeek (Engine, 0x04)); // check lower nybble of vertical coordinate saved earlier
    Engine->c = 1;
    SmbSbcA (Engine, 0x08); // subtract eight pixels
    SmbCompare (Engine, SmbGetA (Engine), 0x05); // used to determine whether enemy landed from falling
    if (Engine->c)
        goto ChkForRedKoopa; // branch if lower nybble in range of $0d-$0f before subtract
    SmbSetA (Engine, SmbPeek (Engine, Enemy_State + SmbGetX (Engine)));
    SmbAndA (Engine, 0x40); // branch if d6 in enemy state is set
    if (!Engine->z)
        goto LandEnemyInitState;
    SmbSetA (Engine, SmbPeek (Engine, Enemy_State + SmbGetX (Engine)));
    SmbShlA (Engine, 1); // branch if d7 in enemy state is not set
    if (!Engine->c)
        goto ChkLandedEnemyState;

SChkA: // if lower nybble < $0d, d7 set but d6 not set, jump here
    goto DoEnemySideCheck;

ChkLandedEnemyState:
    SmbSetA (Engine, SmbPeek (Engine, Enemy_State + SmbGetX (Engine))); // if enemy in normal state, branch back to jump here
    if (Engine->z)
        goto SChkA;
    SmbCompare (Engine, SmbGetA (Engine), 0x05); // if in state used by spiny's egg
    if (Engine->z)
        goto ProcEnemyDirection; // then branch elsewhere
    SmbCompare (Engine, SmbGetA (Engine), 0x03); // if already in state used by koopas and buzzy beetles
    if (Engine->c)
        goto ExSteChk; // or in higher numbered state, branch to leave
    SmbSetA (Engine, SmbPeek (Engine, Enemy_State + SmbGetX (Engine))); // load enemy state again (why?)
    SmbCompare (Engine, SmbGetA (Engine), 0x02); // if not in $02 state (used by koopas and buzzy beetles)
    if (!Engine->z)
        goto ProcEnemyDirection; // then branch elsewhere
    SmbSetA (Engine, 0x10); // load default timer here
    SmbSetY (Engine, SmbPeek (Engine, Enemy_ID + SmbGetX (Engine))); // check enemy identifier for spiny
    SmbCompare (Engine, SmbGetY (Engine), Spiny);
    if (!Engine->z)
        goto SetForStn; // branch if not found
    SmbSetA (Engine, 0x00); // set timer for $00 if spiny

SetForStn: // set timer here
    SmbWriteByteRaw (Engine, EnemyIntervalTimer + SmbGetX (Engine), SmbGetA (Engine));
    SmbSetA (Engine, 0x03); // set state here, apparently used to render
    SmbWriteByteRaw (Engine, Enemy_State + SmbGetX (Engine), SmbGetA (Engine)); // upside-down koopas and buzzy beetles
    JSR (Engine, EnemyLanding, 476); // then land it properly

ExSteChk: // then leave
    goto Return;

//------------------------------------------------------------------------

ProcEnemyDirection:
    SmbSetA (Engine, SmbPeek (Engine, Enemy_ID + SmbGetX (Engine))); // check enemy identifier for goomba
    SmbCompare (Engine, SmbGetA (Engine), Goomba); // branch if found
    if (Engine->z)
        goto LandEnemyInitState;
    SmbCompare (Engine, SmbGetA (Engine), Spiny); // check for spiny
    if (!Engine->z)
        goto InvtD; // branch if not found
    SmbSetA (Engine, 0x01);
    SmbWriteByteRaw (Engine, Enemy_MovingDir + SmbGetX (Engine), SmbGetA (Engine)); // send enemy moving to the right by default
    SmbSetA (Engine, 0x08);
    SmbWriteByteRaw (Engine, Enemy_X_Speed + SmbGetX (Engine), SmbGetA (Engine)); // set horizontal speed accordingly
    SmbSetA (Engine, SmbPeek (Engine, FrameCounter));
    SmbAndA (Engine, 0x7); // if timed appropriately, spiny will skip over
    if (Engine->z)
        goto LandEnemyInitState; // trying to face the player

InvtD: // load 1 for enemy to face the left (inverted here)
    SmbSetY (Engine, 0x01);
    JSR (Engine, PlayerEnemyDiff, 477); // get horizontal difference between player and enemy
    if (!Engine->n)
        goto CNwCDir; // if enemy to the right of player, branch
    SmbSetY (Engine, SmbGetY (Engine) + 1); // if to the left, increment by one for enemy to face right (inverted)

CNwCDir:
    SmbSetA (Engine, SmbGetY (Engine));
    SmbCompare (Engine, SmbGetA (Engine), M(Enemy_MovingDir + SmbGetX (Engine))); // compare direction in A with current direction in memory
    if (!Engine->z)
        goto LandEnemyInitState;
    JSR (Engine, ChkForBump_HammerBroJ, 478); // if equal, not facing in correct dir, do sub to turn around

LandEnemyInitState:
    JSR (Engine, EnemyLanding, 479); // land enemy properly
    SmbSetA (Engine, SmbPeek (Engine, Enemy_State + SmbGetX (Engine)));
    SmbAndA (Engine, 0x80); // if d7 of enemy state is set, branch
    if (!Engine->z)
        goto NMovShellFallBit;
    SmbSetA (Engine, 0x00); // otherwise initialize enemy state and leave
    SmbWriteByteRaw (Engine, Enemy_State + SmbGetX (Engine), SmbGetA (Engine)); // note this will also turn spiny's egg into spiny
    goto Return;

//------------------------------------------------------------------------

NMovShellFallBit:
    SmbSetA (Engine, SmbPeek (Engine, Enemy_State + SmbGetX (Engine))); // nullify d6 of enemy state, save other bits
    SmbAndA (Engine, 0xbf); // and store, then leave
    SmbWriteByteRaw (Engine, Enemy_State + SmbGetX (Engine), SmbGetA (Engine));
    goto Return;

//------------------------------------------------------------------------

ChkForRedKoopa:
    SmbSetA (Engine, SmbPeek (Engine, Enemy_ID + SmbGetX (Engine))); // check for red koopa troopa $03
    SmbCompare (Engine, SmbGetA (Engine), RedKoopa);
    if (!Engine->z)
        goto Chk2MSBSt; // branch if not found
    SmbSetA (Engine, SmbPeek (Engine, Enemy_State + SmbGetX (Engine)));
    if (Engine->z)
        goto ChkForBump_HammerBroJ; // if enemy found and in normal state, branch

Chk2MSBSt: // save enemy state into Y
    SmbSetA (Engine, SmbPeek (Engine, Enemy_State + SmbGetX (Engine)));
    SmbSetY (Engine, SmbGetA (Engine));
    SmbShlA (Engine, 1); // check for d7 set
    if (!Engine->c)
        goto GetSteFromD; // branch if not set
    SmbSetA (Engine, SmbPeek (Engine, Enemy_State + SmbGetX (Engine)));
    SmbOraA (Engine, 0x40); // set d6
    goto SetD6Ste; // jump ahead of this part

GetSteFromD: // load new enemy state with old as offset
    SmbSetA (Engine, SmbPeek (Engine, EnemyBGCStateData + SmbGetY (Engine)));

SetD6Ste: // set as new state
    SmbWriteByteRaw (Engine, Enemy_State + SmbGetX (Engine), SmbGetA (Engine));

DoEnemySideCheck:
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Y_Position + SmbGetX (Engine))); // if enemy within status bar, branch to leave
    SmbCompare (Engine, SmbGetA (Engine), 0x20); // because there's nothing there that impedes movement
    if (!Engine->c)
        goto ExESdeC;
    SmbSetY (Engine, 0x16); // start by finding block to the left of enemy ($00,$14)
    SmbSetA (Engine, 0x02); // set value here in what is also used as
    SmbWriteByteRaw (Engine, 0xeb, SmbGetA (Engine)); // OAM data offset

SdeCLoop: // check value
    SmbSetA (Engine, SmbPeek (Engine, 0xeb));
    SmbCompare (Engine, SmbGetA (Engine), M(Enemy_MovingDir + SmbGetX (Engine))); // compare value against moving direction
    if (!Engine->z)
        goto NextSdeC; // branch if different and do not seek block there
    SmbSetA (Engine, 0x01); // set flag in A for save horizontal coordinate 
    JSR (Engine, BlockBufferChk_Enemy, 480); // find block to left or right of enemy object
    if (Engine->z)
        goto NextSdeC; // if nothing found, branch
    JSR (Engine, ChkForNonSolids, 481); // check for non-solid blocks
    if (!Engine->z)
        goto ChkForBump_HammerBroJ; // branch if not found

NextSdeC: // move to the next direction
    SmbDecMem (Engine, 0xeb);
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbCompare (Engine, SmbGetY (Engine), 0x18); // increment Y, loop only if Y < $18, thus we check
    if (!Engine->c)
        goto SdeCLoop; // enemy ($00, $14) and ($10, $14) pixel coordinates

ExESdeC:
    goto Return;

//------------------------------------------------------------------------

ChkForBump_HammerBroJ:
    SmbCompare (Engine, SmbGetX (Engine), 0x05); // check if we're on the special use slot
    if (Engine->z)
        goto NoBump; // and if so, branch ahead and do not play sound
    SmbSetA (Engine, SmbPeek (Engine, Enemy_State + SmbGetX (Engine))); // if enemy state d7 not set, branch
    SmbShlA (Engine, 1); // ahead and do not play sound
    if (!Engine->c)
        goto NoBump;
    SmbSetA (Engine, Sfx_Bump); // otherwise, play bump sound
    SmbWriteByteRaw (Engine, Square1SoundQueue, SmbGetA (Engine)); // sound will never be played if branching from ChkForRedKoopa

NoBump: // check for hammer bro
    SmbSetA (Engine, SmbPeek (Engine, Enemy_ID + SmbGetX (Engine)));
    SmbCompare (Engine, SmbGetA (Engine), 0x05);
    if (!Engine->z)
        goto InvEnemyDir; // branch if not found
    SmbSetA (Engine, 0x00);
    SmbWriteByteRaw (Engine, 0x00, SmbGetA (Engine)); // initialize value here for bitmask  
    SmbSetY (Engine, 0xfa); // load default vertical speed for jumping
    goto SetHJ; // jump to code that makes hammer bro jump

InvEnemyDir:
    goto RXSpd; // jump to turn the enemy around

PlayerEnemyDiff:
    SmbSetA (Engine, SmbPeek (Engine, Enemy_X_Position + SmbGetX (Engine))); // get distance between enemy object's
    Engine->c = 1; // horizontal coordinate and the player's
    SmbSbcA (Engine, M(Player_X_Position)); // horizontal coordinate
    SmbWriteByteRaw (Engine, 0x00, SmbGetA (Engine)); // and store here
    SmbSetA (Engine, SmbPeek (Engine, Enemy_PageLoc + SmbGetX (Engine)));
    SmbSbcA (Engine, M(Player_PageLoc)); // subtract borrow, then leave
    goto Return;

//------------------------------------------------------------------------

EnemyLanding:
    JSR (Engine, InitVStf, 482); // do something here to vertical speed and something else
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Y_Position + SmbGetX (Engine)));
    SmbAndA (Engine, 0xf0); // save high nybble of vertical coordinate, and
    SmbOraA (Engine, 0x8); // set d3, then store, probably used to set enemy object
    SmbWriteByteRaw (Engine, Enemy_Y_Position + SmbGetX (Engine), SmbGetA (Engine)); // neatly on whatever it's landing on
    goto Return;

//------------------------------------------------------------------------

SubtEnemyYPos:
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Y_Position + SmbGetX (Engine))); // add 62 pixels to enemy object's
    Engine->c = 0; // vertical coordinate
    SmbAdcA (Engine, 0x3e);
    SmbCompare (Engine, SmbGetA (Engine), 0x44); // compare against a certain range
    goto Return; // and leave with flags set for conditional branch

//------------------------------------------------------------------------

EnemyJump:
    JSR (Engine, SubtEnemyYPos, 483); // do a sub here
    if (!Engine->c)
        goto DoSide; // if enemy vertical coord + 62 < 68, branch to leave
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Y_Speed + SmbGetX (Engine)));
    Engine->c = 0; // add two to vertical speed
    SmbAdcA (Engine, 0x02);
    SmbCompare (Engine, SmbGetA (Engine), 0x03); // if green paratroopa not falling, branch ahead
    if (!Engine->c)
        goto DoSide;
    JSR (Engine, ChkUnderEnemy, 484); // otherwise, check to see if green paratroopa is 
    if (Engine->z)
        goto DoSide; // standing on anything, then branch to same place if not
    JSR (Engine, ChkForNonSolids, 485); // check for non-solid blocks
    if (Engine->z)
        goto DoSide; // branch if found
    JSR (Engine, EnemyLanding, 486); // change vertical coordinate and speed
    SmbSetA (Engine, 0xfd);
    SmbWriteByteRaw (Engine, Enemy_Y_Speed + SmbGetX (Engine), SmbGetA (Engine)); // make the paratroopa jump again

DoSide: // check for horizontal blockage, then leave
    goto DoEnemySideCheck;

HammerBroBGColl:
    JSR (Engine, ChkUnderEnemy, 487); // check to see if hammer bro is standing on anything
    if (Engine->z)
        goto NoUnderHammerBro;
    SmbCompare (Engine, SmbGetA (Engine), 0x23); // check for blank metatile $23 and branch if not found
    if (!Engine->z)
        goto UnderHammerBro;

KillEnemyAboveBlock:
    JSR (Engine, ShellOrBlockDefeat, 488); // do this sub to kill enemy
    SmbSetA (Engine, 0xfc); // alter vertical speed of enemy and leave
    SmbWriteByteRaw (Engine, Enemy_Y_Speed + SmbGetX (Engine), SmbGetA (Engine));
    goto Return;

//------------------------------------------------------------------------

UnderHammerBro:
    SmbSetA (Engine, SmbPeek (Engine, EnemyFrameTimer + SmbGetX (Engine))); // check timer used by hammer bro
    if (!Engine->z)
        goto NoUnderHammerBro; // branch if not expired
    SmbSetA (Engine, SmbPeek (Engine, Enemy_State + SmbGetX (Engine)));
    SmbAndA (Engine, 0x88); // save d7 and d3 from enemy state, nullify other bits
    SmbWriteByteRaw (Engine, Enemy_State + SmbGetX (Engine), SmbGetA (Engine)); // and store
    JSR (Engine, EnemyLanding, 489); // modify vertical coordinate, speed and something else
    goto DoEnemySideCheck; // then check for horizontal blockage and leave

NoUnderHammerBro:
    SmbSetA (Engine, SmbPeek (Engine, Enemy_State + SmbGetX (Engine))); // if hammer bro is not standing on anything, set d0
    SmbOraA (Engine, 0x01); // in the enemy state to indicate jumping or falling, then leave
    SmbWriteByteRaw (Engine, Enemy_State + SmbGetX (Engine), SmbGetA (Engine));
    goto Return;

//------------------------------------------------------------------------

ChkUnderEnemy:
    SmbSetA (Engine, 0x00); // set flag in A for save vertical coordinate
    SmbSetY (Engine, 0x15); // set Y to check the bottom middle (8,18) of enemy object
    goto BlockBufferChk_Enemy; // hop to it!

ChkForNonSolids:
    SmbCompare (Engine, SmbGetA (Engine), 0x26); // blank metatile used for vines?
    if (Engine->z)
        goto NSFnd;
    SmbCompare (Engine, SmbGetA (Engine), 0xc2); // regular coin?
    if (Engine->z)
        goto NSFnd;
    SmbCompare (Engine, SmbGetA (Engine), 0xc3); // underwater coin?
    if (Engine->z)
        goto NSFnd;
    SmbCompare (Engine, SmbGetA (Engine), 0x5f); // hidden coin block?
    if (Engine->z)
        goto NSFnd;
    SmbCompare (Engine, SmbGetA (Engine), 0x60); // hidden 1-up block?

NSFnd:
    goto Return;

//------------------------------------------------------------------------

FireballBGCollision:
    SmbSetA (Engine, SmbPeek (Engine, Fireball_Y_Position + SmbGetX (Engine))); // check fireball's vertical coordinate
    SmbCompare (Engine, SmbGetA (Engine), 0x18);
    if (!Engine->c)
        goto ClearBounceFlag; // if within the status bar area of the screen, branch ahead
    JSR (Engine, BlockBufferChk_FBall, 490); // do fireball to background collision detection on bottom of it
    if (Engine->z)
        goto ClearBounceFlag; // if nothing underneath fireball, branch
    JSR (Engine, ChkForNonSolids, 491); // check for non-solid metatiles
    if (Engine->z)
        goto ClearBounceFlag; // branch if any found
    SmbSetA (Engine, SmbPeek (Engine, Fireball_Y_Speed + SmbGetX (Engine))); // if fireball's vertical speed set to move upwards,
    if (Engine->n)
        goto InitFireballExplode; // branch to set exploding bit in fireball's state
    SmbSetA (Engine, SmbPeek (Engine, FireballBouncingFlag + SmbGetX (Engine))); // if bouncing flag already set,
    if (!Engine->z)
        goto InitFireballExplode; // branch to set exploding bit in fireball's state
    SmbSetA (Engine, 0xfd);
    SmbWriteByteRaw (Engine, Fireball_Y_Speed + SmbGetX (Engine), SmbGetA (Engine)); // otherwise set vertical speed to move upwards (give it bounce)
    SmbSetA (Engine, 0x01);
    SmbWriteByteRaw (Engine, FireballBouncingFlag + SmbGetX (Engine), SmbGetA (Engine)); // set bouncing flag
    SmbSetA (Engine, SmbPeek (Engine, Fireball_Y_Position + SmbGetX (Engine)));
    SmbAndA (Engine, 0xf8); // modify vertical coordinate to land it properly
    SmbWriteByteRaw (Engine, Fireball_Y_Position + SmbGetX (Engine), SmbGetA (Engine)); // store as new vertical coordinate
    goto Return; // leave

//------------------------------------------------------------------------

ClearBounceFlag:
    SmbSetA (Engine, 0x00);
    SmbWriteByteRaw (Engine, FireballBouncingFlag + SmbGetX (Engine), SmbGetA (Engine)); // clear bouncing flag by default
    goto Return; // leave

//------------------------------------------------------------------------

InitFireballExplode:
    SmbSetA (Engine, 0x80);
    SmbWriteByteRaw (Engine, Fireball_State + SmbGetX (Engine), SmbGetA (Engine)); // set exploding flag in fireball's state
    SmbSetA (Engine, Sfx_Bump);
    SmbWriteByteRaw (Engine, Square1SoundQueue, SmbGetA (Engine)); // load bump sound
    goto Return; // leave

//------------------------------------------------------------------------

GetFireballBoundBox:
    SmbSetA (Engine, SmbGetX (Engine)); // add seven bytes to offset
    Engine->c = 0; // to use in routines as offset for fireball
    SmbAdcA (Engine, 0x07);
    SmbSetX (Engine, SmbGetA (Engine));
    SmbSetY (Engine, 0x02); // set offset for relative coordinates
    if (!Engine->z)
        goto FBallB; // unconditional branch

GetMiscBoundBox:
    SmbSetA (Engine, SmbGetX (Engine)); // add nine bytes to offset
    Engine->c = 0; // to use in routines as offset for misc object
    SmbAdcA (Engine, 0x09);
    SmbSetX (Engine, SmbGetA (Engine));
    SmbSetY (Engine, 0x06); // set offset for relative coordinates

FBallB: // get bounding box coordinates
    JSR (Engine, BoundingBoxCore, 492);
    goto CheckRightScreenBBox; // jump to handle any offscreen coordinates

GetEnemyBoundBox:
    SmbSetY (Engine, 0x48); // store bitmask here for now
    SmbWriteByteRaw (Engine, 0x00, SmbGetY (Engine));
    SmbSetY (Engine, 0x44); // store another bitmask here for now and jump
    goto GetMaskedOffScrBits;

SmallPlatformBoundBox:
    SmbSetY (Engine, 0x08); // store bitmask here for now
    SmbWriteByteRaw (Engine, 0x00, SmbGetY (Engine));
    SmbSetY (Engine, 0x04); // store another bitmask here for now

GetMaskedOffScrBits:
    SmbSetA (Engine, SmbPeek (Engine, Enemy_X_Position + SmbGetX (Engine))); // get enemy object position relative
    Engine->c = 1; // to the left side of the screen
    SmbSbcA (Engine, M(ScreenLeft_X_Pos));
    SmbWriteByteRaw (Engine, 0x01, SmbGetA (Engine)); // store here
    SmbSetA (Engine, SmbPeek (Engine, Enemy_PageLoc + SmbGetX (Engine))); // subtract borrow from current page location
    SmbSbcA (Engine, M(ScreenLeft_PageLoc)); // of left side
    if (Engine->n)
        goto CMBits; // if enemy object is beyond left edge, branch
    SmbOraA (Engine, M(0x01));
    if (Engine->z)
        goto CMBits; // if precisely at the left edge, branch
    SmbSetY (Engine, SmbPeek (Engine, 0x00)); // if to the right of left edge, use value in $00 for A

CMBits: // otherwise use contents of Y
    SmbSetA (Engine, SmbGetY (Engine));
    SmbAndA (Engine, M(Enemy_OffscreenBits)); // preserve bitwise whatever's in here
    SmbWriteByteRaw (Engine, EnemyOffscrBitsMasked + SmbGetX (Engine), SmbGetA (Engine)); // save masked offscreen bits here
    if (!Engine->z)
        goto MoveBoundBoxOffscreen; // if anything set here, branch
    goto SetupEOffsetFBBox; // otherwise, do something else

LargePlatformBoundBox:
    SmbSetX (Engine, SmbGetX (Engine) + 1); // increment X to get the proper offset
    JSR (Engine, GetXOffscreenBits, 493); // then jump directly to the sub for horizontal offscreen bits
    SmbSetX (Engine, SmbGetX (Engine) - 1); // decrement to return to original offset
    SmbCompare (Engine, SmbGetA (Engine), 0xfe); // if completely offscreen, branch to put entire bounding
    if (Engine->c)
        goto MoveBoundBoxOffscreen; // box offscreen, otherwise start getting coordinates

SetupEOffsetFBBox:
    SmbSetA (Engine, SmbGetX (Engine)); // add 1 to offset to properly address
    Engine->c = 0; // the enemy object memory locations
    SmbAdcA (Engine, 0x01);
    SmbSetX (Engine, SmbGetA (Engine));
    SmbSetY (Engine, 0x01); // load 1 as offset here, same reason
    JSR (Engine, BoundingBoxCore, 494); // do a sub to get the coordinates of the bounding box
    goto CheckRightScreenBBox; // jump to handle offscreen coordinates of bounding box

MoveBoundBoxOffscreen:
    SmbSetA (Engine, SmbGetX (Engine)); // multiply offset by 4
    SmbShlA (Engine, 1);
    SmbShlA (Engine, 1);
    SmbSetY (Engine, SmbGetA (Engine)); // use as offset here
    SmbSetA (Engine, 0xff);
    SmbWriteByteRaw (Engine, EnemyBoundingBoxCoord + SmbGetY (Engine), SmbGetA (Engine)); // load value into four locations here and leave
    SmbWriteByteRaw (Engine, EnemyBoundingBoxCoord + 1 + SmbGetY (Engine), SmbGetA (Engine));
    SmbWriteByteRaw (Engine, EnemyBoundingBoxCoord + 2 + SmbGetY (Engine), SmbGetA (Engine));
    SmbWriteByteRaw (Engine, EnemyBoundingBoxCoord + 3 + SmbGetY (Engine), SmbGetA (Engine));
    goto Return;

//------------------------------------------------------------------------

BoundingBoxCore:
    SmbWriteByteRaw (Engine, 0x00, SmbGetX (Engine)); // save offset here
    SmbSetA (Engine, SmbPeek (Engine, SprObject_Rel_YPos + SmbGetY (Engine))); // store object coordinates relative to screen
    SmbWriteByteRaw (Engine, 0x02, SmbGetA (Engine)); // vertically and horizontally, respectively
    SmbSetA (Engine, SmbPeek (Engine, SprObject_Rel_XPos + SmbGetY (Engine)));
    SmbWriteByteRaw (Engine, 0x01, SmbGetA (Engine));
    SmbSetA (Engine, SmbGetX (Engine)); // multiply offset by four and save to stack
    SmbShlA (Engine, 1);
    SmbShlA (Engine, 1);
    SmbPha (Engine);
    SmbSetY (Engine, SmbGetA (Engine)); // use as offset for Y, X is left alone
    SmbSetA (Engine, SmbPeek (Engine, SprObj_BoundBoxCtrl + SmbGetX (Engine))); // load value here to be used as offset for X
    SmbShlA (Engine, 1); // multiply that by four and use as X
    SmbShlA (Engine, 1);
    SmbSetX (Engine, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, 0x01)); // add the first number in the bounding box data to the
    Engine->c = 0; // relative horizontal coordinate using enemy object offset
    SmbAdcA (Engine, M(BoundBoxCtrlData + SmbGetX (Engine))); // and store somewhere using same offset * 4
    SmbWriteByteRaw (Engine, BoundingBox_UL_Corner + SmbGetY (Engine), SmbGetA (Engine)); // store here
    SmbSetA (Engine, SmbPeek (Engine, 0x01));
    Engine->c = 0;
    SmbAdcA (Engine, M(BoundBoxCtrlData + 2 + SmbGetX (Engine))); // add the third number in the bounding box data to the
    SmbWriteByteRaw (Engine, BoundingBox_LR_Corner + SmbGetY (Engine), SmbGetA (Engine)); // relative horizontal coordinate and store
    SmbSetX (Engine, SmbGetX (Engine) + 1); // increment both offsets
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbSetA (Engine, SmbPeek (Engine, 0x02)); // add the second number to the relative vertical coordinate
    Engine->c = 0; // using incremented offset and store using the other
    SmbAdcA (Engine, M(BoundBoxCtrlData + SmbGetX (Engine))); // incremented offset
    SmbWriteByteRaw (Engine, BoundingBox_UL_Corner + SmbGetY (Engine), SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, 0x02));
    Engine->c = 0;
    SmbAdcA (Engine, M(BoundBoxCtrlData + 2 + SmbGetX (Engine))); // add the fourth number to the relative vertical coordinate
    SmbWriteByteRaw (Engine, BoundingBox_LR_Corner + SmbGetY (Engine), SmbGetA (Engine)); // and store
    SmbPla (Engine); // get original offset loaded into $00 * y from stack
    SmbSetY (Engine, SmbGetA (Engine)); // use as Y
    SmbSetX (Engine, SmbPeek (Engine, 0x00)); // get original offset and use as X again
    goto Return;

//------------------------------------------------------------------------

CheckRightScreenBBox:
    SmbSetA (Engine, SmbPeek (Engine, ScreenLeft_X_Pos)); // add 128 pixels to left side of screen
    Engine->c = 0; // and store as horizontal coordinate of middle
    SmbAdcA (Engine, 0x80);
    SmbWriteByteRaw (Engine, 0x02, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, ScreenLeft_PageLoc)); // add carry to page location of left side of screen
    SmbAdcA (Engine, 0x00); // and store as page location of middle
    SmbWriteByteRaw (Engine, 0x01, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, SprObject_X_Position + SmbGetX (Engine))); // get horizontal coordinate
    SmbCompare (Engine, SmbGetA (Engine), M(0x02)); // compare against middle horizontal coordinate
    SmbSetA (Engine, SmbPeek (Engine, SprObject_PageLoc + SmbGetX (Engine))); // get page location
    SmbSbcA (Engine, M(0x01)); // subtract from middle page location
    if (!Engine->c)
        goto CheckLeftScreenBBox; // if object is on the left side of the screen, branch
    SmbSetA (Engine, SmbPeek (Engine, BoundingBox_DR_XPos + SmbGetY (Engine))); // check right-side edge of bounding box for offscreen
    if (Engine->n)
        goto NoOfs; // coordinates, branch if still on the screen
    SmbSetA (Engine, 0xff); // load offscreen value here to use on one or both horizontal sides
    SmbSetX (Engine, SmbPeek (Engine, BoundingBox_UL_XPos + SmbGetY (Engine))); // check left-side edge of bounding box for offscreen
    if (Engine->n)
        goto SORte; // coordinates, and branch if still on the screen
    SmbWriteByteRaw (Engine, BoundingBox_UL_XPos + SmbGetY (Engine), SmbGetA (Engine)); // store offscreen value for left side

SORte: // store offscreen value for right side
    SmbWriteByteRaw (Engine, BoundingBox_DR_XPos + SmbGetY (Engine), SmbGetA (Engine));

NoOfs: // get object offset and leave
    SmbSetX (Engine, SmbPeek (Engine, ObjectOffset));
    goto Return;

//------------------------------------------------------------------------

CheckLeftScreenBBox:
    SmbSetA (Engine, SmbPeek (Engine, BoundingBox_UL_XPos + SmbGetY (Engine))); // check left-side edge of bounding box for offscreen
    if (!Engine->n)
        goto NoOfs2; // coordinates, and branch if still on the screen
    SmbCompare (Engine, SmbGetA (Engine), 0xa0); // check to see if left-side edge is in the middle of the
    if (!Engine->c)
        goto NoOfs2; // screen or really offscreen, and branch if still on
    SmbSetA (Engine, 0x00);
    SmbSetX (Engine, SmbPeek (Engine, BoundingBox_DR_XPos + SmbGetY (Engine))); // check right-side edge of bounding box for offscreen
    if (!Engine->n)
        goto SOLft; // coordinates, branch if still onscreen
    SmbWriteByteRaw (Engine, BoundingBox_DR_XPos + SmbGetY (Engine), SmbGetA (Engine)); // store offscreen value for right side

SOLft: // store offscreen value for left side
    SmbWriteByteRaw (Engine, BoundingBox_UL_XPos + SmbGetY (Engine), SmbGetA (Engine));

NoOfs2: // get object offset and leave
    SmbSetX (Engine, SmbPeek (Engine, ObjectOffset));
    goto Return;

//------------------------------------------------------------------------

PlayerCollisionCore:
    SmbSetX (Engine, 0x00); // initialize X to use player's bounding box for comparison

SprObjectCollisionCore:
    SmbWriteByteRaw (Engine, 0x06, SmbGetY (Engine)); // save contents of Y here
    SmbSetA (Engine, 0x01);
    SmbWriteByteRaw (Engine, 0x07, SmbGetA (Engine)); // save value 1 here as counter, compare horizontal coordinates first

CollisionCoreLoop:
    SmbSetA (Engine, SmbPeek (Engine, BoundingBox_UL_Corner + SmbGetY (Engine))); // compare left/top coordinates
    SmbCompare (Engine, SmbGetA (Engine), M(BoundingBox_UL_Corner + SmbGetX (Engine))); // of first and second objects' bounding boxes
    if (Engine->c)
        goto FirstBoxGreater; // if first left/top => second, branch
    SmbCompare (Engine, SmbGetA (Engine), M(BoundingBox_LR_Corner + SmbGetX (Engine))); // otherwise compare to right/bottom of second
    if (!Engine->c)
        goto SecondBoxVerticalChk; // if first left/top < second right/bottom, branch elsewhere
    if (Engine->z)
        goto CollisionFound; // if somehow equal, collision, thus branch
    SmbSetA (Engine, SmbPeek (Engine, BoundingBox_LR_Corner + SmbGetY (Engine))); // if somehow greater, check to see if bottom of
    SmbCompare (Engine, SmbGetA (Engine), M(BoundingBox_UL_Corner + SmbGetY (Engine))); // first object's bounding box is greater than its top
    if (!Engine->c)
        goto CollisionFound; // if somehow less, vertical wrap collision, thus branch
    SmbCompare (Engine, SmbGetA (Engine), M(BoundingBox_UL_Corner + SmbGetX (Engine))); // otherwise compare bottom of first bounding box to the top
    if (Engine->c)
        goto CollisionFound; // of second box, and if equal or greater, collision, thus branch
    SmbSetY (Engine, SmbPeek (Engine, 0x06)); // otherwise return with carry clear and Y = $0006
    goto Return; // note horizontal wrapping never occurs

//------------------------------------------------------------------------

SecondBoxVerticalChk:
    SmbSetA (Engine, SmbPeek (Engine, BoundingBox_LR_Corner + SmbGetX (Engine))); // check to see if the vertical bottom of the box
    SmbCompare (Engine, SmbGetA (Engine), M(BoundingBox_UL_Corner + SmbGetX (Engine))); // is greater than the vertical top
    if (!Engine->c)
        goto CollisionFound; // if somehow less, vertical wrap collision, thus branch
    SmbSetA (Engine, SmbPeek (Engine, BoundingBox_LR_Corner + SmbGetY (Engine))); // otherwise compare horizontal right or vertical bottom
    SmbCompare (Engine, SmbGetA (Engine), M(BoundingBox_UL_Corner + SmbGetX (Engine))); // of first box with horizontal left or vertical top of second box
    if (Engine->c)
        goto CollisionFound; // if equal or greater, collision, thus branch
    SmbSetY (Engine, SmbPeek (Engine, 0x06)); // otherwise return with carry clear and Y = $0006
    goto Return;

//------------------------------------------------------------------------

FirstBoxGreater:
    SmbCompare (Engine, SmbGetA (Engine), M(BoundingBox_UL_Corner + SmbGetX (Engine))); // compare first and second box horizontal left/vertical top again
    if (Engine->z)
        goto CollisionFound; // if first coordinate = second, collision, thus branch
    SmbCompare (Engine, SmbGetA (Engine), M(BoundingBox_LR_Corner + SmbGetX (Engine))); // if not, compare with second object right or bottom edge
    if (!Engine->c)
        goto CollisionFound; // if left/top of first less than or equal to right/bottom of second
    if (Engine->z)
        goto CollisionFound; // then collision, thus branch
    SmbCompare (Engine, SmbGetA (Engine), M(BoundingBox_LR_Corner + SmbGetY (Engine))); // otherwise check to see if top of first box is greater than bottom
    if (!Engine->c)
        goto NoCollisionFound; // if less than or equal, no collision, branch to end
    if (Engine->z)
        goto NoCollisionFound;
    SmbSetA (Engine, SmbPeek (Engine, BoundingBox_LR_Corner + SmbGetY (Engine))); // otherwise compare bottom of first to top of second
    SmbCompare (Engine, SmbGetA (Engine), M(BoundingBox_UL_Corner + SmbGetX (Engine))); // if bottom of first is greater than top of second, vertical wrap
    if (Engine->c)
        goto CollisionFound; // collision, and branch, otherwise, proceed onwards here

NoCollisionFound:
    Engine->c = 0; // clear carry, then load value set earlier, then leave
    SmbSetY (Engine, SmbPeek (Engine, 0x06)); // like previous ones, if horizontal coordinates do not collide, we do
    goto Return; // not bother checking vertical ones, because what's the point?

//------------------------------------------------------------------------

CollisionFound:
    SmbSetX (Engine, SmbGetX (Engine) + 1); // increment offsets on both objects to check
    SmbSetY (Engine, SmbGetY (Engine) + 1); // the vertical coordinates
    SmbDecMem (Engine, 0x07); // decrement counter to reflect this
    if (!Engine->n)
        goto CollisionCoreLoop; // if counter not expired, branch to loop
    Engine->c = 1; // otherwise we already did both sets, therefore collision, so set carry
    SmbSetY (Engine, SmbPeek (Engine, 0x06)); // load original value set here earlier, then leave
    goto Return;

//------------------------------------------------------------------------

BlockBufferChk_Enemy:
    SmbPha (Engine); // save contents of A to stack
    SmbSetA (Engine, SmbGetX (Engine));
    Engine->c = 0; // add 1 to X to run sub with enemy offset in mind
    SmbAdcA (Engine, 0x01);
    SmbSetX (Engine, SmbGetA (Engine));
    SmbPla (Engine); // pull A from stack and jump elsewhere
    goto BBChk_E;

ResidualMiscObjectCode:
    SmbSetA (Engine, SmbGetX (Engine));
    Engine->c = 0; // supposedly used once to set offset for
    SmbAdcA (Engine, 0x0d); // miscellaneous objects
    SmbSetX (Engine, SmbGetA (Engine));
    SmbSetY (Engine, 0x1b); // supposedly used once to set offset for block buffer data
    goto ResJmpM; // probably used in early stages to do misc to bg collision detection

BlockBufferChk_FBall:
    SmbSetY (Engine, 0x1a); // set offset for block buffer adder data
    SmbSetA (Engine, SmbGetX (Engine));
    Engine->c = 0;
    SmbAdcA (Engine, 0x07); // add seven bytes to use
    SmbSetX (Engine, SmbGetA (Engine));

ResJmpM: // set A to return vertical coordinate
    SmbSetA (Engine, 0x00);

BBChk_E: // do collision detection subroutine for sprite object
    JSR (Engine, BlockBufferCollision, 495);
    SmbSetX (Engine, SmbPeek (Engine, ObjectOffset)); // get object offset
    SmbCompare (Engine, SmbGetA (Engine), 0x00); // check to see if object bumped into anything
    goto Return;

//------------------------------------------------------------------------

BlockBufferColli_Feet:
    SmbSetY (Engine, SmbGetY (Engine) + 1); // if branched here, increment to next set of adders

BlockBufferColli_Head:
    SmbSetA (Engine, 0x00); // set flag to return vertical coordinate
    goto Skip_9;

BlockBufferColli_Side:
    SmbSetA (Engine, 0x01); // set flag to return horizontal coordinate
Skip_9:
    SmbSetX (Engine, 0x00); // set offset for player object

BlockBufferCollision:
    SmbPha (Engine); // save contents of A to stack
    SmbWriteByteRaw (Engine, 0x04, SmbGetY (Engine)); // save contents of Y here
    SmbSetA (Engine, SmbPeek (Engine, BlockBuffer_X_Adder + SmbGetY (Engine))); // add horizontal coordinate
    Engine->c = 0; // of object to value obtained using Y as offset
    SmbAdcA (Engine, M(SprObject_X_Position + SmbGetX (Engine)));
    SmbWriteByteRaw (Engine, 0x05, SmbGetA (Engine)); // store here
    SmbSetA (Engine, SmbPeek (Engine, SprObject_PageLoc + SmbGetX (Engine)));
    SmbAdcA (Engine, 0x00); // add carry to page location
    SmbAndA (Engine, 0x01); // get LSB, mask out all other bits
    SmbShrA (Engine, 1); // move to carry
    SmbOraA (Engine, M(0x05)); // get stored value
    SmbRorA (Engine); // rotate carry to MSB of A
    SmbShrA (Engine, 1); // and effectively move high nybble to
    SmbShrA (Engine, 1); // lower, LSB which became MSB will be
    SmbShrA (Engine, 1); // d4 at this point
    JSR (Engine, GetBlockBufferAddr, 496); // get address of block buffer into $06, $07
    SmbSetY (Engine, SmbPeek (Engine, 0x04)); // get old contents of Y
    SmbSetA (Engine, SmbPeek (Engine, SprObject_Y_Position + SmbGetX (Engine))); // get vertical coordinate of object
    Engine->c = 0;
    SmbAdcA (Engine, M(BlockBuffer_Y_Adder + SmbGetY (Engine))); // add it to value obtained using Y as offset
    SmbAndA (Engine, 0xf0); // mask out low nybble
    Engine->c = 1;
    SmbSbcA (Engine, 0x20); // subtract 32 pixels for the status bar
    SmbWriteByteRaw (Engine, 0x02, SmbGetA (Engine)); // store result here
    SmbSetY (Engine, SmbGetA (Engine)); // use as offset for block buffer
    SmbSetA (Engine, M(W(0x06) + SmbGetY (Engine))); // check current content of block buffer
    SmbWriteByteRaw (Engine, 0x03, SmbGetA (Engine)); // and store here
    SmbSetY (Engine, SmbPeek (Engine, 0x04)); // get old contents of Y again
    SmbPla (Engine); // pull A from stack
    if (!Engine->z)
        goto RetXC; // if A = 1, branch
    SmbSetA (Engine, SmbPeek (Engine, SprObject_Y_Position + SmbGetX (Engine))); // if A = 0, load vertical coordinate
    goto RetYC; // and jump

RetXC: // otherwise load horizontal coordinate
    SmbSetA (Engine, SmbPeek (Engine, SprObject_X_Position + SmbGetX (Engine)));

RetYC: // and mask out high nybble
    SmbAndA (Engine, 0xf);
    SmbWriteByteRaw (Engine, 0x04, SmbGetA (Engine)); // store masked out result here
    SmbSetA (Engine, SmbPeek (Engine, 0x03)); // get saved content of block buffer
    goto Return; // and leave

//------------------------------------------------------------------------

DrawVine:
    SmbWriteByteRaw (Engine, 0x00, SmbGetY (Engine)); // save offset here
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Rel_YPos)); // get relative vertical coordinate
    Engine->c = 0;
    SmbAdcA (Engine, M(VineYPosAdder + SmbGetY (Engine))); // add value using offset in Y to get value
    SmbSetX (Engine, SmbPeek (Engine, VineObjOffset + SmbGetY (Engine))); // get offset to vine
    SmbSetY (Engine, SmbPeek (Engine, Enemy_SprDataOffset + SmbGetX (Engine))); // get sprite data offset
    SmbWriteByteRaw (Engine, 0x02, SmbGetY (Engine)); // store sprite data offset here
    JSR (Engine, SixSpriteStacker, 497); // stack six sprites on top of each other vertically
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Rel_XPos)); // get relative horizontal coordinate
    SmbWriteByteRaw (Engine, Sprite_X_Position + SmbGetY (Engine), SmbGetA (Engine)); // store in first, third and fifth sprites
    SmbWriteByteRaw (Engine, Sprite_X_Position + 8 + SmbGetY (Engine), SmbGetA (Engine));
    SmbWriteByteRaw (Engine, Sprite_X_Position + 16 + SmbGetY (Engine), SmbGetA (Engine));
    Engine->c = 0;
    SmbAdcA (Engine, 0x06); // add six pixels to second, fourth and sixth sprites
    SmbWriteByteRaw (Engine, Sprite_X_Position + 4 + SmbGetY (Engine), SmbGetA (Engine)); // to give characteristic staggered vine shape to
    SmbWriteByteRaw (Engine, Sprite_X_Position + 12 + SmbGetY (Engine), SmbGetA (Engine)); // our vertical stack of sprites
    SmbWriteByteRaw (Engine, Sprite_X_Position + 20 + SmbGetY (Engine), SmbGetA (Engine));
    SmbSetA (Engine, 0x21); // set bg priority and palette attribute bits
    SmbWriteByteRaw (Engine, Sprite_Attributes + SmbGetY (Engine), SmbGetA (Engine)); // set in first, third and fifth sprites
    SmbWriteByteRaw (Engine, Sprite_Attributes + 8 + SmbGetY (Engine), SmbGetA (Engine));
    SmbWriteByteRaw (Engine, Sprite_Attributes + 16 + SmbGetY (Engine), SmbGetA (Engine));
    SmbOraA (Engine, 0x40); // additionally, set horizontal flip bit
    SmbWriteByteRaw (Engine, Sprite_Attributes + 4 + SmbGetY (Engine), SmbGetA (Engine)); // for second, fourth and sixth sprites
    SmbWriteByteRaw (Engine, Sprite_Attributes + 12 + SmbGetY (Engine), SmbGetA (Engine));
    SmbWriteByteRaw (Engine, Sprite_Attributes + 20 + SmbGetY (Engine), SmbGetA (Engine));
    SmbSetX (Engine, 0x05); // set tiles for six sprites

VineTL: // set tile number for sprite
    SmbSetA (Engine, 0xe1);
    SmbWriteByteRaw (Engine, Sprite_Tilenumber + SmbGetY (Engine), SmbGetA (Engine));
    SmbSetY (Engine, SmbGetY (Engine) + 1); // move offset to next sprite data
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbSetX (Engine, SmbGetX (Engine) - 1); // move onto next sprite
    if (!Engine->n)
        goto VineTL; // loop until all sprites are done
    SmbSetY (Engine, SmbPeek (Engine, 0x02)); // get original offset
    SmbSetA (Engine, SmbPeek (Engine, 0x00)); // get offset to vine adding data
    if (!Engine->z)
        goto SkpVTop; // if offset not zero, skip this part
    SmbSetA (Engine, 0xe0);
    SmbWriteByteRaw (Engine, Sprite_Tilenumber + SmbGetY (Engine), SmbGetA (Engine)); // set other tile number for top of vine

SkpVTop: // start with the first sprite again
    SmbSetX (Engine, 0x00);

ChkFTop: // get original starting vertical coordinate
    SmbSetA (Engine, SmbPeek (Engine, VineStart_Y_Position));
    Engine->c = 1;
    SmbSbcA (Engine, M(Sprite_Y_Position + SmbGetY (Engine))); // subtract top-most sprite's Y coordinate
    SmbCompare (Engine, SmbGetA (Engine), 0x64); // if two coordinates are less than 100/$64 pixels
    if (!Engine->c)
        goto NextVSp; // apart, skip this to leave sprite alone
    SmbSetA (Engine, 0xf8);
    SmbWriteByteRaw (Engine, Sprite_Y_Position + SmbGetY (Engine), SmbGetA (Engine)); // otherwise move sprite offscreen

NextVSp: // move offset to next OAM data
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbSetX (Engine, SmbGetX (Engine) + 1); // move onto next sprite
    SmbCompare (Engine, SmbGetX (Engine), 0x06); // do this until all sprites are checked
    if (!Engine->z)
        goto ChkFTop;
    SmbSetY (Engine, SmbPeek (Engine, 0x00)); // return offset set earlier
    goto Return;

//------------------------------------------------------------------------

SixSpriteStacker:
    SmbSetX (Engine, 0x06); // do six sprites

StkLp: // store X or Y coordinate into OAM data
    SmbWriteByteRaw (Engine, Sprite_Data + SmbGetY (Engine), SmbGetA (Engine));
    Engine->c = 0;
    SmbAdcA (Engine, 0x08); // add eight pixels
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbSetY (Engine, SmbGetY (Engine) + 1); // move offset four bytes forward
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbSetX (Engine, SmbGetX (Engine) - 1); // do another sprite
    if (!Engine->z)
        goto StkLp; // do this until all sprites are done
    SmbSetY (Engine, SmbPeek (Engine, 0x02)); // get saved OAM data offset and leave
    goto Return;

//------------------------------------------------------------------------

DrawHammer:
    SmbSetY (Engine, SmbPeek (Engine, Misc_SprDataOffset + SmbGetX (Engine))); // get misc object OAM data offset
    SmbSetA (Engine, SmbPeek (Engine, TimerControl));
    if (!Engine->z)
        goto ForceHPose; // if master timer control set, skip this part
    SmbSetA (Engine, SmbPeek (Engine, Misc_State + SmbGetX (Engine))); // otherwise get hammer's state
    SmbAndA (Engine, 0x7f); // mask out d7
    SmbCompare (Engine, SmbGetA (Engine), 0x01); // check to see if set to 1 yet
    if (Engine->z)
        goto GetHPose; // if so, branch

ForceHPose: // reset offset here
    SmbSetX (Engine, 0x00);
    if (Engine->z)
        goto RenderH; // do unconditional branch to rendering part

GetHPose: // get frame counter
    SmbSetA (Engine, SmbPeek (Engine, FrameCounter));
    SmbShrA (Engine, 1); // move d3-d2 to d1-d0
    SmbShrA (Engine, 1);
    SmbAndA (Engine, 0x3); // mask out all but d1-d0 (changes every four frames)
    SmbSetX (Engine, SmbGetA (Engine)); // use as timing offset

RenderH: // get relative vertical coordinate
    SmbSetA (Engine, SmbPeek (Engine, Misc_Rel_YPos));
    Engine->c = 0;
    SmbAdcA (Engine, M(FirstSprYPos + SmbGetX (Engine))); // add first sprite vertical adder based on offset
    SmbWriteByteRaw (Engine, Sprite_Y_Position + SmbGetY (Engine), SmbGetA (Engine)); // store as sprite Y coordinate for first sprite
    Engine->c = 0;
    SmbAdcA (Engine, M(SecondSprYPos + SmbGetX (Engine))); // add second sprite vertical adder based on offset
    SmbWriteByteRaw (Engine, Sprite_Y_Position + 4 + SmbGetY (Engine), SmbGetA (Engine)); // store as sprite Y coordinate for second sprite
    SmbSetA (Engine, SmbPeek (Engine, Misc_Rel_XPos)); // get relative horizontal coordinate
    Engine->c = 0;
    SmbAdcA (Engine, M(FirstSprXPos + SmbGetX (Engine))); // add first sprite horizontal adder based on offset
    SmbWriteByteRaw (Engine, Sprite_X_Position + SmbGetY (Engine), SmbGetA (Engine)); // store as sprite X coordinate for first sprite
    Engine->c = 0;
    SmbAdcA (Engine, M(SecondSprXPos + SmbGetX (Engine))); // add second sprite horizontal adder based on offset
    SmbWriteByteRaw (Engine, Sprite_X_Position + 4 + SmbGetY (Engine), SmbGetA (Engine)); // store as sprite X coordinate for second sprite
    SmbSetA (Engine, SmbPeek (Engine, FirstSprTilenum + SmbGetX (Engine)));
    SmbWriteByteRaw (Engine, Sprite_Tilenumber + SmbGetY (Engine), SmbGetA (Engine)); // get and store tile number of first sprite
    SmbSetA (Engine, SmbPeek (Engine, SecondSprTilenum + SmbGetX (Engine)));
    SmbWriteByteRaw (Engine, Sprite_Tilenumber + 4 + SmbGetY (Engine), SmbGetA (Engine)); // get and store tile number of second sprite
    SmbSetA (Engine, SmbPeek (Engine, HammerSprAttrib + SmbGetX (Engine)));
    SmbWriteByteRaw (Engine, Sprite_Attributes + SmbGetY (Engine), SmbGetA (Engine)); // get and store attribute bytes for both
    SmbWriteByteRaw (Engine, Sprite_Attributes + 4 + SmbGetY (Engine), SmbGetA (Engine)); // note in this case they use the same data
    SmbSetX (Engine, SmbPeek (Engine, ObjectOffset)); // get misc object offset
    SmbSetA (Engine, SmbPeek (Engine, Misc_OffscreenBits));
    SmbAndA (Engine, 0xfc); // check offscreen bits
    if (Engine->z)
        goto NoHOffscr; // if all bits clear, leave object alone
    SmbSetA (Engine, 0x00);
    SmbWriteByteRaw (Engine, Misc_State + SmbGetX (Engine), SmbGetA (Engine)); // otherwise nullify misc object state
    SmbSetA (Engine, 0xf8);
    JSR (Engine, DumpTwoSpr, 498); // do sub to move hammer sprites offscreen

NoHOffscr: // leave
    goto Return;

//------------------------------------------------------------------------

FlagpoleGfxHandler:
    SmbSetY (Engine, SmbPeek (Engine, Enemy_SprDataOffset + SmbGetX (Engine))); // get sprite data offset for flagpole flag
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Rel_XPos)); // get relative horizontal coordinate
    SmbWriteByteRaw (Engine, Sprite_X_Position + SmbGetY (Engine), SmbGetA (Engine)); // store as X coordinate for first sprite
    Engine->c = 0;
    SmbAdcA (Engine, 0x08); // add eight pixels and store
    SmbWriteByteRaw (Engine, Sprite_X_Position + 4 + SmbGetY (Engine), SmbGetA (Engine)); // as X coordinate for second and third sprites
    SmbWriteByteRaw (Engine, Sprite_X_Position + 8 + SmbGetY (Engine), SmbGetA (Engine));
    Engine->c = 0;
    SmbAdcA (Engine, 0x0c); // add twelve more pixels and
    SmbWriteByteRaw (Engine, 0x05, SmbGetA (Engine)); // store here to be used later by floatey number
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Y_Position + SmbGetX (Engine))); // get vertical coordinate
    JSR (Engine, DumpTwoSpr, 499); // and do sub to dump into first and second sprites
    SmbAdcA (Engine, 0x08); // add eight pixels
    SmbWriteByteRaw (Engine, Sprite_Y_Position + 8 + SmbGetY (Engine), SmbGetA (Engine)); // and store into third sprite
    SmbSetA (Engine, SmbPeek (Engine, FlagpoleFNum_Y_Pos)); // get vertical coordinate for floatey number
    SmbWriteByteRaw (Engine, 0x02, SmbGetA (Engine)); // store it here
    SmbSetA (Engine, 0x01);
    SmbWriteByteRaw (Engine, 0x03, SmbGetA (Engine)); // set value for flip which will not be used, and
    SmbWriteByteRaw (Engine, 0x04, SmbGetA (Engine)); // attribute byte for floatey number
    SmbWriteByteRaw (Engine, Sprite_Attributes + SmbGetY (Engine), SmbGetA (Engine)); // set attribute bytes for all three sprites
    SmbWriteByteRaw (Engine, Sprite_Attributes + 4 + SmbGetY (Engine), SmbGetA (Engine));
    SmbWriteByteRaw (Engine, Sprite_Attributes + 8 + SmbGetY (Engine), SmbGetA (Engine));
    SmbSetA (Engine, 0x7e);
    SmbWriteByteRaw (Engine, Sprite_Tilenumber + SmbGetY (Engine), SmbGetA (Engine)); // put triangle shaped tile
    SmbWriteByteRaw (Engine, Sprite_Tilenumber + 8 + SmbGetY (Engine), SmbGetA (Engine)); // into first and third sprites
    SmbSetA (Engine, 0x7f);
    SmbWriteByteRaw (Engine, Sprite_Tilenumber + 4 + SmbGetY (Engine), SmbGetA (Engine)); // put skull tile into second sprite
    SmbSetA (Engine, SmbPeek (Engine, FlagpoleCollisionYPos)); // get vertical coordinate at time of collision
    if (Engine->z)
        goto ChkFlagOffscreen; // if zero, branch ahead
    SmbSetA (Engine, SmbGetY (Engine));
    Engine->c = 0; // add 12 bytes to sprite data offset
    SmbAdcA (Engine, 0x0c);
    SmbSetY (Engine, SmbGetA (Engine)); // put back in Y
    SmbSetA (Engine, SmbPeek (Engine, FlagpoleScore)); // get offset used to award points for touching flagpole
    SmbShlA (Engine, 1); // multiply by 2 to get proper offset here
    SmbSetX (Engine, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, FlagpoleScoreNumTiles + SmbGetX (Engine))); // get appropriate tile data
    SmbWriteByteRaw (Engine, 0x00, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, FlagpoleScoreNumTiles + 1 + SmbGetX (Engine)));
    JSR (Engine, DrawOneSpriteRow, 500); // use it to render floatey number

ChkFlagOffscreen:
    SmbSetX (Engine, SmbPeek (Engine, ObjectOffset)); // get object offset for flag
    SmbSetY (Engine, SmbPeek (Engine, Enemy_SprDataOffset + SmbGetX (Engine))); // get OAM data offset
    SmbSetA (Engine, SmbPeek (Engine, Enemy_OffscreenBits)); // get offscreen bits
    SmbAndA (Engine, 0xe); // mask out all but d3-d1
    if (Engine->z)
        goto ExitDumpSpr; // if none of these bits set, branch to leave

MoveSixSpritesOffscreen:
    SmbSetA (Engine, 0xf8); // set offscreen coordinate if jumping here

DumpSixSpr:
    SmbWriteByteRaw (Engine, Sprite_Data + 20 + SmbGetY (Engine), SmbGetA (Engine)); // dump A contents
    SmbWriteByteRaw (Engine, Sprite_Data + 16 + SmbGetY (Engine), SmbGetA (Engine)); // into third row sprites

DumpFourSpr:
    SmbWriteByteRaw (Engine, Sprite_Data + 12 + SmbGetY (Engine), SmbGetA (Engine)); // into second row sprites

DumpThreeSpr:
    SmbWriteByteRaw (Engine, Sprite_Data + 8 + SmbGetY (Engine), SmbGetA (Engine));

DumpTwoSpr:
    SmbWriteByteRaw (Engine, Sprite_Data + 4 + SmbGetY (Engine), SmbGetA (Engine)); // and into first row sprites
    SmbWriteByteRaw (Engine, Sprite_Data + SmbGetY (Engine), SmbGetA (Engine));

ExitDumpSpr:
    goto Return;

//------------------------------------------------------------------------

DrawLargePlatform:
    SmbSetY (Engine, SmbPeek (Engine, Enemy_SprDataOffset + SmbGetX (Engine))); // get OAM data offset
    SmbWriteByteRaw (Engine, 0x02, SmbGetY (Engine)); // store here
    SmbSetY (Engine, SmbGetY (Engine) + 1); // add 3 to it for offset
    SmbSetY (Engine, SmbGetY (Engine) + 1); // to X coordinate
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Rel_XPos)); // get horizontal relative coordinate
    JSR (Engine, SixSpriteStacker, 501); // store X coordinates using A as base, stack horizontally
    SmbSetX (Engine, SmbPeek (Engine, ObjectOffset));
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Y_Position + SmbGetX (Engine))); // get vertical coordinate
    JSR (Engine, DumpFourSpr, 502); // dump into first four sprites as Y coordinate
    SmbSetY (Engine, SmbPeek (Engine, AreaType));
    SmbCompare (Engine, SmbGetY (Engine), 0x03); // check for castle-type level
    if (Engine->z)
        goto ShrinkPlatform;
    SmbSetY (Engine, SmbPeek (Engine, SecondaryHardMode)); // check for secondary hard mode flag set
    if (Engine->z)
        goto SetLast2Platform; // branch if not set elsewhere

ShrinkPlatform:
    SmbSetA (Engine, 0xf8); // load offscreen coordinate if flag set or castle-type level

SetLast2Platform:
    SmbSetY (Engine, SmbPeek (Engine, Enemy_SprDataOffset + SmbGetX (Engine))); // get OAM data offset
    SmbWriteByteRaw (Engine, Sprite_Y_Position + 16 + SmbGetY (Engine), SmbGetA (Engine)); // store vertical coordinate or offscreen
    SmbWriteByteRaw (Engine, Sprite_Y_Position + 20 + SmbGetY (Engine), SmbGetA (Engine)); // coordinate into last two sprites as Y coordinate
    SmbSetA (Engine, 0x5b); // load default tile for platform (girder)
    SmbSetX (Engine, SmbPeek (Engine, CloudTypeOverride));
    if (Engine->z)
        goto SetPlatformTilenum; // if cloud level override flag not set, use
    SmbSetA (Engine, 0x75); // otherwise load other tile for platform (puff)

SetPlatformTilenum:
    SmbSetX (Engine, SmbPeek (Engine, ObjectOffset)); // get enemy object buffer offset
    SmbSetY (Engine, SmbGetY (Engine) + 1); // increment Y for tile offset
    JSR (Engine, DumpSixSpr, 503); // dump tile number into all six sprites
    SmbSetA (Engine, 0x02); // set palette controls
    SmbSetY (Engine, SmbGetY (Engine) + 1); // increment Y for sprite attributes
    JSR (Engine, DumpSixSpr, 504); // dump attributes into all six sprites
    SmbSetX (Engine, SmbGetX (Engine) + 1); // increment X for enemy objects
    JSR (Engine, GetXOffscreenBits, 505); // get offscreen bits again
    SmbSetX (Engine, SmbGetX (Engine) - 1);
    SmbSetY (Engine, SmbPeek (Engine, Enemy_SprDataOffset + SmbGetX (Engine))); // get OAM data offset
    SmbShlA (Engine, 1); // rotate d7 into carry, save remaining
    SmbPha (Engine); // bits to the stack
    if (!Engine->c)
        goto SChk2;
    SmbSetA (Engine, 0xf8); // if d7 was set, move first sprite offscreen
    SmbWriteByteRaw (Engine, Sprite_Y_Position + SmbGetY (Engine), SmbGetA (Engine));

SChk2: // get bits from stack
    SmbPla (Engine);
    SmbShlA (Engine, 1); // rotate d6 into carry
    SmbPha (Engine); // save to stack
    if (!Engine->c)
        goto SChk3;
    SmbSetA (Engine, 0xf8); // if d6 was set, move second sprite offscreen
    SmbWriteByteRaw (Engine, Sprite_Y_Position + 4 + SmbGetY (Engine), SmbGetA (Engine));

SChk3: // get bits from stack
    SmbPla (Engine);
    SmbShlA (Engine, 1); // rotate d5 into carry
    SmbPha (Engine); // save to stack
    if (!Engine->c)
        goto SChk4;
    SmbSetA (Engine, 0xf8); // if d5 was set, move third sprite offscreen
    SmbWriteByteRaw (Engine, Sprite_Y_Position + 8 + SmbGetY (Engine), SmbGetA (Engine));

SChk4: // get bits from stack
    SmbPla (Engine);
    SmbShlA (Engine, 1); // rotate d4 into carry
    SmbPha (Engine); // save to stack
    if (!Engine->c)
        goto SChk5;
    SmbSetA (Engine, 0xf8); // if d4 was set, move fourth sprite offscreen
    SmbWriteByteRaw (Engine, Sprite_Y_Position + 12 + SmbGetY (Engine), SmbGetA (Engine));

SChk5: // get bits from stack
    SmbPla (Engine);
    SmbShlA (Engine, 1); // rotate d3 into carry
    SmbPha (Engine); // save to stack
    if (!Engine->c)
        goto SChk6;
    SmbSetA (Engine, 0xf8); // if d3 was set, move fifth sprite offscreen
    SmbWriteByteRaw (Engine, Sprite_Y_Position + 16 + SmbGetY (Engine), SmbGetA (Engine));

SChk6: // get bits from stack
    SmbPla (Engine);
    SmbShlA (Engine, 1); // rotate d2 into carry
    if (!Engine->c)
        goto SLChk; // save to stack
    SmbSetA (Engine, 0xf8);
    SmbWriteByteRaw (Engine, Sprite_Y_Position + 20 + SmbGetY (Engine), SmbGetA (Engine)); // if d2 was set, move sixth sprite offscreen

SLChk: // check d7 of offscreen bits
    SmbSetA (Engine, SmbPeek (Engine, Enemy_OffscreenBits));
    SmbShlA (Engine, 1); // and if d7 is not set, skip sub
    if (!Engine->c)
        goto ExDLPl;
    JSR (Engine, MoveSixSpritesOffscreen, 506); // otherwise branch to move all sprites offscreen

ExDLPl:
    goto Return;

//------------------------------------------------------------------------

DrawFloateyNumber_Coin:
    SmbSetA (Engine, SmbPeek (Engine, FrameCounter)); // get frame counter
    SmbShrA (Engine, 1); // divide by 2
    if (Engine->c)
        goto NotRsNum; // branch if d0 not set to raise number every other frame
    SmbDecMem (Engine, Misc_Y_Position + SmbGetX (Engine)); // otherwise, decrement vertical coordinate

NotRsNum: // get vertical coordinate
    SmbSetA (Engine, SmbPeek (Engine, Misc_Y_Position + SmbGetX (Engine)));
    JSR (Engine, DumpTwoSpr, 507); // dump into both sprites
    SmbSetA (Engine, SmbPeek (Engine, Misc_Rel_XPos)); // get relative horizontal coordinate
    SmbWriteByteRaw (Engine, Sprite_X_Position + SmbGetY (Engine), SmbGetA (Engine)); // store as X coordinate for first sprite
    Engine->c = 0;
    SmbAdcA (Engine, 0x08); // add eight pixels
    SmbWriteByteRaw (Engine, Sprite_X_Position + 4 + SmbGetY (Engine), SmbGetA (Engine)); // store as X coordinate for second sprite
    SmbSetA (Engine, 0x02);
    SmbWriteByteRaw (Engine, Sprite_Attributes + SmbGetY (Engine), SmbGetA (Engine)); // store attribute byte in both sprites
    SmbWriteByteRaw (Engine, Sprite_Attributes + 4 + SmbGetY (Engine), SmbGetA (Engine));
    SmbSetA (Engine, 0xf7);
    SmbWriteByteRaw (Engine, Sprite_Tilenumber + SmbGetY (Engine), SmbGetA (Engine)); // put tile numbers into both sprites
    SmbSetA (Engine, 0xfb); // that resemble "200"
    SmbWriteByteRaw (Engine, Sprite_Tilenumber + 4 + SmbGetY (Engine), SmbGetA (Engine));
    goto ExJCGfx; // then jump to leave (why not an rts here instead?)

JCoinGfxHandler:
    SmbSetY (Engine, SmbPeek (Engine, Misc_SprDataOffset + SmbGetX (Engine))); // get coin/floatey number's OAM data offset
    SmbSetA (Engine, SmbPeek (Engine, Misc_State + SmbGetX (Engine))); // get state of misc object
    SmbCompare (Engine, SmbGetA (Engine), 0x02); // if 2 or greater, 
    if (Engine->c)
        goto DrawFloateyNumber_Coin; // branch to draw floatey number
    SmbSetA (Engine, SmbPeek (Engine, Misc_Y_Position + SmbGetX (Engine))); // store vertical coordinate as
    SmbWriteByteRaw (Engine, Sprite_Y_Position + SmbGetY (Engine), SmbGetA (Engine)); // Y coordinate for first sprite
    Engine->c = 0;
    SmbAdcA (Engine, 0x08); // add eight pixels
    SmbWriteByteRaw (Engine, Sprite_Y_Position + 4 + SmbGetY (Engine), SmbGetA (Engine)); // store as Y coordinate for second sprite
    SmbSetA (Engine, SmbPeek (Engine, Misc_Rel_XPos)); // get relative horizontal coordinate
    SmbWriteByteRaw (Engine, Sprite_X_Position + SmbGetY (Engine), SmbGetA (Engine));
    SmbWriteByteRaw (Engine, Sprite_X_Position + 4 + SmbGetY (Engine), SmbGetA (Engine)); // store as X coordinate for first and second sprites
    SmbSetA (Engine, SmbPeek (Engine, FrameCounter)); // get frame counter
    SmbShrA (Engine, 1); // divide by 2 to alter every other frame
    SmbAndA (Engine, 0x3); // mask out d2-d1
    SmbSetX (Engine, SmbGetA (Engine)); // use as graphical offset
    SmbSetA (Engine, SmbPeek (Engine, JumpingCoinTiles + SmbGetX (Engine))); // load tile number
    SmbSetY (Engine, SmbGetY (Engine) + 1); // increment OAM data offset to write tile numbers
    JSR (Engine, DumpTwoSpr, 508); // do sub to dump tile number into both sprites
    SmbSetY (Engine, SmbGetY (Engine) - 1); // decrement to get old offset
    SmbSetA (Engine, 0x02);
    SmbWriteByteRaw (Engine, Sprite_Attributes + SmbGetY (Engine), SmbGetA (Engine)); // set attribute byte in first sprite
    SmbSetA (Engine, 0x82);
    SmbWriteByteRaw (Engine, Sprite_Attributes + 4 + SmbGetY (Engine), SmbGetA (Engine)); // set attribute byte with vertical flip in second sprite
    SmbSetX (Engine, SmbPeek (Engine, ObjectOffset)); // get misc object offset

ExJCGfx: // leave
    goto Return;

//------------------------------------------------------------------------

DrawPowerUp:
    SmbSetY (Engine, SmbPeek (Engine, Enemy_SprDataOffset + 5)); // get power-up's sprite data offset
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Rel_YPos)); // get relative vertical coordinate
    Engine->c = 0;
    SmbAdcA (Engine, 0x08); // add eight pixels
    SmbWriteByteRaw (Engine, 0x02, SmbGetA (Engine)); // store result here
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Rel_XPos)); // get relative horizontal coordinate
    SmbWriteByteRaw (Engine, 0x05, SmbGetA (Engine)); // store here
    SmbSetX (Engine, SmbPeek (Engine, PowerUpType)); // get power-up type
    SmbSetA (Engine, SmbPeek (Engine, PowerUpAttributes + SmbGetX (Engine))); // get attribute data for power-up type
    SmbOraA (Engine, M(Enemy_SprAttrib + 5)); // add background priority bit if set
    SmbWriteByteRaw (Engine, 0x04, SmbGetA (Engine)); // store attributes here
    SmbSetA (Engine, SmbGetX (Engine));
    SmbPha (Engine); // save power-up type to the stack
    SmbShlA (Engine, 1);
    SmbShlA (Engine, 1); // multiply by four to get proper offset
    SmbSetX (Engine, SmbGetA (Engine)); // use as X
    SmbSetA (Engine, 0x01);
    SmbWriteByteRaw (Engine, 0x07, SmbGetA (Engine)); // set counter here to draw two rows of sprite object
    SmbWriteByteRaw (Engine, 0x03, SmbGetA (Engine)); // init d1 of flip control

PUpDrawLoop:
    SmbSetA (Engine, SmbPeek (Engine, PowerUpGfxTable + SmbGetX (Engine))); // load left tile of power-up object
    SmbWriteByteRaw (Engine, 0x00, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, PowerUpGfxTable + 1 + SmbGetX (Engine))); // load right tile
    JSR (Engine, DrawOneSpriteRow, 509); // branch to draw one row of our power-up object
    SmbDecMem (Engine, 0x07); // decrement counter
    if (!Engine->n)
        goto PUpDrawLoop; // branch until two rows are drawn
    SmbSetY (Engine, SmbPeek (Engine, Enemy_SprDataOffset + 5)); // get sprite data offset again
    SmbPla (Engine); // pull saved power-up type from the stack
    if (Engine->z)
        goto PUpOfs; // if regular mushroom, branch, do not change colors or flip
    SmbCompare (Engine, SmbGetA (Engine), 0x03);
    if (Engine->z)
        goto PUpOfs; // if 1-up mushroom, branch, do not change colors or flip
    SmbWriteByteRaw (Engine, 0x00, SmbGetA (Engine)); // store power-up type here now
    SmbSetA (Engine, SmbPeek (Engine, FrameCounter)); // get frame counter
    SmbShrA (Engine, 1); // divide by 2 to change colors every two frames
    SmbAndA (Engine, 0x3); // mask out all but d1 and d0 (previously d2 and d1)
    SmbOraA (Engine, M(Enemy_SprAttrib + 5)); // add background priority bit if any set
    SmbWriteByteRaw (Engine, Sprite_Attributes + SmbGetY (Engine), SmbGetA (Engine)); // set as new palette bits for top left and
    SmbWriteByteRaw (Engine, Sprite_Attributes + 4 + SmbGetY (Engine), SmbGetA (Engine)); // top right sprites for fire flower and star
    SmbSetX (Engine, SmbPeek (Engine, 0x00));
    SmbSetX (Engine, SmbGetX (Engine) - 1); // check power-up type for fire flower
    if (Engine->z)
        goto FlipPUpRightSide; // if found, skip this part
    SmbWriteByteRaw (Engine, Sprite_Attributes + 8 + SmbGetY (Engine), SmbGetA (Engine)); // otherwise set new palette bits  for bottom left
    SmbWriteByteRaw (Engine, Sprite_Attributes + 12 + SmbGetY (Engine), SmbGetA (Engine)); // and bottom right sprites as well for star only

FlipPUpRightSide:
    SmbSetA (Engine, SmbPeek (Engine, Sprite_Attributes + 4 + SmbGetY (Engine)));
    SmbOraA (Engine, 0x40); // set horizontal flip bit for top right sprite
    SmbWriteByteRaw (Engine, Sprite_Attributes + 4 + SmbGetY (Engine), SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, Sprite_Attributes + 12 + SmbGetY (Engine)));
    SmbOraA (Engine, 0x40); // set horizontal flip bit for bottom right sprite
    SmbWriteByteRaw (Engine, Sprite_Attributes + 12 + SmbGetY (Engine), SmbGetA (Engine)); // note these are only done for fire flower and star power-ups

PUpOfs: // jump to check to see if power-up is offscreen at all, then leave
    goto SprObjectOffscrChk;

EnemyGfxHandler:
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Y_Position + SmbGetX (Engine))); // get enemy object vertical position
    SmbWriteByteRaw (Engine, 0x02, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Rel_XPos)); // get enemy object horizontal position
    SmbWriteByteRaw (Engine, 0x05, SmbGetA (Engine)); // relative to screen
    SmbSetY (Engine, SmbPeek (Engine, Enemy_SprDataOffset + SmbGetX (Engine)));
    SmbWriteByteRaw (Engine, 0xeb, SmbGetY (Engine)); // get sprite data offset
    SmbSetA (Engine, 0x00);
    SmbWriteByteRaw (Engine, VerticalFlipFlag, SmbGetA (Engine)); // initialize vertical flip flag by default
    SmbSetA (Engine, SmbPeek (Engine, Enemy_MovingDir + SmbGetX (Engine)));
    SmbWriteByteRaw (Engine, 0x03, SmbGetA (Engine)); // get enemy object moving direction
    SmbSetA (Engine, SmbPeek (Engine, Enemy_SprAttrib + SmbGetX (Engine)));
    SmbWriteByteRaw (Engine, 0x04, SmbGetA (Engine)); // get enemy object sprite attributes
    SmbSetA (Engine, SmbPeek (Engine, Enemy_ID + SmbGetX (Engine)));
    SmbCompare (Engine, SmbGetA (Engine), PiranhaPlant); // is enemy object piranha plant?
    if (!Engine->z)
        goto CheckForRetainerObj; // if not, branch
    SmbSetY (Engine, SmbPeek (Engine, PiranhaPlant_Y_Speed + SmbGetX (Engine)));
    if (Engine->n)
        goto CheckForRetainerObj; // if piranha plant moving upwards, branch
    SmbSetY (Engine, SmbPeek (Engine, EnemyFrameTimer + SmbGetX (Engine)));
    if (Engine->z)
        goto CheckForRetainerObj; // if timer for movement expired, branch
    goto Return; // if all conditions fail, leave

//------------------------------------------------------------------------

CheckForRetainerObj:
    SmbSetA (Engine, SmbPeek (Engine, Enemy_State + SmbGetX (Engine))); // store enemy state
    SmbWriteByteRaw (Engine, 0xed, SmbGetA (Engine));
    SmbAndA (Engine, 0x1f); // nullify all but 5 LSB and use as Y
    SmbSetY (Engine, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, Enemy_ID + SmbGetX (Engine))); // check for mushroom retainer/princess object
    SmbCompare (Engine, SmbGetA (Engine), RetainerObject);
    if (!Engine->z)
        goto CheckForBulletBillCV; // if not found, branch
    SmbSetY (Engine, 0x00); // if found, nullify saved state in Y
    SmbSetA (Engine, 0x01); // set value that will not be used
    SmbWriteByteRaw (Engine, 0x03, SmbGetA (Engine));
    SmbSetA (Engine, 0x15); // set value $15 as code for mushroom retainer/princess object

CheckForBulletBillCV:
    SmbCompare (Engine, SmbGetA (Engine), BulletBill_CannonVar); // otherwise check for bullet bill object
    if (!Engine->z)
        goto CheckForJumpspring; // if not found, branch again
    SmbDecMem (Engine, 0x02); // decrement saved vertical position
    SmbSetA (Engine, 0x03);
    SmbSetY (Engine, SmbPeek (Engine, EnemyFrameTimer + SmbGetX (Engine))); // get timer for enemy object
    if (Engine->z)
        goto SBBAt; // if expired, do not set priority bit
    SmbOraA (Engine, 0x20); // otherwise do so

SBBAt: // set new sprite attributes
    SmbWriteByteRaw (Engine, 0x04, SmbGetA (Engine));
    SmbSetY (Engine, 0x00); // nullify saved enemy state both in Y and in
    SmbWriteByteRaw (Engine, 0xed, SmbGetY (Engine)); // memory location here
    SmbSetA (Engine, 0x08); // set specific value to unconditionally branch once

CheckForJumpspring:
    SmbCompare (Engine, SmbGetA (Engine), JumpspringObject); // check for jumpspring object
    if (!Engine->z)
        goto CheckForPodoboo;
    SmbSetY (Engine, 0x03); // set enemy state -2 MSB here for jumpspring object
    SmbSetX (Engine, SmbPeek (Engine, JumpspringAnimCtrl)); // get current frame number for jumpspring object
    SmbSetA (Engine, SmbPeek (Engine, JumpspringFrameOffsets + SmbGetX (Engine))); // load data using frame number as offset

CheckForPodoboo:
    SmbWriteByteRaw (Engine, 0xef, SmbGetA (Engine)); // store saved enemy object value here
    SmbWriteByteRaw (Engine, 0xec, SmbGetY (Engine)); // and Y here (enemy state -2 MSB if not changed)
    SmbSetX (Engine, SmbPeek (Engine, ObjectOffset)); // get enemy object offset
    SmbCompare (Engine, SmbGetA (Engine), 0x0c); // check for podoboo object
    if (!Engine->z)
        goto CheckBowserGfxFlag; // branch if not found
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Y_Speed + SmbGetX (Engine))); // if moving upwards, branch
    if (Engine->n)
        goto CheckBowserGfxFlag;
    SmbIncMem (Engine, VerticalFlipFlag); // otherwise, set flag for vertical flip

CheckBowserGfxFlag:
    SmbSetA (Engine, SmbPeek (Engine, BowserGfxFlag)); // if not drawing bowser at all, skip to something else
    if (Engine->z)
        goto CheckForGoomba;
    SmbSetY (Engine, 0x16); // if set to 1, draw bowser's front
    SmbCompare (Engine, SmbGetA (Engine), 0x01);
    if (Engine->z)
        goto SBwsrGfxOfs;
    SmbSetY (Engine, SmbGetY (Engine) + 1); // otherwise draw bowser's rear

SBwsrGfxOfs:
    SmbWriteByteRaw (Engine, 0xef, SmbGetY (Engine));

CheckForGoomba:
    SmbSetY (Engine, SmbPeek (Engine, 0xef)); // check value for goomba object
    SmbCompare (Engine, SmbGetY (Engine), Goomba);
    if (!Engine->z)
        goto CheckBowserFront; // branch if not found
    SmbSetA (Engine, SmbPeek (Engine, Enemy_State + SmbGetX (Engine)));
    SmbCompare (Engine, SmbGetA (Engine), 0x02); // check for defeated state
    if (!Engine->c)
        goto GmbaAnim; // if not defeated, go ahead and animate
    SmbSetX (Engine, 0x04); // if defeated, write new value here
    SmbWriteByteRaw (Engine, 0xec, SmbGetX (Engine));

GmbaAnim: // check for d5 set in enemy object state 
    SmbAndA (Engine, 0x20);
    SmbOraA (Engine, M(TimerControl)); // or timer disable flag set
    if (!Engine->z)
        goto CheckBowserFront; // if either condition TRUE, do not animate goomba
    SmbSetA (Engine, SmbPeek (Engine, FrameCounter));
    SmbAndA (Engine, 0x8); // check for every eighth frame
    if (!Engine->z)
        goto CheckBowserFront;
    SmbSetA (Engine, SmbPeek (Engine, 0x03));
    SmbEorA (Engine, 0x3); // invert bits to flip horizontally every eight frames
    SmbWriteByteRaw (Engine, 0x03, SmbGetA (Engine)); // leave alone otherwise

CheckBowserFront:
    SmbSetA (Engine, SmbPeek (Engine, EnemyAttributeData + SmbGetY (Engine))); // load sprite attribute using enemy object
    SmbOraA (Engine, M(0x04)); // as offset, and add to bits already loaded
    SmbWriteByteRaw (Engine, 0x04, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, EnemyGfxTableOffsets + SmbGetY (Engine))); // load value based on enemy object as offset
    SmbSetX (Engine, SmbGetA (Engine)); // save as X
    SmbSetY (Engine, SmbPeek (Engine, 0xec)); // get previously saved value
    SmbSetA (Engine, SmbPeek (Engine, BowserGfxFlag));
    if (Engine->z)
        goto CheckForSpiny; // if not drawing bowser object at all, skip all of this
    SmbCompare (Engine, SmbGetA (Engine), 0x01);
    if (!Engine->z)
        goto CheckBowserRear; // if not drawing front part, branch to draw the rear part
    SmbSetA (Engine, SmbPeek (Engine, BowserBodyControls)); // check bowser's body control bits
    if (!Engine->n)
        goto ChkFrontSte; // branch if d7 not set (control's bowser's mouth)      
    SmbSetX (Engine, 0xde); // otherwise load offset for second frame

ChkFrontSte: // check saved enemy state
    SmbSetA (Engine, SmbPeek (Engine, 0xed));
    SmbAndA (Engine, 0x20); // if bowser not defeated, do not set flag
    if (Engine->z)
        goto DrawBowser;

FlipBowserOver:
    SmbWriteByteRaw (Engine, VerticalFlipFlag, SmbGetX (Engine)); // set vertical flip flag to nonzero

DrawBowser:
    goto DrawEnemyObject; // draw bowser's graphics now

CheckBowserRear:
    SmbSetA (Engine, SmbPeek (Engine, BowserBodyControls)); // check bowser's body control bits
    SmbAndA (Engine, 0x01);
    if (Engine->z)
        goto ChkRearSte; // branch if d0 not set (control's bowser's feet)
    SmbSetX (Engine, 0xe4); // otherwise load offset for second frame

ChkRearSte: // check saved enemy state
    SmbSetA (Engine, SmbPeek (Engine, 0xed));
    SmbAndA (Engine, 0x20); // if bowser not defeated, do not set flag
    if (Engine->z)
        goto DrawBowser;
    SmbSetA (Engine, SmbPeek (Engine, 0x02)); // subtract 16 pixels from
    Engine->c = 1; // saved vertical coordinate
    SmbSbcA (Engine, 0x10);
    SmbWriteByteRaw (Engine, 0x02, SmbGetA (Engine));
    goto FlipBowserOver; // jump to set vertical flip flag

CheckForSpiny:
    SmbCompare (Engine, SmbGetX (Engine), 0x24); // check if value loaded is for spiny
    if (!Engine->z)
        goto CheckForLakitu; // if not found, branch
    SmbCompare (Engine, SmbGetY (Engine), 0x05); // if enemy state set to $05, do this,
    if (!Engine->z)
        goto NotEgg; // otherwise branch
    SmbSetX (Engine, 0x30); // set to spiny egg offset
    SmbSetA (Engine, 0x02);
    SmbWriteByteRaw (Engine, 0x03, SmbGetA (Engine)); // set enemy direction to reverse sprites horizontally
    SmbSetA (Engine, 0x05);
    SmbWriteByteRaw (Engine, 0xec, SmbGetA (Engine)); // set enemy state

NotEgg: // skip a big chunk of this if we found spiny but not in egg
    goto CheckForHammerBro;

CheckForLakitu:
    SmbCompare (Engine, SmbGetX (Engine), 0x90); // check value for lakitu's offset loaded
    if (!Engine->z)
        goto CheckUpsideDownShell; // branch if not loaded
    SmbSetA (Engine, SmbPeek (Engine, 0xed));
    SmbAndA (Engine, 0x20); // check for d5 set in enemy state
    if (!Engine->z)
        goto NoLAFr; // branch if set
    SmbSetA (Engine, SmbPeek (Engine, FrenzyEnemyTimer));
    SmbCompare (Engine, SmbGetA (Engine), 0x10); // check timer to see if we've reached a certain range
    if (Engine->c)
        goto NoLAFr; // branch if not
    SmbSetX (Engine, 0x96); // if d6 not set and timer in range, load alt frame for lakitu

NoLAFr: // skip this next part if we found lakitu but alt frame not needed
    goto CheckDefeatedState;

CheckUpsideDownShell:
    SmbSetA (Engine, SmbPeek (Engine, 0xef)); // check for enemy object => $04
    SmbCompare (Engine, SmbGetA (Engine), 0x04);
    if (Engine->c)
        goto CheckRightSideUpShell; // branch if TRUE
    SmbCompare (Engine, SmbGetY (Engine), 0x02);
    if (!Engine->c)
        goto CheckRightSideUpShell; // branch if enemy state < $02
    SmbSetX (Engine, 0x5a); // set for upside-down koopa shell by default
    SmbSetY (Engine, SmbPeek (Engine, 0xef));
    SmbCompare (Engine, SmbGetY (Engine), BuzzyBeetle); // check for buzzy beetle object
    if (!Engine->z)
        goto CheckRightSideUpShell;
    SmbSetX (Engine, 0x7e); // set for upside-down buzzy beetle shell if found
    SmbIncMem (Engine, 0x02); // increment vertical position by one pixel

CheckRightSideUpShell:
    SmbSetA (Engine, SmbPeek (Engine, 0xec)); // check for value set here
    SmbCompare (Engine, SmbGetA (Engine), 0x04); // if enemy state < $02, do not change to shell, if
    if (!Engine->z)
        goto CheckForHammerBro; // enemy state => $02 but not = $04, leave shell upside-down
    SmbSetX (Engine, 0x72); // set right-side up buzzy beetle shell by default
    SmbIncMem (Engine, 0x02); // increment saved vertical position by one pixel
    SmbSetY (Engine, SmbPeek (Engine, 0xef));
    SmbCompare (Engine, SmbGetY (Engine), BuzzyBeetle); // check for buzzy beetle object
    if (Engine->z)
        goto CheckForDefdGoomba; // branch if found
    SmbSetX (Engine, 0x66); // change to right-side up koopa shell if not found
    SmbIncMem (Engine, 0x02); // and increment saved vertical position again

CheckForDefdGoomba:
    SmbCompare (Engine, SmbGetY (Engine), Goomba); // check for goomba object (necessary if previously
    if (!Engine->z)
        goto CheckForHammerBro; // failed buzzy beetle object test)
    SmbSetX (Engine, 0x54); // load for regular goomba
    SmbSetA (Engine, SmbPeek (Engine, 0xed)); // note that this only gets performed if enemy state => $02
    SmbAndA (Engine, 0x20); // check saved enemy state for d5 set
    if (!Engine->z)
        goto CheckForHammerBro; // branch if set
    SmbSetX (Engine, 0x8a); // load offset for defeated goomba
    SmbDecMem (Engine, 0x02); // set different value and decrement saved vertical position

CheckForHammerBro:
    SmbSetY (Engine, SmbPeek (Engine, ObjectOffset));
    SmbSetA (Engine, SmbPeek (Engine, 0xef)); // check for hammer bro object
    SmbCompare (Engine, SmbGetA (Engine), HammerBro);
    if (!Engine->z)
        goto CheckForBloober; // branch if not found
    SmbSetA (Engine, SmbPeek (Engine, 0xed));
    if (Engine->z)
        goto CheckToAnimateEnemy; // branch if not in normal enemy state
    SmbAndA (Engine, 0x8);
    if (Engine->z)
        goto CheckDefeatedState; // if d3 not set, branch further away
    SmbSetX (Engine, 0xb4); // otherwise load offset for different frame
    if (!Engine->z)
        goto CheckToAnimateEnemy; // unconditional branch

CheckForBloober:
    SmbCompare (Engine, SmbGetX (Engine), 0x48); // check for cheep-cheep offset loaded
    if (Engine->z)
        goto CheckToAnimateEnemy; // branch if found
    SmbSetA (Engine, SmbPeek (Engine, EnemyIntervalTimer + SmbGetY (Engine)));
    SmbCompare (Engine, SmbGetA (Engine), 0x05);
    if (Engine->c)
        goto CheckDefeatedState; // branch if some timer is above a certain point
    SmbCompare (Engine, SmbGetX (Engine), 0x3c); // check for bloober offset loaded
    if (!Engine->z)
        goto CheckToAnimateEnemy; // branch if not found this time
    SmbCompare (Engine, SmbGetA (Engine), 0x01);
    if (Engine->z)
        goto CheckDefeatedState; // branch if timer is set to certain point
    SmbIncMem (Engine, 0x02); // increment saved vertical coordinate three pixels
    SmbIncMem (Engine, 0x02);
    SmbIncMem (Engine, 0x02);
    goto CheckAnimationStop; // and do something else

CheckToAnimateEnemy:
    SmbSetA (Engine, SmbPeek (Engine, 0xef)); // check for specific enemy objects
    SmbCompare (Engine, SmbGetA (Engine), Goomba);
    if (Engine->z)
        goto CheckDefeatedState; // branch if goomba
    SmbCompare (Engine, SmbGetA (Engine), 0x08);
    if (Engine->z)
        goto CheckDefeatedState; // branch if bullet bill (note both variants use $08 here)
    SmbCompare (Engine, SmbGetA (Engine), Podoboo);
    if (Engine->z)
        goto CheckDefeatedState; // branch if podoboo
    SmbCompare (Engine, SmbGetA (Engine), 0x18); // branch if => $18
    if (Engine->c)
        goto CheckDefeatedState;
    SmbSetY (Engine, 0x00);
    SmbCompare (Engine, SmbGetA (Engine), 0x15); // check for mushroom retainer/princess object
    if (!Engine->z)
        goto CheckForSecondFrame; // which uses different code here, branch if not found
    SmbSetY (Engine, SmbGetY (Engine) + 1); // residual instruction
    SmbSetA (Engine, SmbPeek (Engine, WorldNumber)); // are we on world 8?
    SmbCompare (Engine, SmbGetA (Engine), World8);
    if (Engine->c)
        goto CheckDefeatedState; // if so, leave the offset alone (use princess)
    SmbSetX (Engine, 0xa2); // otherwise, set for mushroom retainer object instead
    SmbSetA (Engine, 0x03); // set alternate state here
    SmbWriteByteRaw (Engine, 0xec, SmbGetA (Engine));
    if (!Engine->z)
        goto CheckDefeatedState; // unconditional branch

CheckForSecondFrame:
    SmbSetA (Engine, SmbPeek (Engine, FrameCounter)); // load frame counter
    SmbAndA (Engine, M(EnemyAnimTimingBMask + SmbGetY (Engine))); // mask it (partly residual, one byte not ever used)
    if (!Engine->z)
        goto CheckDefeatedState; // branch if timing is off

CheckAnimationStop:
    SmbSetA (Engine, SmbPeek (Engine, 0xed)); // check saved enemy state
    SmbAndA (Engine, 0xa0); // for d7 or d5, or check for timers stopped
    SmbOraA (Engine, M(TimerControl));
    if (!Engine->z)
        goto CheckDefeatedState; // if either condition TRUE, branch
    SmbSetA (Engine, SmbGetX (Engine));
    Engine->c = 0;
    SmbAdcA (Engine, 0x06); // add $06 to current enemy offset
    SmbSetX (Engine, SmbGetA (Engine)); // to animate various enemy objects

CheckDefeatedState:
    SmbSetA (Engine, SmbPeek (Engine, 0xed)); // check saved enemy state
    SmbAndA (Engine, 0x20); // for d5 set
    if (Engine->z)
        goto DrawEnemyObject; // branch if not set
    SmbSetA (Engine, SmbPeek (Engine, 0xef));
    SmbCompare (Engine, SmbGetA (Engine), 0x04); // check for saved enemy object => $04
    if (!Engine->c)
        goto DrawEnemyObject; // branch if less
    SmbSetY (Engine, 0x01);
    SmbWriteByteRaw (Engine, VerticalFlipFlag, SmbGetY (Engine)); // set vertical flip flag
    SmbSetY (Engine, SmbGetY (Engine) - 1);
    SmbWriteByteRaw (Engine, 0xec, SmbGetY (Engine)); // init saved value here

DrawEnemyObject:
    SmbSetY (Engine, SmbPeek (Engine, 0xeb)); // load sprite data offset
    JSR (Engine, DrawEnemyObjRow, 510); // draw six tiles of data
    JSR (Engine, DrawEnemyObjRow, 511); // into sprite data
    JSR (Engine, DrawEnemyObjRow, 512);
    SmbSetX (Engine, SmbPeek (Engine, ObjectOffset)); // get enemy object offset
    SmbSetY (Engine, SmbPeek (Engine, Enemy_SprDataOffset + SmbGetX (Engine))); // get sprite data offset
    SmbSetA (Engine, SmbPeek (Engine, 0xef));
    SmbCompare (Engine, SmbGetA (Engine), 0x08); // get saved enemy object and check
    if (!Engine->z)
        goto CheckForVerticalFlip; // for bullet bill, branch if not found

SkipToOffScrChk:
    goto SprObjectOffscrChk; // jump if found

CheckForVerticalFlip:
    SmbSetA (Engine, SmbPeek (Engine, VerticalFlipFlag)); // check if vertical flip flag is set here
    if (Engine->z)
        goto CheckForESymmetry; // branch if not
    SmbSetA (Engine, SmbPeek (Engine, Sprite_Attributes + SmbGetY (Engine))); // get attributes of first sprite we dealt with
    SmbOraA (Engine, 0x80); // set bit for vertical flip
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbSetY (Engine, SmbGetY (Engine) + 1); // increment two bytes so that we store the vertical flip
    JSR (Engine, DumpSixSpr, 513); // in attribute bytes of enemy obj sprite data
    SmbSetY (Engine, SmbGetY (Engine) - 1);
    SmbSetY (Engine, SmbGetY (Engine) - 1); // now go back to the Y coordinate offset
    SmbSetA (Engine, SmbGetY (Engine));
    SmbSetX (Engine, SmbGetA (Engine)); // give offset to X
    SmbSetA (Engine, SmbPeek (Engine, 0xef));
    SmbCompare (Engine, SmbGetA (Engine), HammerBro); // check saved enemy object for hammer bro
    if (Engine->z)
        goto FlipEnemyVertically;
    SmbCompare (Engine, SmbGetA (Engine), Lakitu); // check saved enemy object for lakitu
    if (Engine->z)
        goto FlipEnemyVertically; // branch for hammer bro or lakitu
    SmbCompare (Engine, SmbGetA (Engine), 0x15);
    if (Engine->c)
        goto FlipEnemyVertically; // also branch if enemy object => $15
    SmbSetA (Engine, SmbGetX (Engine));
    Engine->c = 0;
    SmbAdcA (Engine, 0x08); // if not selected objects or => $15, set
    SmbSetX (Engine, SmbGetA (Engine)); // offset in X for next row

FlipEnemyVertically:
    SmbSetA (Engine, SmbPeek (Engine, Sprite_Tilenumber + SmbGetX (Engine))); // load first or second row tiles
    SmbPha (Engine); // and save tiles to the stack
    SmbSetA (Engine, SmbPeek (Engine, Sprite_Tilenumber + 4 + SmbGetX (Engine)));
    SmbPha (Engine);
    SmbSetA (Engine, SmbPeek (Engine, Sprite_Tilenumber + 16 + SmbGetY (Engine))); // exchange third row tiles
    SmbWriteByteRaw (Engine, Sprite_Tilenumber + SmbGetX (Engine), SmbGetA (Engine)); // with first or second row tiles
    SmbSetA (Engine, SmbPeek (Engine, Sprite_Tilenumber + 20 + SmbGetY (Engine)));
    SmbWriteByteRaw (Engine, Sprite_Tilenumber + 4 + SmbGetX (Engine), SmbGetA (Engine));
    SmbPla (Engine); // pull first or second row tiles from stack
    SmbWriteByteRaw (Engine, Sprite_Tilenumber + 20 + SmbGetY (Engine), SmbGetA (Engine)); // and save in third row
    SmbPla (Engine);
    SmbWriteByteRaw (Engine, Sprite_Tilenumber + 16 + SmbGetY (Engine), SmbGetA (Engine));

CheckForESymmetry:
    SmbSetA (Engine, SmbPeek (Engine, BowserGfxFlag)); // are we drawing bowser at all?
    if (!Engine->z)
        goto SkipToOffScrChk; // branch if so
    SmbSetA (Engine, SmbPeek (Engine, 0xef));
    SmbSetX (Engine, SmbPeek (Engine, 0xec)); // get alternate enemy state
    SmbCompare (Engine, SmbGetA (Engine), 0x05); // check for hammer bro object
    if (!Engine->z)
        goto ContES;
    goto SprObjectOffscrChk; // jump if found

ContES: // check for bloober object
    SmbCompare (Engine, SmbGetA (Engine), Bloober);
    if (Engine->z)
        goto MirrorEnemyGfx;
    SmbCompare (Engine, SmbGetA (Engine), PiranhaPlant); // check for piranha plant object
    if (Engine->z)
        goto MirrorEnemyGfx;
    SmbCompare (Engine, SmbGetA (Engine), Podoboo); // check for podoboo object
    if (Engine->z)
        goto MirrorEnemyGfx; // branch if either of three are found
    SmbCompare (Engine, SmbGetA (Engine), Spiny); // check for spiny object
    if (!Engine->z)
        goto ESRtnr; // branch closer if not found
    SmbCompare (Engine, SmbGetX (Engine), 0x05); // check spiny's state
    if (!Engine->z)
        goto CheckToMirrorLakitu; // branch if not an egg, otherwise

ESRtnr: // check for princess/mushroom retainer object
    SmbCompare (Engine, SmbGetA (Engine), 0x15);
    if (!Engine->z)
        goto SpnySC;
    SmbSetA (Engine, 0x42); // set horizontal flip on bottom right sprite
    SmbWriteByteRaw (Engine, Sprite_Attributes + 20 + SmbGetY (Engine), SmbGetA (Engine)); // note that palette bits were already set earlier

SpnySC: // if alternate enemy state set to 1 or 0, branch
    SmbCompare (Engine, SmbGetX (Engine), 0x02);
    if (!Engine->c)
        goto CheckToMirrorLakitu;

MirrorEnemyGfx:
    SmbSetA (Engine, SmbPeek (Engine, BowserGfxFlag)); // if enemy object is bowser, skip all of this
    if (!Engine->z)
        goto CheckToMirrorLakitu;
    SmbSetA (Engine, SmbPeek (Engine, Sprite_Attributes + SmbGetY (Engine))); // load attribute bits of first sprite
    SmbAndA (Engine, 0xa3);
    SmbWriteByteRaw (Engine, Sprite_Attributes + SmbGetY (Engine), SmbGetA (Engine)); // save vertical flip, priority, and palette bits
    SmbWriteByteRaw (Engine, Sprite_Attributes + 8 + SmbGetY (Engine), SmbGetA (Engine)); // in left sprite column of enemy object OAM data
    SmbWriteByteRaw (Engine, Sprite_Attributes + 16 + SmbGetY (Engine), SmbGetA (Engine));
    SmbOraA (Engine, 0x40); // set horizontal flip
    SmbCompare (Engine, SmbGetX (Engine), 0x05); // check for state used by spiny's egg
    if (!Engine->z)
        goto EggExc; // if alternate state not set to $05, branch
    SmbOraA (Engine, 0x80); // otherwise set vertical flip

EggExc: // set bits of right sprite column
    SmbWriteByteRaw (Engine, Sprite_Attributes + 4 + SmbGetY (Engine), SmbGetA (Engine));
    SmbWriteByteRaw (Engine, Sprite_Attributes + 12 + SmbGetY (Engine), SmbGetA (Engine)); // of enemy object sprite data
    SmbWriteByteRaw (Engine, Sprite_Attributes + 20 + SmbGetY (Engine), SmbGetA (Engine));
    SmbCompare (Engine, SmbGetX (Engine), 0x04); // check alternate enemy state
    if (!Engine->z)
        goto CheckToMirrorLakitu; // branch if not $04
    SmbSetA (Engine, SmbPeek (Engine, Sprite_Attributes + 8 + SmbGetY (Engine))); // get second row left sprite attributes
    SmbOraA (Engine, 0x80);
    SmbWriteByteRaw (Engine, Sprite_Attributes + 8 + SmbGetY (Engine), SmbGetA (Engine)); // store bits with vertical flip in
    SmbWriteByteRaw (Engine, Sprite_Attributes + 16 + SmbGetY (Engine), SmbGetA (Engine)); // second and third row left sprites
    SmbOraA (Engine, 0x40);
    SmbWriteByteRaw (Engine, Sprite_Attributes + 12 + SmbGetY (Engine), SmbGetA (Engine)); // store with horizontal and vertical flip in
    SmbWriteByteRaw (Engine, Sprite_Attributes + 20 + SmbGetY (Engine), SmbGetA (Engine)); // second and third row right sprites

CheckToMirrorLakitu:
    SmbSetA (Engine, SmbPeek (Engine, 0xef)); // check for lakitu enemy object
    SmbCompare (Engine, SmbGetA (Engine), Lakitu);
    if (!Engine->z)
        goto CheckToMirrorJSpring; // branch if not found
    SmbSetA (Engine, SmbPeek (Engine, VerticalFlipFlag));
    if (!Engine->z)
        goto NVFLak; // branch if vertical flip flag not set
    SmbSetA (Engine, SmbPeek (Engine, Sprite_Attributes + 16 + SmbGetY (Engine))); // save vertical flip and palette bits
    SmbAndA (Engine, 0x81); // in third row left sprite
    SmbWriteByteRaw (Engine, Sprite_Attributes + 16 + SmbGetY (Engine), SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, Sprite_Attributes + 20 + SmbGetY (Engine))); // set horizontal flip and palette bits
    SmbOraA (Engine, 0x41); // in third row right sprite
    SmbWriteByteRaw (Engine, Sprite_Attributes + 20 + SmbGetY (Engine), SmbGetA (Engine));
    SmbSetX (Engine, SmbPeek (Engine, FrenzyEnemyTimer)); // check timer
    SmbCompare (Engine, SmbGetX (Engine), 0x10);
    if (Engine->c)
        goto SprObjectOffscrChk; // branch if timer has not reached a certain range
    SmbWriteByteRaw (Engine, Sprite_Attributes + 12 + SmbGetY (Engine), SmbGetA (Engine)); // otherwise set same for second row right sprite
    SmbAndA (Engine, 0x81);
    SmbWriteByteRaw (Engine, Sprite_Attributes + 8 + SmbGetY (Engine), SmbGetA (Engine)); // preserve vertical flip and palette bits for left sprite
    if (!Engine->c)
        goto SprObjectOffscrChk; // unconditional branch

NVFLak: // get first row left sprite attributes
    SmbSetA (Engine, SmbPeek (Engine, Sprite_Attributes + SmbGetY (Engine)));
    SmbAndA (Engine, 0x81);
    SmbWriteByteRaw (Engine, Sprite_Attributes + SmbGetY (Engine), SmbGetA (Engine)); // save vertical flip and palette bits
    SmbSetA (Engine, SmbPeek (Engine, Sprite_Attributes + 4 + SmbGetY (Engine))); // get first row right sprite attributes
    SmbOraA (Engine, 0x41); // set horizontal flip and palette bits
    SmbWriteByteRaw (Engine, Sprite_Attributes + 4 + SmbGetY (Engine), SmbGetA (Engine)); // note that vertical flip is left as-is

CheckToMirrorJSpring:
    SmbSetA (Engine, SmbPeek (Engine, 0xef)); // check for jumpspring object (any frame)
    SmbCompare (Engine, SmbGetA (Engine), 0x18);
    if (!Engine->c)
        goto SprObjectOffscrChk; // branch if not jumpspring object at all
    SmbSetA (Engine, 0x82);
    SmbWriteByteRaw (Engine, Sprite_Attributes + 8 + SmbGetY (Engine), SmbGetA (Engine)); // set vertical flip and palette bits of 
    SmbWriteByteRaw (Engine, Sprite_Attributes + 16 + SmbGetY (Engine), SmbGetA (Engine)); // second and third row left sprites
    SmbOraA (Engine, 0x40);
    SmbWriteByteRaw (Engine, Sprite_Attributes + 12 + SmbGetY (Engine), SmbGetA (Engine)); // set, in addition to those, horizontal flip
    SmbWriteByteRaw (Engine, Sprite_Attributes + 20 + SmbGetY (Engine), SmbGetA (Engine)); // for second and third row right sprites

SprObjectOffscrChk:
    SmbSetX (Engine, SmbPeek (Engine, ObjectOffset)); // get enemy buffer offset
    SmbSetA (Engine, SmbPeek (Engine, Enemy_OffscreenBits)); // check offscreen information
    SmbShrA (Engine, 1);
    SmbShrA (Engine, 1); // shift three times to the right
    SmbShrA (Engine, 1); // which puts d2 into carry
    SmbPha (Engine); // save to stack
    if (!Engine->c)
        goto LcChk; // branch if not set
    SmbSetA (Engine, 0x04); // set for right column sprites
    JSR (Engine, MoveESprColOffscreen, 514); // and move them offscreen

LcChk: // get from stack
    SmbPla (Engine);
    SmbShrA (Engine, 1); // move d3 to carry
    SmbPha (Engine); // save to stack
    if (!Engine->c)
        goto Row3C; // branch if not set
    SmbSetA (Engine, 0x00); // set for left column sprites,
    JSR (Engine, MoveESprColOffscreen, 515); // move them offscreen

Row3C: // get from stack again
    SmbPla (Engine);
    SmbShrA (Engine, 1); // move d5 to carry this time
    SmbShrA (Engine, 1);
    SmbPha (Engine); // save to stack again
    if (!Engine->c)
        goto Row23C; // branch if carry not set
    SmbSetA (Engine, 0x10); // set for third row of sprites
    JSR (Engine, MoveESprRowOffscreen, 516); // and move them offscreen

Row23C: // get from stack
    SmbPla (Engine);
    SmbShrA (Engine, 1); // move d6 into carry
    SmbPha (Engine); // save to stack
    if (!Engine->c)
        goto AllRowC;
    SmbSetA (Engine, 0x08); // set for second and third rows
    JSR (Engine, MoveESprRowOffscreen, 517); // move them offscreen

AllRowC: // get from stack once more
    SmbPla (Engine);
    SmbShrA (Engine, 1); // move d7 into carry
    if (!Engine->c)
        goto ExEGHandler;
    JSR (Engine, MoveESprRowOffscreen, 518); // move all sprites offscreen (A should be 0 by now)
    SmbSetA (Engine, SmbPeek (Engine, Enemy_ID + SmbGetX (Engine)));
    SmbCompare (Engine, SmbGetA (Engine), Podoboo); // check enemy identifier for podoboo
    if (Engine->z)
        goto ExEGHandler; // skip this part if found, we do not want to erase podoboo!
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Y_HighPos + SmbGetX (Engine))); // check high byte of vertical position
    SmbCompare (Engine, SmbGetA (Engine), 0x02); // if not yet past the bottom of the screen, branch
    if (!Engine->z)
        goto ExEGHandler;
    JSR (Engine, EraseEnemyObject, 519); // what it says

ExEGHandler:
    goto Return;

//------------------------------------------------------------------------

DrawEnemyObjRow:
    SmbSetA (Engine, SmbPeek (Engine, EnemyGraphicsTable + SmbGetX (Engine))); // load two tiles of enemy graphics
    SmbWriteByteRaw (Engine, 0x00, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, EnemyGraphicsTable + 1 + SmbGetX (Engine)));

DrawOneSpriteRow:
    SmbWriteByteRaw (Engine, 0x01, SmbGetA (Engine));
    goto DrawSpriteObject; // draw them

MoveESprRowOffscreen:
    Engine->c = 0; // add A to enemy object OAM data offset
    SmbAdcA (Engine, M(Enemy_SprDataOffset + SmbGetX (Engine)));
    SmbSetY (Engine, SmbGetA (Engine)); // use as offset
    SmbSetA (Engine, 0xf8);
    goto DumpTwoSpr; // move first row of sprites offscreen

MoveESprColOffscreen:
    Engine->c = 0; // add A to enemy object OAM data offset
    SmbAdcA (Engine, M(Enemy_SprDataOffset + SmbGetX (Engine)));
    SmbSetY (Engine, SmbGetA (Engine)); // use as offset
    JSR (Engine, MoveColOffscreen, 520); // move first and second row sprites in column offscreen
    SmbWriteByteRaw (Engine, Sprite_Data + 16 + SmbGetY (Engine), SmbGetA (Engine)); // move third row sprite in column offscreen
    goto Return;

//------------------------------------------------------------------------

DrawBlock:
    SmbSetA (Engine, SmbPeek (Engine, Block_Rel_YPos)); // get relative vertical coordinate of block object
    SmbWriteByteRaw (Engine, 0x02, SmbGetA (Engine)); // store here
    SmbSetA (Engine, SmbPeek (Engine, Block_Rel_XPos)); // get relative horizontal coordinate of block object
    SmbWriteByteRaw (Engine, 0x05, SmbGetA (Engine)); // store here
    SmbSetA (Engine, 0x03);
    SmbWriteByteRaw (Engine, 0x04, SmbGetA (Engine)); // set attribute byte here
    SmbShrA (Engine, 1);
    SmbWriteByteRaw (Engine, 0x03, SmbGetA (Engine)); // set horizontal flip bit here (will not be used)
    SmbSetY (Engine, SmbPeek (Engine, Block_SprDataOffset + SmbGetX (Engine))); // get sprite data offset
    SmbSetX (Engine, 0x00); // reset X for use as offset to tile data

DBlkLoop: // get left tile number
    SmbSetA (Engine, SmbPeek (Engine, DefaultBlockObjTiles + SmbGetX (Engine)));
    SmbWriteByteRaw (Engine, 0x00, SmbGetA (Engine)); // set here
    SmbSetA (Engine, SmbPeek (Engine, DefaultBlockObjTiles + 1 + SmbGetX (Engine))); // get right tile number
    JSR (Engine, DrawOneSpriteRow, 521); // do sub to write tile numbers to first row of sprites
    SmbCompare (Engine, SmbGetX (Engine), 0x04); // check incremented offset
    if (!Engine->z)
        goto DBlkLoop; // and loop back until all four sprites are done
    SmbSetX (Engine, SmbPeek (Engine, ObjectOffset)); // get block object offset
    SmbSetY (Engine, SmbPeek (Engine, Block_SprDataOffset + SmbGetX (Engine))); // get sprite data offset
    SmbSetA (Engine, SmbPeek (Engine, AreaType));
    SmbCompare (Engine, SmbGetA (Engine), 0x01); // check for ground level type area
    if (Engine->z)
        goto ChkRep; // if found, branch to next part
    SmbSetA (Engine, 0x86);
    SmbWriteByteRaw (Engine, Sprite_Tilenumber + SmbGetY (Engine), SmbGetA (Engine)); // otherwise remove brick tiles with lines
    SmbWriteByteRaw (Engine, Sprite_Tilenumber + 4 + SmbGetY (Engine), SmbGetA (Engine)); // and replace then with lineless brick tiles

ChkRep: // check replacement metatile
    SmbSetA (Engine, SmbPeek (Engine, Block_Metatile + SmbGetX (Engine)));
    SmbCompare (Engine, SmbGetA (Engine), 0xc4); // if not used block metatile, then
    if (!Engine->z)
        goto BlkOffscr; // branch ahead to use current graphics
    SmbSetA (Engine, 0x87); // set A for used block tile
    SmbSetY (Engine, SmbGetY (Engine) + 1); // increment Y to write to tile bytes
    JSR (Engine, DumpFourSpr, 522); // do sub to dump into all four sprites
    SmbSetY (Engine, SmbGetY (Engine) - 1); // return Y to original offset
    SmbSetA (Engine, 0x03); // set palette bits
    SmbSetX (Engine, SmbPeek (Engine, AreaType));
    SmbSetX (Engine, SmbGetX (Engine) - 1); // check for ground level type area again
    if (Engine->z)
        goto SetBFlip; // if found, use current palette bits
    SmbShrA (Engine, 1); // otherwise set to $01

SetBFlip: // put block object offset back in X
    SmbSetX (Engine, SmbPeek (Engine, ObjectOffset));
    SmbWriteByteRaw (Engine, Sprite_Attributes + SmbGetY (Engine), SmbGetA (Engine)); // store attribute byte as-is in first sprite
    SmbOraA (Engine, 0x40);
    SmbWriteByteRaw (Engine, Sprite_Attributes + 4 + SmbGetY (Engine), SmbGetA (Engine)); // set horizontal flip bit for second sprite
    SmbOraA (Engine, 0x80);
    SmbWriteByteRaw (Engine, Sprite_Attributes + 12 + SmbGetY (Engine), SmbGetA (Engine)); // set both flip bits for fourth sprite
    SmbAndA (Engine, 0x83);
    SmbWriteByteRaw (Engine, Sprite_Attributes + 8 + SmbGetY (Engine), SmbGetA (Engine)); // set vertical flip bit for third sprite

BlkOffscr: // get offscreen bits for block object
    SmbSetA (Engine, SmbPeek (Engine, Block_OffscreenBits));
    SmbPha (Engine); // save to stack
    SmbAndA (Engine, 0x4); // check to see if d2 in offscreen bits are set
    if (Engine->z)
        goto PullOfsB; // if not set, branch, otherwise move sprites offscreen
    SmbSetA (Engine, 0xf8); // move offscreen two OAMs
    SmbWriteByteRaw (Engine, Sprite_Y_Position + 4 + SmbGetY (Engine), SmbGetA (Engine)); // on the right side
    SmbWriteByteRaw (Engine, Sprite_Y_Position + 12 + SmbGetY (Engine), SmbGetA (Engine));

PullOfsB: // pull offscreen bits from stack
    SmbPla (Engine);

ChkLeftCo: // check to see if d3 in offscreen bits are set
    SmbAndA (Engine, 0x8);
    if (Engine->z)
        goto ExDBlk; // if not set, branch, otherwise move sprites offscreen

MoveColOffscreen:
    SmbSetA (Engine, 0xf8); // move offscreen two OAMs
    SmbWriteByteRaw (Engine, Sprite_Y_Position + SmbGetY (Engine), SmbGetA (Engine)); // on the left side (or two rows of enemy on either side
    SmbWriteByteRaw (Engine, Sprite_Y_Position + 8 + SmbGetY (Engine), SmbGetA (Engine)); // if branched here from enemy graphics handler)

ExDBlk:
    goto Return;

//------------------------------------------------------------------------

DrawBrickChunks:
    SmbSetA (Engine, 0x02); // set palette bits here
    SmbWriteByteRaw (Engine, 0x00, SmbGetA (Engine));
    SmbSetA (Engine, 0x75); // set tile number for ball (something residual, likely)
    SmbSetY (Engine, SmbPeek (Engine, GameEngineSubroutine));
    SmbCompare (Engine, SmbGetY (Engine), 0x05); // if end-of-level routine running,
    if (Engine->z)
        goto DChunks; // use palette and tile number assigned
    SmbSetA (Engine, 0x03); // otherwise set different palette bits
    SmbWriteByteRaw (Engine, 0x00, SmbGetA (Engine));
    SmbSetA (Engine, 0x84); // and set tile number for brick chunks

DChunks: // get OAM data offset
    SmbSetY (Engine, SmbPeek (Engine, Block_SprDataOffset + SmbGetX (Engine)));
    SmbSetY (Engine, SmbGetY (Engine) + 1); // increment to start with tile bytes in OAM
    JSR (Engine, DumpFourSpr, 523); // do sub to dump tile number into all four sprites
    SmbSetA (Engine, SmbPeek (Engine, FrameCounter)); // get frame counter
    SmbShlA (Engine, 1);
    SmbShlA (Engine, 1);
    SmbShlA (Engine, 1); // move low nybble to high
    SmbShlA (Engine, 1);
    SmbAndA (Engine, 0xc0); // get what was originally d3-d2 of low nybble
    SmbOraA (Engine, M(0x00)); // add palette bits
    SmbSetY (Engine, SmbGetY (Engine) + 1); // increment offset for attribute bytes
    JSR (Engine, DumpFourSpr, 524); // do sub to dump attribute data into all four sprites
    SmbSetY (Engine, SmbGetY (Engine) - 1);
    SmbSetY (Engine, SmbGetY (Engine) - 1); // decrement offset to Y coordinate
    SmbSetA (Engine, SmbPeek (Engine, Block_Rel_YPos)); // get first block object's relative vertical coordinate
    JSR (Engine, DumpTwoSpr, 525); // do sub to dump current Y coordinate into two sprites
    SmbSetA (Engine, SmbPeek (Engine, Block_Rel_XPos)); // get first block object's relative horizontal coordinate
    SmbWriteByteRaw (Engine, Sprite_X_Position + SmbGetY (Engine), SmbGetA (Engine)); // save into X coordinate of first sprite
    SmbSetA (Engine, SmbPeek (Engine, Block_Orig_XPos + SmbGetX (Engine))); // get original horizontal coordinate
    Engine->c = 1;
    SmbSbcA (Engine, M(ScreenLeft_X_Pos)); // subtract coordinate of left side from original coordinate
    SmbWriteByteRaw (Engine, 0x00, SmbGetA (Engine)); // store result as relative horizontal coordinate of original
    Engine->c = 1;
    SmbSbcA (Engine, M(Block_Rel_XPos)); // get difference of relative positions of original - current
    SmbAdcA (Engine, M(0x00)); // add original relative position to result
    SmbAdcA (Engine, 0x06); // plus 6 pixels to position second brick chunk correctly
    SmbWriteByteRaw (Engine, Sprite_X_Position + 4 + SmbGetY (Engine), SmbGetA (Engine)); // save into X coordinate of second sprite
    SmbSetA (Engine, SmbPeek (Engine, Block_Rel_YPos + 1)); // get second block object's relative vertical coordinate
    SmbWriteByteRaw (Engine, Sprite_Y_Position + 8 + SmbGetY (Engine), SmbGetA (Engine));
    SmbWriteByteRaw (Engine, Sprite_Y_Position + 12 + SmbGetY (Engine), SmbGetA (Engine)); // dump into Y coordinates of third and fourth sprites
    SmbSetA (Engine, SmbPeek (Engine, Block_Rel_XPos + 1)); // get second block object's relative horizontal coordinate
    SmbWriteByteRaw (Engine, Sprite_X_Position + 8 + SmbGetY (Engine), SmbGetA (Engine)); // save into X coordinate of third sprite
    SmbSetA (Engine, SmbPeek (Engine, 0x00)); // use original relative horizontal position
    Engine->c = 1;
    SmbSbcA (Engine, M(Block_Rel_XPos + 1)); // get difference of relative positions of original - current
    SmbAdcA (Engine, M(0x00)); // add original relative position to result
    SmbAdcA (Engine, 0x06); // plus 6 pixels to position fourth brick chunk correctly
    SmbWriteByteRaw (Engine, Sprite_X_Position + 12 + SmbGetY (Engine), SmbGetA (Engine)); // save into X coordinate of fourth sprite
    SmbSetA (Engine, SmbPeek (Engine, Block_OffscreenBits)); // get offscreen bits for block object
    JSR (Engine, ChkLeftCo, 526); // do sub to move left half of sprites offscreen if necessary
    SmbSetA (Engine, SmbPeek (Engine, Block_OffscreenBits)); // get offscreen bits again
    SmbShlA (Engine, 1); // shift d7 into carry
    if (!Engine->c)
        goto ChnkOfs; // if d7 not set, branch to last part
    SmbSetA (Engine, 0xf8);
    JSR (Engine, DumpTwoSpr, 527); // otherwise move top sprites offscreen

ChnkOfs: // if relative position on left side of screen,
    SmbSetA (Engine, SmbPeek (Engine, 0x00));
    if (!Engine->n)
        goto ExBCDr; // go ahead and leave
    SmbSetA (Engine, SmbPeek (Engine, Sprite_X_Position + SmbGetY (Engine))); // otherwise compare left-side X coordinate
    SmbCompare (Engine, SmbGetA (Engine), M(Sprite_X_Position + 4 + SmbGetY (Engine))); // to right-side X coordinate
    if (!Engine->c)
        goto ExBCDr; // branch to leave if less
    SmbSetA (Engine, 0xf8); // otherwise move right half of sprites offscreen
    SmbWriteByteRaw (Engine, Sprite_Y_Position + 4 + SmbGetY (Engine), SmbGetA (Engine));
    SmbWriteByteRaw (Engine, Sprite_Y_Position + 12 + SmbGetY (Engine), SmbGetA (Engine));

ExBCDr: // leave
    goto Return;

//------------------------------------------------------------------------

DrawFireball:
    SmbSetY (Engine, SmbPeek (Engine, FBall_SprDataOffset + SmbGetX (Engine))); // get fireball's sprite data offset
    SmbSetA (Engine, SmbPeek (Engine, Fireball_Rel_YPos)); // get relative vertical coordinate
    SmbWriteByteRaw (Engine, Sprite_Y_Position + SmbGetY (Engine), SmbGetA (Engine)); // store as sprite Y coordinate
    SmbSetA (Engine, SmbPeek (Engine, Fireball_Rel_XPos)); // get relative horizontal coordinate
    SmbWriteByteRaw (Engine, Sprite_X_Position + SmbGetY (Engine), SmbGetA (Engine)); // store as sprite X coordinate, then do shared code

DrawFirebar:
    SmbSetA (Engine, SmbPeek (Engine, FrameCounter)); // get frame counter
    SmbShrA (Engine, 1); // divide by four
    SmbShrA (Engine, 1);
    SmbPha (Engine); // save result to stack
    SmbAndA (Engine, 0x01); // mask out all but last bit
    SmbEorA (Engine, 0x64); // set either tile $64 or $65 as fireball tile
    SmbWriteByteRaw (Engine, Sprite_Tilenumber + SmbGetY (Engine), SmbGetA (Engine)); // thus tile changes every four frames
    SmbPla (Engine); // get from stack
    SmbShrA (Engine, 1); // divide by four again
    SmbShrA (Engine, 1);
    SmbSetA (Engine, 0x02); // load value $02 to set palette in attrib byte
    if (!Engine->c)
        goto FireA; // if last bit shifted out was not set, skip this
    SmbOraA (Engine, 0xc0); // otherwise flip both ways every eight frames

FireA: // store attribute byte and leave
    SmbWriteByteRaw (Engine, Sprite_Attributes + SmbGetY (Engine), SmbGetA (Engine));
    goto Return;

//------------------------------------------------------------------------

DrawExplosion_Fireball:
    SmbSetY (Engine, SmbPeek (Engine, Alt_SprDataOffset + SmbGetX (Engine))); // get OAM data offset of alternate sort for fireball's explosion
    SmbSetA (Engine, SmbPeek (Engine, Fireball_State + SmbGetX (Engine))); // load fireball state
    SmbIncMem (Engine, Fireball_State + SmbGetX (Engine)); // increment state for next frame
    SmbShrA (Engine, 1); // divide by 2
    SmbAndA (Engine, 0x7); // mask out all but d3-d1
    SmbCompare (Engine, SmbGetA (Engine), 0x03); // check to see if time to kill fireball
    if (Engine->c)
        goto KillFireBall; // branch if so, otherwise continue to draw explosion

DrawExplosion_Fireworks:
    SmbSetX (Engine, SmbGetA (Engine)); // use whatever's in A for offset
    SmbSetA (Engine, SmbPeek (Engine, ExplosionTiles + SmbGetX (Engine))); // get tile number using offset
    SmbSetY (Engine, SmbGetY (Engine) + 1); // increment Y (contains sprite data offset)
    JSR (Engine, DumpFourSpr, 528); // and dump into tile number part of sprite data
    SmbSetY (Engine, SmbGetY (Engine) - 1); // decrement Y so we have the proper offset again
    SmbSetX (Engine, SmbPeek (Engine, ObjectOffset)); // return enemy object buffer offset to X
    SmbSetA (Engine, SmbPeek (Engine, Fireball_Rel_YPos)); // get relative vertical coordinate
    Engine->c = 1; // subtract four pixels vertically
    SmbSbcA (Engine, 0x04); // for first and third sprites
    SmbWriteByteRaw (Engine, Sprite_Y_Position + SmbGetY (Engine), SmbGetA (Engine));
    SmbWriteByteRaw (Engine, Sprite_Y_Position + 8 + SmbGetY (Engine), SmbGetA (Engine));
    Engine->c = 0; // add eight pixels vertically
    SmbAdcA (Engine, 0x08); // for second and fourth sprites
    SmbWriteByteRaw (Engine, Sprite_Y_Position + 4 + SmbGetY (Engine), SmbGetA (Engine));
    SmbWriteByteRaw (Engine, Sprite_Y_Position + 12 + SmbGetY (Engine), SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, Fireball_Rel_XPos)); // get relative horizontal coordinate
    Engine->c = 1; // subtract four pixels horizontally
    SmbSbcA (Engine, 0x04); // for first and second sprites
    SmbWriteByteRaw (Engine, Sprite_X_Position + SmbGetY (Engine), SmbGetA (Engine));
    SmbWriteByteRaw (Engine, Sprite_X_Position + 4 + SmbGetY (Engine), SmbGetA (Engine));
    Engine->c = 0; // add eight pixels horizontally
    SmbAdcA (Engine, 0x08); // for third and fourth sprites
    SmbWriteByteRaw (Engine, Sprite_X_Position + 8 + SmbGetY (Engine), SmbGetA (Engine));
    SmbWriteByteRaw (Engine, Sprite_X_Position + 12 + SmbGetY (Engine), SmbGetA (Engine));
    SmbSetA (Engine, 0x02); // set palette attributes for all sprites, but
    SmbWriteByteRaw (Engine, Sprite_Attributes + SmbGetY (Engine), SmbGetA (Engine)); // set no flip at all for first sprite
    SmbSetA (Engine, 0x82);
    SmbWriteByteRaw (Engine, Sprite_Attributes + 4 + SmbGetY (Engine), SmbGetA (Engine)); // set vertical flip for second sprite
    SmbSetA (Engine, 0x42);
    SmbWriteByteRaw (Engine, Sprite_Attributes + 8 + SmbGetY (Engine), SmbGetA (Engine)); // set horizontal flip for third sprite
    SmbSetA (Engine, 0xc2);
    SmbWriteByteRaw (Engine, Sprite_Attributes + 12 + SmbGetY (Engine), SmbGetA (Engine)); // set both flips for fourth sprite
    goto Return; // we are done

//------------------------------------------------------------------------

KillFireBall:
    SmbSetA (Engine, 0x00); // clear fireball state to kill it
    SmbWriteByteRaw (Engine, Fireball_State + SmbGetX (Engine), SmbGetA (Engine));
    goto Return;

//------------------------------------------------------------------------

DrawSmallPlatform:
    SmbSetY (Engine, SmbPeek (Engine, Enemy_SprDataOffset + SmbGetX (Engine))); // get OAM data offset
    SmbSetA (Engine, 0x5b); // load tile number for small platforms
    SmbSetY (Engine, SmbGetY (Engine) + 1); // increment offset for tile numbers
    JSR (Engine, DumpSixSpr, 529); // dump tile number into all six sprites
    SmbSetY (Engine, SmbGetY (Engine) + 1); // increment offset for attributes
    SmbSetA (Engine, 0x02); // load palette controls
    JSR (Engine, DumpSixSpr, 530); // dump attributes into all six sprites
    SmbSetY (Engine, SmbGetY (Engine) - 1); // decrement for original offset
    SmbSetY (Engine, SmbGetY (Engine) - 1);
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Rel_XPos)); // get relative horizontal coordinate
    SmbWriteByteRaw (Engine, Sprite_X_Position + SmbGetY (Engine), SmbGetA (Engine));
    SmbWriteByteRaw (Engine, Sprite_X_Position + 12 + SmbGetY (Engine), SmbGetA (Engine)); // dump as X coordinate into first and fourth sprites
    Engine->c = 0;
    SmbAdcA (Engine, 0x08); // add eight pixels
    SmbWriteByteRaw (Engine, Sprite_X_Position + 4 + SmbGetY (Engine), SmbGetA (Engine)); // dump into second and fifth sprites
    SmbWriteByteRaw (Engine, Sprite_X_Position + 16 + SmbGetY (Engine), SmbGetA (Engine));
    Engine->c = 0;
    SmbAdcA (Engine, 0x08); // add eight more pixels
    SmbWriteByteRaw (Engine, Sprite_X_Position + 8 + SmbGetY (Engine), SmbGetA (Engine)); // dump into third and sixth sprites
    SmbWriteByteRaw (Engine, Sprite_X_Position + 20 + SmbGetY (Engine), SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, Enemy_Y_Position + SmbGetX (Engine))); // get vertical coordinate
    SmbSetX (Engine, SmbGetA (Engine));
    SmbPha (Engine); // save to stack
    SmbCompare (Engine, SmbGetX (Engine), 0x20); // if vertical coordinate below status bar,
    if (Engine->c)
        goto TopSP; // do not mess with it
    SmbSetA (Engine, 0xf8); // otherwise move first three sprites offscreen

TopSP: // dump vertical coordinate into Y coordinates
    JSR (Engine, DumpThreeSpr, 531);
    SmbPla (Engine); // pull from stack
    Engine->c = 0;
    SmbAdcA (Engine, 0x80); // add 128 pixels
    SmbSetX (Engine, SmbGetA (Engine));
    SmbCompare (Engine, SmbGetX (Engine), 0x20); // if below status bar (taking wrap into account)
    if (Engine->c)
        goto BotSP; // then do not change altered coordinate
    SmbSetA (Engine, 0xf8); // otherwise move last three sprites offscreen

BotSP: // dump vertical coordinate + 128 pixels
    SmbWriteByteRaw (Engine, Sprite_Y_Position + 12 + SmbGetY (Engine), SmbGetA (Engine));
    SmbWriteByteRaw (Engine, Sprite_Y_Position + 16 + SmbGetY (Engine), SmbGetA (Engine)); // into Y coordinates
    SmbWriteByteRaw (Engine, Sprite_Y_Position + 20 + SmbGetY (Engine), SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, Enemy_OffscreenBits)); // get offscreen bits
    SmbPha (Engine); // save to stack
    SmbAndA (Engine, 0x8); // check d3
    if (Engine->z)
        goto SOfs;
    SmbSetA (Engine, 0xf8); // if d3 was set, move first and
    SmbWriteByteRaw (Engine, Sprite_Y_Position + SmbGetY (Engine), SmbGetA (Engine)); // fourth sprites offscreen
    SmbWriteByteRaw (Engine, Sprite_Y_Position + 12 + SmbGetY (Engine), SmbGetA (Engine));

SOfs: // move out and back into stack
    SmbPla (Engine);
    SmbPha (Engine);
    SmbAndA (Engine, 0x4); // check d2
    if (Engine->z)
        goto SOfs2;
    SmbSetA (Engine, 0xf8); // if d2 was set, move second and
    SmbWriteByteRaw (Engine, Sprite_Y_Position + 4 + SmbGetY (Engine), SmbGetA (Engine)); // fifth sprites offscreen
    SmbWriteByteRaw (Engine, Sprite_Y_Position + 16 + SmbGetY (Engine), SmbGetA (Engine));

SOfs2: // get from stack
    SmbPla (Engine);
    SmbAndA (Engine, 0x2); // check d1
    if (Engine->z)
        goto ExSPl;
    SmbSetA (Engine, 0xf8); // if d1 was set, move third and
    SmbWriteByteRaw (Engine, Sprite_Y_Position + 8 + SmbGetY (Engine), SmbGetA (Engine)); // sixth sprites offscreen
    SmbWriteByteRaw (Engine, Sprite_Y_Position + 20 + SmbGetY (Engine), SmbGetA (Engine));

ExSPl: // get enemy object offset and leave
    SmbSetX (Engine, SmbPeek (Engine, ObjectOffset));
    goto Return;

//------------------------------------------------------------------------

DrawBubble:
    SmbSetY (Engine, SmbPeek (Engine, Player_Y_HighPos)); // if player's vertical high position
    SmbSetY (Engine, SmbGetY (Engine) - 1); // not within screen, skip all of this
    if (!Engine->z)
        goto ExDBub;
    SmbSetA (Engine, SmbPeek (Engine, Bubble_OffscreenBits)); // check air bubble's offscreen bits
    SmbAndA (Engine, 0x8);
    if (!Engine->z)
        goto ExDBub; // if bit set, branch to leave
    SmbSetY (Engine, SmbPeek (Engine, Bubble_SprDataOffset + SmbGetX (Engine))); // get air bubble's OAM data offset
    SmbSetA (Engine, SmbPeek (Engine, Bubble_Rel_XPos)); // get relative horizontal coordinate
    SmbWriteByteRaw (Engine, Sprite_X_Position + SmbGetY (Engine), SmbGetA (Engine)); // store as X coordinate here
    SmbSetA (Engine, SmbPeek (Engine, Bubble_Rel_YPos)); // get relative vertical coordinate
    SmbWriteByteRaw (Engine, Sprite_Y_Position + SmbGetY (Engine), SmbGetA (Engine)); // store as Y coordinate here
    SmbSetA (Engine, 0x74);
    SmbWriteByteRaw (Engine, Sprite_Tilenumber + SmbGetY (Engine), SmbGetA (Engine)); // put air bubble tile into OAM data
    SmbSetA (Engine, 0x02);
    SmbWriteByteRaw (Engine, Sprite_Attributes + SmbGetY (Engine), SmbGetA (Engine)); // set attribute byte

ExDBub: // leave
    goto Return;

//------------------------------------------------------------------------

PlayerGfxHandler:
    SmbSetA (Engine, SmbPeek (Engine, InjuryTimer)); // if player's injured invincibility timer
    if (Engine->z)
        goto CntPl; // not set, skip checkpoint and continue code
    SmbSetA (Engine, SmbPeek (Engine, FrameCounter));
    SmbShrA (Engine, 1); // otherwise check frame counter and branch
    if (Engine->c)
        goto ExPGH; // to leave on every other frame (when d0 is set)

CntPl: // if executing specific game engine routine,
    SmbSetA (Engine, SmbPeek (Engine, GameEngineSubroutine));
    SmbCompare (Engine, SmbGetA (Engine), 0x0b); // branch ahead to some other part
    if (Engine->z)
        goto PlayerKilled;
    SmbSetA (Engine, SmbPeek (Engine, PlayerChangeSizeFlag)); // if grow/shrink flag set
    if (!Engine->z)
        goto DoChangeSize; // then branch to some other code
    SmbSetY (Engine, SmbPeek (Engine, SwimmingFlag)); // if swimming flag set, branch to
    if (Engine->z)
        goto FindPlayerAction; // different part, do not return
    SmbSetA (Engine, SmbPeek (Engine, Player_State));
    SmbCompare (Engine, SmbGetA (Engine), 0x00); // if player status normal,
    if (Engine->z)
        goto FindPlayerAction; // branch and do not return
    JSR (Engine, FindPlayerAction, 532); // otherwise jump and return
    SmbSetA (Engine, SmbPeek (Engine, FrameCounter));
    SmbAndA (Engine, 0x4); // check frame counter for d2 set (8 frames every
    if (!Engine->z)
        goto ExPGH; // eighth frame), and branch if set to leave
    SmbSetX (Engine, SmbGetA (Engine)); // initialize X to zero
    SmbSetY (Engine, SmbPeek (Engine, Player_SprDataOffset)); // get player sprite data offset
    SmbSetA (Engine, SmbPeek (Engine, PlayerFacingDir)); // get player's facing direction
    SmbShrA (Engine, 1);
    if (Engine->c)
        goto SwimKT; // if player facing to the right, use current offset
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbSetY (Engine, SmbGetY (Engine) + 1); // otherwise move to next OAM data
    SmbSetY (Engine, SmbGetY (Engine) + 1);
    SmbSetY (Engine, SmbGetY (Engine) + 1);

SwimKT: // check player's size
    SmbSetA (Engine, SmbPeek (Engine, PlayerSize));
    if (Engine->z)
        goto BigKTS; // if big, use first tile
    SmbSetA (Engine, SmbPeek (Engine, Sprite_Tilenumber + 24 + SmbGetY (Engine))); // check tile number of seventh/eighth sprite
    SmbCompare (Engine, SmbGetA (Engine), M(SwimTileRepOffset)); // against tile number in player graphics table
    if (Engine->z)
        goto ExPGH; // if spr7/spr8 tile number = value, branch to leave
    SmbSetX (Engine, SmbGetX (Engine) + 1); // otherwise increment X for second tile

BigKTS: // overwrite tile number in sprite 7/8
    SmbSetA (Engine, SmbPeek (Engine, SwimKickTileNum + SmbGetX (Engine)));
    SmbWriteByteRaw (Engine, Sprite_Tilenumber + 24 + SmbGetY (Engine), SmbGetA (Engine)); // to animate player's feet when swimming

ExPGH: // then leave
    goto Return;

//------------------------------------------------------------------------

FindPlayerAction:
    JSR (Engine, ProcessPlayerAction, 533); // find proper offset to graphics table by player's actions
    goto PlayerGfxProcessing; // draw player, then process for fireball throwing

DoChangeSize:
    JSR (Engine, HandleChangeSize, 534); // find proper offset to graphics table for grow/shrink
    goto PlayerGfxProcessing; // draw player, then process for fireball throwing

PlayerKilled:
    SmbSetY (Engine, 0x0e); // load offset for player killed
    SmbSetA (Engine, SmbPeek (Engine, PlayerGfxTblOffsets + SmbGetY (Engine))); // get offset to graphics table

PlayerGfxProcessing:
    SmbWriteByteRaw (Engine, PlayerGfxOffset, SmbGetA (Engine)); // store offset to graphics table here
    SmbSetA (Engine, 0x04);
    JSR (Engine, RenderPlayerSub, 535); // draw player based on offset loaded
    JSR (Engine, ChkForPlayerAttrib, 536); // set horizontal flip bits as necessary
    SmbSetA (Engine, SmbPeek (Engine, FireballThrowingTimer));
    if (Engine->z)
        goto PlayerOffscreenChk; // if fireball throw timer not set, skip to the end
    SmbSetY (Engine, 0x00); // set value to initialize by default
    SmbSetA (Engine, SmbPeek (Engine, PlayerAnimTimer)); // get animation frame timer
    SmbCompare (Engine, SmbGetA (Engine), M(FireballThrowingTimer)); // compare to fireball throw timer
    SmbWriteByteRaw (Engine, FireballThrowingTimer, SmbGetY (Engine)); // initialize fireball throw timer
    if (Engine->c)
        goto PlayerOffscreenChk; // if animation frame timer => fireball throw timer skip to end
    SmbWriteByteRaw (Engine, FireballThrowingTimer, SmbGetA (Engine)); // otherwise store animation timer into fireball throw timer
    SmbSetY (Engine, 0x07); // load offset for throwing
    SmbSetA (Engine, SmbPeek (Engine, PlayerGfxTblOffsets + SmbGetY (Engine))); // get offset to graphics table
    SmbWriteByteRaw (Engine, PlayerGfxOffset, SmbGetA (Engine)); // store it for use later
    SmbSetY (Engine, 0x04); // set to update four sprite rows by default
    SmbSetA (Engine, SmbPeek (Engine, Player_X_Speed));
    SmbOraA (Engine, M(Left_Right_Buttons)); // check for horizontal speed or left/right button press
    if (Engine->z)
        goto SUpdR; // if no speed or button press, branch using set value in Y
    SmbSetY (Engine, SmbGetY (Engine) - 1); // otherwise set to update only three sprite rows

SUpdR: // save in A for use
    SmbSetA (Engine, SmbGetY (Engine));
    JSR (Engine, RenderPlayerSub, 537); // in sub, draw player object again

PlayerOffscreenChk:
    SmbSetA (Engine, SmbPeek (Engine, Player_OffscreenBits)); // get player's offscreen bits
    SmbShrA (Engine, 1);
    SmbShrA (Engine, 1); // move vertical bits to low nybble
    SmbShrA (Engine, 1);
    SmbShrA (Engine, 1);
    SmbWriteByteRaw (Engine, 0x00, SmbGetA (Engine)); // store here
    SmbSetX (Engine, 0x03); // check all four rows of player sprites
    SmbSetA (Engine, SmbPeek (Engine, Player_SprDataOffset)); // get player's sprite data offset
    Engine->c = 0;
    SmbAdcA (Engine, 0x18); // add 24 bytes to start at bottom row
    SmbSetY (Engine, SmbGetA (Engine)); // set as offset here

PROfsLoop: // load offscreen Y coordinate just in case
    SmbSetA (Engine, 0xf8);
    SmbShrMem (Engine, 0x00, 1); // shift bit into carry
    if (!Engine->c)
        goto NPROffscr; // if bit not set, skip, do not move sprites
    JSR (Engine, DumpTwoSpr, 538); // otherwise dump offscreen Y coordinate into sprite data

NPROffscr:
    SmbSetA (Engine, SmbGetY (Engine));
    Engine->c = 1; // subtract eight bytes to do
    SmbSbcA (Engine, 0x08); // next row up
    SmbSetY (Engine, SmbGetA (Engine));
    SmbSetX (Engine, SmbGetX (Engine) - 1); // decrement row counter
    if (!Engine->n)
        goto PROfsLoop; // do this until all sprite rows are checked
    goto Return; // then we are done!

//------------------------------------------------------------------------

DrawPlayer_Intermediate:
    SmbSetX (Engine, 0x05); // store data into zero page memory

PIntLoop: // load data to display player as he always
    SmbSetA (Engine, SmbPeek (Engine, IntermediatePlayerData + SmbGetX (Engine)));
    SmbWriteByteRaw (Engine, 0x02 + SmbGetX (Engine), SmbGetA (Engine)); // appears on world/lives display
    SmbSetX (Engine, SmbGetX (Engine) - 1);
    if (!Engine->n)
        goto PIntLoop; // do this until all data is loaded
    SmbSetX (Engine, 0xb8); // load offset for small standing
    SmbSetY (Engine, 0x04); // load sprite data offset
    JSR (Engine, DrawPlayerLoop, 539); // draw player accordingly
    SmbSetA (Engine, SmbPeek (Engine, Sprite_Attributes + 36)); // get empty sprite attributes
    SmbOraA (Engine, 0x40); // set horizontal flip bit for bottom-right sprite
    SmbWriteByteRaw (Engine, Sprite_Attributes + 32, SmbGetA (Engine)); // store and leave
    goto Return;

//------------------------------------------------------------------------

RenderPlayerSub:
    SmbWriteByteRaw (Engine, 0x07, SmbGetA (Engine)); // store number of rows of sprites to draw
    SmbSetA (Engine, SmbPeek (Engine, Player_Rel_XPos));
    SmbWriteByteRaw (Engine, Player_Pos_ForScroll, SmbGetA (Engine)); // store player's relative horizontal position
    SmbWriteByteRaw (Engine, 0x05, SmbGetA (Engine)); // store it here also
    SmbSetA (Engine, SmbPeek (Engine, Player_Rel_YPos));
    SmbWriteByteRaw (Engine, 0x02, SmbGetA (Engine)); // store player's vertical position
    SmbSetA (Engine, SmbPeek (Engine, PlayerFacingDir));
    SmbWriteByteRaw (Engine, 0x03, SmbGetA (Engine)); // store player's facing direction
    SmbSetA (Engine, SmbPeek (Engine, Player_SprAttrib));
    SmbWriteByteRaw (Engine, 0x04, SmbGetA (Engine)); // store player's sprite attributes
    SmbSetX (Engine, SmbPeek (Engine, PlayerGfxOffset)); // load graphics table offset
    SmbSetY (Engine, SmbPeek (Engine, Player_SprDataOffset)); // get player's sprite data offset

DrawPlayerLoop:
    SmbSetA (Engine, SmbPeek (Engine, PlayerGraphicsTable + SmbGetX (Engine))); // load player's left side
    SmbWriteByteRaw (Engine, 0x00, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, PlayerGraphicsTable + 1 + SmbGetX (Engine))); // now load right side
    JSR (Engine, DrawOneSpriteRow, 540);
    SmbDecMem (Engine, 0x07); // decrement rows of sprites to draw
    if (!Engine->z)
        goto DrawPlayerLoop; // do this until all rows are drawn
    goto Return;

//------------------------------------------------------------------------

ProcessPlayerAction:
    SmbSetA (Engine, SmbPeek (Engine, Player_State)); // get player's state
    SmbCompare (Engine, SmbGetA (Engine), 0x03);
    if (Engine->z)
        goto ActionClimbing; // if climbing, branch here
    SmbCompare (Engine, SmbGetA (Engine), 0x02);
    if (Engine->z)
        goto ActionFalling; // if falling, branch here
    SmbCompare (Engine, SmbGetA (Engine), 0x01);
    if (!Engine->z)
        goto ProcOnGroundActs; // if not jumping, branch here
    SmbSetA (Engine, SmbPeek (Engine, SwimmingFlag));
    if (!Engine->z)
        goto ActionSwimming; // if swimming flag set, branch elsewhere
    SmbSetY (Engine, 0x06); // load offset for crouching
    SmbSetA (Engine, SmbPeek (Engine, CrouchingFlag)); // get crouching flag
    if (!Engine->z)
        goto NonAnimatedActs; // if set, branch to get offset for graphics table
    SmbSetY (Engine, 0x00); // otherwise load offset for jumping
    goto NonAnimatedActs; // go to get offset to graphics table

ProcOnGroundActs:
    SmbSetY (Engine, 0x06); // load offset for crouching
    SmbSetA (Engine, SmbPeek (Engine, CrouchingFlag)); // get crouching flag
    if (!Engine->z)
        goto NonAnimatedActs; // if set, branch to get offset for graphics table
    SmbSetY (Engine, 0x02); // load offset for standing
    SmbSetA (Engine, SmbPeek (Engine, Player_X_Speed)); // check player's horizontal speed
    SmbOraA (Engine, M(Left_Right_Buttons)); // and left/right controller bits
    if (Engine->z)
        goto NonAnimatedActs; // if no speed or buttons pressed, use standing offset
    SmbSetA (Engine, SmbPeek (Engine, Player_XSpeedAbsolute)); // load walking/running speed
    SmbCompare (Engine, SmbGetA (Engine), 0x09);
    if (!Engine->c)
        goto ActionWalkRun; // if less than a certain amount, branch, too slow to skid
    SmbSetA (Engine, SmbPeek (Engine, Player_MovingDir)); // otherwise check to see if moving direction
    SmbAndA (Engine, M(PlayerFacingDir)); // and facing direction are the same
    if (!Engine->z)
        goto ActionWalkRun; // if moving direction = facing direction, branch, don't skid
    SmbSetY (Engine, SmbGetY (Engine) + 1); // otherwise increment to skid offset ($03)

NonAnimatedActs:
    JSR (Engine, GetGfxOffsetAdder, 541); // do a sub here to get offset adder for graphics table
    SmbSetA (Engine, 0x00);
    SmbWriteByteRaw (Engine, PlayerAnimCtrl, SmbGetA (Engine)); // initialize animation frame control
    SmbSetA (Engine, SmbPeek (Engine, PlayerGfxTblOffsets + SmbGetY (Engine))); // load offset to graphics table using size as offset
    goto Return;

//------------------------------------------------------------------------

ActionFalling:
    SmbSetY (Engine, 0x04); // load offset for walking/running
    JSR (Engine, GetGfxOffsetAdder, 542); // get offset to graphics table
    goto GetCurrentAnimOffset; // execute instructions for falling state

ActionWalkRun:
    SmbSetY (Engine, 0x04); // load offset for walking/running
    JSR (Engine, GetGfxOffsetAdder, 543); // get offset to graphics table
    goto FourFrameExtent; // execute instructions for normal state

ActionClimbing:
    SmbSetY (Engine, 0x05); // load offset for climbing
    SmbSetA (Engine, SmbPeek (Engine, Player_Y_Speed)); // check player's vertical speed
    if (Engine->z)
        goto NonAnimatedActs; // if no speed, branch, use offset as-is
    JSR (Engine, GetGfxOffsetAdder, 544); // otherwise get offset for graphics table
    goto ThreeFrameExtent; // then skip ahead to more code

ActionSwimming:
    SmbSetY (Engine, 0x01); // load offset for swimming
    JSR (Engine, GetGfxOffsetAdder, 545);
    SmbSetA (Engine, SmbPeek (Engine, JumpSwimTimer)); // check jump/swim timer
    SmbOraA (Engine, M(PlayerAnimCtrl)); // and animation frame control
    if (!Engine->z)
        goto FourFrameExtent; // if any one of these set, branch ahead
    SmbSetA (Engine, SmbPeek (Engine, A_B_Buttons));
    SmbShlA (Engine, 1); // check for A button pressed
    if (Engine->c)
        goto FourFrameExtent; // branch to same place if A button pressed

GetCurrentAnimOffset:
    SmbSetA (Engine, SmbPeek (Engine, PlayerAnimCtrl)); // get animation frame control
    goto GetOffsetFromAnimCtrl; // jump to get proper offset to graphics table

FourFrameExtent:
    SmbSetA (Engine, 0x03); // load upper extent for frame control
    goto AnimationControl; // jump to get offset and animate player object

ThreeFrameExtent:
    SmbSetA (Engine, 0x02); // load upper extent for frame control for climbing

AnimationControl:
    SmbWriteByteRaw (Engine, 0x00, SmbGetA (Engine)); // store upper extent here
    JSR (Engine, GetCurrentAnimOffset, 546); // get proper offset to graphics table
    SmbPha (Engine); // save offset to stack
    SmbSetA (Engine, SmbPeek (Engine, PlayerAnimTimer)); // load animation frame timer
    if (!Engine->z)
        goto ExAnimC; // branch if not expired
    SmbSetA (Engine, SmbPeek (Engine, PlayerAnimTimerSet)); // get animation frame timer amount
    SmbWriteByteRaw (Engine, PlayerAnimTimer, SmbGetA (Engine)); // and set timer accordingly
    SmbSetA (Engine, SmbPeek (Engine, PlayerAnimCtrl));
    Engine->c = 0; // add one to animation frame control
    SmbAdcA (Engine, 0x01);
    SmbCompare (Engine, SmbGetA (Engine), M(0x00)); // compare to upper extent
    if (!Engine->c)
        goto SetAnimC; // if frame control + 1 < upper extent, use as next
    SmbSetA (Engine, 0x00); // otherwise initialize frame control

SetAnimC: // store as new animation frame control
    SmbWriteByteRaw (Engine, PlayerAnimCtrl, SmbGetA (Engine));

ExAnimC: // get offset to graphics table from stack and leave
    SmbPla (Engine);
    goto Return;

//------------------------------------------------------------------------

GetGfxOffsetAdder:
    SmbSetA (Engine, SmbPeek (Engine, PlayerSize)); // get player's size
    if (Engine->z)
        goto SzOfs; // if player big, use current offset as-is
    SmbSetA (Engine, SmbGetY (Engine)); // for big player
    Engine->c = 0; // otherwise add eight bytes to offset
    SmbAdcA (Engine, 0x08); // for small player
    SmbSetY (Engine, SmbGetA (Engine));

SzOfs: // go back
    goto Return;

//------------------------------------------------------------------------

HandleChangeSize:
    SmbSetY (Engine, SmbPeek (Engine, PlayerAnimCtrl)); // get animation frame control
    SmbSetA (Engine, SmbPeek (Engine, FrameCounter));
    SmbAndA (Engine, 0x3); // get frame counter and execute this code every
    if (!Engine->z)
        goto GorSLog; // fourth frame, otherwise branch ahead
    SmbSetY (Engine, SmbGetY (Engine) + 1); // increment frame control
    SmbCompare (Engine, SmbGetY (Engine), 0x0a); // check for preset upper extent
    if (!Engine->c)
        goto CSzNext; // if not there yet, skip ahead to use
    SmbSetY (Engine, 0x00); // otherwise initialize both grow/shrink flag
    SmbWriteByteRaw (Engine, PlayerChangeSizeFlag, SmbGetY (Engine)); // and animation frame control

CSzNext: // store proper frame control
    SmbWriteByteRaw (Engine, PlayerAnimCtrl, SmbGetY (Engine));

GorSLog: // get player's size
    SmbSetA (Engine, SmbPeek (Engine, PlayerSize));
    if (!Engine->z)
        goto ShrinkPlayer; // if player small, skip ahead to next part
    SmbSetA (Engine, SmbPeek (Engine, ChangeSizeOffsetAdder + SmbGetY (Engine))); // get offset adder based on frame control as offset
    SmbSetY (Engine, 0x0f); // load offset for player growing

GetOffsetFromAnimCtrl:
    SmbShlA (Engine, 1); // multiply animation frame control
    SmbShlA (Engine, 1); // by eight to get proper amount
    SmbShlA (Engine, 1); // to add to our offset
    SmbAdcA (Engine, M(PlayerGfxTblOffsets + SmbGetY (Engine))); // add to offset to graphics table
    goto Return; // and return with result in A

//------------------------------------------------------------------------

ShrinkPlayer:
    SmbSetA (Engine, SmbGetY (Engine)); // add ten bytes to frame control as offset
    Engine->c = 0;
    SmbAdcA (Engine, 0x0a); // this thing apparently uses two of the swimming frames
    SmbSetX (Engine, SmbGetA (Engine)); // to draw the player shrinking
    SmbSetY (Engine, 0x09); // load offset for small player swimming
    SmbSetA (Engine, SmbPeek (Engine, ChangeSizeOffsetAdder + SmbGetX (Engine))); // get what would normally be offset adder
    if (!Engine->z)
        goto ShrPlF; // and branch to use offset if nonzero
    SmbSetY (Engine, 0x01); // otherwise load offset for big player swimming

ShrPlF: // get offset to graphics table based on offset loaded
    SmbSetA (Engine, SmbPeek (Engine, PlayerGfxTblOffsets + SmbGetY (Engine)));
    goto Return; // and leave

//------------------------------------------------------------------------

ChkForPlayerAttrib:
    SmbSetY (Engine, SmbPeek (Engine, Player_SprDataOffset)); // get sprite data offset
    SmbSetA (Engine, SmbPeek (Engine, GameEngineSubroutine));
    SmbCompare (Engine, SmbGetA (Engine), 0x0b); // if executing specific game engine routine,
    if (Engine->z)
        goto KilledAtt; // branch to change third and fourth row OAM attributes
    SmbSetA (Engine, SmbPeek (Engine, PlayerGfxOffset)); // get graphics table offset
    SmbCompare (Engine, SmbGetA (Engine), 0x50);
    if (Engine->z)
        goto C_S_IGAtt; // if crouch offset, either standing offset,
    SmbCompare (Engine, SmbGetA (Engine), 0xb8); // or intermediate growing offset,
    if (Engine->z)
        goto C_S_IGAtt; // go ahead and execute code to change 
    SmbCompare (Engine, SmbGetA (Engine), 0xc0); // fourth row OAM attributes only
    if (Engine->z)
        goto C_S_IGAtt;
    SmbCompare (Engine, SmbGetA (Engine), 0xc8);
    if (!Engine->z)
        goto ExPlyrAt; // if none of these, branch to leave

KilledAtt:
    SmbSetA (Engine, SmbPeek (Engine, Sprite_Attributes + 16 + SmbGetY (Engine)));
    SmbAndA (Engine, 0x3f); // mask out horizontal and vertical flip bits
    SmbWriteByteRaw (Engine, Sprite_Attributes + 16 + SmbGetY (Engine), SmbGetA (Engine)); // for third row sprites and save
    SmbSetA (Engine, SmbPeek (Engine, Sprite_Attributes + 20 + SmbGetY (Engine)));
    SmbAndA (Engine, 0x3f);
    SmbOraA (Engine, 0x40); // set horizontal flip bit for second
    SmbWriteByteRaw (Engine, Sprite_Attributes + 20 + SmbGetY (Engine), SmbGetA (Engine)); // sprite in the third row

C_S_IGAtt:
    SmbSetA (Engine, SmbPeek (Engine, Sprite_Attributes + 24 + SmbGetY (Engine)));
    SmbAndA (Engine, 0x3f); // mask out horizontal and vertical flip bits
    SmbWriteByteRaw (Engine, Sprite_Attributes + 24 + SmbGetY (Engine), SmbGetA (Engine)); // for fourth row sprites and save
    SmbSetA (Engine, SmbPeek (Engine, Sprite_Attributes + 28 + SmbGetY (Engine)));
    SmbAndA (Engine, 0x3f);
    SmbOraA (Engine, 0x40); // set horizontal flip bit for second
    SmbWriteByteRaw (Engine, Sprite_Attributes + 28 + SmbGetY (Engine), SmbGetA (Engine)); // sprite in the fourth row

ExPlyrAt: // leave
    goto Return;

//------------------------------------------------------------------------

RelativePlayerPosition:
    SmbSetX (Engine, 0x00); // set offsets for relative cooordinates
    SmbSetY (Engine, 0x00); // routine to correspond to player object
    goto RelWOfs; // get the coordinates

RelativeBubblePosition:
    SmbSetY (Engine, 0x01); // set for air bubble offsets
    JSR (Engine, GetProperObjOffset, 547); // modify X to get proper air bubble offset
    SmbSetY (Engine, 0x03);
    goto RelWOfs; // get the coordinates

RelativeFireballPosition:
    SmbSetY (Engine, 0x00); // set for fireball offsets
    JSR (Engine, GetProperObjOffset, 548); // modify X to get proper fireball offset
    SmbSetY (Engine, 0x02);

RelWOfs: // get the coordinates
    JSR (Engine, GetObjRelativePosition, 549);
    SmbSetX (Engine, SmbPeek (Engine, ObjectOffset)); // return original offset
    goto Return; // leave

//------------------------------------------------------------------------

RelativeMiscPosition:
    SmbSetY (Engine, 0x02); // set for misc object offsets
    JSR (Engine, GetProperObjOffset, 550); // modify X to get proper misc object offset
    SmbSetY (Engine, 0x06);
    goto RelWOfs; // get the coordinates

RelativeEnemyPosition:
    SmbSetA (Engine, 0x01); // get coordinates of enemy object 
    SmbSetY (Engine, 0x01); // relative to the screen
    goto VariableObjOfsRelPos;

RelativeBlockPosition:
    SmbSetA (Engine, 0x09); // get coordinates of one block object
    SmbSetY (Engine, 0x04); // relative to the screen
    JSR (Engine, VariableObjOfsRelPos, 551);
    SmbSetX (Engine, SmbGetX (Engine) + 1); // adjust offset for other block object if any
    SmbSetX (Engine, SmbGetX (Engine) + 1);
    SmbSetA (Engine, 0x09);
    SmbSetY (Engine, SmbGetY (Engine) + 1); // adjust other and get coordinates for other one

VariableObjOfsRelPos:
    SmbWriteByteRaw (Engine, 0x00, SmbGetX (Engine)); // store value to add to A here
    Engine->c = 0;
    SmbAdcA (Engine, M(0x00)); // add A to value stored
    SmbSetX (Engine, SmbGetA (Engine)); // use as enemy offset
    JSR (Engine, GetObjRelativePosition, 552);
    SmbSetX (Engine, SmbPeek (Engine, ObjectOffset)); // reload old object offset and leave
    goto Return;

//------------------------------------------------------------------------

GetObjRelativePosition:
    SmbSetA (Engine, SmbPeek (Engine, SprObject_Y_Position + SmbGetX (Engine))); // load vertical coordinate low
    SmbWriteByteRaw (Engine, SprObject_Rel_YPos + SmbGetY (Engine), SmbGetA (Engine)); // store here
    SmbSetA (Engine, SmbPeek (Engine, SprObject_X_Position + SmbGetX (Engine))); // load horizontal coordinate
    Engine->c = 1; // subtract left edge coordinate
    SmbSbcA (Engine, M(ScreenLeft_X_Pos));
    SmbWriteByteRaw (Engine, SprObject_Rel_XPos + SmbGetY (Engine), SmbGetA (Engine)); // store result here
    goto Return;

//------------------------------------------------------------------------

GetPlayerOffscreenBits:
    SmbSetX (Engine, 0x00); // set offsets for player-specific variables
    SmbSetY (Engine, 0x00); // and get offscreen information about player
    goto GetOffScreenBitsSet;

GetFireballOffscreenBits:
    SmbSetY (Engine, 0x00); // set for fireball offsets
    JSR (Engine, GetProperObjOffset, 553); // modify X to get proper fireball offset
    SmbSetY (Engine, 0x02); // set other offset for fireball's offscreen bits
    goto GetOffScreenBitsSet; // and get offscreen information about fireball

GetBubbleOffscreenBits:
    SmbSetY (Engine, 0x01); // set for air bubble offsets
    JSR (Engine, GetProperObjOffset, 554); // modify X to get proper air bubble offset
    SmbSetY (Engine, 0x03); // set other offset for airbubble's offscreen bits
    goto GetOffScreenBitsSet; // and get offscreen information about air bubble

GetMiscOffscreenBits:
    SmbSetY (Engine, 0x02); // set for misc object offsets
    JSR (Engine, GetProperObjOffset, 555); // modify X to get proper misc object offset
    SmbSetY (Engine, 0x06); // set other offset for misc object's offscreen bits
    goto GetOffScreenBitsSet; // and get offscreen information about misc object

GetProperObjOffset:
    SmbSetA (Engine, SmbGetX (Engine)); // move offset to A
    Engine->c = 0;
    SmbAdcA (Engine, M(ObjOffsetData + SmbGetY (Engine))); // add amount of bytes to offset depending on setting in Y
    SmbSetX (Engine, SmbGetA (Engine)); // put back in X and leave
    goto Return;

//------------------------------------------------------------------------

GetEnemyOffscreenBits:
    SmbSetA (Engine, 0x01); // set A to add 1 byte in order to get enemy offset
    SmbSetY (Engine, 0x01); // set Y to put offscreen bits in Enemy_OffscreenBits
    goto SetOffscrBitsOffset;

GetBlockOffscreenBits:
    SmbSetA (Engine, 0x09); // set A to add 9 bytes in order to get block obj offset
    SmbSetY (Engine, 0x04); // set Y to put offscreen bits in Block_OffscreenBits

SetOffscrBitsOffset:
    SmbWriteByteRaw (Engine, 0x00, SmbGetX (Engine));
    Engine->c = 0; // add contents of X to A to get
    SmbAdcA (Engine, M(0x00)); // appropriate offset, then give back to X
    SmbSetX (Engine, SmbGetA (Engine));

GetOffScreenBitsSet:
    SmbSetA (Engine, SmbGetY (Engine)); // save offscreen bits offset to stack for now
    SmbPha (Engine);
    JSR (Engine, RunOffscrBitsSubs, 556);
    SmbShlA (Engine, 1); // move low nybble to high nybble
    SmbShlA (Engine, 1);
    SmbShlA (Engine, 1);
    SmbShlA (Engine, 1);
    SmbOraA (Engine, M(0x00)); // mask together with previously saved low nybble
    SmbWriteByteRaw (Engine, 0x00, SmbGetA (Engine)); // store both here
    SmbPla (Engine); // get offscreen bits offset from stack
    SmbSetY (Engine, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, 0x00)); // get value here and store elsewhere
    SmbWriteByteRaw (Engine, SprObject_OffscrBits + SmbGetY (Engine), SmbGetA (Engine));
    SmbSetX (Engine, SmbPeek (Engine, ObjectOffset));
    goto Return;

//------------------------------------------------------------------------

RunOffscrBitsSubs:
    JSR (Engine, GetXOffscreenBits, 557); // do subroutine here
    SmbShrA (Engine, 1); // move high nybble to low
    SmbShrA (Engine, 1);
    SmbShrA (Engine, 1);
    SmbShrA (Engine, 1);
    SmbWriteByteRaw (Engine, 0x00, SmbGetA (Engine)); // store here
    goto GetYOffscreenBits;

GetXOffscreenBits:
    SmbWriteByteRaw (Engine, 0x04, SmbGetX (Engine)); // save position in buffer to here
    SmbSetY (Engine, 0x01); // start with right side of screen

XOfsLoop: // get pixel coordinate of edge
    SmbSetA (Engine, SmbPeek (Engine, ScreenEdge_X_Pos + SmbGetY (Engine)));
    Engine->c = 1; // get difference between pixel coordinate of edge
    SmbSbcA (Engine, M(SprObject_X_Position + SmbGetX (Engine))); // and pixel coordinate of object position
    SmbWriteByteRaw (Engine, 0x07, SmbGetA (Engine)); // store here
    SmbSetA (Engine, SmbPeek (Engine, ScreenEdge_PageLoc + SmbGetY (Engine))); // get page location of edge
    SmbSbcA (Engine, M(SprObject_PageLoc + SmbGetX (Engine))); // subtract from page location of object position
    SmbSetX (Engine, SmbPeek (Engine, DefaultXOnscreenOfs + SmbGetY (Engine))); // load offset value here
    SmbCompare (Engine, SmbGetA (Engine), 0x00);
    if (Engine->n)
        goto XLdBData; // if beyond right edge or in front of left edge, branch
    SmbSetX (Engine, SmbPeek (Engine, DefaultXOnscreenOfs + 1 + SmbGetY (Engine))); // if not, load alternate offset value here
    SmbCompare (Engine, SmbGetA (Engine), 0x01);
    if (!Engine->n)
        goto XLdBData; // if one page or more to the left of either edge, branch
    SmbSetA (Engine, 0x38); // if no branching, load value here and store
    SmbWriteByteRaw (Engine, 0x06, SmbGetA (Engine));
    SmbSetA (Engine, 0x08); // load some other value and execute subroutine
    JSR (Engine, DividePDiff, 558);

XLdBData: // get bits here
    SmbSetA (Engine, SmbPeek (Engine, XOffscreenBitsData + SmbGetX (Engine)));
    SmbSetX (Engine, SmbPeek (Engine, 0x04)); // reobtain position in buffer
    SmbCompare (Engine, SmbGetA (Engine), 0x00); // if bits not zero, branch to leave
    if (!Engine->z)
        goto ExXOfsBS;
    SmbSetY (Engine, SmbGetY (Engine) - 1); // otherwise, do left side of screen now
    if (!Engine->n)
        goto XOfsLoop; // branch if not already done with left side

ExXOfsBS:
    goto Return;

//------------------------------------------------------------------------

GetYOffscreenBits:
    SmbWriteByteRaw (Engine, 0x04, SmbGetX (Engine)); // save position in buffer to here
    SmbSetY (Engine, 0x01); // start with top of screen

YOfsLoop: // load coordinate for edge of vertical unit
    SmbSetA (Engine, SmbPeek (Engine, HighPosUnitData + SmbGetY (Engine)));
    Engine->c = 1;
    SmbSbcA (Engine, M(SprObject_Y_Position + SmbGetX (Engine))); // subtract from vertical coordinate of object
    SmbWriteByteRaw (Engine, 0x07, SmbGetA (Engine)); // store here
    SmbSetA (Engine, 0x01); // subtract one from vertical high byte of object
    SmbSbcA (Engine, M(SprObject_Y_HighPos + SmbGetX (Engine)));
    SmbSetX (Engine, SmbPeek (Engine, DefaultYOnscreenOfs + SmbGetY (Engine))); // load offset value here
    SmbCompare (Engine, SmbGetA (Engine), 0x00);
    if (Engine->n)
        goto YLdBData; // if under top of the screen or beyond bottom, branch
    SmbSetX (Engine, SmbPeek (Engine, DefaultYOnscreenOfs + 1 + SmbGetY (Engine))); // if not, load alternate offset value here
    SmbCompare (Engine, SmbGetA (Engine), 0x01);
    if (!Engine->n)
        goto YLdBData; // if one vertical unit or more above the screen, branch
    SmbSetA (Engine, 0x20); // if no branching, load value here and store
    SmbWriteByteRaw (Engine, 0x06, SmbGetA (Engine));
    SmbSetA (Engine, 0x04); // load some other value and execute subroutine
    JSR (Engine, DividePDiff, 559);

YLdBData: // get offscreen data bits using offset
    SmbSetA (Engine, SmbPeek (Engine, YOffscreenBitsData + SmbGetX (Engine)));
    SmbSetX (Engine, SmbPeek (Engine, 0x04)); // reobtain position in buffer
    SmbCompare (Engine, SmbGetA (Engine), 0x00);
    if (!Engine->z)
        goto ExYOfsBS; // if bits not zero, branch to leave
    SmbSetY (Engine, SmbGetY (Engine) - 1); // otherwise, do bottom of the screen now
    if (!Engine->n)
        goto YOfsLoop;

ExYOfsBS:
    goto Return;

//------------------------------------------------------------------------

DividePDiff:
    SmbWriteByteRaw (Engine, 0x05, SmbGetA (Engine)); // store current value in A here
    SmbSetA (Engine, SmbPeek (Engine, 0x07)); // get pixel difference
    SmbCompare (Engine, SmbGetA (Engine), M(0x06)); // compare to preset value
    if (Engine->c)
        goto ExDivPD; // if pixel difference >= preset value, branch
    SmbShrA (Engine, 1); // divide by eight
    SmbShrA (Engine, 1);
    SmbShrA (Engine, 1);
    SmbAndA (Engine, 0x07); // mask out all but 3 LSB
    SmbCompare (Engine, SmbGetY (Engine), 0x01); // right side of the screen or top?
    if (Engine->c)
        goto SetOscrO; // if so, branch, use difference / 8 as offset
    SmbAdcA (Engine, M(0x05)); // if not, add value to difference / 8

SetOscrO: // use as offset
    SmbSetX (Engine, SmbGetA (Engine));

ExDivPD: // leave
    goto Return;

//------------------------------------------------------------------------

DrawSpriteObject:
    SmbSetA (Engine, SmbPeek (Engine, 0x03)); // get saved flip control bits
    SmbShrA (Engine, 1);
    SmbShrA (Engine, 1); // move d1 into carry
    SmbSetA (Engine, SmbPeek (Engine, 0x00));
    if (!Engine->c)
        goto NoHFlip; // if d1 not set, branch
    SmbWriteByteRaw (Engine, Sprite_Tilenumber + 4 + SmbGetY (Engine), SmbGetA (Engine)); // store first tile into second sprite
    SmbSetA (Engine, SmbPeek (Engine, 0x01)); // and second into first sprite
    SmbWriteByteRaw (Engine, Sprite_Tilenumber + SmbGetY (Engine), SmbGetA (Engine));
    SmbSetA (Engine, 0x40); // activate horizontal flip OAM attribute
    if (!Engine->z)
        goto SetHFAt; // and unconditionally branch

NoHFlip: // store first tile into first sprite
    SmbWriteByteRaw (Engine, Sprite_Tilenumber + SmbGetY (Engine), SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, 0x01)); // and second into second sprite
    SmbWriteByteRaw (Engine, Sprite_Tilenumber + 4 + SmbGetY (Engine), SmbGetA (Engine));
    SmbSetA (Engine, 0x00); // clear bit for horizontal flip

SetHFAt: // add other OAM attributes if necessary
    SmbOraA (Engine, M(0x04));
    SmbWriteByteRaw (Engine, Sprite_Attributes + SmbGetY (Engine), SmbGetA (Engine)); // store sprite attributes
    SmbWriteByteRaw (Engine, Sprite_Attributes + 4 + SmbGetY (Engine), SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, 0x02)); // now the y coordinates
    SmbWriteByteRaw (Engine, Sprite_Y_Position + SmbGetY (Engine), SmbGetA (Engine)); // note because they are
    SmbWriteByteRaw (Engine, Sprite_Y_Position + 4 + SmbGetY (Engine), SmbGetA (Engine)); // side by side, they are the same
    SmbSetA (Engine, SmbPeek (Engine, 0x05));
    SmbWriteByteRaw (Engine, Sprite_X_Position + SmbGetY (Engine), SmbGetA (Engine)); // store x coordinate, then
    Engine->c = 0; // add 8 pixels and store another to
    SmbAdcA (Engine, 0x08); // put them side by side
    SmbWriteByteRaw (Engine, Sprite_X_Position + 4 + SmbGetY (Engine), SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, 0x02)); // add eight pixels to the next y
    Engine->c = 0; // coordinate
    SmbAdcA (Engine, 0x08);
    SmbWriteByteRaw (Engine, 0x02, SmbGetA (Engine));
    SmbSetA (Engine, SmbGetY (Engine)); // add eight to the offset in Y to
    Engine->c = 0; // move to the next two sprites
    SmbAdcA (Engine, 0x08);
    SmbSetY (Engine, SmbGetA (Engine));
    SmbSetX (Engine, SmbGetX (Engine) + 1); // increment offset to return it to the
    SmbSetX (Engine, SmbGetX (Engine) + 1); // routine that called this subroutine
    goto Return;

//------------------------------------------------------------------------

SoundEngine:
    SmbSetA (Engine, SmbPeek (Engine, OperMode)); // are we in title screen mode?
    if (!Engine->z)
        goto SndOn;
    SmbWriteByteRaw (Engine, SND_MASTERCTRL_REG, SmbGetA (Engine)); // if so, disable sound and leave
    goto Return;

//------------------------------------------------------------------------

SndOn:
    SmbSetA (Engine, 0xff);
    SmbWriteByteRaw (Engine, JOYPAD_PORT2, SmbGetA (Engine)); // disable irqs and set frame counter mode???
    SmbSetA (Engine, 0x0f);
    SmbWriteByteRaw (Engine, SND_MASTERCTRL_REG, SmbGetA (Engine)); // enable first four channels
    SmbSetA (Engine, SmbPeek (Engine, PauseModeFlag)); // is sound already in pause mode?
    if (!Engine->z)
        goto InPause;
    SmbSetA (Engine, SmbPeek (Engine, PauseSoundQueue)); // if not, check pause sfx queue    
    SmbCompare (Engine, SmbGetA (Engine), 0x01);
    if (!Engine->z)
        goto RunSoundSubroutines; // if queue is empty, skip pause mode routine

InPause: // check pause sfx buffer
    SmbSetA (Engine, SmbPeek (Engine, PauseSoundBuffer));
    if (!Engine->z)
        goto ContPau;
    SmbSetA (Engine, SmbPeek (Engine, PauseSoundQueue)); // check pause queue
    if (Engine->z)
        goto SkipSoundSubroutines;
    SmbWriteByteRaw (Engine, PauseSoundBuffer, SmbGetA (Engine)); // if queue full, store in buffer and activate
    SmbWriteByteRaw (Engine, PauseModeFlag, SmbGetA (Engine)); // pause mode to interrupt game sounds
    SmbSetA (Engine, 0x00); // disable sound and clear sfx buffers
    SmbWriteByteRaw (Engine, SND_MASTERCTRL_REG, SmbGetA (Engine));
    SmbWriteByteRaw (Engine, Square1SoundBuffer, SmbGetA (Engine));
    SmbWriteByteRaw (Engine, Square2SoundBuffer, SmbGetA (Engine));
    SmbWriteByteRaw (Engine, NoiseSoundBuffer, SmbGetA (Engine));
    SmbSetA (Engine, 0x0f);
    SmbWriteByteRaw (Engine, SND_MASTERCTRL_REG, SmbGetA (Engine)); // enable sound again
    SmbSetA (Engine, 0x2a); // store length of sound in pause counter
    SmbWriteByteRaw (Engine, Squ1_SfxLenCounter, SmbGetA (Engine));

PTone1F: // play first tone
    SmbSetA (Engine, 0x44);
    if (!Engine->z)
        goto PTRegC; // unconditional branch

ContPau: // check pause length left
    SmbSetA (Engine, SmbPeek (Engine, Squ1_SfxLenCounter));
    SmbCompare (Engine, SmbGetA (Engine), 0x24); // time to play second?
    if (Engine->z)
        goto PTone2F;
    SmbCompare (Engine, SmbGetA (Engine), 0x1e); // time to play first again?
    if (Engine->z)
        goto PTone1F;
    SmbCompare (Engine, SmbGetA (Engine), 0x18); // time to play second again?
    if (!Engine->z)
        goto DecPauC; // only load regs during times, otherwise skip

PTone2F: // store reg contents and play the pause sfx
    SmbSetA (Engine, 0x64);

PTRegC:
    SmbSetX (Engine, 0x84);
    SmbSetY (Engine, 0x7f);
    JSR (Engine, PlaySqu1Sfx, 560);

DecPauC: // decrement pause sfx counter
    SmbDecMem (Engine, Squ1_SfxLenCounter);
    if (!Engine->z)
        goto SkipSoundSubroutines;
    SmbSetA (Engine, 0x00); // disable sound if in pause mode and
    SmbWriteByteRaw (Engine, SND_MASTERCTRL_REG, SmbGetA (Engine)); // not currently playing the pause sfx
    SmbSetA (Engine, SmbPeek (Engine, PauseSoundBuffer)); // if no longer playing pause sfx, check to see
    SmbCompare (Engine, SmbGetA (Engine), 0x02); // if we need to be playing sound again
    if (!Engine->z)
        goto SkipPIn;
    SmbSetA (Engine, 0x00); // clear pause mode to allow game sounds again
    SmbWriteByteRaw (Engine, PauseModeFlag, SmbGetA (Engine));

SkipPIn: // clear pause sfx buffer
    SmbSetA (Engine, 0x00);
    SmbWriteByteRaw (Engine, PauseSoundBuffer, SmbGetA (Engine));
    if (Engine->z)
        goto SkipSoundSubroutines;

RunSoundSubroutines:
    JSR (Engine, Square1SfxHandler, 561); // play sfx on square channel 1
    JSR (Engine, Square2SfxHandler, 562); //  ''  ''  '' square channel 2
    JSR (Engine, NoiseSfxHandler, 563); //  ''  ''  '' noise channel
    JSR (Engine, MusicHandler, 564); // play music on all channels
    SmbSetA (Engine, 0x00); // clear the music queues
    SmbWriteByteRaw (Engine, AreaMusicQueue, SmbGetA (Engine));
    SmbWriteByteRaw (Engine, EventMusicQueue, SmbGetA (Engine));

SkipSoundSubroutines:
    SmbSetA (Engine, 0x00); // clear the sound effects queues
    SmbWriteByteRaw (Engine, Square1SoundQueue, SmbGetA (Engine));
    SmbWriteByteRaw (Engine, Square2SoundQueue, SmbGetA (Engine));
    SmbWriteByteRaw (Engine, NoiseSoundQueue, SmbGetA (Engine));
    SmbWriteByteRaw (Engine, PauseSoundQueue, SmbGetA (Engine));
    SmbSetY (Engine, SmbPeek (Engine, DAC_Counter)); // load some sort of counter 
    SmbSetA (Engine, SmbPeek (Engine, AreaMusicBuffer));
    SmbAndA (Engine, 0x3); // check for specific music
    if (Engine->z)
        goto NoIncDAC;
    SmbIncMem (Engine, DAC_Counter); // increment and check counter
    SmbCompare (Engine, SmbGetY (Engine), 0x30);
    if (!Engine->c)
        goto StrWave; // if not there yet, just store it

NoIncDAC:
    SmbSetA (Engine, SmbGetY (Engine));
    if (Engine->z)
        goto StrWave; // if we are at zero, do not decrement 
    SmbDecMem (Engine, DAC_Counter); // decrement counter

StrWave: // store into DMC load register (??)
    SmbWriteByteRaw (Engine, SND_DELTA_REG + 1, SmbGetY (Engine));
    goto Return; // we are done here

//------------------------------------------------------------------------

Dump_Squ1_Regs:
    SmbWriteByteRaw (Engine, SND_SQUARE1_REG + 1, SmbGetY (Engine)); // dump the contents of X and Y into square 1's control regs
    SmbWriteByteRaw (Engine, SND_SQUARE1_REG, SmbGetX (Engine));
    goto Return;

//------------------------------------------------------------------------

PlaySqu1Sfx:
    JSR (Engine, Dump_Squ1_Regs, 565); // do sub to set ctrl regs for square 1, then set frequency regs

SetFreq_Squ1:
    SmbSetX (Engine, 0x00); // set frequency reg offset for square 1 sound channel

Dump_Freq_Regs:
    SmbSetY (Engine, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, FreqRegLookupTbl + 1 + SmbGetY (Engine))); // use previous contents of A for sound reg offset
    if (Engine->z)
        goto NoTone; // if zero, then do not load
    SmbWriteByteRaw (Engine, SND_REGISTER + 2 + SmbGetX (Engine), SmbGetA (Engine)); // first byte goes into LSB of frequency divider
    SmbSetA (Engine, SmbPeek (Engine, FreqRegLookupTbl + SmbGetY (Engine))); // second byte goes into 3 MSB plus extra bit for 
    SmbOraA (Engine, 0x8); // length counter
    SmbWriteByteRaw (Engine, SND_REGISTER + 3 + SmbGetX (Engine), SmbGetA (Engine));

NoTone:
    goto Return;

//------------------------------------------------------------------------

Dump_Sq2_Regs:
    SmbWriteByteRaw (Engine, SND_SQUARE2_REG, SmbGetX (Engine)); // dump the contents of X and Y into square 2's control regs
    SmbWriteByteRaw (Engine, SND_SQUARE2_REG + 1, SmbGetY (Engine));
    goto Return;

//------------------------------------------------------------------------

PlaySqu2Sfx:
    JSR (Engine, Dump_Sq2_Regs, 566); // do sub to set ctrl regs for square 2, then set frequency regs

SetFreq_Squ2:
    SmbSetX (Engine, 0x04); // set frequency reg offset for square 2 sound channel
    if (!Engine->z)
        goto Dump_Freq_Regs; // unconditional branch

SetFreq_Tri:
    SmbSetX (Engine, 0x08); // set frequency reg offset for triangle sound channel
    if (!Engine->z)
        goto Dump_Freq_Regs; // unconditional branch

PlayFlagpoleSlide:
    SmbSetA (Engine, 0x40); // store length of flagpole sound
    SmbWriteByteRaw (Engine, Squ1_SfxLenCounter, SmbGetA (Engine));
    SmbSetA (Engine, 0x62); // load part of reg contents for flagpole sound
    JSR (Engine, SetFreq_Squ1, 567);
    SmbSetX (Engine, 0x99); // now load the rest
    if (!Engine->z)
        goto FPS2nd;

PlaySmallJump:
    SmbSetA (Engine, 0x26); // branch here for small mario jumping sound
    if (!Engine->z)
        goto JumpRegContents;

PlayBigJump:
    SmbSetA (Engine, 0x18); // branch here for big mario jumping sound

JumpRegContents:
    SmbSetX (Engine, 0x82); // note that small and big jump borrow each others' reg contents
    SmbSetY (Engine, 0xa7); // anyway, this loads the first part of mario's jumping sound
    JSR (Engine, PlaySqu1Sfx, 568);
    SmbSetA (Engine, 0x28); // store length of sfx for both jumping sounds
    SmbWriteByteRaw (Engine, Squ1_SfxLenCounter, SmbGetA (Engine)); // then continue on here

ContinueSndJump:
    SmbSetA (Engine, SmbPeek (Engine, Squ1_SfxLenCounter)); // jumping sounds seem to be composed of three parts
    SmbCompare (Engine, SmbGetA (Engine), 0x25); // check for time to play second part yet
    if (!Engine->z)
        goto N2Prt;
    SmbSetX (Engine, 0x5f); // load second part
    SmbSetY (Engine, 0xf6);
    if (!Engine->z)
        goto DmpJpFPS; // unconditional branch

N2Prt: // check for third part
    SmbCompare (Engine, SmbGetA (Engine), 0x20);
    if (!Engine->z)
        goto DecJpFPS;
    SmbSetX (Engine, 0x48); // load third part

FPS2nd: // the flagpole slide sound shares part of third part
    SmbSetY (Engine, 0xbc);

DmpJpFPS:
    JSR (Engine, Dump_Squ1_Regs, 569);
    if (!Engine->z)
        goto DecJpFPS; // unconditional branch outta here

PlayFireballThrow:
    SmbSetA (Engine, 0x05);
    SmbSetY (Engine, 0x99); // load reg contents for fireball throw sound
    if (!Engine->z)
        goto Fthrow; // unconditional branch

PlayBump:
    SmbSetA (Engine, 0x0a); // load length of sfx and reg contents for bump sound
    SmbSetY (Engine, 0x93);

Fthrow: // the fireball sound shares reg contents with the bump sound
    SmbSetX (Engine, 0x9e);
    SmbWriteByteRaw (Engine, Squ1_SfxLenCounter, SmbGetA (Engine));
    SmbSetA (Engine, 0x0c); // load offset for bump sound
    JSR (Engine, PlaySqu1Sfx, 570);

ContinueBumpThrow:
    SmbSetA (Engine, SmbPeek (Engine, Squ1_SfxLenCounter)); // check for second part of bump sound
    SmbCompare (Engine, SmbGetA (Engine), 0x06);
    if (!Engine->z)
        goto DecJpFPS;
    SmbSetA (Engine, 0xbb); // load second part directly
    SmbWriteByteRaw (Engine, SND_SQUARE1_REG + 1, SmbGetA (Engine));

DecJpFPS: // unconditional branch
    if (!Engine->z)
        goto BranchToDecLength1;

Square1SfxHandler:
    SmbSetY (Engine, SmbPeek (Engine, Square1SoundQueue)); // check for sfx in queue
    if (Engine->z)
        goto CheckSfx1Buffer;
    SmbWriteByteRaw (Engine, Square1SoundBuffer, SmbGetY (Engine)); // if found, put in buffer
    if (Engine->n)
        goto PlaySmallJump; // small jump
    SmbShrMem (Engine, Square1SoundQueue, 1);
    if (Engine->c)
        goto PlayBigJump; // big jump
    SmbShrMem (Engine, Square1SoundQueue, 1);
    if (Engine->c)
        goto PlayBump; // bump
    SmbShrMem (Engine, Square1SoundQueue, 1);
    if (Engine->c)
        goto PlaySwimStomp; // swim/stomp
    SmbShrMem (Engine, Square1SoundQueue, 1);
    if (Engine->c)
        goto PlaySmackEnemy; // smack enemy
    SmbShrMem (Engine, Square1SoundQueue, 1);
    if (Engine->c)
        goto PlayPipeDownInj; // pipedown/injury
    SmbShrMem (Engine, Square1SoundQueue, 1);
    if (Engine->c)
        goto PlayFireballThrow; // fireball throw
    SmbShrMem (Engine, Square1SoundQueue, 1);
    if (Engine->c)
        goto PlayFlagpoleSlide; // slide flagpole

CheckSfx1Buffer:
    SmbSetA (Engine, SmbPeek (Engine, Square1SoundBuffer)); // check for sfx in buffer 
    if (Engine->z)
        goto ExS1H; // if not found, exit sub
    if (Engine->n)
        goto ContinueSndJump; // small mario jump 
    SmbShrA (Engine, 1);
    if (Engine->c)
        goto ContinueSndJump; // big mario jump 
    SmbShrA (Engine, 1);
    if (Engine->c)
        goto ContinueBumpThrow; // bump
    SmbShrA (Engine, 1);
    if (Engine->c)
        goto ContinueSwimStomp; // swim/stomp
    SmbShrA (Engine, 1);
    if (Engine->c)
        goto ContinueSmackEnemy; // smack enemy
    SmbShrA (Engine, 1);
    if (Engine->c)
        goto ContinuePipeDownInj; // pipedown/injury
    SmbShrA (Engine, 1);
    if (Engine->c)
        goto ContinueBumpThrow; // fireball throw
    SmbShrA (Engine, 1);
    if (Engine->c)
        goto DecrementSfx1Length; // slide flagpole

ExS1H:
    goto Return;

//------------------------------------------------------------------------

PlaySwimStomp:
    SmbSetA (Engine, 0x0e); // store length of swim/stomp sound
    SmbWriteByteRaw (Engine, Squ1_SfxLenCounter, SmbGetA (Engine));
    SmbSetY (Engine, 0x9c); // store reg contents for swim/stomp sound
    SmbSetX (Engine, 0x9e);
    SmbSetA (Engine, 0x26);
    JSR (Engine, PlaySqu1Sfx, 571);

ContinueSwimStomp:
    SmbSetY (Engine, SmbPeek (Engine, Squ1_SfxLenCounter)); // look up reg contents in data section based on
    SmbSetA (Engine, SmbPeek (Engine, SwimStompEnvelopeData - 1 + SmbGetY (Engine))); // length of sound left, used to control sound's
    SmbWriteByteRaw (Engine, SND_SQUARE1_REG, SmbGetA (Engine)); // envelope
    SmbCompare (Engine, SmbGetY (Engine), 0x06);
    if (!Engine->z)
        goto BranchToDecLength1;
    SmbSetA (Engine, 0x9e); // when the length counts down to a certain point, put this
    SmbWriteByteRaw (Engine, SND_SQUARE1_REG + 2, SmbGetA (Engine)); // directly into the LSB of square 1's frequency divider

BranchToDecLength1:
    if (!Engine->z)
        goto DecrementSfx1Length; // unconditional branch (regardless of how we got here)

PlaySmackEnemy:
    SmbSetA (Engine, 0x0e); // store length of smack enemy sound
    SmbSetY (Engine, 0xcb);
    SmbSetX (Engine, 0x9f);
    SmbWriteByteRaw (Engine, Squ1_SfxLenCounter, SmbGetA (Engine));
    SmbSetA (Engine, 0x28); // store reg contents for smack enemy sound
    JSR (Engine, PlaySqu1Sfx, 572);
    if (!Engine->z)
        goto DecrementSfx1Length; // unconditional branch

ContinueSmackEnemy:
    SmbSetY (Engine, SmbPeek (Engine, Squ1_SfxLenCounter)); // check about halfway through
    SmbCompare (Engine, SmbGetY (Engine), 0x08);
    if (!Engine->z)
        goto SmSpc;
    SmbSetA (Engine, 0xa0); // if we're at the about-halfway point, make the second tone
    SmbWriteByteRaw (Engine, SND_SQUARE1_REG + 2, SmbGetA (Engine)); // in the smack enemy sound
    SmbSetA (Engine, 0x9f);
    if (!Engine->z)
        goto SmTick;

SmSpc: // this creates spaces in the sound, giving it its distinct noise
    SmbSetA (Engine, 0x90);

SmTick:
    SmbWriteByteRaw (Engine, SND_SQUARE1_REG, SmbGetA (Engine));

DecrementSfx1Length:
    SmbDecMem (Engine, Squ1_SfxLenCounter); // decrement length of sfx
    if (!Engine->z)
        goto ExSfx1;

StopSquare1Sfx:
    SmbSetX (Engine, 0x00); // if end of sfx reached, clear buffer
    SmbWriteByteRaw (Engine, 0xf1, SmbGetX (Engine)); // and stop making the sfx
    SmbSetX (Engine, 0x0e);
    SmbWriteByteRaw (Engine, SND_MASTERCTRL_REG, SmbGetX (Engine));
    SmbSetX (Engine, 0x0f);
    SmbWriteByteRaw (Engine, SND_MASTERCTRL_REG, SmbGetX (Engine));

ExSfx1:
    goto Return;

//------------------------------------------------------------------------

PlayPipeDownInj:
    SmbSetA (Engine, 0x2f); // load length of pipedown sound
    SmbWriteByteRaw (Engine, Squ1_SfxLenCounter, SmbGetA (Engine));

ContinuePipeDownInj:
    SmbSetA (Engine, SmbPeek (Engine, Squ1_SfxLenCounter)); // some bitwise logic, forces the regs
    SmbShrA (Engine, 1); // to be written to only during six specific times
    if (Engine->c)
        goto NoPDwnL; // during which d3 must be set and d1-0 must be clear
    SmbShrA (Engine, 1);
    if (Engine->c)
        goto NoPDwnL;
    SmbAndA (Engine, 0x2);
    if (Engine->z)
        goto NoPDwnL;
    SmbSetY (Engine, 0x91); // and this is where it actually gets written in
    SmbSetX (Engine, 0x9a);
    SmbSetA (Engine, 0x44);
    JSR (Engine, PlaySqu1Sfx, 573);

NoPDwnL:
    goto DecrementSfx1Length;

PlayCoinGrab:
    SmbSetA (Engine, 0x35); // load length of coin grab sound
    SmbSetX (Engine, 0x8d); // and part of reg contents
    if (!Engine->z)
        goto CGrab_TTickRegL;

PlayTimerTick:
    SmbSetA (Engine, 0x06); // load length of timer tick sound
    SmbSetX (Engine, 0x98); // and part of reg contents

CGrab_TTickRegL:
    SmbWriteByteRaw (Engine, Squ2_SfxLenCounter, SmbGetA (Engine));
    SmbSetY (Engine, 0x7f); // load the rest of reg contents 
    SmbSetA (Engine, 0x42); // of coin grab and timer tick sound
    JSR (Engine, PlaySqu2Sfx, 574);

ContinueCGrabTTick:
    SmbSetA (Engine, SmbPeek (Engine, Squ2_SfxLenCounter)); // check for time to play second tone yet
    SmbCompare (Engine, SmbGetA (Engine), 0x30); // timer tick sound also executes this, not sure why
    if (!Engine->z)
        goto N2Tone;
    SmbSetA (Engine, 0x54); // if so, load the tone directly into the reg
    SmbWriteByteRaw (Engine, SND_SQUARE2_REG + 2, SmbGetA (Engine));

N2Tone:
    if (!Engine->z)
        goto DecrementSfx2Length;

PlayBlast:
    SmbSetA (Engine, 0x20); // load length of fireworks/gunfire sound
    SmbWriteByteRaw (Engine, Squ2_SfxLenCounter, SmbGetA (Engine));
    SmbSetY (Engine, 0x94); // load reg contents of fireworks/gunfire sound
    SmbSetA (Engine, 0x5e);
    if (!Engine->z)
        goto SBlasJ;

ContinueBlast:
    SmbSetA (Engine, SmbPeek (Engine, Squ2_SfxLenCounter)); // check for time to play second part
    SmbCompare (Engine, SmbGetA (Engine), 0x18);
    if (!Engine->z)
        goto DecrementSfx2Length;
    SmbSetY (Engine, 0x93); // load second part reg contents then
    SmbSetA (Engine, 0x18);

SBlasJ: // unconditional branch to load rest of reg contents
    if (!Engine->z)
        goto BlstSJp;

PlayPowerUpGrab:
    SmbSetA (Engine, 0x36); // load length of power-up grab sound
    SmbWriteByteRaw (Engine, Squ2_SfxLenCounter, SmbGetA (Engine));

ContinuePowerUpGrab:
    SmbSetA (Engine, SmbPeek (Engine, Squ2_SfxLenCounter)); // load frequency reg based on length left over
    SmbShrA (Engine, 1); // divide by 2
    if (Engine->c)
        goto DecrementSfx2Length; // alter frequency every other frame
    SmbSetY (Engine, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, PowerUpGrabFreqData - 1 + SmbGetY (Engine))); // use length left over / 2 for frequency offset
    SmbSetX (Engine, 0x5d); // store reg contents of power-up grab sound
    SmbSetY (Engine, 0x7f);

LoadSqu2Regs:
    JSR (Engine, PlaySqu2Sfx, 575);

DecrementSfx2Length:
    SmbDecMem (Engine, Squ2_SfxLenCounter); // decrement length of sfx
    if (!Engine->z)
        goto ExSfx2;

EmptySfx2Buffer:
    SmbSetX (Engine, 0x00); // initialize square 2's sound effects buffer
    SmbWriteByteRaw (Engine, Square2SoundBuffer, SmbGetX (Engine));

StopSquare2Sfx:
    SmbSetX (Engine, 0x0d); // stop playing the sfx
    SmbWriteByteRaw (Engine, SND_MASTERCTRL_REG, SmbGetX (Engine));
    SmbSetX (Engine, 0x0f);
    SmbWriteByteRaw (Engine, SND_MASTERCTRL_REG, SmbGetX (Engine));

ExSfx2:
    goto Return;

//------------------------------------------------------------------------

Square2SfxHandler:
    SmbSetA (Engine, SmbPeek (Engine, Square2SoundBuffer)); // special handling for the 1-up sound to keep it
    SmbAndA (Engine, Sfx_ExtraLife); // from being interrupted by other sounds on square 2
    if (!Engine->z)
        goto ContinueExtraLife;
    SmbSetY (Engine, SmbPeek (Engine, Square2SoundQueue)); // check for sfx in queue
    if (Engine->z)
        goto CheckSfx2Buffer;
    SmbWriteByteRaw (Engine, Square2SoundBuffer, SmbGetY (Engine)); // if found, put in buffer and check for the following
    if (Engine->n)
        goto PlayBowserFall; // bowser fall
    SmbShrMem (Engine, Square2SoundQueue, 1);
    if (Engine->c)
        goto PlayCoinGrab; // coin grab
    SmbShrMem (Engine, Square2SoundQueue, 1);
    if (Engine->c)
        goto PlayGrowPowerUp; // power-up reveal
    SmbShrMem (Engine, Square2SoundQueue, 1);
    if (Engine->c)
        goto PlayGrowVine; // vine grow
    SmbShrMem (Engine, Square2SoundQueue, 1);
    if (Engine->c)
        goto PlayBlast; // fireworks/gunfire
    SmbShrMem (Engine, Square2SoundQueue, 1);
    if (Engine->c)
        goto PlayTimerTick; // timer tick
    SmbShrMem (Engine, Square2SoundQueue, 1);
    if (Engine->c)
        goto PlayPowerUpGrab; // power-up grab
    SmbShrMem (Engine, Square2SoundQueue, 1);
    if (Engine->c)
        goto PlayExtraLife; // 1-up

CheckSfx2Buffer:
    SmbSetA (Engine, SmbPeek (Engine, Square2SoundBuffer)); // check for sfx in buffer
    if (Engine->z)
        goto ExS2H; // if not found, exit sub
    if (Engine->n)
        goto ContinueBowserFall; // bowser fall
    SmbShrA (Engine, 1);
    if (Engine->c)
        goto Cont_CGrab_TTick; // coin grab
    SmbShrA (Engine, 1);
    if (Engine->c)
        goto ContinueGrowItems; // power-up reveal
    SmbShrA (Engine, 1);
    if (Engine->c)
        goto ContinueGrowItems; // vine grow
    SmbShrA (Engine, 1);
    if (Engine->c)
        goto ContinueBlast; // fireworks/gunfire
    SmbShrA (Engine, 1);
    if (Engine->c)
        goto Cont_CGrab_TTick; // timer tick
    SmbShrA (Engine, 1);
    if (Engine->c)
        goto ContinuePowerUpGrab; // power-up grab
    SmbShrA (Engine, 1);
    if (Engine->c)
        goto ContinueExtraLife; // 1-up

ExS2H:
    goto Return;

//------------------------------------------------------------------------

Cont_CGrab_TTick:
    goto ContinueCGrabTTick;

JumpToDecLength2:
    goto DecrementSfx2Length;

PlayBowserFall:
    SmbSetA (Engine, 0x38); // load length of bowser defeat sound
    SmbWriteByteRaw (Engine, Squ2_SfxLenCounter, SmbGetA (Engine));
    SmbSetY (Engine, 0xc4); // load contents of reg for bowser defeat sound
    SmbSetA (Engine, 0x18);

BlstSJp:
    if (!Engine->z)
        goto PBFRegs;

ContinueBowserFall:
    SmbSetA (Engine, SmbPeek (Engine, Squ2_SfxLenCounter)); // check for almost near the end
    SmbCompare (Engine, SmbGetA (Engine), 0x08);
    if (!Engine->z)
        goto DecrementSfx2Length;
    SmbSetY (Engine, 0xa4); // if so, load the rest of reg contents for bowser defeat sound
    SmbSetA (Engine, 0x5a);

PBFRegs: // the fireworks/gunfire sound shares part of reg contents here
    SmbSetX (Engine, 0x9f);

EL_LRegs: // this is an unconditional branch outta here
    if (!Engine->z)
        goto LoadSqu2Regs;

PlayExtraLife:
    SmbSetA (Engine, 0x30); // load length of 1-up sound
    SmbWriteByteRaw (Engine, Squ2_SfxLenCounter, SmbGetA (Engine));

ContinueExtraLife:
    SmbSetA (Engine, SmbPeek (Engine, Squ2_SfxLenCounter));
    SmbSetX (Engine, 0x03); // load new tones only every eight frames

DivLLoop:
    SmbShrA (Engine, 1);
    if (Engine->c)
        goto JumpToDecLength2; // if any bits set here, branch to dec the length
    SmbSetX (Engine, SmbGetX (Engine) - 1);
    if (!Engine->z)
        goto DivLLoop; // do this until all bits checked, if none set, continue
    SmbSetY (Engine, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, ExtraLifeFreqData - 1 + SmbGetY (Engine))); // load our reg contents
    SmbSetX (Engine, 0x82);
    SmbSetY (Engine, 0x7f);
    if (!Engine->z)
        goto EL_LRegs; // unconditional branch

PlayGrowPowerUp:
    SmbSetA (Engine, 0x10); // load length of power-up reveal sound
    if (!Engine->z)
        goto GrowItemRegs;

PlayGrowVine:
    SmbSetA (Engine, 0x20); // load length of vine grow sound

GrowItemRegs:
    SmbWriteByteRaw (Engine, Squ2_SfxLenCounter, SmbGetA (Engine));
    SmbSetA (Engine, 0x7f); // load contents of reg for both sounds directly
    SmbWriteByteRaw (Engine, SND_SQUARE2_REG + 1, SmbGetA (Engine));
    SmbSetA (Engine, 0x00); // start secondary counter for both sounds
    SmbWriteByteRaw (Engine, Sfx_SecondaryCounter, SmbGetA (Engine));

ContinueGrowItems:
    SmbIncMem (Engine, Sfx_SecondaryCounter); // increment secondary counter for both sounds
    SmbSetA (Engine, SmbPeek (Engine, Sfx_SecondaryCounter)); // this sound doesn't decrement the usual counter
    SmbShrA (Engine, 1); // divide by 2 to get the offset
    SmbSetY (Engine, SmbGetA (Engine));
    SmbCompare (Engine, SmbGetY (Engine), M(Squ2_SfxLenCounter)); // have we reached the end yet?
    if (Engine->z)
        goto StopGrowItems; // if so, branch to jump, and stop playing sounds
    SmbSetA (Engine, 0x9d); // load contents of other reg directly
    SmbWriteByteRaw (Engine, SND_SQUARE2_REG, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, PUp_VGrow_FreqData + SmbGetY (Engine))); // use secondary counter / 2 as offset for frequency regs
    JSR (Engine, SetFreq_Squ2, 576);
    goto Return;

//------------------------------------------------------------------------

StopGrowItems:
    goto EmptySfx2Buffer; // branch to stop playing sounds

PlayBrickShatter:
    SmbSetA (Engine, 0x20); // load length of brick shatter sound
    SmbWriteByteRaw (Engine, Noise_SfxLenCounter, SmbGetA (Engine));

ContinueBrickShatter:
    SmbSetA (Engine, SmbPeek (Engine, Noise_SfxLenCounter));
    SmbShrA (Engine, 1); // divide by 2 and check for bit set to use offset
    if (!Engine->c)
        goto DecrementSfx3Length;
    SmbSetY (Engine, SmbGetA (Engine));
    SmbSetX (Engine, SmbPeek (Engine, BrickShatterFreqData + SmbGetY (Engine))); // load reg contents of brick shatter sound
    SmbSetA (Engine, SmbPeek (Engine, BrickShatterEnvData + SmbGetY (Engine)));

PlayNoiseSfx:
    SmbWriteByteRaw (Engine, SND_NOISE_REG, SmbGetA (Engine)); // play the sfx
    SmbWriteByteRaw (Engine, SND_NOISE_REG + 2, SmbGetX (Engine));
    SmbSetA (Engine, 0x18);
    SmbWriteByteRaw (Engine, SND_NOISE_REG + 3, SmbGetA (Engine));

DecrementSfx3Length:
    SmbDecMem (Engine, Noise_SfxLenCounter); // decrement length of sfx
    if (!Engine->z)
        goto ExSfx3;
    SmbSetA (Engine, 0xf0); // if done, stop playing the sfx
    SmbWriteByteRaw (Engine, SND_NOISE_REG, SmbGetA (Engine));
    SmbSetA (Engine, 0x00);
    SmbWriteByteRaw (Engine, NoiseSoundBuffer, SmbGetA (Engine));

ExSfx3:
    goto Return;

//------------------------------------------------------------------------

NoiseSfxHandler:
    SmbSetY (Engine, SmbPeek (Engine, NoiseSoundQueue)); // check for sfx in queue
    if (Engine->z)
        goto CheckNoiseBuffer;
    SmbWriteByteRaw (Engine, NoiseSoundBuffer, SmbGetY (Engine)); // if found, put in buffer
    SmbShrMem (Engine, NoiseSoundQueue, 1);
    if (Engine->c)
        goto PlayBrickShatter; // brick shatter
    SmbShrMem (Engine, NoiseSoundQueue, 1);
    if (Engine->c)
        goto PlayBowserFlame; // bowser flame

CheckNoiseBuffer:
    SmbSetA (Engine, SmbPeek (Engine, NoiseSoundBuffer)); // check for sfx in buffer
    if (Engine->z)
        goto ExNH; // if not found, exit sub
    SmbShrA (Engine, 1);
    if (Engine->c)
        goto ContinueBrickShatter; // brick shatter
    SmbShrA (Engine, 1);
    if (Engine->c)
        goto ContinueBowserFlame; // bowser flame

ExNH:
    goto Return;

//------------------------------------------------------------------------

PlayBowserFlame:
    SmbSetA (Engine, 0x40); // load length of bowser flame sound
    SmbWriteByteRaw (Engine, Noise_SfxLenCounter, SmbGetA (Engine));

ContinueBowserFlame:
    SmbSetA (Engine, SmbPeek (Engine, Noise_SfxLenCounter));
    SmbShrA (Engine, 1);
    SmbSetY (Engine, SmbGetA (Engine));
    SmbSetX (Engine, 0x0f); // load reg contents of bowser flame sound
    SmbSetA (Engine, SmbPeek (Engine, BowserFlameEnvData - 1 + SmbGetY (Engine)));
    if (!Engine->z)
        goto PlayNoiseSfx; // unconditional branch here

ContinueMusic:
    goto HandleSquare2Music; // if we have music, start with square 2 channel

MusicHandler:
    SmbSetA (Engine, SmbPeek (Engine, EventMusicQueue)); // check event music queue
    if (!Engine->z)
        goto LoadEventMusic;
    SmbSetA (Engine, SmbPeek (Engine, AreaMusicQueue)); // check area music queue
    if (!Engine->z)
        goto LoadAreaMusic;
    SmbSetA (Engine, SmbPeek (Engine, EventMusicBuffer)); // check both buffers
    SmbOraA (Engine, M(AreaMusicBuffer));
    if (!Engine->z)
        goto ContinueMusic;
    goto Return; // no music, then leave

//------------------------------------------------------------------------

LoadEventMusic:
    SmbWriteByteRaw (Engine, EventMusicBuffer, SmbGetA (Engine)); // copy event music queue contents to buffer
    SmbCompare (Engine, SmbGetA (Engine), DeathMusic); // is it death music?
    if (!Engine->z)
        goto NoStopSfx; // if not, jump elsewhere
    JSR (Engine, StopSquare1Sfx, 577); // stop sfx in square 1 and 2
    JSR (Engine, StopSquare2Sfx, 578); // but clear only square 1's sfx buffer

NoStopSfx:
    SmbSetX (Engine, SmbPeek (Engine, AreaMusicBuffer));
    SmbWriteByteRaw (Engine, AreaMusicBuffer_Alt, SmbGetX (Engine)); // save current area music buffer to be re-obtained later
    SmbSetY (Engine, 0x00);
    SmbWriteByteRaw (Engine, NoteLengthTblAdder, SmbGetY (Engine)); // default value for additional length byte offset
    SmbWriteByteRaw (Engine, AreaMusicBuffer, SmbGetY (Engine)); // clear area music buffer
    SmbCompare (Engine, SmbGetA (Engine), TimeRunningOutMusic); // is it time running out music?
    if (!Engine->z)
        goto FindEventMusicHeader;
    SmbSetX (Engine, 0x08); // load offset to be added to length byte of header
    SmbWriteByteRaw (Engine, NoteLengthTblAdder, SmbGetX (Engine));
    if (!Engine->z)
        goto FindEventMusicHeader; // unconditional branch

LoadAreaMusic:
    SmbCompare (Engine, SmbGetA (Engine), 0x04); // is it underground music?
    if (!Engine->z)
        goto NoStop1; // no, do not stop square 1 sfx
    JSR (Engine, StopSquare1Sfx, 579);

NoStop1: // start counter used only by ground level music
    SmbSetY (Engine, 0x10);

GMLoopB:
    SmbWriteByteRaw (Engine, GroundMusicHeaderOfs, SmbGetY (Engine));

HandleAreaMusicLoopB:
    SmbSetY (Engine, 0x00); // clear event music buffer
    SmbWriteByteRaw (Engine, EventMusicBuffer, SmbGetY (Engine));
    SmbWriteByteRaw (Engine, AreaMusicBuffer, SmbGetA (Engine)); // copy area music queue contents to buffer
    SmbCompare (Engine, SmbGetA (Engine), 0x01); // is it ground level music?
    if (!Engine->z)
        goto FindAreaMusicHeader;
    SmbIncMem (Engine, GroundMusicHeaderOfs); // increment but only if playing ground level music
    SmbSetY (Engine, SmbPeek (Engine, GroundMusicHeaderOfs)); // is it time to loopback ground level music?
    SmbCompare (Engine, SmbGetY (Engine), 0x32);
    if (!Engine->z)
        goto LoadHeader; // branch ahead with alternate offset
    SmbSetY (Engine, 0x11);
    if (!Engine->z)
        goto GMLoopB; // unconditional branch

FindAreaMusicHeader:
    SmbSetY (Engine, 0x08); // load Y for offset of area music
    SmbWriteByteRaw (Engine, MusicOffset_Square2, SmbGetY (Engine)); // residual instruction here

FindEventMusicHeader:
    SmbSetY (Engine, SmbGetY (Engine) + 1); // increment Y pointer based on previously loaded queue contents
    SmbShrA (Engine, 1); // bit shift and increment until we find a set bit for music
    if (!Engine->c)
        goto FindEventMusicHeader;

LoadHeader:
    SmbSetA (Engine, SmbPeek (Engine, MusicHeaderOffsetData + SmbGetY (Engine))); // load offset for header
    SmbSetY (Engine, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, MusicHeaderData + SmbGetY (Engine))); // now load the header
    SmbWriteByteRaw (Engine, NoteLenLookupTblOfs, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, MusicHeaderData + 1 + SmbGetY (Engine)));
    SmbWriteByteRaw (Engine, MusicDataLow, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, MusicHeaderData + 2 + SmbGetY (Engine)));
    SmbWriteByteRaw (Engine, MusicDataHigh, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, MusicHeaderData + 3 + SmbGetY (Engine)));
    SmbWriteByteRaw (Engine, MusicOffset_Triangle, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, MusicHeaderData + 4 + SmbGetY (Engine)));
    SmbWriteByteRaw (Engine, MusicOffset_Square1, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, MusicHeaderData + 5 + SmbGetY (Engine)));
    SmbWriteByteRaw (Engine, MusicOffset_Noise, SmbGetA (Engine));
    SmbWriteByteRaw (Engine, NoiseDataLoopbackOfs, SmbGetA (Engine));
    SmbSetA (Engine, 0x01); // initialize music note counters
    SmbWriteByteRaw (Engine, Squ2_NoteLenCounter, SmbGetA (Engine));
    SmbWriteByteRaw (Engine, Squ1_NoteLenCounter, SmbGetA (Engine));
    SmbWriteByteRaw (Engine, Tri_NoteLenCounter, SmbGetA (Engine));
    SmbWriteByteRaw (Engine, Noise_BeatLenCounter, SmbGetA (Engine));
    SmbSetA (Engine, 0x00); // initialize music data offset for square 2
    SmbWriteByteRaw (Engine, MusicOffset_Square2, SmbGetA (Engine));
    SmbWriteByteRaw (Engine, AltRegContentFlag, SmbGetA (Engine)); // initialize alternate control reg data used by square 1
    SmbSetA (Engine, 0x0b); // disable triangle channel and reenable it
    SmbWriteByteRaw (Engine, SND_MASTERCTRL_REG, SmbGetA (Engine));
    SmbSetA (Engine, 0x0f);
    SmbWriteByteRaw (Engine, SND_MASTERCTRL_REG, SmbGetA (Engine));

HandleSquare2Music:
    SmbDecMem (Engine, Squ2_NoteLenCounter); // decrement square 2 note length
    if (!Engine->z)
        goto MiscSqu2MusicTasks; // is it time for more data?  if not, branch to end tasks
    SmbSetY (Engine, SmbPeek (Engine, MusicOffset_Square2)); // increment square 2 music offset and fetch data
    SmbIncMem (Engine, MusicOffset_Square2);
    SmbSetA (Engine, M(W(MusicData) + SmbGetY (Engine)));
    if (Engine->z)
        goto EndOfMusicData; // if zero, the data is a null terminator
    if (!Engine->n)
        goto Squ2NoteHandler; // if non-negative, data is a note
    if (!Engine->z)
        goto Squ2LengthHandler; // otherwise it is length data

EndOfMusicData:
    SmbSetA (Engine, SmbPeek (Engine, EventMusicBuffer)); // check secondary buffer for time running out music
    SmbCompare (Engine, SmbGetA (Engine), TimeRunningOutMusic);
    if (!Engine->z)
        goto NotTRO;
    SmbSetA (Engine, SmbPeek (Engine, AreaMusicBuffer_Alt)); // load previously saved contents of primary buffer
    if (!Engine->z)
        goto MusicLoopBack; // and start playing the song again if there is one

NotTRO: // check for victory music (the only secondary that loops)
    SmbAndA (Engine, VictoryMusic);
    if (!Engine->z)
        goto VictoryMLoopBack;
    SmbSetA (Engine, SmbPeek (Engine, AreaMusicBuffer)); // check primary buffer for any music except pipe intro
    SmbAndA (Engine, 0x5f);
    if (!Engine->z)
        goto MusicLoopBack; // if any area music except pipe intro, music loops
    SmbSetA (Engine, 0x00); // clear primary and secondary buffers and initialize
    SmbWriteByteRaw (Engine, AreaMusicBuffer, SmbGetA (Engine)); // control regs of square and triangle channels
    SmbWriteByteRaw (Engine, EventMusicBuffer, SmbGetA (Engine));
    SmbWriteByteRaw (Engine, SND_TRIANGLE_REG, SmbGetA (Engine));
    SmbSetA (Engine, 0x90);
    SmbWriteByteRaw (Engine, SND_SQUARE1_REG, SmbGetA (Engine));
    SmbWriteByteRaw (Engine, SND_SQUARE2_REG, SmbGetA (Engine));
    goto Return;

//------------------------------------------------------------------------

MusicLoopBack:
    goto HandleAreaMusicLoopB;

VictoryMLoopBack:
    goto LoadEventMusic;

Squ2LengthHandler:
    JSR (Engine, ProcessLengthData, 580); // store length of note
    SmbWriteByteRaw (Engine, Squ2_NoteLenBuffer, SmbGetA (Engine));
    SmbSetY (Engine, SmbPeek (Engine, MusicOffset_Square2)); // fetch another byte (MUST NOT BE LENGTH BYTE!)
    SmbIncMem (Engine, MusicOffset_Square2);
    SmbSetA (Engine, M(W(MusicData) + SmbGetY (Engine)));

Squ2NoteHandler:
    SmbSetX (Engine, SmbPeek (Engine, Square2SoundBuffer)); // is there a sound playing on this channel?
    if (!Engine->z)
        goto SkipFqL1;
    JSR (Engine, SetFreq_Squ2, 581); // no, then play the note
    if (Engine->z)
        goto Rest; // check to see if note is rest
    JSR (Engine, LoadControlRegs, 582); // if not, load control regs for square 2

Rest: // save contents of A
    SmbWriteByteRaw (Engine, Squ2_EnvelopeDataCtrl, SmbGetA (Engine));
    JSR (Engine, Dump_Sq2_Regs, 583); // dump X and Y into square 2 control regs

SkipFqL1: // save length in square 2 note counter
    SmbSetA (Engine, SmbPeek (Engine, Squ2_NoteLenBuffer));
    SmbWriteByteRaw (Engine, Squ2_NoteLenCounter, SmbGetA (Engine));

MiscSqu2MusicTasks:
    SmbSetA (Engine, SmbPeek (Engine, Square2SoundBuffer)); // is there a sound playing on square 2?
    if (!Engine->z)
        goto HandleSquare1Music;
    SmbSetA (Engine, SmbPeek (Engine, EventMusicBuffer)); // check for death music or d4 set on secondary buffer
    SmbAndA (Engine, 0x91); // note that regs for death music or d4 are loaded by default
    if (!Engine->z)
        goto HandleSquare1Music;
    SmbSetY (Engine, SmbPeek (Engine, Squ2_EnvelopeDataCtrl)); // check for contents saved from LoadControlRegs
    if (Engine->z)
        goto NoDecEnv1;
    SmbDecMem (Engine, Squ2_EnvelopeDataCtrl); // decrement unless already zero

NoDecEnv1: // do a load of envelope data to replace default
    JSR (Engine, LoadEnvelopeData, 584);
    SmbWriteByteRaw (Engine, SND_SQUARE2_REG, SmbGetA (Engine)); // based on offset set by first load unless playing
    SmbSetX (Engine, 0x7f); // death music or d4 set on secondary buffer
    SmbWriteByteRaw (Engine, SND_SQUARE2_REG + 1, SmbGetX (Engine));

HandleSquare1Music:
    SmbSetY (Engine, SmbPeek (Engine, MusicOffset_Square1)); // is there a nonzero offset here?
    if (Engine->z)
        goto HandleTriangleMusic; // if not, skip ahead to the triangle channel
    SmbDecMem (Engine, Squ1_NoteLenCounter); // decrement square 1 note length
    if (!Engine->z)
        goto MiscSqu1MusicTasks; // is it time for more data?

FetchSqu1MusicData:
    SmbSetY (Engine, SmbPeek (Engine, MusicOffset_Square1)); // increment square 1 music offset and fetch data
    SmbIncMem (Engine, MusicOffset_Square1);
    SmbSetA (Engine, M(W(MusicData) + SmbGetY (Engine)));
    if (!Engine->z)
        goto Squ1NoteHandler; // if nonzero, then skip this part
    SmbSetA (Engine, 0x83);
    SmbWriteByteRaw (Engine, SND_SQUARE1_REG, SmbGetA (Engine)); // store some data into control regs for square 1
    SmbSetA (Engine, 0x94); // and fetch another byte of data, used to give
    SmbWriteByteRaw (Engine, SND_SQUARE1_REG + 1, SmbGetA (Engine)); // death music its unique sound
    SmbWriteByteRaw (Engine, AltRegContentFlag, SmbGetA (Engine));
    if (!Engine->z)
        goto FetchSqu1MusicData; // unconditional branch

Squ1NoteHandler:
    JSR (Engine, AlternateLengthHandler, 585);
    SmbWriteByteRaw (Engine, Squ1_NoteLenCounter, SmbGetA (Engine)); // save contents of A in square 1 note counter
    SmbSetY (Engine, SmbPeek (Engine, Square1SoundBuffer)); // is there a sound playing on square 1?
    if (!Engine->z)
        goto HandleTriangleMusic;
    SmbSetA (Engine, SmbGetX (Engine));
    SmbAndA (Engine, 0x3e); // change saved data to appropriate note format
    JSR (Engine, SetFreq_Squ1, 586); // play the note
    if (Engine->z)
        goto SkipCtrlL;
    JSR (Engine, LoadControlRegs, 587);

SkipCtrlL: // save envelope offset
    SmbWriteByteRaw (Engine, Squ1_EnvelopeDataCtrl, SmbGetA (Engine));
    JSR (Engine, Dump_Squ1_Regs, 588);

MiscSqu1MusicTasks:
    SmbSetA (Engine, SmbPeek (Engine, Square1SoundBuffer)); // is there a sound playing on square 1?
    if (!Engine->z)
        goto HandleTriangleMusic;
    SmbSetA (Engine, SmbPeek (Engine, EventMusicBuffer)); // check for death music or d4 set on secondary buffer
    SmbAndA (Engine, 0x91);
    if (!Engine->z)
        goto DeathMAltReg;
    SmbSetY (Engine, SmbPeek (Engine, Squ1_EnvelopeDataCtrl)); // check saved envelope offset
    if (Engine->z)
        goto NoDecEnv2;
    SmbDecMem (Engine, Squ1_EnvelopeDataCtrl); // decrement unless already zero

NoDecEnv2: // do a load of envelope data
    JSR (Engine, LoadEnvelopeData, 589);
    SmbWriteByteRaw (Engine, SND_SQUARE1_REG, SmbGetA (Engine)); // based on offset set by first load

DeathMAltReg: // check for alternate control reg data
    SmbSetA (Engine, SmbPeek (Engine, AltRegContentFlag));
    if (!Engine->z)
        goto DoAltLoad;
    SmbSetA (Engine, 0x7f); // load this value if zero, the alternate value

DoAltLoad: // if nonzero, and let's move on
    SmbWriteByteRaw (Engine, SND_SQUARE1_REG + 1, SmbGetA (Engine));

HandleTriangleMusic:
    SmbSetA (Engine, SmbPeek (Engine, MusicOffset_Triangle));
    SmbDecMem (Engine, Tri_NoteLenCounter); // decrement triangle note length
    if (!Engine->z)
        goto HandleNoiseMusic; // is it time for more data?
    SmbSetY (Engine, SmbPeek (Engine, MusicOffset_Triangle)); // increment square 1 music offset and fetch data
    SmbIncMem (Engine, MusicOffset_Triangle);
    SmbSetA (Engine, M(W(MusicData) + SmbGetY (Engine)));
    if (Engine->z)
        goto LoadTriCtrlReg; // if zero, skip all this and move on to noise 
    if (!Engine->n)
        goto TriNoteHandler; // if non-negative, data is note
    JSR (Engine, ProcessLengthData, 590); // otherwise, it is length data
    SmbWriteByteRaw (Engine, Tri_NoteLenBuffer, SmbGetA (Engine)); // save contents of A
    SmbSetA (Engine, 0x1f);
    SmbWriteByteRaw (Engine, SND_TRIANGLE_REG, SmbGetA (Engine)); // load some default data for triangle control reg
    SmbSetY (Engine, SmbPeek (Engine, MusicOffset_Triangle)); // fetch another byte
    SmbIncMem (Engine, MusicOffset_Triangle);
    SmbSetA (Engine, M(W(MusicData) + SmbGetY (Engine)));
    if (Engine->z)
        goto LoadTriCtrlReg; // check once more for nonzero data

TriNoteHandler:
    JSR (Engine, SetFreq_Tri, 591);
    SmbSetX (Engine, SmbPeek (Engine, Tri_NoteLenBuffer)); // save length in triangle note counter
    SmbWriteByteRaw (Engine, Tri_NoteLenCounter, SmbGetX (Engine));
    SmbSetA (Engine, SmbPeek (Engine, EventMusicBuffer));
    SmbAndA (Engine, 0x6e); // check for death music or d4 set on secondary buffer
    if (!Engine->z)
        goto NotDOrD4; // if playing any other secondary, skip primary buffer check
    SmbSetA (Engine, SmbPeek (Engine, AreaMusicBuffer)); // check primary buffer for water or castle level music
    SmbAndA (Engine, 0xa);
    if (Engine->z)
        goto HandleNoiseMusic; // if playing any other primary, or death or d4, go on to noise routine

NotDOrD4: // if playing water or castle music or any secondary
    SmbSetA (Engine, SmbGetX (Engine));
    SmbCompare (Engine, SmbGetA (Engine), 0x12); // besides death music or d4 set, check length of note
    if (Engine->c)
        goto LongN;
    SmbSetA (Engine, SmbPeek (Engine, EventMusicBuffer)); // check for win castle music again if not playing a long note
    SmbAndA (Engine, EndOfCastleMusic);
    if (Engine->z)
        goto MediN;
    SmbSetA (Engine, 0x0f); // load value $0f if playing the win castle music and playing a short
    if (!Engine->z)
        goto LoadTriCtrlReg; // note, load value $1f if playing water or castle level music or any

MediN: // secondary besides death and d4 except win castle or win castle and playing
    SmbSetA (Engine, 0x1f);
    if (!Engine->z)
        goto LoadTriCtrlReg; // a short note, and load value $ff if playing a long note on water, castle

LongN: // or any secondary (including win castle) except death and d4
    SmbSetA (Engine, 0xff);

LoadTriCtrlReg:
    SmbWriteByteRaw (Engine, SND_TRIANGLE_REG, SmbGetA (Engine)); // save final contents of A into control reg for triangle

HandleNoiseMusic:
    SmbSetA (Engine, SmbPeek (Engine, AreaMusicBuffer)); // check if playing underground or castle music
    SmbAndA (Engine, 0xf3);
    if (Engine->z)
        goto ExitMusicHandler; // if so, skip the noise routine
    SmbDecMem (Engine, Noise_BeatLenCounter); // decrement noise beat length
    if (!Engine->z)
        goto ExitMusicHandler; // is it time for more data?

FetchNoiseBeatData:
    SmbSetY (Engine, SmbPeek (Engine, MusicOffset_Noise)); // increment noise beat offset and fetch data
    SmbIncMem (Engine, MusicOffset_Noise);
    SmbSetA (Engine, M(W(MusicData) + SmbGetY (Engine))); // get noise beat data, if nonzero, branch to handle
    if (!Engine->z)
        goto NoiseBeatHandler;
    SmbSetA (Engine, SmbPeek (Engine, NoiseDataLoopbackOfs)); // if data is zero, reload original noise beat offset
    SmbWriteByteRaw (Engine, MusicOffset_Noise, SmbGetA (Engine)); // and loopback next time around
    if (!Engine->z)
        goto FetchNoiseBeatData; // unconditional branch

NoiseBeatHandler:
    JSR (Engine, AlternateLengthHandler, 592);
    SmbWriteByteRaw (Engine, Noise_BeatLenCounter, SmbGetA (Engine)); // store length in noise beat counter
    SmbSetA (Engine, SmbGetX (Engine));
    SmbAndA (Engine, 0x3e); // reload data and erase length bits
    if (Engine->z)
        goto SilentBeat; // if no beat data, silence
    SmbCompare (Engine, SmbGetA (Engine), 0x30); // check the beat data and play the appropriate
    if (Engine->z)
        goto LongBeat; // noise accordingly
    SmbCompare (Engine, SmbGetA (Engine), 0x20);
    if (Engine->z)
        goto StrongBeat;
    SmbAndA (Engine, 0x10);
    if (Engine->z)
        goto SilentBeat;
    SmbSetA (Engine, 0x1c); // short beat data
    SmbSetX (Engine, 0x03);
    SmbSetY (Engine, 0x18);
    if (!Engine->z)
        goto PlayBeat;

StrongBeat:
    SmbSetA (Engine, 0x1c); // strong beat data
    SmbSetX (Engine, 0x0c);
    SmbSetY (Engine, 0x18);
    if (!Engine->z)
        goto PlayBeat;

LongBeat:
    SmbSetA (Engine, 0x1c); // long beat data
    SmbSetX (Engine, 0x03);
    SmbSetY (Engine, 0x58);
    if (!Engine->z)
        goto PlayBeat;

SilentBeat:
    SmbSetA (Engine, 0x10); // silence

PlayBeat:
    SmbWriteByteRaw (Engine, SND_NOISE_REG, SmbGetA (Engine)); // load beat data into noise regs
    SmbWriteByteRaw (Engine, SND_NOISE_REG + 2, SmbGetX (Engine));
    SmbWriteByteRaw (Engine, SND_NOISE_REG + 3, SmbGetY (Engine));

ExitMusicHandler:
    goto Return;

//------------------------------------------------------------------------

AlternateLengthHandler:
    SmbSetX (Engine, SmbGetA (Engine)); // save a copy of original byte into X
    SmbRorA (Engine); // save LSB from original byte into carry
    SmbSetA (Engine, SmbGetX (Engine)); // reload original byte and rotate three times
    SmbRolA (Engine); // turning xx00000x into 00000xxx, with the
    SmbRolA (Engine); // bit in carry as the MSB here
    SmbRolA (Engine);

ProcessLengthData:
    SmbAndA (Engine, 0x7); // clear all but the three LSBs
    Engine->c = 0;
    SmbAdcA (Engine, M(0xf0)); // add offset loaded from first header byte
    SmbAdcA (Engine, M(NoteLengthTblAdder)); // add extra if time running out music
    SmbSetY (Engine, SmbGetA (Engine));
    SmbSetA (Engine, SmbPeek (Engine, MusicLengthLookupTbl + SmbGetY (Engine))); // load length
    goto Return;

//------------------------------------------------------------------------

LoadControlRegs:
    SmbSetA (Engine, SmbPeek (Engine, EventMusicBuffer)); // check secondary buffer for win castle music
    SmbAndA (Engine, EndOfCastleMusic);
    if (Engine->z)
        goto NotECstlM;
    SmbSetA (Engine, 0x04); // this value is only used for win castle music
    if (!Engine->z)
        goto AllMus; // unconditional branch

NotECstlM:
    SmbSetA (Engine, SmbPeek (Engine, AreaMusicBuffer));
    SmbAndA (Engine, 0x7d); // check primary buffer for water music
    if (Engine->z)
        goto WaterMus;
    SmbSetA (Engine, 0x08); // this is the default value for all other music
    if (!Engine->z)
        goto AllMus;

WaterMus: // this value is used for water music and all other event music
    SmbSetA (Engine, 0x28);

AllMus: // load contents of other sound regs for square 2
    SmbSetX (Engine, 0x82);
    SmbSetY (Engine, 0x7f);
    goto Return;

//------------------------------------------------------------------------

LoadEnvelopeData:
    SmbSetA (Engine, SmbPeek (Engine, EventMusicBuffer)); // check secondary buffer for win castle music
    SmbAndA (Engine, EndOfCastleMusic);
    if (Engine->z)
        goto LoadUsualEnvData;
    SmbSetA (Engine, SmbPeek (Engine, EndOfCastleMusicEnvData + SmbGetY (Engine))); // load data from offset for win castle music
    goto Return;

//------------------------------------------------------------------------

LoadUsualEnvData:
    SmbSetA (Engine, SmbPeek (Engine, AreaMusicBuffer)); // check primary buffer for water music
    SmbAndA (Engine, 0x7d);
    if (Engine->z)
        goto LoadWaterEventMusEnvData;
    SmbSetA (Engine, SmbPeek (Engine, AreaMusicEnvData + SmbGetY (Engine))); // load default data from offset for all other music
    goto Return;

//------------------------------------------------------------------------

LoadWaterEventMusEnvData:
    SmbSetA (Engine, SmbPeek (Engine, WaterEventMusEnvData + SmbGetY (Engine))); // load data from offset for water music and all other event music
    goto Return;

//------------------------------------------------------------------------
// Return handler
// This emulates the RTS instruction using a generated jump table
//
Return:
    switch (SmbPopReturnIndex (Engine))
    {
    case 0:
        goto Return_0;
    case 1:
        goto Return_1;
    case 2:
        goto Return_2;
    case 3:
        goto Return_3;
    case 4:
        goto Return_4;
    case 5:
        goto Return_5;
    case 6:
        goto Return_6;
    case 7:
        goto Return_7;
    case 8:
        goto Return_8;
    case 9:
        goto Return_9;
    case 10:
        goto Return_10;
    case 11:
        goto Return_11;
    case 12:
        goto Return_12;
    case 13:
        goto Return_13;
    case 14:
        goto Return_14;
    case 15:
        goto Return_15;
    case 16:
        goto Return_16;
    case 17:
        goto Return_17;
    case 18:
        goto Return_18;
    case 19:
        goto Return_19;
    case 20:
        goto Return_20;
    case 21:
        goto Return_21;
    case 22:
        goto Return_22;
    case 23:
        goto Return_23;
    case 24:
        goto Return_24;
    case 25:
        goto Return_25;
    case 26:
        goto Return_26;
    case 27:
        goto Return_27;
    case 28:
        goto Return_28;
    case 29:
        goto Return_29;
    case 30:
        goto Return_30;
    case 31:
        goto Return_31;
    case 32:
        goto Return_32;
    case 33:
        goto Return_33;
    case 34:
        goto Return_34;
    case 35:
        goto Return_35;
    case 36:
        goto Return_36;
    case 37:
        goto Return_37;
    case 38:
        goto Return_38;
    case 39:
        goto Return_39;
    case 40:
        goto Return_40;
    case 41:
        goto Return_41;
    case 42:
        goto Return_42;
    case 43:
        goto Return_43;
    case 44:
        goto Return_44;
    case 45:
        goto Return_45;
    case 46:
        goto Return_46;
    case 47:
        goto Return_47;
    case 48:
        goto Return_48;
    case 49:
        goto Return_49;
    case 50:
        goto Return_50;
    case 51:
        goto Return_51;
    case 52:
        goto Return_52;
    case 53:
        goto Return_53;
    case 54:
        goto Return_54;
    case 55:
        goto Return_55;
    case 56:
        goto Return_56;
    case 57:
        goto Return_57;
    case 58:
        goto Return_58;
    case 59:
        goto Return_59;
    case 60:
        goto Return_60;
    case 61:
        goto Return_61;
    case 62:
        goto Return_62;
    case 63:
        goto Return_63;
    case 64:
        goto Return_64;
    case 65:
        goto Return_65;
    case 66:
        goto Return_66;
    case 67:
        goto Return_67;
    case 68:
        goto Return_68;
    case 69:
        goto Return_69;
    case 70:
        goto Return_70;
    case 71:
        goto Return_71;
    case 72:
        goto Return_72;
    case 73:
        goto Return_73;
    case 74:
        goto Return_74;
    case 75:
        goto Return_75;
    case 76:
        goto Return_76;
    case 77:
        goto Return_77;
    case 78:
        goto Return_78;
    case 79:
        goto Return_79;
    case 80:
        goto Return_80;
    case 81:
        goto Return_81;
    case 82:
        goto Return_82;
    case 83:
        goto Return_83;
    case 84:
        goto Return_84;
    case 85:
        goto Return_85;
    case 86:
        goto Return_86;
    case 87:
        goto Return_87;
    case 88:
        goto Return_88;
    case 89:
        goto Return_89;
    case 90:
        goto Return_90;
    case 91:
        goto Return_91;
    case 92:
        goto Return_92;
    case 93:
        goto Return_93;
    case 94:
        goto Return_94;
    case 95:
        goto Return_95;
    case 96:
        goto Return_96;
    case 97:
        goto Return_97;
    case 98:
        goto Return_98;
    case 99:
        goto Return_99;
    case 100:
        goto Return_100;
    case 101:
        goto Return_101;
    case 102:
        goto Return_102;
    case 103:
        goto Return_103;
    case 104:
        goto Return_104;
    case 105:
        goto Return_105;
    case 106:
        goto Return_106;
    case 107:
        goto Return_107;
    case 108:
        goto Return_108;
    case 109:
        goto Return_109;
    case 110:
        goto Return_110;
    case 111:
        goto Return_111;
    case 112:
        goto Return_112;
    case 113:
        goto Return_113;
    case 114:
        goto Return_114;
    case 115:
        goto Return_115;
    case 116:
        goto Return_116;
    case 117:
        goto Return_117;
    case 118:
        goto Return_118;
    case 119:
        goto Return_119;
    case 120:
        goto Return_120;
    case 121:
        goto Return_121;
    case 122:
        goto Return_122;
    case 123:
        goto Return_123;
    case 124:
        goto Return_124;
    case 125:
        goto Return_125;
    case 126:
        goto Return_126;
    case 127:
        goto Return_127;
    case 128:
        goto Return_128;
    case 129:
        goto Return_129;
    case 130:
        goto Return_130;
    case 131:
        goto Return_131;
    case 132:
        goto Return_132;
    case 133:
        goto Return_133;
    case 134:
        goto Return_134;
    case 135:
        goto Return_135;
    case 136:
        goto Return_136;
    case 137:
        goto Return_137;
    case 138:
        goto Return_138;
    case 139:
        goto Return_139;
    case 140:
        goto Return_140;
    case 141:
        goto Return_141;
    case 142:
        goto Return_142;
    case 143:
        goto Return_143;
    case 144:
        goto Return_144;
    case 145:
        goto Return_145;
    case 146:
        goto Return_146;
    case 147:
        goto Return_147;
    case 148:
        goto Return_148;
    case 149:
        goto Return_149;
    case 150:
        goto Return_150;
    case 151:
        goto Return_151;
    case 152:
        goto Return_152;
    case 153:
        goto Return_153;
    case 154:
        goto Return_154;
    case 155:
        goto Return_155;
    case 156:
        goto Return_156;
    case 157:
        goto Return_157;
    case 158:
        goto Return_158;
    case 159:
        goto Return_159;
    case 160:
        goto Return_160;
    case 161:
        goto Return_161;
    case 162:
        goto Return_162;
    case 163:
        goto Return_163;
    case 164:
        goto Return_164;
    case 165:
        goto Return_165;
    case 166:
        goto Return_166;
    case 167:
        goto Return_167;
    case 168:
        goto Return_168;
    case 169:
        goto Return_169;
    case 170:
        goto Return_170;
    case 171:
        goto Return_171;
    case 172:
        goto Return_172;
    case 173:
        goto Return_173;
    case 174:
        goto Return_174;
    case 175:
        goto Return_175;
    case 176:
        goto Return_176;
    case 177:
        goto Return_177;
    case 178:
        goto Return_178;
    case 179:
        goto Return_179;
    case 180:
        goto Return_180;
    case 181:
        goto Return_181;
    case 182:
        goto Return_182;
    case 183:
        goto Return_183;
    case 184:
        goto Return_184;
    case 185:
        goto Return_185;
    case 186:
        goto Return_186;
    case 187:
        goto Return_187;
    case 188:
        goto Return_188;
    case 189:
        goto Return_189;
    case 190:
        goto Return_190;
    case 191:
        goto Return_191;
    case 192:
        goto Return_192;
    case 193:
        goto Return_193;
    case 194:
        goto Return_194;
    case 195:
        goto Return_195;
    case 196:
        goto Return_196;
    case 197:
        goto Return_197;
    case 198:
        goto Return_198;
    case 199:
        goto Return_199;
    case 200:
        goto Return_200;
    case 201:
        goto Return_201;
    case 202:
        goto Return_202;
    case 203:
        goto Return_203;
    case 204:
        goto Return_204;
    case 205:
        goto Return_205;
    case 206:
        goto Return_206;
    case 207:
        goto Return_207;
    case 208:
        goto Return_208;
    case 209:
        goto Return_209;
    case 210:
        goto Return_210;
    case 211:
        goto Return_211;
    case 212:
        goto Return_212;
    case 213:
        goto Return_213;
    case 214:
        goto Return_214;
    case 215:
        goto Return_215;
    case 216:
        goto Return_216;
    case 217:
        goto Return_217;
    case 218:
        goto Return_218;
    case 219:
        goto Return_219;
    case 220:
        goto Return_220;
    case 221:
        goto Return_221;
    case 222:
        goto Return_222;
    case 223:
        goto Return_223;
    case 224:
        goto Return_224;
    case 225:
        goto Return_225;
    case 226:
        goto Return_226;
    case 227:
        goto Return_227;
    case 228:
        goto Return_228;
    case 229:
        goto Return_229;
    case 230:
        goto Return_230;
    case 231:
        goto Return_231;
    case 232:
        goto Return_232;
    case 233:
        goto Return_233;
    case 234:
        goto Return_234;
    case 235:
        goto Return_235;
    case 236:
        goto Return_236;
    case 237:
        goto Return_237;
    case 238:
        goto Return_238;
    case 239:
        goto Return_239;
    case 240:
        goto Return_240;
    case 241:
        goto Return_241;
    case 242:
        goto Return_242;
    case 243:
        goto Return_243;
    case 244:
        goto Return_244;
    case 245:
        goto Return_245;
    case 246:
        goto Return_246;
    case 247:
        goto Return_247;
    case 248:
        goto Return_248;
    case 249:
        goto Return_249;
    case 250:
        goto Return_250;
    case 251:
        goto Return_251;
    case 252:
        goto Return_252;
    case 253:
        goto Return_253;
    case 254:
        goto Return_254;
    case 255:
        goto Return_255;
    case 256:
        goto Return_256;
    case 257:
        goto Return_257;
    case 258:
        goto Return_258;
    case 259:
        goto Return_259;
    case 260:
        goto Return_260;
    case 261:
        goto Return_261;
    case 262:
        goto Return_262;
    case 263:
        goto Return_263;
    case 264:
        goto Return_264;
    case 265:
        goto Return_265;
    case 266:
        goto Return_266;
    case 267:
        goto Return_267;
    case 268:
        goto Return_268;
    case 269:
        goto Return_269;
    case 270:
        goto Return_270;
    case 271:
        goto Return_271;
    case 272:
        goto Return_272;
    case 273:
        goto Return_273;
    case 274:
        goto Return_274;
    case 275:
        goto Return_275;
    case 276:
        goto Return_276;
    case 277:
        goto Return_277;
    case 278:
        goto Return_278;
    case 279:
        goto Return_279;
    case 280:
        goto Return_280;
    case 281:
        goto Return_281;
    case 282:
        goto Return_282;
    case 283:
        goto Return_283;
    case 284:
        goto Return_284;
    case 285:
        goto Return_285;
    case 286:
        goto Return_286;
    case 287:
        goto Return_287;
    case 288:
        goto Return_288;
    case 289:
        goto Return_289;
    case 290:
        goto Return_290;
    case 291:
        goto Return_291;
    case 292:
        goto Return_292;
    case 293:
        goto Return_293;
    case 294:
        goto Return_294;
    case 295:
        goto Return_295;
    case 296:
        goto Return_296;
    case 297:
        goto Return_297;
    case 298:
        goto Return_298;
    case 299:
        goto Return_299;
    case 300:
        goto Return_300;
    case 301:
        goto Return_301;
    case 302:
        goto Return_302;
    case 303:
        goto Return_303;
    case 304:
        goto Return_304;
    case 305:
        goto Return_305;
    case 306:
        goto Return_306;
    case 307:
        goto Return_307;
    case 308:
        goto Return_308;
    case 309:
        goto Return_309;
    case 310:
        goto Return_310;
    case 311:
        goto Return_311;
    case 312:
        goto Return_312;
    case 313:
        goto Return_313;
    case 314:
        goto Return_314;
    case 315:
        goto Return_315;
    case 316:
        goto Return_316;
    case 317:
        goto Return_317;
    case 318:
        goto Return_318;
    case 319:
        goto Return_319;
    case 320:
        goto Return_320;
    case 321:
        goto Return_321;
    case 322:
        goto Return_322;
    case 323:
        goto Return_323;
    case 324:
        goto Return_324;
    case 325:
        goto Return_325;
    case 326:
        goto Return_326;
    case 327:
        goto Return_327;
    case 328:
        goto Return_328;
    case 329:
        goto Return_329;
    case 330:
        goto Return_330;
    case 331:
        goto Return_331;
    case 332:
        goto Return_332;
    case 333:
        goto Return_333;
    case 334:
        goto Return_334;
    case 335:
        goto Return_335;
    case 336:
        goto Return_336;
    case 337:
        goto Return_337;
    case 338:
        goto Return_338;
    case 339:
        goto Return_339;
    case 340:
        goto Return_340;
    case 341:
        goto Return_341;
    case 342:
        goto Return_342;
    case 343:
        goto Return_343;
    case 344:
        goto Return_344;
    case 345:
        goto Return_345;
    case 346:
        goto Return_346;
    case 347:
        goto Return_347;
    case 348:
        goto Return_348;
    case 349:
        goto Return_349;
    case 350:
        goto Return_350;
    case 351:
        goto Return_351;
    case 352:
        goto Return_352;
    case 353:
        goto Return_353;
    case 354:
        goto Return_354;
    case 355:
        goto Return_355;
    case 356:
        goto Return_356;
    case 357:
        goto Return_357;
    case 358:
        goto Return_358;
    case 359:
        goto Return_359;
    case 360:
        goto Return_360;
    case 361:
        goto Return_361;
    case 362:
        goto Return_362;
    case 363:
        goto Return_363;
    case 364:
        goto Return_364;
    case 365:
        goto Return_365;
    case 366:
        goto Return_366;
    case 367:
        goto Return_367;
    case 368:
        goto Return_368;
    case 369:
        goto Return_369;
    case 370:
        goto Return_370;
    case 371:
        goto Return_371;
    case 372:
        goto Return_372;
    case 373:
        goto Return_373;
    case 374:
        goto Return_374;
    case 375:
        goto Return_375;
    case 376:
        goto Return_376;
    case 377:
        goto Return_377;
    case 378:
        goto Return_378;
    case 379:
        goto Return_379;
    case 380:
        goto Return_380;
    case 381:
        goto Return_381;
    case 382:
        goto Return_382;
    case 383:
        goto Return_383;
    case 384:
        goto Return_384;
    case 385:
        goto Return_385;
    case 386:
        goto Return_386;
    case 387:
        goto Return_387;
    case 388:
        goto Return_388;
    case 389:
        goto Return_389;
    case 390:
        goto Return_390;
    case 391:
        goto Return_391;
    case 392:
        goto Return_392;
    case 393:
        goto Return_393;
    case 394:
        goto Return_394;
    case 395:
        goto Return_395;
    case 396:
        goto Return_396;
    case 397:
        goto Return_397;
    case 398:
        goto Return_398;
    case 399:
        goto Return_399;
    case 400:
        goto Return_400;
    case 401:
        goto Return_401;
    case 402:
        goto Return_402;
    case 403:
        goto Return_403;
    case 404:
        goto Return_404;
    case 405:
        goto Return_405;
    case 406:
        goto Return_406;
    case 407:
        goto Return_407;
    case 408:
        goto Return_408;
    case 409:
        goto Return_409;
    case 410:
        goto Return_410;
    case 411:
        goto Return_411;
    case 412:
        goto Return_412;
    case 413:
        goto Return_413;
    case 414:
        goto Return_414;
    case 415:
        goto Return_415;
    case 416:
        goto Return_416;
    case 417:
        goto Return_417;
    case 418:
        goto Return_418;
    case 419:
        goto Return_419;
    case 420:
        goto Return_420;
    case 421:
        goto Return_421;
    case 422:
        goto Return_422;
    case 423:
        goto Return_423;
    case 424:
        goto Return_424;
    case 425:
        goto Return_425;
    case 426:
        goto Return_426;
    case 427:
        goto Return_427;
    case 428:
        goto Return_428;
    case 429:
        goto Return_429;
    case 430:
        goto Return_430;
    case 431:
        goto Return_431;
    case 432:
        goto Return_432;
    case 433:
        goto Return_433;
    case 434:
        goto Return_434;
    case 435:
        goto Return_435;
    case 436:
        goto Return_436;
    case 437:
        goto Return_437;
    case 438:
        goto Return_438;
    case 439:
        goto Return_439;
    case 440:
        goto Return_440;
    case 441:
        goto Return_441;
    case 442:
        goto Return_442;
    case 443:
        goto Return_443;
    case 444:
        goto Return_444;
    case 445:
        goto Return_445;
    case 446:
        goto Return_446;
    case 447:
        goto Return_447;
    case 448:
        goto Return_448;
    case 449:
        goto Return_449;
    case 450:
        goto Return_450;
    case 451:
        goto Return_451;
    case 452:
        goto Return_452;
    case 453:
        goto Return_453;
    case 454:
        goto Return_454;
    case 455:
        goto Return_455;
    case 456:
        goto Return_456;
    case 457:
        goto Return_457;
    case 458:
        goto Return_458;
    case 459:
        goto Return_459;
    case 460:
        goto Return_460;
    case 461:
        goto Return_461;
    case 462:
        goto Return_462;
    case 463:
        goto Return_463;
    case 464:
        goto Return_464;
    case 465:
        goto Return_465;
    case 466:
        goto Return_466;
    case 467:
        goto Return_467;
    case 468:
        goto Return_468;
    case 469:
        goto Return_469;
    case 470:
        goto Return_470;
    case 471:
        goto Return_471;
    case 472:
        goto Return_472;
    case 473:
        goto Return_473;
    case 474:
        goto Return_474;
    case 475:
        goto Return_475;
    case 476:
        goto Return_476;
    case 477:
        goto Return_477;
    case 478:
        goto Return_478;
    case 479:
        goto Return_479;
    case 480:
        goto Return_480;
    case 481:
        goto Return_481;
    case 482:
        goto Return_482;
    case 483:
        goto Return_483;
    case 484:
        goto Return_484;
    case 485:
        goto Return_485;
    case 486:
        goto Return_486;
    case 487:
        goto Return_487;
    case 488:
        goto Return_488;
    case 489:
        goto Return_489;
    case 490:
        goto Return_490;
    case 491:
        goto Return_491;
    case 492:
        goto Return_492;
    case 493:
        goto Return_493;
    case 494:
        goto Return_494;
    case 495:
        goto Return_495;
    case 496:
        goto Return_496;
    case 497:
        goto Return_497;
    case 498:
        goto Return_498;
    case 499:
        goto Return_499;
    case 500:
        goto Return_500;
    case 501:
        goto Return_501;
    case 502:
        goto Return_502;
    case 503:
        goto Return_503;
    case 504:
        goto Return_504;
    case 505:
        goto Return_505;
    case 506:
        goto Return_506;
    case 507:
        goto Return_507;
    case 508:
        goto Return_508;
    case 509:
        goto Return_509;
    case 510:
        goto Return_510;
    case 511:
        goto Return_511;
    case 512:
        goto Return_512;
    case 513:
        goto Return_513;
    case 514:
        goto Return_514;
    case 515:
        goto Return_515;
    case 516:
        goto Return_516;
    case 517:
        goto Return_517;
    case 518:
        goto Return_518;
    case 519:
        goto Return_519;
    case 520:
        goto Return_520;
    case 521:
        goto Return_521;
    case 522:
        goto Return_522;
    case 523:
        goto Return_523;
    case 524:
        goto Return_524;
    case 525:
        goto Return_525;
    case 526:
        goto Return_526;
    case 527:
        goto Return_527;
    case 528:
        goto Return_528;
    case 529:
        goto Return_529;
    case 530:
        goto Return_530;
    case 531:
        goto Return_531;
    case 532:
        goto Return_532;
    case 533:
        goto Return_533;
    case 534:
        goto Return_534;
    case 535:
        goto Return_535;
    case 536:
        goto Return_536;
    case 537:
        goto Return_537;
    case 538:
        goto Return_538;
    case 539:
        goto Return_539;
    case 540:
        goto Return_540;
    case 541:
        goto Return_541;
    case 542:
        goto Return_542;
    case 543:
        goto Return_543;
    case 544:
        goto Return_544;
    case 545:
        goto Return_545;
    case 546:
        goto Return_546;
    case 547:
        goto Return_547;
    case 548:
        goto Return_548;
    case 549:
        goto Return_549;
    case 550:
        goto Return_550;
    case 551:
        goto Return_551;
    case 552:
        goto Return_552;
    case 553:
        goto Return_553;
    case 554:
        goto Return_554;
    case 555:
        goto Return_555;
    case 556:
        goto Return_556;
    case 557:
        goto Return_557;
    case 558:
        goto Return_558;
    case 559:
        goto Return_559;
    case 560:
        goto Return_560;
    case 561:
        goto Return_561;
    case 562:
        goto Return_562;
    case 563:
        goto Return_563;
    case 564:
        goto Return_564;
    case 565:
        goto Return_565;
    case 566:
        goto Return_566;
    case 567:
        goto Return_567;
    case 568:
        goto Return_568;
    case 569:
        goto Return_569;
    case 570:
        goto Return_570;
    case 571:
        goto Return_571;
    case 572:
        goto Return_572;
    case 573:
        goto Return_573;
    case 574:
        goto Return_574;
    case 575:
        goto Return_575;
    case 576:
        goto Return_576;
    case 577:
        goto Return_577;
    case 578:
        goto Return_578;
    case 579:
        goto Return_579;
    case 580:
        goto Return_580;
    case 581:
        goto Return_581;
    case 582:
        goto Return_582;
    case 583:
        goto Return_583;
    case 584:
        goto Return_584;
    case 585:
        goto Return_585;
    case 586:
        goto Return_586;
    case 587:
        goto Return_587;
    case 588:
        goto Return_588;
    case 589:
        goto Return_589;
    case 590:
        goto Return_590;
    case 591:
        goto Return_591;
    case 592:
        goto Return_592;
    }
}
