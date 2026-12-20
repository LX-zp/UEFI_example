# Super Mario Enhanced — UEFI Port

[![中文](https://img.shields.io/badge/lang-中文-red)](README.md)

A port of the NES classic *Super Mario Bros.* to the **UEFI firmware environment** with numerous gameplay enhancements. Built on static 6502 binary recompilation, implemented in pure C, with graphics output via the UEFI GOP protocol. Runs directly on QEMU virtual machines or real hardware — no operating system required.

> **Original source**: [MitchellSternke/SuperMarioBros-C](https://github.com/MitchellSternke/SuperMarioBros-C) — This project is a manual C++ → C rewrite that removes SDL2, Boost, and APU dependencies, targets the UEFI execution environment, and adds several gameplay enhancements.

## Enhanced Features

### Level Select (Including Bonus Rooms)
- Press **B / 1 / Z** on the title screen to cycle through worlds (WORLD 1-8); the in-game mushroom icon shows the current world number
- Press **2** to cycle through levels (LEVEL 1-5); the overlay text shows the current selection (e.g. "Enhanced SM W3-2")
- Level selection **includes bonus rooms** (e.g. the coin room in 1-2), totaling 5 area slots per world
- Press **Enter** to start; the in-game "WORLD X-Y" display correctly reflects the selected level

### Start at Max Power + Death Persistence
- Game starts with **Fire Mario** (big size + fireball ability)
- After dying, the new life **immediately restores Fire Mario status** — no need to recollect power-ups

### Adjustable Jump Height
- Default **2x** jump height
- Press **3** during gameplay to cycle: 2x → 1.5x → 1x → 1.5x → 2x → ...
- Jump mode persists across resets (R key)

### 99 Lives
- Start with 99 lives (crown icon displayed for 10+ lives, standard SMB behavior)

### Normal Enemy Difficulty
- Hard mode is automatically disabled when world select is active, keeping enemies at normal difficulty

## Controls

### Title Screen

| Action | Key |
|---|---|
| Select World (1-8) | **B** / **1** / **Z** |
| Select Level (1-5) | **2** |
| Start Game | **Enter** |
| Toggle 1P/2P | **Backspace** |

### In-Game

| Action | Key |
|---|---|
| Move ↑ ↓ ← → | Arrow Keys or **W** **S** **A** **D** |
| Jump (A Button) | **2** / **X** |
| Run / Shoot (B Button) | **1** / **Z** |
| Jump Mode Toggle | **3** (cycle: 2x → 1.5x → 1x → 1.5x → 2x) |
| Pause | **Enter** |
| Reset Game | **R** |
| Exit | **ESC** |

## Architecture

```
┌──────────────────────────────────────────┐
│ UEFI Shell / QEMU + OVMF                 │
├──────────────────────────────────────────┤
│ main.c       — Entry, GOP, scaling,      │
│                input, enhancement hacks   │
│ smb_engine   — CPU emulation (A/X/Y/S,   │
│                C/Z/N flags, address space)│
│ smb_code     — Game logic (18k lines,    │
│                6502 decompiled C w/ goto) │
│ smb_data     — Game constants (levels,   │
│                palettes, sound queues)    │
│ ppu          — Picture Processing Unit   │
│ controller   — Gamepad emulation (8-btn  │
│                shift register)            │
│ chr_data     — CHR tile data (8 KB)      │
└──────────────────────────────────────────┘
```

## Quick Start

### Build

```bash
cd D:\Work\Code\edk2
edksetup.bat
build -p EmulatorPkg\EmulatorPkg.dsc -a X64 -t VS2019 -b DEBUG
copy Build\EmulatorX64\DEBUG_VS2019\X64\SmbUefi.efi qemu_test\
```

### Run

```bash
qemu-system-x86_64.exe \
  -drive if=pflash,format=raw,file=QEMU_CODE.fd,readonly=on \
  -drive if=pflash,format=raw,file=QEMU_VARS.fd \
  -drive file=fat:rw:qemu_test,format=raw \
  -net none -m 512 -vga std
```

The application auto-launches via `startup.nsh`.

## Directory Structure

```
SmbUefi/
├── main.c                # UEFI entry + game loop + enhancement hacks
├── smb_engine.c/h        # CPU emulation engine
├── smb_code.c            # Game logic (18,000 lines)
├── smb_data.c            # Game constant data
├── smb_data_pointers.c/h # Data pointer table
├── smb_constants.h       # NES address constants
├── smb.h                 # JSR/W/M macros
├── ppu.c/h               # Picture Processing Unit
├── controller.c/h        # Gamepad emulation
├── chr_data.h            # CHR ROM data (8 KB)
├── constants.h           # Application constants
├── config.h              # Compile-time configuration
├── SmbUefi.inf           # EDK2 module definition
├── docs/
│   ├── manual_zh.md      # Chinese Product Manual
│   └── manual_en.md      # English Product Manual
├── README.md             # Chinese README
└── README_en.md          # This file
```

## Credits

- Original project: [MitchellSternke/SuperMarioBros-C](https://github.com/MitchellSternke/SuperMarioBros-C)
- Original NES *Super Mario Bros.* by Nintendo (1985)
- EDK II / TianoCore project
- QEMU virtualization platform

## License

This project is released under the same license as the original SuperMarioBros-C. The original ROM data is copyright Nintendo; this project is intended for educational and technical research purposes only.
