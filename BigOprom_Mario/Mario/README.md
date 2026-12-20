# 超级玛丽魔改移植版 — UEFI

[![English](https://img.shields.io/badge/lang-English-blue)](README_en.md)

将任天堂 NES 经典《超级马力欧兄弟》移植到 **UEFI 固件环境** 中运行，并进行多项魔改增强。基于静态 6502 反编译技术，纯 C 语言实现，图形通过 UEFI GOP 协议输出，无需操作系统即可在 QEMU 虚拟机或真实硬件上直接启动。
<img width="1272" height="797" alt="enhanced_demo" src="https://github.com/user-attachments/assets/9e07248d-56b4-422c-9b5f-db06c9ff234a" />

> **原出处**：[MitchellSternke/SuperMarioBros-C](https://github.com/MitchellSternke/SuperMarioBros-C) — 本项目将原 C++ 代码手工转写为 C、移除 SDL2/Boost/APU 依赖、适配 UEFI 执行环境，并加入多项游戏性增强。

## 魔改特性
如这个GIF包含的特性：
<img width="1272" height="797" alt="enhanced_dragon_slayer" src="https://github.com/user-attachments/assets/4cd90117-40f2-4f2a-9ba0-080f5610bd6a" />
### 关卡选择（含 Bonus 关）
- 标题画面按 **B / 1 / Z** 循环切换大关（WORLD 1-8），游戏内置蘑菇图标显示世界编号
- 按 **2** 循环切换小关（LEVEL 1-5），叠加文字实时显示当前选择（如 "Enhanced SM W3-2"）
- 可选关卡**包含奖励房间**（如 1-2 的管道金币屋），总计 5 个关卡槽位
- 选好后按 **Enter** 开始，进入后游戏内文字同步显示正确的世界/关卡号

### 出场满级 + 死亡不掉级
- 游戏开始时自动获得 **火焰马里奥**（大个子 + 打子弹能力）
- 死亡后新命**立即恢复火焰满级状态**，无需重新吃蘑菇/火花

### 跳跃增强（可切换）
- 初始默认 **2 倍**跳跃高度
- 游戏中按 **3** 循环切换：2x → 1.5x → 1x → 1.5x → 2x → ...
- 按 **R** 复位后保持当前跳跃模式

### 99 条命
- 初始生命数 99（游戏内显示皇冠图标，表示 10+ 条命）

### 敌人不升级
- 开启世界选择时，自动禁用硬核模式，敌人保持正常难度

## 操作说明

### 标题画面

| 操作 | 按键 |
|---|---|
| 选择大关（WORLD 1-8） | **B** / **1** / **Z** |
| 选择小关（LEVEL 1-5） | **2** |
| 开始游戏 | **Enter** |
| 切换 1P/2P | **Backspace** |

### 游戏中

| 操作 | 按键 |
|---|---|
| 移动 ↑ ↓ ← → | 方向键 或 **W** **S** **A** **D** |
| 跳跃（A 键） | **2** / **X** |
| 加速 / 发子弹（B 键） | **1** / **Z** |
| 跳跃模式切换 | **3**（循环: 2x → 1.5x → 1x → 1.5x → 2x） |
| 暂停 | **Enter** |
| 复位游戏 | **R** |
| 退出 | **ESC** |

## 技术架构

```
┌──────────────────────────────────────────┐
│ UEFI Shell / QEMU + OVMF                 │
├──────────────────────────────────────────┤
│ main.c       — 入口、GOP、缩放、输入、魔改  │
│ smb_engine   — CPU 模拟（A/X/Y/S 寄存器、  │
│                C/Z/N 标志位、地址空间）    │
│ smb_code     — 游戏逻辑（18000 行，       │
│                6502 反编译 → C goto 跳转） │
│ smb_data     — 游戏常量（关卡/调色板/等等） │
│ ppu          — 图像处理器（背景/精灵渲染）  │
│ controller   — 手柄模拟（8 键移位寄存器）   │
│ chr_data     — CHR 图块数据（8KB 内嵌）    │
└──────────────────────────────────────────┘
```

## 快速开始

### 构建

```bash
cd D:\Work\Code\edk2
edksetup.bat
build -p EmulatorPkg\EmulatorPkg.dsc -a X64 -t VS2019 -b DEBUG
copy Build\EmulatorX64\DEBUG_VS2019\X64\SmbUefi.efi qemu_test\
```

### 运行

```bash
qemu-system-x86_64.exe \
  -drive if=pflash,format=raw,file=QEMU_CODE.fd,readonly=on \
  -drive if=pflash,format=raw,file=QEMU_VARS.fd \
  -drive file=fat:rw:qemu_test,format=raw \
  -net none -m 512 -vga std
```

应用通过 `startup.nsh` 自动运行。

## 目录结构

```
SmbUefi/
├── main.c                # UEFI 入口 + 游戏主循环 + 魔改逻辑
├── smb_engine.c/h        # CPU 模拟引擎
├── smb_code.c            # 游戏逻辑（18000 行）
├── smb_data.c            # 游戏常量数据
├── smb_data_pointers.c/h # 数据指针表
├── smb_constants.h       # NES 地址常量
├── smb.h                 # JSR/W/M 宏
├── ppu.c/h               # 图像处理器
├── controller.c/h        # 手柄模拟
├── chr_data.h            # CHR ROM 数据（8KB）
├── constants.h           # 应用常量
├── config.h              # 编译期配置
├── SmbUefi.inf           # EDK2 模块定义
├── docs/
│   ├── manual_zh.md      # 中文产品说明书
│   └── manual_en.md      # English Product Manual
├── README.md             # 本文件
└── README_en.md          # English README
```

## 致谢

- 原始项目：[MitchellSternke/SuperMarioBros-C](https://github.com/MitchellSternke/SuperMarioBros-C)
- 任天堂原版《超级马力欧兄弟》（1985）
- EDK II / TianoCore 项目
- QEMU 虚拟化平台

## 许可证

本项目基于原始 SuperMarioBros-C 项目的许可证发布。原始 ROM 数据版权归任天堂所有，本项目仅用于教育和技术研究目的。
