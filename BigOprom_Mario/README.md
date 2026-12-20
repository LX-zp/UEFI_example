# BigOprom_Mario — CH366 option ROM 两段式加载超级马里奥(实现流程)

> 目标:把 `UEFI_SuperMario_MVer-main`(编译产物 `SmbUefi.efi` 约 415KB)放到 CH366 PCIe option ROM 卡上,
> 开机由 BIOS 自动加载并运行游戏。
> 工程路径:`E:\UEFI\UEFIWorkspace\edk2-libc\AppPkg\Applications\BigOprom_Mario\`
> 框架参考同卡已验证的 `BigOprom`(前 32KB option ROM + 0x8000 起辅助区),把它升级成**两段式加载**:
> 阶段 1 = option ROM 里的 loader,阶段 2 = Flash 0x8000 起的真 UEFI 应用(马里奥)。

> **上机验证(2026-12-20)通过 ✅**:`CH364PB2 OPmario.bin` 烧写 + 校验 OK;插卡开机,BIOS 加载 option ROM,
> loader 从 Flash 读出载荷并 `LoadImage`/`StartImage`,**超级马里奥游戏正常运行**(ESC 退出回到引导)。

---

## 0. 一页速览

| 项 | 值 |
|---|---|
| Flash 芯片 | SST25VF080B(1MB, SPI NOR);配套烧写器 `CH364PB2.COM`(3370 B,AAI-Word `0xAD` 写) |
| Flash 布局 | `0x00000` option ROM(6.5KB)+ `0x08000` 16B 载荷头 + `0x08010` 起 `SmbUefi.efi`(415.2KB) |
| option ROM 主程序 | `BigOprom_Mario.efi` 12928 B → `BigOprom_Mario.rom` **6656 B** ≤ 32KB 窗口 |
| 阶段 2 载荷 | `SmbUefi.efi` **425120 B**(源码在工程内 `Mario\`) |
| 烧写镜像 | `tools\OPmario.bin`(1MB,`MakeFlash_Mario.py` 拼装) |
| 一键构建 | `build_bigoprom_mario.bat`:编 loader → 编 Mario → 拼 `OPmario.bin` |
| 关键寄存器 | GPOR `base+0xE8`(位操作)、SPICR `base+0xFD`、SPIDR `base+0xFE`(硬件快通道)、SPI Mode 0 |
| 跳线 | `UP32K#` 必须**高**(选第一套 32KB 主程序 0x00000-0x07FFF) |

---

## 1. 前置知识与硬件

### 1.1 为什么必须"两段式"

1. CH366 的 option ROM **窗口固定 32KB**(BIOS 只从 Flash `0x00000-0x07FFF` 自动加载一段 PCI ROM);
2. 马里奥 `SmbUefi.efi` = **415KB**,塞不进 32KB;128KB 的 SST25VF010A 也装不下;
3. 所以把 415KB 的游戏放在 Flash 辅助区(0x8000 起),由 option ROM 里的**小 loader 运行时用 SPI 读进内存**,
   再交给 UEFI 的 `LoadImage`/`StartImage` 执行。

### 1.2 Flash 布局(1MB, SST25VF080B)

```
0x00000 - 0x07FFF  32KB   option ROM 主程序 BigOprom_Mario.rom (BIOS 自动加载, 实际 6.5KB)
0x08000 - 0x0800F   16B   载荷头 "MRM1" + UINT32 载荷长度 + 8 字节保留
0x08010 - 0x6FCAF        阶段 2 载荷 SmbUefi.efi (425120 字节 = 415.2KB)
0x6FCB0 - 0xFFFFF        剩余 0xFF
```

载荷头结构(`Common.h` 的 `MARIO_PAYLOAD_HEADER`,小端,16 字节):

| 偏移 | 长度 | 内容 |
|---|---|---|
| +0 | 4 | 魔数 `"MRM1"` |
| +4 | 4 | 载荷长度(字节),= SmbUefi.efi 大小 425120 |
| +8 | 8 | 保留 0 |

> 加这层头的目的:loader 先读 16 字节拿到长度,才知道 `AllocatePool` 多大、要读多少字节;
> 否则要解析 PE 头算文件大小,逻辑更绕。

### 1.3 CH366 mode 2 的 SPI 接口(与实机验证过的 CH364PB2 一致)

- 线制:三线半双工 **SCS/SCL/SDX**,SPI 总线时序为 **Mode 0**(SCL 空闲低、下降沿换数据、上升沿采样);
- 寄存器(相对 I/O BAR,`base` 如 0xC000):

| 寄存器 | 偏移 | 位定义 |
|---|---|---|
| GPOR(位操作端口) | `base+0xE8` | bit1=SCL、bit2=SCS、bit6=SDX 方向(1=输出)、bit7=SDX 数据 |
| SPICR(SPI 控制) | `base+0xFD` | bit4=传输忙、bit5=时钟(0=31.3MHz / 1=15.6MHz)、bit7=读 SPIDR 后启动下一字节 |
| SPIDR(SPI 数据) | `base+0xFE` | 每读一次收 1 字节并启动下一字节传输 |

> ⚠️ CH366DS1 手册 I/O 映射写的 `GPOR=0x00/GPIR=0x02` **是错的**(旧 BigOprom 照手册写);
> 反汇编 CH364PGM.COM + CH364PB2.COM 实机验证证明 mode 2 实际是上面这套高位偏移(0xE8/0xFD/0xFE)。

---

## 2. 总体设计:两段式加载流程

```
BIOS 上电 → 读 Flash 0x20 处 option ROM 头(55AA+PCIR, VID 0x1C00/DID 0x4349)
  → 解压加载 32KB 窗口里的 BigOprom_Mario.rom (UEFI_DRIVER)
  → PciBus 枚举到 CH366(1C00:4349) → Supported() 匹配 VID/DID
  → Driver Binding Start()
      ① 读 BAR0(config 0x10) → 使能 Command(0x04 |= 0x07)
      ② Ch366SpiSetIoBase(base)
      ③ SPI 读 Flash 0x8000 的 16 字节载荷头 → 校验 "MRM1" + Size
      ④ AllocatePool(Size) → 按 32KB 分块把 0x8010 起的 SmbUefi.efi 读进内存
      ⑤ 校验 PE('M','Z')、gST->ConIn 存在
      ⑥ gBS->LoadImage(FALSE, 本驱动, NULL, Image, Size, &Child)
      ⑦ 关看门狗 → gBS->StartImage(Child) —— 马里奥运行(ESC 退出)
      ⑧ 恢复看门狗 5 分钟 → FreePool → Start() 返回 EFI_SUCCESS
```

阶段 2 的 `SmbUefi.efi` 与在 Shell 里直接运行完全一样(只依赖 GOP + ConIn + AllocatePool),
由 DxeCore 的 `LoadImage` 重新分配到内存页执行,**不依赖 Flash 的 32KB 窗口**;
`LoadImage` 在 `SourceBuffer != NULL` 时允许 `DevicePath == NULL`(已核对 `MdeModulePkg\Core\Dxe\Image\Image.c` 的 `CoreLoadImageCommon`)。

---

## 3. 工程结构

| 文件 | 作用 |
|---|---|
| `BigOprom_Mario.inf` | 模块定义(纯 ASCII):UEFI_DRIVER、PCI_VID/DID、源文件、库/协议 → EfiRom 自动生成 `.rom` |
| `MainOprom.c` | Driver Binding + `LoadAndRunMario()`:读载荷 → LoadImage → StartImage |
| `Ch366Spi.c/.h` | CH366 mode 2 SPI:GPOR `0xE8` 位操作发命令/地址 + SPIDR/SPICR 快通道读 |
| `Common.c/.h` | 公共宏(Flash 布局、载荷头 `MARIO_PAYLOAD_HEADER`)、`Delayms`、函数声明 |
| `ComponentName.c` | ComponentName(2) 协议 |
| `build_bigoprom_mario.bat` | 一键构建:编 loader → 编 Mario → 拼镜像 |
| `Mario\` | 阶段 2 游戏源码(原 `UEFI_SuperMario_MVer-main` 整体搬入,23 文件:`SmbUefi.inf`、`main.c`、`smb_code.c`… ) |
| `tools\MakeFlash_Mario.py` | 组装 1MB 镜像(rom + MRM1 头 + SmbUefi.efi) |
| `tools\OPmario.bin` | 已生成好的 1MB 镜像,直接烧写 |

---

## 4. 实现流程(step by step)

### 4.1 定 Flash 布局与载荷头(`Common.h`)

```c
#define FLASH_PAYLOAD_OFFSET  0x8000
#define FLASH_READ_CHUNK      0x8000          // 每次 SPI 读 32KB(一个片选周期)
#define MARIO_MAGIC           "MRM1"

#pragma pack(1)
typedef struct {
  UINT8     Magic[4];       // "MRM1"
  UINT32    Size;           // 载荷(SmbUefi.efi)字节数
  UINT32    Reserved[2];
} MARIO_PAYLOAD_HEADER;
#pragma pack()

#define MARIO_MAX_PAYLOAD  (1024 * 1024 - FLASH_PAYLOAD_OFFSET - sizeof (MARIO_PAYLOAD_HEADER))
```

外加 `CH366_VENDOR_ID=0x1C00` / `CH366_DEVICE_ID=0x4349`(与 Flash 头/卡配置一致)。

### 4.2 编写 `BigOprom_Mario.inf`

- `MODULE_TYPE = UEFI_DRIVER` + `ENTRY_POINT = UefiMain` + `UNLOAD_IMAGE = DefaultUnload`;
- `[Defines]` 写 `PCI_VENDOR_ID = 0x1C00`、`PCI_DEVICE_ID = 0x4349`、`PCI_CLASS_CODE = 0x020000`、
  `PCI_REVISION = 0x0003`、`PCI_COMPRESS = TRUE` → EDK II 自动调 EfiRom 生成 `.rom`(内部压缩);
- `FILE_GUID` 用新值 `b1a2c3d4-1111-2222-3333-444455556677`(与 BigOprom 区分);
- `[Sources]` 列 `MainOprom.c / ComponentName.c / Common.c / Ch366Spi.c` + 头文件;
- `[LibraryClasses]`:UefiDriverEntryPoint、BaseMemoryLib、MemoryAllocationLib、UefiBootServicesTableLib、
  UefiLib、DebugLib、IoLib;`[Protocols]`:`gEfiPciIoProtocolGuid ## BY_START`;
- `[BuildOptions]`:BigOprom 同款 `MSFT:*_*_*_CC_FLAGS = /utf-8 /w`(C 源里有中文注释)。

> INF 必须**纯 ASCII**——之前踩过:含中文/em-dash 会 `error 0004: File read failure`。

### 4.3 移植 `Ch366Spi.c`(最关键的一步)

不照抄 BigOprom 的 `0x00/0x02`,而是**逐条移植 `CH364PB2.asm`**(已在 SST25VF080B 实机验证过):

```
片选进入:  SPICR = (in & 0x20) ^ 0x80        ; bit7=1:读 SPIDR 后自动起下一字节
           GPOR  = (in & 0x39)              ; 保存为位操作基值 mSpiBase
片选退出:  SPICR = ((in & 0x20) | 0x84) ^ 0x80
           GPOR  = (in & 0x39) | 0x84
发 1 字节(MSB 先):
           out GPOR = (数据bit7) | mSpiBase | 0x40 (SDX 输出)
           out GPOR = 上值 | 0x02             ; SCL 高(上升沿锁存)
           循环 8 位 → out GPOR = 最后值 & 0x3D
快通道读(命令 0x03 + 24 位地址 发完后):
           读一次 SPIDR(丢弃,启动传输) → 读 SPICR
           bit5=0(31.3MHz): 连续 in SPIDR
           bit5=1(15.6MHz): 每字节先等 bit4(忙)清零再 in SPIDR
```

接口:`Ch366SpiSetIoBase(UINT16)` + `Ch366SpiFlashRead(UINT32 Address, UINT8 *Buffer, UINT32 Length)`。
`0x03` 标准读(无 dummy byte),地址大端 3 字节,片选内地址自增。
读 425KB 由 loader 按 **32KB/块** 循环调用(每块重新发 `0x03`+地址,同 DOS 工具读 32KB 块的做法)。

### 4.4 编写 `MainOprom.c`

Driver Binding 三件套照 BigOprom(Supported 读 VID/DID;Start 读 BAR0 + 使能 + `Ch366SpiSetIoBase`),
新写核心 `LoadAndRunMario(ParentImageHandle)`:

1. `Ch366SpiFlashRead(0x8000, &Header, 16)` → `CompareMem(Header.Magic,"MRM1",4)` 不符就报
   `no Mario payload at 0x8000 (magic=..)`;
2. `Header.Size` 范围检查(0 或 > `MARIO_MAX_PAYLOAD` → `bad payload size`);
3. `AllocatePool(Header.Size)`;循环 `Chunk = min(32KB, 剩余)` 从 `0x8010+Offset` 读进 `Image + Offset`;
4. 校验 `Image[0]=='M' && Image[1]=='Z'`(PE 文件);
5. `gST->ConIn == NULL` → 报 `no console input (ConIn)` 并放弃(游戏直接解引用 `gST->ConIn`);
6. `gBS->LoadImage(FALSE, ParentImageHandle, NULL, Image, Header.Size, &ChildHandle)`;
7. `gBS->SetWatchdogTimer(0,0,0,NULL)` 关看门狗(游戏循环无时限,否则 5 分钟被固件复位)→
   `gBS->StartImage(ChildHandle, NULL, NULL)`;返回后恢复 `SetWatchdogTimer(300,0,0,NULL)`;
8. `FreePool(Image)`,`Start()` 返回。

运行期间打印(经 ConOut):
```
BigOprom_Mario: CH366 at I/O base 0xC000
BigOprom_Mario: payload 425120 bytes, reading from flash ...
BigOprom_Mario: starting Mario, ESC exits ...
(游戏)  === Enhanced Super Mario Bros. - UEFI ===
BigOprom_Mario: Mario exited (Success).
```

### 4.5 `ComponentName.c` / `Common.c`

照 BigOprom 改名(驱动名 `BigOprom_Mario Option Rom`);`Common.c` 只剩 `Delayms()`。

### 4.6 把 Mario 源码并入本工程

- 原 `AppPkg\Applications\UEFI_SuperMario_MVer-main\` 整体移入 `BigOprom_Mario\Mario\`(23 个文件,未改源码);
- `AppPkg.dsc` 的 `[Components]`:
  - 新增 `AppPkg/Applications/BigOprom_Mario/BigOprom_Mario.inf`(紧挨 BigOprom 那行);
  - 原 `AppPkg/Applications/UEFI_SuperMario_MVer-main/SmbUefi.inf` 改为
    `AppPkg/Applications/BigOprom_Mario/Mario/SmbUefi.inf`。
- 游戏是普通 UEFI 应用(`UEFI_APPLICATION`),`SmbUefi.inf` 原样不动(其 `ShellLib`/`FileHandleLib` 列表无碍,
  代码里没调用 Shell)。

### 4.7 构建脚本 `build_bigoprom_mario.bat`(三步一键)

```bat
cd /d E:\UEFI\UEFIWorkspace
set WORKSPACE=%CD%
set EDK_TOOLS_PATH=%CD%\edk2\BaseTools
set CONF_PATH=%CD%\edk2\Conf
set PACKAGES_PATH=%CD%\edk2;%CD%\edk2-libc
set NASM_PREFIX=E:\UEFI\NASM\
set IASL_PREFIX=E:\UEFI\ASL\
call "D:\VS2019\VC\Auxiliary\Build\vcvars64.bat" > NUL 2>&1
call edk2\edksetup.bat > NUL 2>&1

REM [1/3] loader
call build -p edk2-libc\AppPkg\AppPkg.dsc -m edk2-libc\AppPkg\Applications\BigOprom_Mario\BigOprom_Mario.inf -a X64 -t VS2019 -b DEBUG
REM [2/3] Mario 载荷
call build -p edk2-libc\AppPkg\AppPkg.dsc -m edk2-libc\AppPkg\Applications\BigOprom_Mario\Mario\SmbUefi.inf -a X64 -t VS2019 -b DEBUG
REM [3/3] 拼 1MB 镜像
cd /d ...\BigOprom_Mario\tools
python MakeFlash_Mario.py --out OPmario.bin
```

两个工具链要点(都踩过):
- **必须 `call build`**:`build` 实际是 `BaseTools\BinWrappers\WindowsLike\build.bat`,批处理里不 call 则控制权转移,
  脚本在第一条 build 之后就结束(第二条 build 与 `BUILD_RESULT` 都不会执行);
- **`build -m` 一次只能一个模块**(BaseTools 里是单值选项 `SingleCheckCallback`),所以要分两条 `call build -m`。

结尾打印:`BUILD_RESULT_LOADER=0 BUILD_RESULT_MARIO=0 BUILD_RESULT_IMAGE=0`。

### 4.8 `tools\MakeFlash_Mario.py`

- 缺省在 `Build\` 下自动找最新 `BigOprom_Mario.rom` 与 `SmbUefi.efi`,也可 `--rom/--payload/--out` 指定;
- 校验:rom ≤ 32KB、载荷非空且以 `MZ` 开头、载荷放得进 1MB(`0x8010` 起共 992KB);
- 写 1MB 全 `0xFF` 缓冲:`[0:len(rom)]`、`[0x8000:0x8010] = b"MRM1" + <I size + 8×0`、
  `[0x8010:...] = payload`,输出缺省 `OPmario.bin`。

### 4.9 编译 / 组装结果(实测)

| 产物 | 大小 | 位置 |
|---|---|---|
| `BigOprom_Mario.efi` | 12928 B | `Build\EmulatorX64\DEBUG_VS2019\X64\` |
| `BigOprom_Mario.rom` | **6656 B (6.5KB)** ≤ 32KB 窗口 | `Build\EmulatorX64\DEBUG_VS2019\X64\` |
| `SmbUefi.efi` | **425120 B** | `Build\EmulatorX64\DEBUG_VS2019\X64\` |
| `OPmario.bin` | 1048576 B (1MB) | `tools\OPmario.bin` |

镜像布局实测:`[0x00000-0x019FF] rom`、`[0x08000-0x0800F] header`、`[0x08010-0x6FCAF] payload`,
镜像内 `55AA`+PCIR(VID 1C00 / DID 4349)、`MRM1`+size=425120、`MZ` 逐项校验通过。

> 手工等价命令前先 `call "D:\VS2019\VC\Auxiliary\Build\vcvars64.bat"` + `mybuild.bat` + `call edk2\edksetup.bat`。
> 输出目录是 `Build\EmulatorX64\...`(AppPkg.dsc 的平台名),不是 `Build\AppPkg\`。

### 4.10 烧写(FreeDOS + SST25VF080B 1MB)

把 `CH364PB2.COM`(3370 B)与 `OPmario.bin` 拷到 U 盘:

```
CH364PB2 OPmario.bin
```

应看到:

```
Flash ID = BF 8E  SST25VF080B (1MB), write: AAI-Word 0xAD
Data length = 00100000
Erasing ................
Writing  ................
Verifying................
* OK! written & verified
```

### 4.11 上机

1. `UP32K#` 跳线置**高**(选第一套 32KB 主程序 0x00000-0x07FFF);
2. 插卡开机 → BIOS 加载 option ROM → 驱动 Start();
3. 屏幕依次出现第 4.4 节的 4 行提示 → 进入 `=== Enhanced Super Mario Bros. - UEFI ===` 游戏;
4. ESC 退出 → `BigOprom_Mario: Mario exited (Success).` → 引导继续。

---

## 5. 关键代码逻辑

### 5.1 两段式加载的内存/看门狗处理

```
AllocatePool(425120) ──► 读满 32KB×13 块 ──► LoadImage(内部再分配镜像页, 复制段+重定位)
   ──► StartImage(游戏跑; 看门狗已关) ──► 返回 ──► 恢复看门狗 300s ──► FreePool(镜像源缓冲)
```

- 游戏自身**没有**看门狗处理 → loader 在 `StartImage` 前 `SetWatchdogTimer(0,0,0,NULL)`,退出后恢复;
- 游戏直接解引用 `gST->ConIn` → loader 提前判空;
- 游戏只在 `InitGop` 里 `LocateProtocol(GOP)` 并 `SetMode`/`Blt`,不依赖 Shell。

### 5.2 SPI 为什么能读 415KB 还快

命令+地址只有 4 字节走 GPOR 位操作;415KB 数据全走 CH366 硬件 SPI 引擎(SPIDR),
31.3MHz 下按 32KB 块循环读,整块 415KB 只需零点几秒;若全位操作会慢一个数量级(BigOprom 读 80KB 是秒级)。

---

## 6. 遇到的问题与解决

| 问题 | 原因 | 解决 |
|---|---|---|
| `LNK1104: 无法打开文件 SmbUefi.dll` | 旧 `WinHost.exe`(12月9日残留模拟器)映射着旧 DLL | 结束该进程后重新链接 |
| 批处理里第二条 `build` 不执行、`BUILD_RESULT` 不打印 | `build` 是 `build.bat` wrapper,不 `call` 会转移控制权 | 写 `call build ...` |
| `build -m A.inf -m B.inf` 只编一个 | `-m` 是单值选项 | 分两条 `call build -m` |
| `SmbUefi.efi` 从 425152 变 425120 B | 源码移到 `Mario\` 后 PDB 调试路径字符串变短 | 正常;镜像头 size 由脚本按实际写入 |
| BigOprom 的 `Ch366Spi.c` 在实机可能不通 | 照手册用 GPOR=0x00/GPIR=0x02 | 本工程改用实机验证的 0xE8/0xFD/0xFE |
| INF 报 `error 0004: File read failure` | INF 里写了中文/em-dash | INF 保持纯 ASCII |
| NASM 汇编输出失败 | 中文路径 `pcie拓展卡` | 在 ASCII 临时目录汇编再拷回 |
| 游戏 5 分钟被复位(预防) | 固件看门狗默认 300s | `StartImage` 前关、退出后恢复 |
| `.bat` 保持 CRLF | 编辑器写 LF 的脚本在 cmd 下易出怪问题 | 统一 CRLF |

---

## 7. 与 BigOprom 的差异

| 项 | BigOprom | BigOprom_Mario |
|---|---|---|
| Flash 容量 | 128KB (SST25VF010A) | 1MB (SST25VF080B) |
| 0x8000 起放什么 | 80KB BMP 图片 | 16B 载荷头 + 425KB `SmbUefi.efi` |
| SPI 读法 | GPOR 0x00/GPIR 0x02 位操作(手册偏移,实机可疑) | GPOR **0xE8** 位操作 + **SPIDR(0xFE)/SPICR(0xFD)** 快通道 |
| 阶段 2 执行 | 主程序自己解码 BMP 并 `Blt` | `LoadImage` + `StartImage` 跑真正的 UEFI 应用 |
| 看门狗 | 不涉及 | 游戏期间关闭、退出后恢复 5 分钟 |
| 工程组织 | `BigOprom\` 单模块 | `BigOprom_Mario\`(loader + `Mario\` 游戏源码两个模块,一脚本构建) |

---

## 8. 常见问题排查

| 现象 | 可能原因 / 处理 |
|---|---|
| 完全没有 `BigOprom_Mario:` 输出 | option ROM 没被加载:查 `UP32K#` 是否高、是否烧的 1MB 镜像、Flash 头 0x55AA/PCIR 是否在 0x0 |
| `no Mario payload at 0x8000 (magic=ff ff ff ff)` | 载荷没烧进去 / 烧错镜像:确认是 `MakeFlash_Mario.py` 生成的 1MB 镜像 |
| 读出的载荷不是 `MZ` / `LoadImage failed` | 读到的内容不对:确认 Flash 是 SST25VF080B、SPI 读正常(可用 `CH364PB2 .0` 读回 64KB 检查) |
| `no console input (ConIn)` | 加载时机太早、控制台未就绪(该平台 option ROM 加载早于控制台初始化) |
| 游戏进不去/黑屏 | 该平台 `Start()` 时 GOP 未就绪(与 BigOprom 相同风险点),看是否打印了 `GOP: WxH` 行 |
| 烧写报容量/写不进 | 确认芯片是 080B(打印 `BF 8E`),且用 `CH364PB2.COM`(不是原版 `CH364PGM.COM`) |

---

## 9. 扩展:换游戏 / 多游戏

- **换一个游戏(零改动)**:`python MakeFlash_Mario.py --payload <其它.efi> --out OPmario.bin` 重新拼镜像再烧,
  loader 一行不用改(它只认 `MRM1`+长度,不关心载荷是哪个 EFI)。
- **多游戏菜单(思路,未实现)**:把 0x8000 的单头换成索引表(名称+偏移+大小),
  loader 读表后在 `ConOut` 打文本选单、`ConIn` 上下键选择,再读对应载荷启动。
  容量:1MB − 32KB rom − 表 ≈ 990KB,马里奥 415KB → **最多放 2 个**(3 个约 1245KB 放不下)。

---

## 10. 关键路径速查

```
工程目录 : E:\UEFI\UEFIWorkspace\edk2-libc\AppPkg\Applications\BigOprom_Mario\
一键构建 : build_bigoprom_mario.bat   (loader → Mario → OPmario.bin)
loader   : BigOprom_Mario.inf / MainOprom.c / Ch366Spi.c,h / Common.c,h / ComponentName.c
游戏源码 : Mario\SmbUefi.inf, main.c, smb_code.c, smb_data.c, ...
镜像脚本 : tools\MakeFlash_Mario.py
镜像产物 : tools\OPmario.bin   (1MB)
rom 产物 : Build\EmulatorX64\DEBUG_VS2019\X64\BigOprom_Mario.rom   (6656 B)
efi 产物 : Build\EmulatorX64\DEBUG_VS2019\X64\SmbUefi.efi          (425120 B)
DSC 注册 : edk2-libc\AppPkg\AppPkg.dsc  [Components]
           AppPkg/Applications/BigOprom_Mario/BigOprom_Mario.inf
           AppPkg/Applications/BigOprom_Mario/Mario/SmbUefi.inf
关键常量 : FLASH_PAYLOAD_OFFSET=0x8000, FLASH_READ_CHUNK=0x8000, MARIO_MAGIC="MRM1"
           VID=0x1C00, DID=0x4349;  GPOR=0xE8, SPICR=0xFD, SPIDR=0xFE
烧写工具 : E:\UEFI\pcie拓展卡\CH366PGM\FLASH\CH364PB2.COM   (CH364PB2 OPmario.bin)
```
