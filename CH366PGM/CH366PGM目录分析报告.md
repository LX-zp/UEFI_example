# CH366PGM 目录分析报告

> 分析对象：`E:\UEFI\pcie拓展卡\CH366PGM\`（共 2 个子目录、5 个文件）
> 参考：`..\CH362BRM\BRM\BRM_LIB.ASM`（库 API 文档）、`BRM_LIB.INC`（结构与内存布局）、`CH362BRM.ZIP`
> 方法：静态分析（十六进制/PE/RAR 头解析、GBK 源码转码、汇编逐段阅读）。**未实际编译、未上机运行。**
> 相关：`..\CH366扩展卡分析与项目清单.md`（硬件原理图分析）

---

## 0. 结论摘要

1. 这是 WCH 官方的 **CH366/CH367/CH368 Boot ROM「V4.0 单芯片演示版」完整一套**：源码 + 编译产物 + 演示图 + 烧写工具。
2. `CH366DM.ASM` 是唯一有设计价值的文件——一个 **32KB 的 PCIe option ROM 图形界面程序**，演示了压缩打包、字库裁剪、仿 Windows GUI 控件、FAT 解析、BMP 解码、**Flash 在线读取**、**PCIe 配置空间改写**等 20 项能力。
3. `CH366DM.64K` 只有 61,031 字节，结构是 **32KB 主程序 + 28,263 字节 WZip 压缩图**，正好印证源码注释；ROM 头校验通过（VID=1C00、DID=5031、长度 40H=32KB）。
4. `CH364PGM.EXE` **不是普通程序，是 WinRAR 自解压包**；内部含 `CH36PGM.exe`(64KB) + `CH364PGM.sys`(驱动) + `CH364PGMDLL.dll`。
5. **本目录不自洽**：源码编译缺 `BRM_LIB.ASM / BRM10ASC.ZF / CH366DM.ZF`（在 `..\CH362BRM\`），烧写器需先解自解压包。
6. 最有复用价值的是两点：`BOOT_ROM_INIT` 的**「拨码开关 + Ctrl 双保险跳过加载」救援机制**，和 `MENU_SEL5` 的**「32KB 主程序 + 后 32KB Flash 数据区动态读取」范例**——后者正是大资源突破 32KB 窗口限制的正规做法。

---

## 1. 目录清单

```
CH366PGM/
├─ DEMO/
│   ├─ CH366DM.ASM    94,707 B   2,028 行  GBK 编码  汇编源码（TASM 3.0）
│   ├─ CH366DM.64K    61,031 B   ROM 镜像（32KB 程序 + 28,263B 压缩图）
│   └─ CH366DM.BMP   277,078 B   600×460 8bpp 演示图片（伪造的 Win2000 桌面）
└─ FLASH/
    ├─ CH364PGM.EXE  152,496 B   WinRAR 自解压包（内含烧写器 + 驱动 + DLL）
    └─ CH364PGM.COM    2,231 B   DOS 时代 2KB 小 .COM 编程器（载荷已压缩）
```

ZIP 校验：`CH366PGM.ZIP`（199,129 B）内容与本目录完全一致，无遗漏文件。

---

## 2. `DEMO/CH366DM.ASM` — 源码分析

### 2.1 ROM 头参数（L26–43）

| 常量 | 值 | 说明 |
|---|---|---|
| `CONST_VENDOR_ID` | `1C00H` | WCH 厂商 ID（改成 `0000H` 后 Windows 不提示新硬件） |
| `CONST_DEVICE_ID` | `5031H` | 设备 ID |
| `CONST_CLASS_ID / SID` | `01H / 80H` | 主类=存储控制器，子类=其它 |
| `CONST_THIS_SIG` | `'omeD'` | ROM 标识串（反写的 "Demo"） |
| `CONST_THIS_VER` | `40H` | 版本 4.0 |
| `CONST_THIS_INF` | `'This is a Demo !'` | ROM 信息串 |
| `CONST_CHIP_NAME` | `366H` | 目标芯片 CH366 |
| `WINDOWS_WIDTH` | `30H`(48) | 主窗口宽度（列） |
| `MAX_WIN_WIDTH` | `3CH`(60) | 最宽窗口（列） |

### 2.2 三段式内存模型（L45–66、L73–111）

```asm
SYSTEM_SEG    ; 不可压缩：ROM 头 + 初始化代码（必须在解压前可执行）
COMPRESS_SEG  ; 可压缩：应用程序主体（菜单、GUI、FAT、BMP…）
BUFFER_SEG    ; 压缩段也不驻留：字库 + 4KB 通用缓冲 + 逻辑盘信息缓冲
```

压缩描述表（L76–84）：

```asm
$Zip$ , 00H
DW  OFFSET COMPRESS_START                     ; 压缩数据起始偏移
ROM_ZIP_TABLE:
  ZIP_DATA_RECORD <COMPRESS_START, COMPRESS_END, COMPRESS_START, 80H, 0C0H>  ; 程序主体
  ZIP_DATA_RECORD <ZIP_ASC_START,  ZIP_ASC_END,  CONST_ASC_FONT, 78H, 40H>   ; 英文字库 → 8C00:0100
  ZIP_DATA_RECORD <ZIP_HZ_START,   ZIP_HZ_END,   CONST_HZ_FONT,  78H, 40H>   ; 汉字库   → 8C00:0800
DW 0FFFFH                                     ; 表结束标志
```

`ZIP_DATA_RECORD` 结构（见 `BRM_LIB.INC`）：起始偏移 / 终止偏移 / 输出偏移 / 输出段校正值 / 属性位。

**运行期内存布局**（`BRM_LIB.INC` 定义，占用 640KB 常规内存顶部 144KB，正好止于显存 `0xA0000`）：

| 区域 | 大小 | 实际范围 | 内容 |
|---|---|---|---|
| `RAM_IMAGE` | 48KB | `9400:0000 – 9FFF` | ROM 解压后的镜像（32KB 膨胀为 48KB） |
| `STACK` | 32KB | `8C00:0000 – 93FF` | 高端堆栈；低端放字库（ASC @ `0100H`，HZ @ `0800H`） |
| `BUFFER` | 64KB | `7C00:0000 – 8BFF` | 综合缓冲区 `_THIS_BUF_SEG`（BMP 解压等工作区） |

> 注：`BRM_LIB.INC` 里这段表格的地址写成了 `9400H- BFFFH` / `8C00H-7FFFH` / `7C00H-FFFFH`，是笔误。按段:偏移换算得到上表，且 `48+32+64=144KB` 与 `0xA0000-0x24000=0x7C000` 自洽。

### 2.3 运行阶段时序

```
上电 POST
 └─ BIOS 枚举 PCIe → 发现 CH366（class 01/80，ROM 长度 40H=32KB）
     └─ BIOS 映射 Flash 前 32KB 到 C000:0000 并 call 入口（55 AA … E9）
         └─ ① BOOT_ROM_INIT  ← SYSTEM_SEG，未压缩，裸跑
              ├─ 读 GPI1/DIN 引脚：有人按键吗？
              ├─ _INIT_ROM：挂 INT19 钩子，返回初始化方式 DL=0/1/2/3
              └─ RETF 交还 BIOS
         └─ BIOS 继续 POST → 引导 OS 前触发 INT19
              └─ ② 库的 _ROM_INT19
                   ├─ 32KB 压缩段解压到 9400:0000
                   ├─ 字库解压到 8C00:0100 / 8C00:0800
                   └─ 跳 ③ MAIN_ENTRY
                         ├─ 插件 + ROM ID + 初始化 4 个库变量
                         ├─ _ENTER_GRAPH 进 640×480 256 色图形模式
                         └─ 仿 Windows 菜单循环（demo 本体）
                         └─ 退出时 RET → 库返回 INT19 → BIOS 继续引导 OS
```

**关键点**：32KB 窗口里裸跑的是"引导壳 + 解压器"，真正的应用程序（菜单 GUI）在内存展开后才执行。

### 2.4 启动阶段 `BOOT_ROM_INIT`（L122–205）

| 步骤 | 代码 | 作用 |
|---|---|---|
| 1 | `MOV DX,00FFH` | DL=0FFH → 让库**自动探测**初始化方式（注释里被注掉的 `DX=0003H` 是强制用 3 号方式） |
| 2 | `INT 1AH / AX=0B109H / DI=PC_BASE_ADDR0` → `MOV DX,CX` | 取 PCI 卡 I/O 基址（WCH 私有 BIOS 服务，等价 `_INIT_IO_ADDR`） |
| 3 | `IN AL,DX`（port = base\|`02H` = **CH366_GPIR**）→ 测 bit1 | bit1 对应 **GPI1/DIN** 即板上 SW1 拨码。**高=没按键 / 低=有人按键** |
| 4 | 低电平 → 打印 `Press Ctrl to skip BootROM` → 查 `DS:[0417H]` bit2（BIOS 键盘标志区 Ctrl 位） | 真按住 Ctrl → `POPA/POP BX/DX/RETF` **直接放弃加载** |
| 5 | `_INIT_ROM(BX=_ROM_INT19)` | 装 INT19 钩子；出口 DL = 实际初始化方式 |
| 6 | `INT 10H AH=0EH` 打印 `ROM init-mode N#` | 文本模式诊断输出（此时还没进图形模式，只能用 BIOS） |

**第 3–4 步是本 demo 最实用的设计：拨码开关 + Ctrl 双保险。**
刷固件刷坏、BIOS 一加载就死机时，可在 POST 阶段按住 Ctrl 跳过这块卡的 ROM，进系统重刷。源码注释（L127–129）明说了这个目的，并建议正式产品可以去掉该段。

被注释掉的两段示例（L156–184、L165–184）演示了「**解压之前**」能用的能力：

```asm
CALL _CH363X_I2C7_BYTE_W   ; 解压前读写 24C02（AL=数据, BX=地址）
CALL _CH363X_I2C7_BYTE_R
CALL _CH364X_FLASH_READ    ; 解压前直接从 Flash 读数据块（EBX=起始, SI=长度, ES:DI=缓冲）
```

### 2.5 `MAIN_ENTRY` 准备动作（L496–526）

```asm
MOV _WIN_LAST_TITLE,  OFFSET STR_TITLE       ; 必须：窗口标题
MOV _WIN_LAST_WIDTH,  WINDOWS_WIDTH          ; 必须：窗口宽度 48 列
MOV _BUTTON_CONFIRM,  OFFSET STR_CONFIRM     ; 必须：缺省"确定"按钮
MOV _DISK_INF_BUF,    OFFSET DISK_INFORM_BUF ; 必须：逻辑盘信息缓冲

CALL _INIT_PLUG_IN     ; 可选：检查硬盘上的"插件"（在线升级补丁机制），有效则调用
CALL _INIT_ROM_ID      ; 可选：生成 ROM ID（一卡一号防盗版）
MOV  THIS_ROM_ID,EAX
; 显示 "Show ROM ID 1 seconds: <16位十六进制>" → _DO_DELAY(1000ms)
CALL _ENTER_GRAPH      ; 进图形模式，之后所有输出都是自己画像素
```

那 4 个库变量是**硬性契约**——不初始化，`_PUT_WINDOWS` / `_PUT_MESSAGE` / `_ANALYZE_HD` 全会跑飞。

### 2.6 主菜单与六项功能

主循环 `SHOW_MENU`（L528）：

```asm
MOV AL,48 ; MOV BX,STR_TITLE ; MOV DX,0816H   ; 窗口占第 8~22 行
CALL _PUT_WINDOWS
MOV BP,04H                                     ; 初始焦点落在"退出"
CALL _PUT_MENU     ; 出口 AL=选中项, AH=按键(00=回车确认 / 80=ESC)
```

| 项 | 标题 | 功能 | 核心数据源 |
|---|---|---|---|
| 0 | 显示硬盘上的 `C:\DEMO_PIC.BMP` | 读盘 → 解码 256 色 BMP 全屏显示 → 5.5 秒/按键后恢复 | 硬盘 + `_READ_HD_FILE` |
| 1 | 保存 EDIT_BOX 内容到 `C:\EDIT_BOX.TXT` | 输密码 → 把参数页编辑框内容写成文件 | 硬盘 FAT 写 |
| 2 | 分析第一物理硬盘并显示信息 | 表格显示 盘符/FAT类型/容量/剩余 + 可引导复选框 | 直接读 MBR/BPB |
| 3 | 在仿 WINDOWS 界面中设定参数 | 4 种 GUI 控件演示 | 纯本地 |
| 4 | 退出（或按 ESC 查看芯片说明） | 确认 → 再问"返回/重启/关机" | `_REBOOT_SYSTEM` / `_POWER_OFF` |
| 5 | 显示 FlashROM 后 32KB 压缩过的 BMP 图片 | 从 Flash `0x8000` 读 32KB，边解压边画 | **CH366 Flash 直接读** |

> 注：源码注释写"以下供 5 个菜单项"是**过期注释**，实际 `STR_MENU_LEN = 06H` 共 6 项。

#### 功能 0：显示硬盘 BMP（L595–608）

```asm
MOV  SI,OFFSET NAME_PICTURE   ; "C:\DEMO_PIC.BMP"
MOV  BX,1000H / MOV ES,BX     ; 缓冲区 1000:0000
MOV  BX,0000H
MOV  ECX,00078000H            ; 上限 480KB
CALL _READ_HD_FILE            ; 支持跨段、>64KB 文件
MOV  DI,OFFSET BUFFER         ; 调色板备份缓冲（必须 300H 字节）
CALL _PUT_PICTURE             ; 支持裸 BMP 或 WZip 压缩 BMP
MOV  AH,64H / CALL _GET_KEY   ; 64H×55ms ≈ 5.5 秒超时（或任意键）
CALL _PUT_PIC_PALETT          ; 恢复调色板 + 清屏
```

⚠️ **依赖硬盘上存在 `C:\DEMO_PIC.BMP`**。仓库里的 `CH366DM.BMP` 就是素材，拷到 `C:\DEMO_PIC.BMP` 才能看到效果；否则 `_READ_HD_FILE` 失败，而代码未检查返回值，只会闪一下。

#### 功能 2：分析硬盘（`ANALYZE_HD`，L299–383）——技术含量最高

```
_PUT_WINDOWS(宽度60, "分析第一物理硬盘…", 行7~23)
_PUT_STRING("分析硬盘 ...", 第15行居中)
_ANALYZE_HD(CX=0)              ; CX≤1 → 单引导；结果写进 16 条 LOGIC_DISK_PARA
_PUT_WINDOWS(AL=0)             ; 恢复窗口
_PUT_STRING(表头, 第9行居中)    ; "引导 分区 文件系统 容量(MB) 剩余(MB)"
_PUT_STRING(按键提示, 第19行居中)
循环 CL = 0 .. _DISK_TOTAL-1：
    _COPY_STRING(STR_HD_STYLE → BUFFER)        ; 模板 '      &:    &        $6        $6'
    _EMBED_STRING(盘符)                        ; 在 '&' 处嵌入
    _SELECT_ITEM(STR_HD_FAT, FAT_CODE)         ; ???/FAT12/FAT16/FAT32/NTFS
    EAX = LOGIC_LENGTH >> 11 → _DATA_STRING    ; 扇区→MB（1MB=2048 扇区）
    EAX = LOGIC_FREE   >> 11 → _DATA_STRING
    _PUT_CHECK_BOX(可引导标志, 第 11+CL 行)     ; 每条盘一个复选框
    按键：ESC 退出 / 回车保存 / UP 回退 / 其余下一个
最后 _PUT_BUTTON("返回"/"取消", 第21行)
```

**字符串模板机制**（库的精髓，极省 ROM）：

| 函数 | 定位符 | 作用 |
|---|---|---|
| `_EMBED_STRING` | `&` | 在标记处嵌入子串（盘符、FAT 类型） |
| `_DATA_STRING` | `$N` | 在标记处输出 N 位十进制数，自动去前导零 |
| `_SELECT_ITEM` | — | 从"首字节=项数 + 若干 00 结尾串"的选项表取第 N 项 |

所以一整行表格 = 一个模板串 + 三次填充。容量换算 `>> 11` 正确（512B 扇区 × 2048 = 1MB）。

#### 功能 3：仿 Windows 参数设置（`SET_PARAMETER`，L386–493）

窗口占第 5~26 行、48 列宽，含一个分组暗线框（`_PUT_GROUP`，第 7~11 行）。

Tab 链是**手写的**，靠 `CH` 传焦点：`CH=00H`（非焦点，只显示）→ 走完一轮 → `CH=80H`（置焦点）。所有控件的 AL **bit7 = 焦点标志**。

| 控件 | AL 编码 | 内容 | 交互 |
|---|---|---|---|
| `_PUT_LIST_BOX` #1 | bit6-0=原选项，bit7=焦点 | 作者姓/名/生日/PCIE芯片 → 敝人姓W / 简称WCH / 保密 / CH366 | 空格或 PgUp/PgDn 改，TAB 下一个 |
| `_OUT_RADIO_BOX` | **低6-0**=0禁止/非0选中，**bit7**=0有效/1灰化 | 显示在上项旁边 | 只显示 |
| `_PUT_LIST_BOX` #2 | 同上 | First / 第2项 / 第3项 / 第4项 / 第5项 | 同 #1 |
| `_PUT_CHECK_BOX` | 0=禁止 1=使能，bit7=焦点 | "这是一个Check_Box样例" | 空格切换，DOWN/UP 移动 |
| `_PUT_EDIT_BOX` | bit6-0=长度(10)，bit7=焦点，`CX=7E20H`=允许 20H–7EH 全部可打印字符 | 初值 `' English !'` | 回车后 `_STRING_DECIMAL` 当十进制解析，`_SHOW_DATA` 显示数值 |
| `_PUT_BUTTON` | `AL=CH` 焦点 | `STR_YES_NO` 首字节 `02H` = 焦点0 / 共2个按钮 | |

**一个巧思**（L411–418）：当第 4 项（PCIE芯片）被选中时，把单选框 AL 置 `80H`（**灰化**）而非 `01H`；选其他项时置 `01H`。语义是"这一项没有'禁止'的含义，所以把单选标记画成 disabled 状态"。

按键返回约定统一：`AH = 00H` 回车、`80H` ESC、`02H` TAB、`01H` DOWN、`0FFH` UP。整个 demo 就靠这 5 个值驱动状态机。

#### 功能 1：保存文件（`SAVE_FILE`，L692–731）

```asm
_PUT_STRING("请输入密码(任意): ", 第13行, DL=88H)   ; 8 = 附加 8 字符位对中
_HIDE_INPUT(AL=8, BX=BUFFER)                        ; 隐藏回显输入
_PUT_MESSAGE(0x80, "密码正确,您太聪明了!")           ; 尾字节 0FFH = 用缺省"确定"
_PUT_WINDOWS(AL=0)                                  ; 恢复窗口（清屏 + 沿用上次参数）
_PUT_STRING("正在保存") / _DO_DELAY(1000)
_STRING_LENGTH(EDIT_BOX_BUF) → ECX
_WRITE_HD_FILE(EDX=0 → 库自动生成时间戳)
JC → 静默返回
_PUT_MESSAGE("文件已经保存")
```

注意 `_WRITE_HD_FILE` 文档：**长度传 0 即删除该文件**。所以把编辑框清空再保存 = 删掉 `C:\EDIT_BOX.TXT`。

#### 功能 4：退出（L621–646）

```asm
_PUT_MESSAGE(AL=0xC0, "您真的想退出本程序吗?")   ; bit7 保留屏幕 + bit6 允许 ESC
  非确认 → 回菜单
_PUT_MESSAGE(AL=0x00, "如何退出?")               ; 先清屏
  STR_SHUTDOWN 首字节 03H → 3 个按钮（返回 / 重启 / 关机）
_QUIT_GRAPH                       ; 退出图形模式
  AL==1 → _REBOOT_SYSTEM
  AL==2 → _POWER_OFF
  否则  → RET 回库 → BIOS 继续引导操作系统
```

`_POWER_OFF` 是纯软件关机（APM/ACPI 端口），POST 阶段能否真关掉取决于主板，多数会挂住。**这是全 demo 唯一有风险的操作。**

#### 功能 5：从 Flash 后 32KB 取图（`MENU_SEL5`，L666–685）——**最该学的一段**

```asm
ES = 6000H, DI = 0000H          ; 目标 6000:0000
EBX = 00008000H                 ; Flash 起始地址 → 跳过前 32KB 主程序
SI  = 8000H                     ; 长度 32KB
CALL _CH364_FLASH_READ          ; Flash → 内存
JNZ FLASH_READ_ERR              ; 失败（可能被完全锁定）
ES:BX = 6000:0000
CALL _PUT_PICTURE               ; 库自动识别 WZip 压缩流，边解压边画
```

这就是「32KB 主程序 + 32KB 数据区」的官方范例：**BIOS 只自动加载前 32KB，后 32KB 由程序自己用 `_CH364_FLASH_READ` 取回**。原图 277,078 B → 压缩 28,263 B，正好塞进后 32KB。

### 2.7 说明页 + 两个隐藏功能（L540–591）

按**任何非确认键**（含 ESC）不退出，而是进"芯片自述页"，显示 `STR_SELF` 那段文本，其中第 4 行：

```
当前CH366设定:INT#=&,GPI1/DIN=&,SDA=&
```

三个 `&` 由代码实时填：

```asm
MOV DX,IO_BASE_ADDR
MOV DL,CH367_GPIR      ; 只保留基址高字节，低字节换成寄存器偏移 02H
IN  AL,DX              ; 读 CH366 的输入寄存器 GPIR
BT  CX,03H → '0'/'1'   ; bit3 = INT#
BT  CX,01H → '0'/'1'   ; bit1 = GPI1/DIN
BT  CX,00H → '0'/'1'   ; bit0 = SDA
```

**这是板上 SW1/SW2 拨码的实时状态显示**——拨动拨码再进这个页面能看到数字变化。

随后 `_GET_KEY(AH=0FFH)`（清空键盘缓冲后等待），只有两个键特殊：

| 键 | 动作 | 效果 |
|---|---|---|
| **TAB** (09H) | `_CH364_FLASH_LOCK(BL=0FFH)` | **完全锁定 Flash**，读写全禁，必须复位才解锁 → 弹出提示 |
| **回车** (0DH) | `_CH367_WR_CFG(BX=0, EAX=50310000H)` | **把配置空间偏移 0 的 VendorID 写成 0000H** → 进 Windows 不弹"发现新硬件" |

解释第二条：配置空间偏移 0 的 DWORD = `VendorID(低16位) | DeviceID(高16位)`。`EAX = CONST_DEVICE_ID SHL 10H` = `0x50310000`，因此只改 VID、保留 DID。**这是全 demo 唯一动 PCIe 配置空间的例子**，改完须重启才恢复（复位时重读 Flash 里的参数）。

两条都是**"不可逆到重启"**的操作，属于教学用危险按键。

### 2.8 填充数据（L735–2028）

约 1,290 行随机字节，作者注释写得很清楚：

> 「以下是无用的填充数据，实际应用中请去掉（否则程序较大时 ROM 溢出），这些填充数据没有任何意义，只是为了填满 32K 数据，便于检查 Flash-ROM 的完整性」

自己建工程时**必须删掉**。

### 2.9 编译依赖与构建链

依赖文件（**均不在本目录**，全部在 `..\CH362BRM\BRM\`）：

| 文件 | 用途 |
|---|---|
| `BRM_LIB.ASM` / `BRM_LIB.LIB` | Boot ROM 库（GUI、FAT、BMP、Flash、I2C） |
| `BRM10ASC.ZF` | 压缩后的英文字库（4,096 B） |
| `CH366DM.ZF` | 压缩后的中文字库，由 `HZ_LIB.EXE` 按本程序用到的汉字自动生成 |
| `HZ_LIB.EXE` | 从源码收集汉字 → 生成 `.ZF` 裁剪字库 |
| `BRM20MK.COM` | `.EXE` → 标准 ROM 格式 `.BIN`，带压缩 |
| `WZIP21.EXE` | WZip V2.1 压缩工具（BMP → `.ZB`） |

完整构建流程（源码 L1–24、L650–664 注释）：

```bat
:: 1. 生成裁剪字库
HZ_LIB   CH366DM.ASM            → CH366DM.ZF
:: 2. 汇编链接
TASM     CH366DM.ASM            → CH366DM.OBJ
TLINK    CH366DM.OBJ,,,BRM_LIB.LIB → CH366DM.EXE
:: 3. 转 ROM 格式 + 压缩
BRM20MK  CH366DM.EXE            → CH366DM.BIN      （32KB 主程序）
:: 4. 压缩图片
WZIP21   CH366DM.BMP            → CH366DM.ZB       （28,263 B）
:: 5. 拼接成最终镜像
COPY /Y  CH366DM.BIN /B + CH366DM.ZB /B  CH366DM.64K
:: 6. 烧写
CH364PGM CH366DM.64K
```

也可直接用批处理：`BRM CH366DM`。DOS 下模拟运行用 `CH362RUN.COM CH366DM.BIN`。

---

## 3. `DEMO/CH366DM.64K` — 镜像分析

**名字叫 64K，实际 61,031 字节**，两端都没填满：

| 区间 | 长度 | 内容 |
|---|---|---|
| `0x00000–0x07FFF` | 32,768 B | 主程序（= `CH366DM.BIN`，含 ROM 头） |
| `0x08000–0x0EE66` | **28,263 B** | WZIP21 压缩后的 BMP —— 与源码注释"压缩后为 28263 字节"完全一致 |

**ROM 头已解析校验通过**：

```
偏移 0x00: 55 AA          ; signature
偏移 0x02: 40             ; 长度 0x40 × 512 = 32KB
偏移 0x03: E9 31 01       ; jmp
偏移 0x1C: 'PCIR'         ; 扩展 ROM 数据结构
  vendor            = 0x1C00   ✓ 与 CONST_VENDOR_ID 一致
  device            = 0x5031   ✓ 与 CONST_DEVICE_ID 一致
  class/subclass    = 0x01 / 0x80
  image length      = 0x0040   （32KB）
  indicator         = 0x80     （末映像）
  max latency       = 0xFFFFF
```

镜像内可读明文串：`20110315`（编译日期）、`This is a Demo !`、`Boot ROM Module`、`HX.S058 2004.12`、`Copyright (C) W.ch`、`$BRM`。

第二半段（`0x8000` 起）开头为 `5A 21 56 3A 0D 36 04 00 …`，是 WZip 压缩流，非裸 BMP（因此搜不到 `BM` 签名）。

---

## 4. `DEMO/CH366DM.BMP` — 演示图

- 格式：**600×460，8bpp（256 色索引）**，277,078 B
- 内容：一张**伪造的 Windows 2000 桌面**——WCH 南京沁恒的广告图，地址栏 `http://wch.cn`，标题"用专业的 PCI 芯片，做一流的 PCI 板卡"，含 WSCRIPT.EXE / WJVIEW.EXE / WINVER.EXE / MS-Windows 2000 Professional 等图标
- 图上自带的说明文字："本图片为 256 色 宽=600 高=460"、"图片数据共 276KB 压缩后存放于 64KB 容量 Flash-ROM 的后 32KB 中"

用途：菜单第 0 项（作为 `C:\DEMO_PIC.BMP` 的素材）和第 5 项（压缩进 Flash 后 32KB 的展示内容）。原图 277,078 B → 28,263 B，压缩比约 10:1，是"32KB 窗口塞不下大资源"的活教材。

---

## 5. `FLASH/CH364PGM.EXE` — **WinRAR 自解压包**

| 属性 | 值 |
|---|---|
| 类型 | PE32 GUI（subsystem = 2），非控制台程序 |
| 段 | `.text` 0x14000 / `.data` 0x7000 / `.idata` 0x1000 / `.rsrc` 0x4000 |
| 导入库 | ADVAPI32 / KERNEL32 / COMCTL32 / COMDLG32 / GDI32 / SHELL32 / USER32 / OLE32 |
| SFX 特征 | 资源里含 `LICENSEDLG` `ASKNEXTVOL` `RENAMEDLG` `REPLACEFILEDLG` `STARTDLG` `WinRAR` `CRC` `msctls_progress32` |
| RAR 归档 | 偏移 `0x19200`，magic `Rar!\x1A\x07\x00`（**RAR4**） |

**归档内容**（解析 RAR 头得到，未解压）：

| 名称 | 压缩后 | 解压后 | 说明 |
|---|---|---|---|
| `CMT` | 137 | 142 | 归档注释（RAR LZ 压缩，需 unrar 才能读） |
| `CH36PGM.exe` | 21,925 | **65,536** | 真正的烧写器主体 |
| `CH364PGM.sys` | 5,880 | 11,962 | 内核态驱动（直接端口访问 CH366） |
| `CH364PGMDLL.dll` | 21,429 | 61,440 | 界面 / 逻辑层 |

所以 `CH364PGM.EXE` 只是个壳；要分析或使用烧写器，**必须先用 WinRAR / UnRAR 解开**拿到那三个文件。

> 本机当前只有 `tar.exe`，不能解 RAR。需要的话可用 WinRAR、7-Zip 或 Python `rarfile`。

---

## 6. `FLASH/CH364PGM.COM` — DOS 编程器（2KB）

- 结构：开头是自举搬运 `mov si,010Dh / mov di,7F00h / mov cx,di / rep movsb / push di / ret` → 把自己重定位到 `0x7F00` 执行
- 主体是压缩/加密载荷（单字节 XOR 暴力破解无效，属 LZ 类）
- 能辨认的明文帮助串：

```
Program ... CH364/... Flash-ROM, Copyright (C) W.ch ... 19xx-20xx
DOS/Win***ows 9x
.BIN ... file ... KB
```

即 **CH364/CH366 Flash-ROM 编程器的 DOS / Win9x 版**，接收 `.BIN` 文件烧写。功能上已被 EXE 取代，仅在纯 DOS 环境有意义。

---

## 7. 完整工具链与物理链路

```
CH366DM.ASM ──TASM/TLINK(BRM_LIB)──> .EXE ──BRM20MK──> 32KB .BIN
CH366DM.BMP ──WZIP21──> .ZB (28,263 B)
        └──── COPY /B 拼接 ────> CH366DM.64K
                                    │
                          CH36PGM.exe（解自解压包后）
                                    │ 经 CH364PGM.sys
                                    ▼
                        CH366 外挂 Flash（SST25VF010A 128KB）
                                    │ 上电复位，CH366 重读 Flash
                                    ▼
                        POST：BIOS 枚举到 CH366（1C00:5031，01/80）
                                    │ 加载前 32KB option ROM
                                    ▼
                        仿 Windows 菜单 demo（BMP 从后 32KB 实时解压显示）
```

对 `CH366扩展卡分析与项目清单.md` 第六节的呼应：**这个 demo 就是"主程序 32KB + 辅助数据动态加载"的官方参考实现**。

---

## 8. demo 演示的技术点清单（20 项）

| # | 能力 | 出现位置 | 库函数 |
|---|---|---|---|
| 1 | 32KB ROM 内压缩打包 | `$Zip$` + 3 条 `ZIP_DATA_RECORD` | 编译期 / 解压期 |
| 2 | 字库按需裁剪 + 压缩 | `BRM10ASC.ZF` + `CH366DM.ZF` | 解压到 8C00:0100 / 0800 |
| 3 | 文本模式诊断输出 | 初始化阶段 | `_PUT_TEXT` |
| 4 | 640×480 256 色图形模式 | 全菜单 | `_ENTER_GRAPH` / `_QUIT_GRAPH` |
| 5 | 仿 Windows 窗口 / 按钮 / 菜单 | 全菜单 | `_PUT_WINDOWS` `_PUT_MESSAGE` `_PUT_BUTTON` `_PUT_MENU` `_PUT_GROUP` |
| 6 | 4 类 GUI 控件 + Tab 焦点链 | 参数页 | `_PUT_LIST_BOX` `_PUT_CHECK_BOX` `_OUT_RADIO_BOX` `_PUT_EDIT_BOX` |
| 7 | 字符串模板 / 定位符机制 | 硬盘表格 | `_EMBED_STRING` `_DATA_STRING` `_SELECT_ITEM` |
| 8 | 动态调色（一行多色） | 串内 `10H/11H/12H/14H/18H` | `_PUT_STRING` 控制符 |
| 9 | 256 色 BMP 解码显示 | 功能 0 / 功能 5 | `_PUT_PICTURE` |
| 10 | FAT12/16/32/NTFS 解析 | 分析硬盘 | `_ANALYZE_HD` |
| 11 | 硬盘文件读写（跨段 >64KB） | 读图 / 存文件 | `_READ_HD_FILE` `_WRITE_HD_FILE` |
| 12 | **Flash 在线读取** | 功能 5 | `_CH364_FLASH_READ` |
| 13 | **Flash 写保护 / 完全锁定** | 说明页 TAB | `_CH364_FLASH_LOCK` |
| 14 | **PCIe 配置空间改写** | 说明页回车 | `_CH367_WR_CFG` |
| 15 | I2C EEPROM 读写（示例，已注释） | L156–163、L518–523 | `_CH363X_I2C7_BYTE_W/R` `_CH363_I2C7_BYTE_W/R` |
| 16 | 插件机制（在线升级） | 启动 | `_INIT_PLUG_IN` |
| 17 | 一卡一号 ROM ID | 启动 | `_INIT_ROM_ID` |
| 18 | 键盘扫描（带超时） | 各处 | `_GET_KEY` |
| 19 | 软重启 / 软关机 | 退出 | `_REBOOT_SYSTEM` `_POWER_OFF` |
| 20 | 拨码开关状态实时显示 | 说明页 | 直接 `IN` 端口 |

**没演示的**：
- Flash 擦除 / 写入（只在注释里给了 4 步流程：`LOCK(00)` 解锁 → `ERASE` → `WRITE` → `LOCK(8C)` 写保护）
- 中断（`INT#` 引脚）
- CH366 的 GPO / SW0 / SW1 输出——**板上 4 个 LED 这个 demo 一个都没点**

---

## 9. 代码约束与坑（11 条）

1. **必须初始化的 4 个库变量**：`_WIN_LAST_TITLE` / `_WIN_LAST_WIDTH` / `_BUTTON_CONFIRM` / `_DISK_INF_BUF`。少一个就崩。
2. **`LOAD_MORE_ROM: RET` 必须存在**（L209）——库会 call 它加载超出窗口的 ROM 数据；本 demo 不需要，空实现。
3. **`ES` 隐含等于 `DS`**：`SAVE_FILE` 里 `_WRITE_HD_FILE` 要求 `ES:BX`，但代码只设了 `BX`。因为 `SEG_GROUP` 把三个段合成一组、库初始化时 `ES=DS`。自己写代码若动过 ES 必须还原。
4. **`_PUT_PICTURE` 自动解压要独占 `_THIS_BUF_SEG`（7C00:0000 起 64KB）**，不能同时在该缓冲区放别的东西。
5. **调色板备份必须 300H 字节**，demo 借用 `BUFFER`（4KB）。`_PUT_PIC_PALETT` 会顺带清屏。
6. **`DISK_INFORM_BUF` 上限 16 条**（`10H DUP (SIZE LOGIC_DISK_PARA)`），填超会踩后面的 `BUFFER`。
7. **L735–2028 是垃圾填充**（约 1,290 行），自建工程必须删，否则稍微加功能就 ROM 溢出。
8. **`_PUT_MESSAGE` 的按钮配置字节藏在字符串 `00H` 之后**：`STR_LOCK_OK` 末尾的 `0FFH` 是"用缺省确定按钮"，`STR_WAIT` 末尾的 `00H` 是"只提示不等待"。改字符串时这个字节千万别漏。
9. **`_GET_KEY` 的 AH 控制语义**：`0`=不等待、`1`=死等、`0FFH`=清缓冲后等、`2–0FEH`=超时值×55ms。demo 用 `AH=64H` 做"5.5 秒自动翻页"。
10. **`_PUT_WINDOWS` 的 AL 一个字节干三件事**：bit7 保屏、bit6-0 宽度（0=沿用上次）。所以 `AL=0` 是"恢复上一个窗口"，`AL=0FFH` 是"只恢复标题栏颜色"。
11. **源码依赖 `..\CH362BRM\`** 的库与工具，本目录无法单独编译。

---

## 10. 对本项目（UEFI OptionROM Card）的意义

### 可直接复用的

- **`BOOT_ROM_INIT` 的"拨码开关 + Ctrl 双保险跳过"**：你的卡有 GPI1/DIN（板上 SW1），可原样照搬，作为刷坏固件后的救援通道。
- **GUI 壳**：`_ENTER_GRAPH` + `_PUT_WINDOWS` / `_PUT_MESSAGE` / `_PUT_MENU` 已经是一个能跑交互的完整固件骨架。
- **"后 32KB 数据区"模式**：`_CH364_FLASH_READ` + `MENU_SEL5` 的十几行代码，就是往 128KB Flash 里放大资源（OLED 字库 / 图片 / 关卡）的标准做法。
- **启动约定**：`_INIT_ROM(BX=_ROM_INT19)`，以及把 `_ROM_INT19` 换成自己的 INT19 handler。

### 必须替换 / 注意的

- 全 demo 面向 **VGA + BIOS INT 10h / INT 13h**。如果目标是 UEFI（`option_rom_card.pdf` 的方向），这套 BIOS 调用全部作废，只能借用「压缩布局 + Flash 读取 + 配置空间改写」的**思路**。
- OLED 是 I2C 设备，demo 里的 I2C 代码**全是注释掉的示例**，需按 `_CH363X_I2C7_BYTE_W/R`（`AL`=数据、`BX`=地址）自行重写。
- 板上 4 个 LED（SW0/SW1/GPO/RSTO）demo 完全没点，等于空着。

### 后续可做

1. 把 demo 的 GUI 精简成 **OLED / I2C 版骨架**：保留 `BOOT_ROM_INIT` + 压缩布局 + Flash 读取，把 VGA 窗口换成 128×64 OLED 的 `_PUT_PIXEL` 原语。
2. 解包 `CH364PGM.EXE`，分析 64KB 的 `CH36PGM.exe` 烧写器如何通过 `.sys` 驱动操作 CH366 Flash（对应"在线烧写"链路）。
3. 深入拆 `BRM_LIB.ASM`（38KB，实际是 `EXTRN` 声明 + API 文档，实现打包在 `BRM_LIB.LIB`）中的 GUI / BMP 实现。

---

## 附录 A：demo 用到的库函数速查

> 完整 API 文档见 `..\CH362BRM\BRM\BRM_LIB.ASM`（`EXTRN` 行后的注释块）。

### 启动 / 系统

| 函数 | 入口 | 出口 |
|---|---|---|
| `_INIT_ROM` | `AX`=总线/设备/功能号；`DH` bit7=检测 ASUS BIOS；`DL`=方式（0FFH 自动）；`BX`=新 INT19 偏移 | `DL`=实际初始化方式 |
| `_ROM_INT19` | — | 不返回（用 INT7B 向量作返回地址） |
| `_INIT_IO_ADDR` | `BUS_DEV_FUNC` | `IO_BASE_ADDR` = 实际 I/O 基址 |
| `_INIT_PLUG_IN` | `BX`=插件程序缓冲区 | — |
| `_INIT_ROM_ID` | `BX`=输出缓冲区 | `EAX`=ROM ID |
| `_ENTER_GRAPH` / `_QUIT_GRAPH` | — | — |
| `_DO_DELAY` | `AX`=毫秒 | — |
| `_REBOOT_SYSTEM` | — | 不返回 |
| `_POWER_OFF` | — | 不返回 |

### 文本 / GUI

| 函数 | 入口 | 出口 |
|---|---|---|
| `_PUT_TEXT` | `CS:BX`=ASCII 串（`00H` 结束） | — |
| `_PUT_STRING` | `AH`=背景色 `AL`=前景色 `BX`=串，`DH`=行，`DL` bit7=1 自动对中（bit6-0=附加串长） | `BX`=串尾后地址；`DH/DL`=最后一个 `&` 的坐标 |
| `_PUT_WINDOWS` | `AL` bit7=保屏 / bit6-0=宽度（0=沿用上次；0FFH=仅恢复标题栏），`BX`=标题，`DX`=起始行/终止行 | — |
| `_PUT_MESSAGE` | `AL` bit7=保屏 / bit6=允许 ESC，`AH`=前景色，`BX`=提示串（`00H` 后为按钮配置字节） | `AL`=选择，`AH`=按键（00=ENTER / 80=ESC） |
| `_PUT_MENU` | `AL`=预置项号，`BX`=菜单串（首字节=项数） | `AL`=选中项，`AH`=按键 |
| `_PUT_BUTTON` | `AL` bit7=置焦点，`BX`=按钮串（首字节高4位=缺省序号/低4位=总数），`DH`=行 | `AL`=新焦点序号，`AH`=按键 |
| `_PUT_GROUP` | `AL`=框宽，`BX`=标题，`DH/DL`=起始行/终止行 | — |
| `_PUT_LIST_BOX` | `AL` bit6-0=原选项 / bit7=焦点，`BX`=提示串+选项字节+选项串，`DH`=行 | `AL`=新选项，`AH`=按键（含 01=DOWN / 0FFH=UP） |
| `_PUT_CHECK_BOX` | `AL` bit6-0=0禁止/1使能，bit7=焦点，`BX`=提示串，`DH`=行 | `AL`=新选项，`AH`=按键 |
| `_OUT_RADIO_BOX` | `AL` 低6-0=0禁止/非0选中，bit7=0有效/1灰化，`DX`=行/列 | — |
| `_PUT_EDIT_BOX` | `AL` bit6-0=长度 / bit7=焦点，`BX`=缓冲，`CH/CL`=字符上下限，`DX`=行/列 | `AL`=0 未编辑/非0 已改，`AH`=按键 |
| `_HIDE_INPUT` | `AL`=最大字符数，`BX`=缓冲，`DX`=行/列 | `NC` 完成（`AX`=长度）/ `CY` 用户 ESC 放弃 |
| `_GET_KEY` | `AH`=0 不等 / 1 死等 / 0FFH 清缓冲后等 / 2–0FEH 超时（×55ms） | `NC`：`AH`=扫描码 `AL`=ASCII |

### 字符串工具

| 函数 | 入口 | 出口 |
|---|---|---|
| `_EMBED_STRING` | `BX`=源串，`SI`=子串 | 在 `&` 处嵌入 |
| `_DATA_STRING` | `EAX`=数据，`BX`=含 `$` 的串（其后字符=输出位数） | 在 `$` 处输出十进制 |
| `_SELECT_ITEM` | `AL`=选项号，`SI`=多选项串（首字节低4位=项数） | `SI`=当前选项串 |
| `_STRING_DECIMAL` | `AL`=0 跳过前置空格，`BX`=串 | `AX`=二进制数 |
| `_STRING_LENGTH` | `BX`=串 | `AX`=长度 |
| `_COPY_STRING` | `SI`=源，`DI`=目的 | `DI`=目的末尾 |
| `_SHOW_DATA` | `AH/AL`=背景/前景，`BX`=数据，`DX`=行/列 | — |

### 硬盘 / 文件

| 函数 | 入口 | 出口 |
|---|---|---|
| `_ANALYZE_HD` | `BX`=多重引导信息，`CX`=引导分区数（≤1 为单引导） | `NC` 完成 / `CY` 失败 |
| `_READ_HD_FILE` | `SI`=文件名，`ES:BX`=缓冲，`ECX`=缓冲长度 | `NC`：`ECX`=文件长度 / `CY` 失败 |
| `_WRITE_HD_FILE` | `SI`=文件名，`ES:BX`=缓冲，`ECX`=长度（**0=删除文件**），`EDX`=时间/日期（0=自动） | `NC` 成功 / `CY` 失败 |

### Flash / PCIe / I2C

| 函数 | 入口 | 出口 |
|---|---|---|
| `_CH364_FLASH_READ` | `EBX`=起始地址，`SI`=字节数（0 代表 10000H），`ES:DI`=缓冲 | `Z` 成功 / `NZ` 失败（可能被锁定） |
| `_CH364_FLASH_WRITE` | 同上 | 同上 |
| `_CH364_FLASH_ERASE` | `EBX`=起始地址，`SI`=字节数 | 同上 |
| `_CH364_FLASH_LOCK` | `BL`=00H 解除写保护 / `8CH` 写保护只读 / `0FFH` 读写完全锁定（须复位解锁） | `Z` 成功 / `NZ` 失败 |
| `_CH367_WR_CFG` | `BX`=寄存器地址，`EAX`=数据 | — |
| `_CH363_I2C7_BYTE_W/R` | `AL`=数据 / `BX`=地址（11 位地址，24C01–16） | `AL`=读出数据 |
| `_CH363X_I2C7_BYTE_W/R` | 同上，**可在解压前使用** | 同上 |
| `_CH364X_FLASH_READ` | 同 `_CH364_FLASH_READ`，**可在解压前使用** | 同上 |

---

## 附录 B：关键结构与常量

### `LOGIC_DISK_PARA`（32 字节，`DISK_INFORM_BUF` 的数组元素）

| 偏移 | 字段 | 说明 |
|---|---|---|
| 00H | `LOGIC_PART` | 逻辑分区起始扇区号 |
| 04H | `LOGIC_START` | 逻辑盘起始扇区号 |
| 08H | `LOGIC_LENGTH` | 总扇区数（`>>11` 得 MB） |
| 0CH | `LOGIC_FREE` | 空闲扇区数 |
| 10H | `LOGIC_BLANK` | 尾部连续空闲扇区数 |
| 18H | `LOGIC_BOOT` | 可引导标志（复选框状态） |
| 19H | `LOGIC_NUMBER` | 盘号（第一个 C 盘为 00H） |
| 1AH | `LOGIC_CHAR` | 盘符 |
| 1BH | `LOGIC_FAT_CODE` | 0 未识别 / 1 FAT12 / 2 FAT16 / 3 FAT32 / 4 NTFS |

### `ZIP_DATA_RECORD`（8 字节）

| 偏移 | 字段 | 说明 |
|---|---|---|
| 00H | `ZIP_DATA_START` | 待压缩/压缩后数据块起始地址 |
| 02H | `ZIP_DATA_END` | 终止地址（不含） |
| 04H | `ZIP_DATA_OFS` | 最终输出偏移地址 |
| 06H | `ZIP_DATA_SEG` | 最终输出段高字节校正值（以 `80H` 为基准） |
| 07H | `ZIP_DATA_ATTR` | bit7 输入 / bit6 输出 / bit0：0 已压缩，1 未压缩 |

### CH366 I/O 寄存器（`CH366_IO_REG`，相对 I/O 基址）

| 偏移 | 寄存器 | 说明 |
|---|---|---|
| 00H | `GPOR` | 输出寄存器 |
| 01H | `CTRL` | 控制寄存器 |
| 02H | `GPIR` | 输入寄存器（demo 读的就是这个） |
| 03H | `INTCR` | 中断控制寄存器 |
| 18H | `AUXR` | 辅助寄存器 |

`GPIR` 位定义（由 demo 反推）：

| 位 | 对应引脚 |
|---|---|
| bit3 | `INT#` |
| bit1 | `GPI1/DIN`（板上 SW1） |
| bit0 | `SDA` |

### 引脚 / 端口常量

| 常量 | 值 | 含义 |
|---|---|---|
| `PC_BASE_ADDR0` | `10H` | PCI 配置空间 BAR0 偏移（demo 用它做 INT 1AH 的参数） |
| `CONST_ASC_FONT` | `0100H` | 英文字库在堆栈段的装载地址 |
| `CONST_HZ_FONT` | `0800H` | 汉字表与字库在堆栈段的装载地址 |
| `CONST_ROM_LEN` | `8000H` | ROM 数据总长（32KB） |
| `CONST_RAM_LEN` | `0C000H` | ROM 展开后的内存镜像长度（48KB） |

---

*报告结束。所有结论均来自静态分析，未经上机验证。*
