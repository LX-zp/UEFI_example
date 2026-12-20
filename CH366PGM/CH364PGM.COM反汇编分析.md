# CH364PGM.COM 反汇编分析报告

> **分析对象**：`CH366PGM/FLASH/CH364PGM.COM`（2,231 字节，DOS 可执行文件）
> **方法**：自解压壳识别 → 自写 16 位 x86 解释器脱壳 → capstone 递归下降反汇编 → 逐段人工阅读
> **产物**：脱壳后 3,524 字节镜像（代码 2,098 字节 / 798 条指令 + 字符串表 1,300 字节 + 变量区）
> **关联**：同目录 `CH366PGM分析报告.md`；API 对照见 `..\CH362BRM\BRM\BRM_LIB.ASM`
> **可信度**：全部结论来自静态分析 + 解释器执行验证。字符串地址、ROM 头字段、`call` 目标三路交叉核对全部自洽（见 §10）。**未上机实跑。**

---

## 0. 结论摘要

1. 该文件**不是普通 DOS 程序，而是 LZSS 压缩的自解压壳**：13 字节自举 + 122 字节解压器 + 2,096 字节压缩数据。
2. 脱壳后是 **WCH 官方的 CH36x 扩展 ROM 卡 Flash 烧写器（DOS/95/98 版，V2.0，1998-2011）**，三种用法：写文件、读 64KB、读 2^n×64KB。
3. 找卡**不靠标准 PCI BIOS**，而是调 WCH 扩展 ROM 挂的私有 `INT 1Ah`（`AH=0B1h`）：`AL=08h/09h/0Ah` 读配置字节/字/双字，`AL=0Ch` 写配置字。
4. 有**两条芯片识别路径**：`0x40/0x42/0x43/0x44` 私有寄存器签名（CH363/CH364）与 **PCIe 能力链表签名** `0x34→0x60(6801h)→0x62(C9C3h)→0x80(0010h)→0x82(12h)`（CH366/367/368）。
5. Flash 访问是**位操作模拟 SPI**（CH366 另开 SPICR/SPIDR 数据快通道），共用到 11 条 SPI 指令，靠 `RDID=0xBF` 识别 SST 并走 SST 专属分支（`0x50` EWSR、`0x20` 4KB 扇区擦、`0xAF` AAI 编程）。
6. 写入模式是严格的 5 阶段流水线：**读源文件 → 头信息体检 → 按 TAB 确认 → 擦除 → 写入 → 回读校验**；擦除前自动解除块保护（相当于库函数 `_CH364_FLASH_LOCK(BL=0)`）。
7. 用的原语与 BRM 库一一对应：`0x7B9≙LOCK`、`0x71F≙READ`、`0x7F6≙ERASE`、`0x889≙WRITE`——**这就是 `CH366DM.ASM` 里 `_CH364_FLASH_*` 的底层实现**。
8. 发现 8 处值得注意的点，含 2 处疑似缺陷（`or bl,bl` 门控、AAI 每片选只发 1 字节），见 §9。

---

## 1. 程序自述与用法

脱壳后 `0x932` 处的版本串与 `0x98A` 处的帮助串（原文照录）：

```
* Program CH364/CH366/CH367/CH368 Flash-ROM, V2.0
* Copyright (C) W.ch 1998-2011
* It read or write FlashROM of CH36X under DOS/Windows9x
* To write binary data into FlashROM, COMMAND:  CH364PGM  data_file_name
* To read 64KB FlashROM and save to file CH364PGM.BIN, COMMAND:  CH364PGM  .
* To read 2^n *64KB (n=4 for 1MB) FlashROM and save, COMMAND:  CH364PGM  .n
```

| 命令 | 行为 |
|---|---|
| `CH364PGM file.bin` | 读源文件 → 擦除 → 写入 → 回读校验 |
| `CH364PGM .` | 读 64KB Flash → 存 `CH364PGM.BIN` |
| `CH364PGM .n` | 读 2^n×64KB（`n=0..5`，`.4`=1MB，`.5`=2MB）→ 存 `CH364PGM.BIN` |
| 无参数 | 打印帮助后退出（返回码 1） |

> 文件名叫 `CH364PGM`，实际支持 CH364/CH366/CH367/CH368 四款。
> 它是 `CH364PGM.EXE`（WinRAR 自解压包里的 64KB `CH36PGM.exe`）的 **DOS 版对等物**。

用到的 DOS 服务：`INT 21h`（3Ch 建立 / 3Dh 打开 / 3Fh 读 / 40h 写 / 3Eh 关闭 / 4Ch 退出）、`INT 10h AH=0Eh`（逐字符显示）、`INT 16h AH=00h`（等按键）、`INT 1Ah AH=0B1h`（WCH 私有 PCI 服务）。

---

## 2. 脱壳：LZSS 自解压壳

### 2.1 文件三段划分

| 原始地址 | 文件偏移 | 大小 | 内容 |
|---|---|---|---|
| `0x100–0x10C` | `0x000–0x00C` | 13 B | 自举（重定位） |
| `0x10D–0x186` | `0x00D–0x086` | 122 B | LZSS 解压器 |
| `0x187–0x9B6` | `0x087–0x8B6` | 2,096 B | 压缩数据 |

> ⚠️ 地址与文件偏移差 `0x100`（.COM 加载基址）。**初看很容易把 `0x187` 当成 1,832 字节算错长度**——正确是 `2231 − 135 = 2096`。

### 2.2 13 字节自举

```asm
0100  BE 0D 01     mov si, 0x10d
0103  BF 00 7F     mov di, 0x7f00
0106  8B CF        mov cx, di        ; cx = 7F00
0108  FC           cld
0109  57           push di           ; 返回地址 = 7F00
010A  F3 A4        rep movsb         ; 整块搬到 7F00
010C  C3           ret               ; → 跳 7F00
```

**注意 `rep movsb` 的 `CX = 0x7F00` 大于文件长度**：它会把 `0x7F00..0xFE0D` 之间 32KB 内存全写成垃圾（含源码区尾部）。因为源 `0x10D` 在前、目的 `0x7F00` 在后且**正向**搬运，真正有意义的前 2,096+122 字节先被完整复制，尾部 269 字节才发生重叠污染——落在无人使用的 `0xFDF3+`，无害。这是典型的"反正机器归我了"写法。

### 2.3 解压器（重定位到 `0x7F00` 后）

| 原址 | 重定位址 | 角色 |
|---|---|---|
| `0x10D` | `0x7F00` | 主入口（`mov di,0x100` 解压到 `0x100`） |
| `0x16D` | `0x7F60` | **取 1 位**到 CF（`call bp` 调用） |
| `0x176` | `0x7F69` | **E8/E9 地址修正**（收尾） |
| `0x187` | `0x7F7A` | 压缩数据起点（`mov si,0x7f7a`） |

主循环语义（LZSS，4KB 窗口、12 位偏移 + 变长匹配）：

```text
loop:
    movsb                      ; 先原样搬 1 个字节（字面量）
    if getbit() == 0: goto loop        ; 0 → 继续字面量
    if getbit() == 0:                  ; 1,0 → 短匹配（长度从 CX 累加）
        cx += 1 ... (0x137 分支：按位累加长度/偏移)
    else:                               ; 1,1 → 长匹配
        bx = 0x10
        if getbit(): goto 0x150         ; 偏移直接给
        else: 逐位 adc bl,bl 累 4 位
    ...
    neg bx ; mov al,[bx+di] ; stosb ; loop   ; 反向拷贝，di 为写指针
```

### 2.4 取位器（`0x7F60`）

```asm
add dl, dl          ; 把 DL 最高位挤进 CF
jne  $+4            ; DL 还没耗尽 → 直接用
lodsb               ; 否则从 [SI] 取新字节
xchg dx, ax
adc dl, dl          ; DL = 新字节*2 + 1（保证高位哨兵，判断"是否耗尽"）
ret                 ; 返回时 CF = 数据位
```

经典"桶式位读取器"：一个字节 8 位，靠 `adc dl,dl` 把哨兵位一路左移到 CF 来判空。

### 2.5 E8/E9 地址修正（`0x176`）——收尾必跑

```asm
0177  pop si
0178  mov cl, 0x7f          ; 最多修正 127 处
017A  lodsb
017B  and al, 0xfe          ; 匹配 E8(CALL) / E9(JMP)
017D  cmp al, 0xe8
017F  jne 0x17A
0181  sub word ptr [si], si ; disp ← 存的值 − 操作数地址
0183  lodsw                 ; 跳过操作数
0184  loop 0x17A
0186  ret
```

**语义**：压缩流里 CALL/JMP 存的是**绝对目标地址**，这里换算成相对位移：

```
修正前：[0x119] = 0x0691 = 0x693 − 2          （= 目标绝对地址 − 2）
修正后：[0x119] = 0x0691 − 0x0119 = 0x0578
CPU 计算：0x11B + 0x0578 = 0x693 ✓
```

- 这是**打包格式的一部分**，不是"损坏修复"：编码端做了镜像的 `add word [si], si`。
- 扫描是**盲扫字节流**（`lodsb` 逐字节），因此会命中"伪 E8/E9"——例如 `C0 E8 04`（`shr al,4`）里的 `E8`。但编码端以同样方式处理过，解码端减法后仍得正确字节（实测 `[0x2CD]: 0xEAD1 → 0xE804`，正好还原出 `04 E8`）。**扫描规则必须与编码端完全一致，否则会破坏数据。**
- 实测**恰好触发 127 次**，正好顶到 `CL=7FH` 的上限——这个程序卡在打包器的极限上。若再多一处，末尾的 `call` 就会失效。

### 2.6 复现方法（我实际怎么脱的壳）

写一个只支持这段代码所用指令子集的 16 位解释器即可，无需完整 CPU：

* 内存 64KB，文件加载到 `0x100`；`CS=DS=ES=SS=0`，`IP=0x100`，`SP=0xFFFE`
* 需要实现的指令：`mov/movsb/stosb/lodsb/lodsw/push/pop/call/ret/jmp/loop/inc/dec/neg/shr/adc/sbb/add/sub/cmp/test/and/xchg/cld/rep movsb/jae/jb/ja/jne/jcxz`
* **两个坑**（我各踩了一次）：
  1. **停机条件**：`IP` 一开始就在 `0x100 < 0x7F00`，若按"离开 `0x7F00` 区就停"会第一步就退出 → 需先等它**进入** `0x7F00–0x8FFF` 再判离开。
  2. **`call bp` 是寄存器间接跳转**，`ops[0].type == X86_OP_REG`，不能按内存操作数取目标。
* 结果：**56,695 步**，`DI(输出指针) = 0xEC4`，输出 **3,524 字节**（压缩比 59.5%）。

---

## 3. 脱壳后的内存布局

| 地址 | 大小 | 内容 |
|---|---|---|
| `0x0100–0x0931` | 2,098 B | **代码**（798 条指令） |
| `0x0932–0x0E65` | 1,300 B | **字符串表**（`$` 结尾 + `00` 分隔），见附录 A |
| `0x0E66` | 2 | 找到的 PCI 地址（bus/dev/func 编码） |
| `0x0E68` | 2 | I/O 基址 |
| `0x0E6A` | 1 | **传输模式**：0 / 1 / 2 |
| `0x0E6B` | 1 | 32KB 块计数（读模式用） |
| `0x0E6C` | 2 | 文件句柄（0 = 未打开） |
| `0x0E6E` | 4 | 当前偏移 |
| `0x0E72` | 4 | 数据总长度 |
| `0x0E76` | 13 | `"CH364PGM.BIN"`（读出时的输出文件名） |
| `0x0E84` | — | 命令行第一个参数缓冲 |
| `0x4000` | — | **栈顶**（入口 `mov esp,0x4000`） |
| `0x6000–0xDFFF` | 32KB | 文件 / Flash 数据缓冲 |
| `0xA000–0xDFFF` | 16KB | 校验回读缓冲（写模式下与上者并存） |

> `0xE76` 与 `0xE84` 只差 14 字节——**输出文件名与命令行参数缓冲紧挨着**，参数缓冲不能超过 14 字节就是靠这个布局限制的。

---

## 4. 主流程

### 4.1 入口（`0x100`）

```asm
0100  nop
0101  cli
0102  mov esp, 0x4000        ; 386 指令：重设栈
0108  mov ax, cs
010A  mov ss, ax
010C  sti
010D  push es
010E  push ds
010F  pushal
0111  push cs
0112  push cs
0113  mov bx, 0x932          ; 版本横幅
0116  pop ds                 ; DS = CS
0117  pop es                 ; ES = CS
0118  call 0x693             ; 打印
```

### 4.2 命令行解析（`0x11B–0x156`）

```asm
011B  mov si, 0x80
011E  mov ah, [si]           ; AH = PSP:80h = 命令行长度
0120  movzx cx, ah
0123  mov [si], ch           ; PSP:80h 写 0（把长度字节变 NUL）
0125  mov bp, 0x98a          ; 缺省提示 = 帮助串
0128  jcxz 0x158             ; 无参数 → 打印帮助并退出
012A~ 逐字节：al ≤ 20h → 写 0        ; 把所有空格/控制符改成 NUL（切 token）
0136  mov byte [si+1], 0              ; 末尾补 0
013A  movzx cx, ah ; mov di, 0x82 ; mov al, 0 ; cld
0143  repe scasb             ; 跳过前导 NUL
0145  jcxz 0x158
0147  lea si, [di-1]         ; ← 关键：scasb 已自增，要退回 1
014A  mov di, 0xe84
014D  lodsb / stosb / or al,al / jne  ; 拷到 0xE84 直到遇 0
0156  jmp 0x175
```

> **读代码时的陷阱**：`repe scasb` 在比较失败时 **DI 已经自增过**，所以 `lea si,[di-1]` 才指向真正的参数首字符。一眼看过去容易误判成"拷了个空文件名"——我第一次读就中招了，靠按指令手推才纠正。判定式：若 `[0x82]='F'`，`scasb` 后 `DI=0x83`，`DI-1=0x82='F'` ✓。

### 4.3 统一退出（`0x158`）

```asm
0158  mov bx, bp            ; BP = 待打印提示串
015A  call 0x693
015D  mov bx, [0xE6C]       ; 句柄
0161  or  bx, bx
0163  je  0x16A
0165  mov ax, 0x3E00        ; INT 21h/3Eh 关闭文件
0168  int 0x21
016A  popal ; pop ds ; pop es
016E  mov ax, 0x4C01        ; 退出，返回码恒为 1
0171  int 0x21
0173  jmp 0x173             ; 死循环保险
```

**整程序所有分支都汇到这个出口**：成功和失败都返回 1（DOS 层不可区分，只能看屏幕输出）。

### 4.4 找卡（`0x175–0x320`）

用 **WCH 扩展 ROM 提供的 `INT 1Ah`（`AH=0B1h`）私有服务**访问配置空间，调用约定（由全部 14 处调用点反推，自洽）：

| AX | 动作 | 入参 | 出参 |
|---|---|---|---|
| `0B108h` | 读配置**字节** | `BX`=PCI 地址, `DI`=配置偏移 | `CL` |
| `0B109h` | 读配置**字** | 同上 | `CX` |
| `0B10Ch` | 写配置**字** | `BX`, `DI`, `CX`=数据 | — |

> ⚠️ 这套编号**不是**标准 PCI BIOS（标准里 `B109h` 是"写配置字"、`B10Ch` 是"设 IRQ"）。多处证据表明这里是 WCH 自己定义的：`0B109h` 明显用于**读**（`CH366DM.ASM` 里 `MOV AX,0B109H / MOV DI,PC_BASE_ADDR0 / INT 1AH ;读取I/O基址` 同一用法），`0B108h` 只用到 `CL`（读字节），`0B10Ch` 用于写（把基址写回 BAR0）。

**两条识别路径**：

```text
读 DI=6（Status）→ CX == 0400h ?
│
├─ 是 → 0x200：CH363/CH364（PCI，老芯片）私有寄存器签名
│        DI=40h == DI=44h 且 ≠ 0
│        DI=10h(BAR0)  bit0 == 1          ; I/O 空间
│        DI=43h(SET)  (val & 0Ah)==2 ; mode = (val >> 7) & 1   ; 0 或 1
│        DI=42h(DIN)  (val & 78h)==0
│
└─ 否 → 0x196：CH366/CH367/CH368（PCIe）能力链表签名
         DI=34h(Cap Ptr) == 0060h
         DI=60h == 6801h   → PM cap @60h，next=68h
         DI=62h == C9C3h   → WCH 魔数
         DI=80h == 0010h   → PCIe cap @80h，next=0（链尾）
         DI=82h  CL == 12h → PCIe Cap Reg: version 2 + endpoint
         DI=10h(BAR0) bit0 == 1
         mode = 2
```

识别成功后：

```asm
026C  [0E66] = BX                     ; 记录 PCI 地址
0271  if [0E68] == 0:                 ; BIOS 没分配 I/O 资源
          IN 0xDC00 / IN 0xA800 探测  ; 两个固定候选端口
          都不合适 → "* CH36X ROM card no I/O address"
          0x294  写 DI=10h ← 基址     ; 手动写回 BAR0
029E  读 DI=4(Command) → or 1 → 写回   ; 打开 I/O 空间
```

**扫描范围**：`BX = 0, 8, 10h, …, 17F8h`（步长 8，符合 CF8 格式 `(bus<<8)|(dev<<3)|func`），共 768 个候选；扫完报 `* CH36X ROM card not found`。`BX` 会被当作 "PCI/PCIE slot HEX address" 打印成 4 位十六进制。

**按 mode 给提示串打补丁**（`0x2AE`）：

```asm
mov cl, [0E6A]
or  cl, cl
mov al, '.'          ; mode 0 → "PCI.ROM"
je  0x2C0
cmp cl, 1
je  0x2C4            ; mode 1 → "PCI-ROM"（不改，保持 '-'）
mov al, 'e'          ; mode 2 → "PCIeROM"
0x2C0: mov cs:[0xB08], al     ; 只改那一个 '-' 字符
```

`mode 0` 与 `mode 1` 除这句文字外**代码路径完全相同**（所有后续判断都是 `mode<2` / `mode==2`），1 号分支基本是历史遗留。

### 4.5 参数分派（`0x320`）

```asm
0320  al = 参数[0] ; cl = 参数[1]
0323  cmp al, '.'
0329  jne 0x3D1                    ; 不是 '.' → 写入模式
032D  cl ∈ '0'..'5' → n = cl-'0' ; al = 1<<n  （否则 al = 1）
033E  shl al, 1                    ; al = 2 << n
0340  [0E6B] = al                  ; 块数（单位 32KB）
0343  → 读 Flash 存文件
```

`2<<n` 个 32KB 块 = `2^n × 64KB` ✓ 与帮助文本一致（`.`→64KB，`.4`→1MB，`.5`→2MB）。

---

## 5. 三条工作流

### A. 读 Flash 存文件（`0x343–0x3CE`）

```text
print "* Start reading 64KB FlashROM"
DI=6000h  EBX=0  SI=10h
call 0x71F                    ; 先读 16 字节（探活，结果随后被覆盖）
  失败 → "* FlashROM read error, maybe locked"
INT 21h/3Ch 建立 CH364PGM.BIN，句柄 → [0E6C]
失败 → "* Error create file CH364PGM.BIN"

repeat  ([0E6B] 次):
    EBX=[0E6E]  DI=6000h  SI=8000h
    call 0x71F                ; 读 32KB
    EBX += 8000h → [0E6E]
    INT 21h/40h 写 8000h 字节
    → "* Error saving data into file CH364PGM.BIN"
    dec [0E6B]
INT 21h/3Eh 关闭 → [0E6C]=0
print "* OK!  read & saved"
```

### B. 写入模式（`0x3D1–0x693`）

```text
=== 阶段 1：源文件读入内存 ===
INT 21h/3Dh 打开 → 失败 "* Error reading source data file"
循环读 32KB 到 6000h，累计 EDI；上限 2MB（cmp edi, 200000h）
  ── 只在第一次（EDI==0）做一次「ROM 头体检」，三条都是【警告】不中止 ──
      [6000h+00h] == AA55h ?   否 → "* Warning: ROM head Data @ 0000H != 55H & 0AAH"
      [6000h+20h] != FFFFh ?   否 → "* Warning: PCI VenderID Data @ 0020H = 0FFFFH"
      [6000h+02h] → "* ROM head size code = ?? H"
      [6000h+20h]/[+22h] → "* PCI VendorID=????H, DeviceID=????H"
      （后两条用 0x6A8 把半字节转 hex，回填串里的 '?'）
关闭文件 → [0E72] = 总长度
print "* Data length = ?????? bytes (HEX)"

=== 阶段 2：等确认 ===
print "* Press TAB key to start program CH364 FlashROM"
INT 16h/00h 等按键；AL != 09h(TAB) → "* User Break & Exit"
（这一步是唯一的防呆闸；没有 --yes 之类的旁路）

=== 阶段 3：擦除 ===
0x521  BL=0 → call 0x7B9         ; 解除 Flash 块保护（写状态寄存器 = 0）
loop  [0E6E] 从 0 递增到 [0E72]，步长 8000h:
    EBX=[0E6E]  SI=8000h → call 0x7F6    ; 擦 32KB
    失败 → "* FlashROM erase or program error, maybe locked"
    print ".."                            ; 进度点
print " *\r\n"

=== 阶段 4：写入 ===
重新 open 源文件，偏移 0
loop:
    剩余 = [0E72] − [0E6E] ; ECX = min(剩余, 4000h)
    INT 21h/3Fh 读 6000h，ECX 字节
    EBX=[0E6E]  ESI=实际读到的字节数  ES:DI=6000h
    call 0x889                        ; 写 Flash
    失败 → 同上错误串
    [0E6E] += ESI ; 未到 [0E72] 继续
    print "."                         ; 每 16KB 一个点
关闭文件
print " *\r\n"

=== 阶段 5：回读校验 ===
重新 open 源文件，偏移 0
loop:
    同上读 16KB 到 6000h
    call 0x71F 读 Flash 16KB 到 A000h  ; CX 由 pushaw/popaw 保护，传到 cmpsb
    repe cmpsb   (DS:SI=6000h, ES:DI=A000h)
    不等 → "* Error verifying data"
关闭文件 → "* OK!  written & verified"
```

> 三个阶段的 chunk 大小不一样：**读=32KB、写/校验=16KB**。因为校验要同时持有"源数据 16KB"和"回读 16KB"两块缓冲（`6000h` 与 `A000h`），放不下两块 32KB。

---

## 6. Flash 原语（`0x693–0x931`）

### 6.1 子程序索引

| 地址 | 功能 | 备注 |
|---|---|---|
| `0x693` | 打印 `$` 结尾串 | `INT 10h AH=0Eh`，逐字节 |
| `0x6A8` | AL 低 4 位 → ASCII hex | 回填 `????` 占位符 |
| `0x6B3` | **进入/片选**（CL=0） | 返回 ZF |
| `0x6B8` | **退出/传片选**（CL=84h） | |
| `0x6E5` | 发 `0x00` | `mov cl,0` 后落入 `0x6E7` |
| `0x6E7` | 串行发 1 字节 | 8 位 MSB 先，位操作 |
| `0x701` | 串行收 1 字节 | 8 位 MSB 先，位操作 |
| `0x71F` | **读数据块** | 命令 `0x03` |
| `0x77B` | 等 WIP（写完成） | 命令 `0x05` + 轮询 bit0 |
| `0x791` | 写使能 | 命令 `0x06` |
| `0x79F` | 读 ID（并作为"卡在线"检测） | 命令 `0x90` + 3×`0x00` → 1 字节 |
| `0x7B9` | **写保护锁定 / 解锁** | `BL` 入参 |
| `0x7F6` | **擦除** | |
| `0x889` | **写入** | |

### 6.2 端口映射（按 mode 分叉）

`0x6B3` / `0x6B8`：

```asm
06BB  DX = [0E68]            ; I/O 基址（低字节为 0）
06C0  cmp byte [0E6A], 2
06C6  mov dl, 40h
06C8  jb  0x6D6              ; mode 0/1 → base+40h
06CA  mov dl, FDh            ; mode 2 → base+FDh (SPICR)
06CC  in al,dx / and al,20h / or al,cl / xor al,80h / out dx,al
06D4  mov dl, E8h            ; → base+E8h (GPOR)
06D6  in al,dx / and al,39h / or al,cl / mov ah,al / out dx,al
06DE  in al,dx / xor al,cl
06E1  pop cx
06E2  and al, 4              ; 返回 bit2 → ZF
```

| mode | 芯片 | 位操作端口 | 数据快通道 |
|---|---|---|---|
| 0 / 1 | CH363 / CH364 | `base+0x40` | 无（全位操作） |
| 2 | CH366 / 367 / 368 | `base+0xE8` (GPOR) | `base+0xFD`(SPICR) / `base+0xFE`(SPIDR) |

`0x6E7` 的位操作细节：

```asm
06E7  push cx ; mov ch,8
06EA  al = (cl & 80h) | ah | 40h     ; bit7=SDX数据 b6=常1
06F2  out dx,al                      ; 送数据位
06F3  or al,2 ; shl cl,1 ; out dx,al ; SCL 拉高（位1）
06F8  dec ch ; jne 0x6EA
06FC  and al,3Dh ; out dx,al         ; 收尾
```

> **重点**：即使在 mode 2（有硬件 SPI 通道），**命令字节和地址字节仍然靠位操作发**，只有**数据字节**走 SPIDR。所以 `0x71F` 里能看到两条并行循环：`mode<2` 用 `0x701` 逐字节收；`mode≥2` 直接 `in/out SPIDR`，并轮询 SPICR 的 bit5 / bit4 状态位。

### 6.3 用到的 SPI 指令（11 条）

| 命令 | 含义 | 出处 |
|---|---|---|
| `0x03` | Read Data | `0x71F` |
| `0x05` | Read Status Register (WIP) | `0x77B` |
| `0x06` | Write Enable (WREN) | `0x791` |
| `0x04` | Write Disable (WRDI) | `0x889` 尾部（结束 AAI） |
| `0x90` | Read Manufacturer / Device ID | `0x79F` |
| `0x01` | Write Status Register (WRSR) | `0x7B9` |
| `0x50` | Enable Write Status Register（**SST 专有**） | `0x7B9` |
| `0x20` | Sector Erase 4KB | `0x7F6` |
| `0xD8` | Block Erase 32KB（通用厂商） | `0x7F6` |
| `0x02` | Byte / Page Program | `0x889` |
| `0xAF` | AAI Word Program（**SST 专有**） | `0x889` |

**厂商判定**：`0x79F` 读出的第一个 ID 字节放 `CL`，全程序 5 处 `cmp cl, 0xBF` —— **`0xBF` 正是 SST 的 JEDEC 厂商 ID**。本卡的 `SST25VF010A` 正好命中这条分支。

### 6.4 三个关键原语的分支

**擦除 `0x7F6`**

```text
if CL == 0xBF (SST) → 0x84A：4KB 扇区擦除
      块数 = (SI + 0xFFF) >> 12；若为 0 则取 16
      每扇区：WREN → 0x20 → 地址(A23..A0) → 等 WIP；BX += 0x10
else → 0xD8：32KB 块擦除
      前置条件：(BX & 7FFFh)==0 且 SI >= 8000h，否则退回 4KB 路径
      每块：WREN → 0xD8 → 地址 → 等 WIP；SI -= 8000h，EBX += 8000h
```

**写入 `0x889`**

```text
if CL == 0xBF (SST):
      WREN → 每 1 字节：进片选 → 0xAF → 地址 → 1 数据字节 → 抬片选 → 等 WIP
      收尾：进片选 → 0x04 (WRDI) → 抬片选
else:
      WREN → 0x02 + 3 字节地址 → 逐字节 out SPIDR（mode≥2）或 0x6E7（mode<2）
      每 256 字节（BL 回绕）重新发命令+地址 → 等 WIP；BX 回绕时 BP++（地址高位）
```

**写保护 `0x7B9`**（= BRM 库 `_CH364_FLASH_LOCK`，`BL` 语义完全一致）

```text
if BL == 0xFF:                        ; "读写完全锁定"
      in GPOR ; or al,8 ; out GPOR     ; 置 GPOR bit3（硬件锁存，仅复位可解）
      xor ax,ax                        ; ZF=1（成功）
else:
      WREN
      if SST: 发 0x50 (EWSR)
      发 0x01 (WRSR) + BL              ; BL=00h 解除 / 8Ch 允许写保护
      等 WIP
```

主流程在擦除前调的就是 `BL=0` 那一路（清块保护位）。

---

## 7. 从入口到烧完：完整调用图

```text
0x100  入口
 ├─ 0x693 打印横幅
 ├─ 0x11B~ 命令行解析（→ 0xE84）
 ├─ 0x175~ 找卡
 │    ├─ INT 1Ah(AH=B1h) 读配置
 │    ├─ 0x200 / 0x196 两条签名路径
 │    ├─ INT 1Ah(AL=0Ch) 写 BAR0
 │    └─ 0x6A8 ×N 填 hex 占位符
 ├─ 0x320 分派
 │    ├─ '.' → 0x343 读流程
 │    │     └─ 0x71F（读）→ 0x6B3/0x6E7/0x701 位操作
 │    └─ 其他 → 0x3D1 写流程
 │          ├─ INT 21h 读源文件 + 头体检（0x6A8 填 hex）
 │          ├─ INT 16h 等 TAB
 │          ├─ 0x7B9 解锁 → 0x7F6 擦除（0x791 WREN / 0x77B 等）
 │          ├─ 0x889 写入（SST: 0xAF AAI；否则 0x02）
 │          └─ 0x71F 回读 + repe cmpsb 校验
 └─ 0x158 统一退出（关句柄 → INT 21h/4Ch，返回码 1）
```

---

## 8. 与 BRM 库的对应关系

这是本次分析最有价值的发现——**DOS 工具用的原语和 `CH366DM.ASM` 里调用的库函数是同一套实现**：

| BRM 库函数（`BRM_LIB.ASM`） | 入参约定 | 本文件对应 |
|---|---|---|
| `_CH364_FLASH_LOCK` | `BL`=00h 解除 / 8Ch 允许写保护 / 0FFh 完全锁定；Z 成功 | **`0x7B9`**（`BL` 语义逐字一致） |
| `_CH364_FLASH_READ` | `EBX`=地址, `SI`=字节数, `ES:DI`=缓冲；Z 成功 | **`0x71F`** |
| `_CH364_FLASH_ERASE` | `EBX`=地址, `SI`=字节数；Z 成功 | **`0x7F6`** |
| `_CH364_FLASH_WRITE` | `EBX`=地址, `SI`=字节数, `ES:DI`=缓冲；Z 成功 | **`0x889`** |

连**返回值约定（ZF 表示成功/失败）都一致**：库文档写 "出口：Z 成功, NZ 失败(存储器可能被完全锁定)"，这里调用点全都是一句 `mov bp,<错误串>` + `jne 退出`——`mov` 不影响标志，正好复用上一步的 ZF。

**这意味着**：`CH366DM.ASM` 里那句 `CALL _CH364_FLASH_READ`（读后 32KB 图片）背后，就是 `0x71F` 这几十条位操作指令。option ROM 与 DOS 工具共用同一套 Flash 时序，互相对得上。

---

## 9. 观察与疑点

1. **强依赖扩展 ROM 提供的 `INT 1Ah` 服务**。若卡上 Boot ROM 被跳过（本板 K2 的 `SKPLD#` 跳线）或系统里没有这套服务，找卡必然失败 → `* CH36X ROM card not found`。也就是说**这个工具不能当通用烧写器**，必须在"插着卡且 ROM 已加载"的环境下运行。

2. **`or bl,bl / jne` 门控可疑**（`0x190`）：
   ```asm
   0190  0A DB        or  bl, bl
   0192  0F 85 C5 00  jne 0x25B      ; BL != 0 → 直接下一个候选
   ```
   完整的 PCIe 签名校验（`0x60/0x62/0x80/0x82/0x34`）**只在 `BL == 0` 的候选上执行**。若 `BX` 是标准 CF8 编码，`BL=(dev<<3)|func`，等于**只在每条总线的 0 号设备上做完整校验**。要么作者假定卡总在 device 0，要么这条 `INT 1Ah` 服务返回时改写了 `BL`。**建议实测确认**（插在不同槽位是否都能找到）。

3. **读路径有个冗余探活**：`0x35A` 先以 `SI=0x10` 读 16 字节，随后 `0x37F` 的循环又从偏移 0 读 32KB 把它覆盖。那次 16 字节的结果完全没被使用，只用来判 ZF。无害但多余。

4. **写/校验用 16KB 块、读用 32KB 块**（`mov cx,0x4000` vs `0x8000`）——因为校验要同时持有源数据与回读数据两块缓冲（`6000h` 与 `A000h`），32KB 放不下。

5. **源文件上限 2MB**（`cmp edi, 200000h`）。超出部分只是停止读取，**不报错**。对 128KB 的 SST25VF010A 无影响。

6. **SST 分支的 AAI（`0xAF`）每片选只发 1 个数据字节**，而 SST 手册里 `0xAF` 是 **AAI-Word**（每个地址自增周期写 2 字节），且循环里 `inc di` 每次 +1。要么该型号的 AAI 行为被这样用可行，要么这里有隐患。**这是唯一一处我无法只靠静态分析定论的地方，建议实机验证**（可先用 1 字节文件 + 回读比对来确认）。

7. **E8/E9 修正上限 127 处，实测恰好用完**（`CL=7FH`）。说明程序刚好卡在打包器极限；再长一点就会留下未修正的 `call`。

8. **退出码恒为 1**，成功/失败在 DOS 层不可区分（只能靠屏幕输出判断）。若要在批处理里用 `if errorlevel` 就得改。

> 另：**字符串地址三路核对全对**（附录 A 的 29 条地址与代码里的 `mov bx/bp, imm` 逐个吻合），这是脱壳正确性最强的证据。

---

## 10. 复现与自查清单

想自己复跑或验证，按这个顺序核对即可：

| 检查点 | 期望值 |
|---|---|
| 文件大小 | 2,231 B，三段为 13 + 122 + 2,096 |
| 自举 13 字节 | `BE 0D 01 BF 00 7F 8B CF FC 57 F3 A4 C3` |
| 解压器源地址 | `mov si,0x7F7A`、`mov bp,0x7F60`、`mov di,0x100` |
| 解释器步数 | 56,695 步 |
| 解压输出长度 | `DI = 0xEC4` → 3,524 字节 |
| 输出前 16 字节 | `90 FA 66 BC 00 40 00 00 8C C8 8E D0 FB 06 1E 66 60` |
| 代码区 | `0x100–0x931`，798 条指令，覆盖 2,098 字节 |
| 字符串条数 | 29 条，首条在 `0x932`，末条在 `0xE31` |
| 关键地址 | `0xE76 = "CH364PGM.BIN"`，`0xE84` = 参数缓冲 |
| E8/E9 修正次数 | 127（= `CL=7FH` 上限） |

**最容易出错的三个地方**（我都踩过）：

1. **地址 vs 文件偏移**混淆（差 `0x100`），导致压缩数据长度算错。
2. **`repe scasb` 后 DI 已自增**，`lea si,[di-1]` 才是参数首字符——否则会误判"文件名恒为空"。
3. **`call bp` 的寄存器间接跳转**在自制解释器里要走寄存器取值，不能当内存操作数。

---

## 附录 A：字符串表（29 条，`0x932–0xE65`）

格式为 `字符串内容 $ 00`，代码里的指针指向字符串首字节（不含前导 `00`）。下表地址已校正。

| 地址 | 长度 | 内容 |
|---|---|---|
| `0932` | 86 | `\r\n* Program CH364/CH366/CH367/CH368 Flash-ROM, V2.0\r\n* Copyright (C) W.ch 1998-2011 \r\n` |
| `098A` | 293 | `\r\n* It read or write FlashROM of CH36X under DOS/Windows9x \r\n* To write binary data into FlashROM, COMMAND:  CH364PGM  data_file_name \r\n* To read 64KB FlashROM and save to file CH364PGM.BIN, COMMAND:  CH364PGM  . \r\n* To read 2^n *64KB (n=4 for 1MB) FlashROM and save, COMMAND:  CH364PGM  .n \r\n` |
| `0AB1` | 30 | `\r\n* CH36X ROM card not found\r\n` |
| `0AD1` | 35 | `\r\n* CH36X ROM card no I/O address\r\n` |
| `0AF6` | 93 | `\r\n* Find CH36X PCI-ROM @ ????H (PCI/PCIE slot HEX address)\r\n* I/O port base address = ????H\r\n` |
| `0B55` | 37 | `* Data length = ?????? bytes (HEX) \r\n` |
| `0B7C` | 48 | `* Warning: ROM head Data @ 0000H != 55H & 0AAH\r\n` |
| `0BAE` | 30 | `* ROM head size code = ?? H \r\n` |
| `0BCE` | 47 | `* Warning: PCI VenderID Data @ 0020H = 0FFFFH\r\n` |
| `0BFF` | 39 | `* PCI VendorID=????H, DeviceID=????H \r\n` |
| `0C28` | 31 | `* Start reading 64KB FlashROM\r\n` |
| `0C49` | 42 | `* Start saving data to file CH364PGM.BIN\r\n` |
| `0C75` | 36 | `\r\n* Error create file CH364PGM.BIN\r\n` |
| `0C9B` | 46 | `\r\n* Error saving data into file CH364PGM.BIN\r\n` |
| `0CCB` | 31 | `\r\n* Error read data from file\r\n` |
| `0CEC` | 23 | `\r\n* OK!  read & saved\r\n` |
| `0D05` | 36 | `\r\n* Error reading source data file\r\n` |
| `0D2B` | 51 | `\r\n* Press TAB key to start program CH364 FlashROM\r\n` |
| `0D60` | 23 | `\r\n* User Break & Exit\r\n` |
| `0D79` | 2 | `..`（擦除进度） |
| `0D7D` | 1 | `.`（写/校验进度） |
| `0D80` | 4 | ` *\r\n`（阶段收尾换行） |
| `0D86` | 21 | `* Start erasing data ` |
| `0D9D` | 21 | `* Start writing data ` |
| `0DB4` | 23 | `* Start verifying data ` |
| `0DCD` | 29 | `\r\n* OK!  written & verified\r\n` |
| `0DEC` | 26 | `\r\n* Error verifying data\r\n` |
| `0E08` | 39 | `\r\n* FlashROM read error, maybe locked\r\n` |
| `0E31` | 51 | `\r\n* FlashROM erase or program error, maybe locked\r\n` |

---

## 附录 B：完整反汇编清单（`0x100–0x931`，798 条指令）

> 说明：递归下降反汇编，种子 = 入口 `0x100` + 各子程序入口（`0x693/0x6A8/0x6B3/0x6E5/0x6E7/0x701/0x71F/0x77B/0x791/0x79F/0x7B9/0x7F6/0x889`）。
> 地址即 `.COM` 运行期地址（加载基址 `0x100`），与 §3/§4 的引用一致。
> `; ---- gap ----` 表示未被任何路径命中的字节（本文件仅 `0x160–0x162` 一处重叠入口，属正常）。
> 已按 E8/E9 修正**之后**的最终字节给出。

```asm
0100  90               nop     
0101  FA               cli     
0102  66 BC 00 40 00 00 mov     esp, 0x4000
0108  8C C8            mov     ax, cs
010A  8E D0            mov     ss, ax
010C  FB               sti     
010D  06               push    es
010E  1E               push    ds
010F  66 60            pushal  
0111  0E               push    cs
0112  0E               push    cs
0113  BB 32 09         mov     bx, 0x932
0116  1F               pop     ds
0117  07               pop     es
0118  E8 78 05         call    0x693
011B  BE 80 00         mov     si, 0x80
011E  8A 24            mov     ah, byte ptr [si]
0120  0F B6 CC         movzx   cx, ah
0123  88 2C            mov     byte ptr [si], ch
0125  BD 8A 09         mov     bp, 0x98a
0128  E3 2E            jcxz    0x158
012A  46               inc     si
012B  8A 04            mov     al, byte ptr [si]
012D  3C 20            cmp     al, 0x20
012F  77 03            ja      0x134
0131  C6 04 00         mov     byte ptr [si], 0
0134  E2 F4            loop    0x12a
0136  C6 44 01 00      mov     byte ptr [si + 1], 0
013A  0F B6 CC         movzx   cx, ah
013D  BF 82 00         mov     di, 0x82
0140  B0 00            mov     al, 0
0142  FC               cld     
0143  F3 AE            repe scasb al, byte ptr es:[di]
0145  E3 11            jcxz    0x158
0147  8D 75 FF         lea     si, [di - 1]
014A  BF 84 0E         mov     di, 0xe84
014D  AC               lodsb   al, byte ptr [si]
014E  2E 88 05         mov     byte ptr cs:[di], al
0151  47               inc     di
0152  0A C0            or      al, al
0154  75 F7            jne     0x14d
0156  EB 1D            jmp     0x175
0158  8B DD            mov     bx, bp
015A  E8 36 05         call    0x693
015D  8B 1E 6C 0E      mov     bx, word ptr [0xe6c]
0161  0B DB            or      bx, bx
0163  74 05            je      0x16a
0165  B8 00 3E         mov     ax, 0x3e00
0168  CD 21            int     0x21
016A  66 61            popal   
016C  1F               pop     ds
016D  07               pop     es
016E  B8 01 4C         mov     ax, 0x4c01
0171  CD 21            int     0x21
0173  EB FE            jmp     0x173
0175  8C C8            mov     ax, cs
0177  8E D8            mov     ds, ax
0179  8E C0            mov     es, ax
017B  BB 00 00         mov     bx, 0
017E  B8 09 B1         mov     ax, 0xb109
0181  BF 06 00         mov     di, 6
0184  33 C9            xor     cx, cx
0186  CD 1A            int     0x1a
0188  81 F9 00 04      cmp     cx, 0x400
018C  74 72            je      0x200
018E  90               nop     
018F  90               nop     
0190  0A DB            or      bl, bl
0192  0F 85 C5 00      jne     0x25b
0196  B8 09 B1         mov     ax, 0xb109
0199  BF 60 00         mov     di, 0x60
019C  CD 1A            int     0x1a
019E  81 F9 01 68      cmp     cx, 0x6801
01A2  0F 85 B5 00      jne     0x25b
01A6  B8 09 B1         mov     ax, 0xb109
01A9  BF 62 00         mov     di, 0x62
01AC  CD 1A            int     0x1a
01AE  81 F9 C3 C9      cmp     cx, 0xc9c3
01B2  0F 85 A5 00      jne     0x25b
01B6  B8 09 B1         mov     ax, 0xb109
01B9  BF 80 00         mov     di, 0x80
01BC  CD 1A            int     0x1a
01BE  83 F9 10         cmp     cx, 0x10
01C1  0F 85 96 00      jne     0x25b
01C5  B8 09 B1         mov     ax, 0xb109
01C8  BF 82 00         mov     di, 0x82
01CB  CD 1A            int     0x1a
01CD  80 F9 12         cmp     cl, 0x12
01D0  0F 85 87 00      jne     0x25b
01D4  B8 09 B1         mov     ax, 0xb109
01D7  BF 34 00         mov     di, 0x34
01DA  CD 1A            int     0x1a
01DC  83 F9 60         cmp     cx, 0x60
01DF  75 7A            jne     0x25b
01E1  B8 09 B1         mov     ax, 0xb109
01E4  BF 10 00         mov     di, 0x10
01E7  CD 1A            int     0x1a
01E9  F6 C1 01         test    cl, 1
01EC  74 6D            je      0x25b
01EE  81 E1 FE FF      and     cx, 0xfffe
01F2  2E 89 0E 68 0E   mov     word ptr cs:[0xe68], cx
01F7  2E C6 06 6A 0E 02 mov     byte ptr cs:[0xe6a], 2
01FD  90               nop     
01FE  EB 6C            jmp     0x26c
0200  B8 09 B1         mov     ax, 0xb109
0203  BF 40 00         mov     di, 0x40
0206  CD 1A            int     0x1a
0208  8B D1            mov     dx, cx
020A  B8 09 B1         mov     ax, 0xb109
020D  BF 44 00         mov     di, 0x44
0210  CD 1A            int     0x1a
0212  3B CA            cmp     cx, dx
0214  75 45            jne     0x25b
0216  83 F9 00         cmp     cx, 0
0219  74 40            je      0x25b
021B  B8 09 B1         mov     ax, 0xb109
021E  BF 10 00         mov     di, 0x10
0221  CD 1A            int     0x1a
0223  F6 C1 01         test    cl, 1
0226  74 33            je      0x25b
0228  81 E1 FE FF      and     cx, 0xfffe
022C  2E 89 0E 68 0E   mov     word ptr cs:[0xe68], cx
0231  B8 08 B1         mov     ax, 0xb108
0234  BF 43 00         mov     di, 0x43
0237  CD 1A            int     0x1a
0239  8A D1            mov     dl, cl
023B  80 E1 0A         and     cl, 0xa
023E  80 F9 02         cmp     cl, 2
0241  75 18            jne     0x25b
0243  C0 EA 07         shr     dl, 7
0246  80 E2 01         and     dl, 1
0249  2E 88 16 6A 0E   mov     byte ptr cs:[0xe6a], dl
024E  B8 08 B1         mov     ax, 0xb108
0251  BF 42 00         mov     di, 0x42
0254  CD 1A            int     0x1a
0256  F6 C1 78         test    cl, 0x78
0259  74 11            je      0x26c
025B  83 C3 08         add     bx, 8
025E  81 FB 00 18      cmp     bx, 0x1800
0262  0F 82 18 FF      jb      0x17e
0266  BD B1 0A         mov     bp, 0xab1
0269  E9 EC FE         jmp     0x158
026C  2E 89 1E 66 0E   mov     word ptr cs:[0xe66], bx
0271  2E 8B 0E 68 0E   mov     cx, word ptr cs:[0xe68]
0276  0B C9            or      cx, cx
0278  75 24            jne     0x29e
027A  BA 00 DC         mov     dx, 0xdc00
027D  EC               in      al, dx
027E  3C FF            cmp     al, 0xff
0280  74 0D            je      0x28f
0282  BA 00 A8         mov     dx, 0xa800
0285  EC               in      al, dx
0286  3C FF            cmp     al, 0xff
0288  BD D1 0A         mov     bp, 0xad1
028B  0F 85 C9 FE      jne     0x158
028F  2E 89 16 68 0E   mov     word ptr cs:[0xe68], dx
0294  B8 0C B1         mov     ax, 0xb10c
0297  8B CA            mov     cx, dx
0299  BF 10 00         mov     di, 0x10
029C  CD 1A            int     0x1a
029E  B8 09 B1         mov     ax, 0xb109
02A1  BF 04 00         mov     di, 4
02A4  CD 1A            int     0x1a
02A6  83 C9 01         or      cx, 1
02A9  B8 0C B1         mov     ax, 0xb10c
02AC  CD 1A            int     0x1a
02AE  2E 8A 0E 6A 0E   mov     cl, byte ptr cs:[0xe6a]
02B3  0A C9            or      cl, cl
02B5  B0 2E            mov     al, 0x2e
02B7  74 07            je      0x2c0
02B9  80 F9 01         cmp     cl, 1
02BC  74 06            je      0x2c4
02BE  B0 65            mov     al, 0x65
02C0  2E A2 08 0B      mov     byte ptr cs:[0xb08], al
02C4  2E 8B 1E 66 0E   mov     bx, word ptr cs:[0xe66]
02C9  8A C7            mov     al, bh
02CB  C0 E8 04         shr     al, 4
02CE  E8 D7 03         call    0x6a8
02D1  A2 0F 0B         mov     byte ptr [0xb0f], al
02D4  8A C7            mov     al, bh
02D6  E8 CF 03         call    0x6a8
02D9  A2 10 0B         mov     byte ptr [0xb10], al
02DC  8A C3            mov     al, bl
02DE  C0 E8 04         shr     al, 4
02E1  E8 C4 03         call    0x6a8
02E4  A2 11 0B         mov     byte ptr [0xb11], al
02E7  8A C3            mov     al, bl
02E9  E8 BC 03         call    0x6a8
02EC  A2 12 0B         mov     byte ptr [0xb12], al
02EF  2E 8B 1E 68 0E   mov     bx, word ptr cs:[0xe68]
02F4  8A C7            mov     al, bh
02F6  C0 E8 04         shr     al, 4
02F9  E8 AC 03         call    0x6a8
02FC  A2 4C 0B         mov     byte ptr [0xb4c], al
02FF  8A C7            mov     al, bh
0301  E8 A4 03         call    0x6a8
0304  A2 4D 0B         mov     byte ptr [0xb4d], al
0307  8A C3            mov     al, bl
0309  C0 E8 04         shr     al, 4
030C  E8 99 03         call    0x6a8
030F  A2 4E 0B         mov     byte ptr [0xb4e], al
0312  8A C3            mov     al, bl
0314  E8 91 03         call    0x6a8
0317  A2 4F 0B         mov     byte ptr [0xb4f], al
031A  BB F6 0A         mov     bx, 0xaf6
031D  E8 73 03         call    0x693
0320  A0 84 0E         mov     al, byte ptr [0xe84]
0323  3C 2E            cmp     al, 0x2e
0325  8A 0E 85 0E      mov     cl, byte ptr [0xe85]
0329  0F 85 A4 00      jne     0x3d1
032D  80 F9 30         cmp     cl, 0x30
0330  B0 01            mov     al, 1
0332  72 0A            jb      0x33e
0334  80 F9 35         cmp     cl, 0x35
0337  77 05            ja      0x33e
0339  80 E9 30         sub     cl, 0x30
033C  D2 E0            shl     al, cl
033E  D0 E0            shl     al, 1
0340  A2 6B 0E         mov     byte ptr [0xe6b], al
0343  BB 28 0C         mov     bx, 0xc28
0346  E8 4A 03         call    0x693
0349  BF 00 60         mov     di, 0x6000
034C  66 BB 00 00 00 00 mov     ebx, 0
0352  BE 10 00         mov     si, 0x10
0355  66 89 1E 6E 0E   mov     dword ptr [0xe6e], ebx
035A  E8 C2 03         call    0x71f
035D  BD 08 0E         mov     bp, 0xe08
0360  0F 85 F4 FD      jne     0x158
0364  BB 49 0C         mov     bx, 0xc49
0367  E8 29 03         call    0x693
036A  BD 75 0C         mov     bp, 0xc75
036D  BA 76 0E         mov     dx, 0xe76
0370  B9 00 00         mov     cx, 0
0373  B8 00 3C         mov     ax, 0x3c00
0376  CD 21            int     0x21
0378  0F 82 DC FD      jb      0x158
037C  A3 6C 0E         mov     word ptr [0xe6c], ax
037F  66 8B 1E 6E 0E   mov     ebx, dword ptr [0xe6e]
0384  BF 00 60         mov     di, 0x6000
0387  BE 00 80         mov     si, 0x8000
038A  E8 92 03         call    0x71f
038D  BD 08 0E         mov     bp, 0xe08
0390  0F 85 C4 FD      jne     0x158
0394  66 81 C3 00 80 00 00 add     ebx, 0x8000
039B  66 89 1E 6E 0E   mov     dword ptr [0xe6e], ebx
03A0  8B 1E 6C 0E      mov     bx, word ptr [0xe6c]
03A4  8B D7            mov     dx, di
03A6  8B CE            mov     cx, si
03A8  B8 00 40         mov     ax, 0x4000
03AB  CD 21            int     0x21
03AD  BD 9B 0C         mov     bp, 0xc9b
03B0  0F 82 A4 FD      jb      0x158
03B4  3B C1            cmp     ax, cx
03B6  0F 85 9E FD      jne     0x158
03BA  FE 0E 6B 0E      dec     byte ptr [0xe6b]
03BE  75 BF            jne     0x37f
03C0  B8 00 3E         mov     ax, 0x3e00
03C3  CD 21            int     0x21
03C5  C7 06 6C 0E 00 00 mov     word ptr [0xe6c], 0
03CB  BD EC 0C         mov     bp, 0xcec
03CE  E9 87 FD         jmp     0x158
03D1  BD 05 0D         mov     bp, 0xd05
03D4  BA 84 0E         mov     dx, 0xe84
03D7  B8 00 3D         mov     ax, 0x3d00
03DA  CD 21            int     0x21
03DC  0F 82 78 FD      jb      0x158
03E0  8B D8            mov     bx, ax
03E2  A3 6C 0E         mov     word ptr [0xe6c], ax
03E5  66 33 FF         xor     edi, edi
03E8  66 89 3E 6E 0E   mov     dword ptr [0xe6e], edi
03ED  BA 00 60         mov     dx, 0x6000
03F0  B9 00 80         mov     cx, 0x8000
03F3  B8 00 3F         mov     ax, 0x3f00
03F6  CD 21            int     0x21
03F8  BD CB 0C         mov     bp, 0xccb
03FB  0F 82 59 FD      jb      0x158
03FF  66 0B FF         or      edi, edi
        ; ---- gap 0402..0400 (-2 B) ----
0400  0B FF            or      di, di
0402  0F 85 93 00      jne     0x499
0406  60               pushaw  
0407  BE 00 60         mov     si, 0x6000
040A  8B 04            mov     ax, word ptr [si]
040C  3D 55 AA         cmp     ax, 0xaa55
040F  74 06            je      0x417
0411  BB 7C 0B         mov     bx, 0xb7c
0414  E8 7C 02         call    0x693
0417  8B 44 20         mov     ax, word ptr [si + 0x20]
041A  3D FF FF         cmp     ax, 0xffff
041D  75 06            jne     0x425
041F  BB CE 0B         mov     bx, 0xbce
0422  E8 6E 02         call    0x693
0425  8A 44 02         mov     al, byte ptr [si + 2]
0428  C0 E8 04         shr     al, 4
042B  E8 7A 02         call    0x6a8
042E  A2 C5 0B         mov     byte ptr [0xbc5], al
0431  8A 44 02         mov     al, byte ptr [si + 2]
0434  E8 71 02         call    0x6a8
0437  A2 C6 0B         mov     byte ptr [0xbc6], al
043A  BB AE 0B         mov     bx, 0xbae
043D  E8 53 02         call    0x693
0440  8B 54 20         mov     dx, word ptr [si + 0x20]
0443  8A C6            mov     al, dh
0445  C0 E8 04         shr     al, 4
0448  E8 5D 02         call    0x6a8
044B  A2 0E 0C         mov     byte ptr [0xc0e], al
044E  8A C6            mov     al, dh
0450  E8 55 02         call    0x6a8
0453  A2 0F 0C         mov     byte ptr [0xc0f], al
0456  8A C2            mov     al, dl
0458  C0 E8 04         shr     al, 4
045B  E8 4A 02         call    0x6a8
045E  A2 10 0C         mov     byte ptr [0xc10], al
0461  8A C2            mov     al, dl
0463  E8 42 02         call    0x6a8
0466  A2 11 0C         mov     byte ptr [0xc11], al
0469  8B 54 22         mov     dx, word ptr [si + 0x22]
046C  8A C6            mov     al, dh
046E  C0 E8 04         shr     al, 4
0471  E8 34 02         call    0x6a8
0474  A2 1E 0C         mov     byte ptr [0xc1e], al
0477  8A C6            mov     al, dh
0479  E8 2C 02         call    0x6a8
047C  A2 1F 0C         mov     byte ptr [0xc1f], al
047F  8A C2            mov     al, dl
0481  C0 E8 04         shr     al, 4
0484  E8 21 02         call    0x6a8
0487  A2 20 0C         mov     byte ptr [0xc20], al
048A  8A C2            mov     al, dl
048C  E8 19 02         call    0x6a8
048F  A2 21 0C         mov     byte ptr [0xc21], al
0492  BB FF 0B         mov     bx, 0xbff
0495  E8 FB 01         call    0x693
0498  61               popaw   
0499  66 0F B7 D0      movzx   edx, ax
049D  66 03 FA         add     edi, edx
04A0  66 81 FF 00 00 20 00 cmp     edi, 0x200000
04A7  73 06            jae     0x4af
04A9  3B C1            cmp     ax, cx
04AB  0F 83 3E FF      jae     0x3ed
04AF  B8 00 3E         mov     ax, 0x3e00
04B2  CD 21            int     0x21
04B4  C7 06 6C 0E 00 00 mov     word ptr [0xe6c], 0
04BA  66 8B DF         mov     ebx, edi
04BD  66 89 3E 72 0E   mov     dword ptr [0xe72], edi
04C2  66 C1 EF 10      shr     edi, 0x10
04C6  8B C7            mov     ax, di
04C8  C0 E8 04         shr     al, 4
04CB  E8 DA 01         call    0x6a8
04CE  A2 65 0B         mov     byte ptr [0xb65], al
04D1  8B C7            mov     ax, di
04D3  E8 D2 01         call    0x6a8
04D6  A2 66 0B         mov     byte ptr [0xb66], al
04D9  8A C7            mov     al, bh
04DB  C0 E8 04         shr     al, 4
04DE  E8 C7 01         call    0x6a8
04E1  A2 67 0B         mov     byte ptr [0xb67], al
04E4  8A C7            mov     al, bh
04E6  E8 BF 01         call    0x6a8
04E9  A2 68 0B         mov     byte ptr [0xb68], al
04EC  8A C3            mov     al, bl
04EE  C0 E8 04         shr     al, 4
04F1  E8 B4 01         call    0x6a8
04F4  A2 69 0B         mov     byte ptr [0xb69], al
04F7  8A C3            mov     al, bl
04F9  E8 AC 01         call    0x6a8
04FC  A2 6A 0B         mov     byte ptr [0xb6a], al
04FF  BB 55 0B         mov     bx, 0xb55
0502  E8 8E 01         call    0x693
0505  BB 2B 0D         mov     bx, 0xd2b
0508  E8 88 01         call    0x693
050B  B8 00 00         mov     ax, 0
050E  CD 16            int     0x16
0510  3C 09            cmp     al, 9
0512  BD 60 0D         mov     bp, 0xd60
0515  0F 85 3F FC      jne     0x158
0519  BB 86 0D         mov     bx, 0xd86
051C  E8 74 01         call    0x693
051F  B3 00            mov     bl, 0
0521  E8 95 02         call    0x7b9
0524  BD 31 0E         mov     bp, 0xe31
0527  0F 85 2D FC      jne     0x158
052B  BB 79 0D         mov     bx, 0xd79
052E  E8 62 01         call    0x693
0531  66 8B 1E 6E 0E   mov     ebx, dword ptr [0xe6e]
0536  66 BE 00 80 00 00 mov     esi, 0x8000
053C  E8 B7 02         call    0x7f6
053F  BD 31 0E         mov     bp, 0xe31
0542  0F 85 12 FC      jne     0x158
0546  66 03 36 6E 0E   add     esi, dword ptr [0xe6e]
054B  66 89 36 6E 0E   mov     dword ptr [0xe6e], esi
0550  66 3B 36 72 0E   cmp     esi, dword ptr [0xe72]
0555  72 D4            jb      0x52b
0557  BB 80 0D         mov     bx, 0xd80
055A  E8 36 01         call    0x693
055D  BB 9D 0D         mov     bx, 0xd9d
0560  E8 30 01         call    0x693
0563  BD 05 0D         mov     bp, 0xd05
0566  BA 84 0E         mov     dx, 0xe84
0569  B8 00 3D         mov     ax, 0x3d00
056C  CD 21            int     0x21
056E  0F 82 E6 FB      jb      0x158
0572  A3 6C 0E         mov     word ptr [0xe6c], ax
0575  66 33 C0         xor     eax, eax
0578  66 A3 6E 0E      mov     dword ptr [0xe6e], eax
057C  BB 7D 0D         mov     bx, 0xd7d
057F  E8 11 01         call    0x693
0582  66 A1 72 0E      mov     eax, dword ptr [0xe72]
0586  8B 1E 6C 0E      mov     bx, word ptr [0xe6c]
058A  66 2B 06 6E 0E   sub     eax, dword ptr [0xe6e]
058F  66 B9 00 40 00 00 mov     ecx, 0x4000
0595  BA 00 60         mov     dx, 0x6000
0598  66 3B C1         cmp     eax, ecx
059B  77 02            ja      0x59f
059D  8B C8            mov     cx, ax
059F  B8 00 3F         mov     ax, 0x3f00
05A2  CD 21            int     0x21
05A4  BD CB 0C         mov     bp, 0xccb
05A7  0F 82 AD FB      jb      0x158
05AB  3B C1            cmp     ax, cx
05AD  0F 85 A7 FB      jne     0x158
05B1  66 8B 1E 6E 0E   mov     ebx, dword ptr [0xe6e]
05B6  BF 00 60         mov     di, 0x6000
05B9  66 0F B7 F0      movzx   esi, ax
05BD  E8 C9 02         call    0x889
05C0  BD 31 0E         mov     bp, 0xe31
05C3  0F 85 91 FB      jne     0x158
05C7  66 03 36 6E 0E   add     esi, dword ptr [0xe6e]
05CC  66 89 36 6E 0E   mov     dword ptr [0xe6e], esi
05D1  66 3B 36 72 0E   cmp     esi, dword ptr [0xe72]
05D6  72 A4            jb      0x57c
05D8  8B 1E 6C 0E      mov     bx, word ptr [0xe6c]
05DC  B8 00 3E         mov     ax, 0x3e00
05DF  CD 21            int     0x21
05E1  C7 06 6C 0E 00 00 mov     word ptr [0xe6c], 0
05E7  BB 80 0D         mov     bx, 0xd80
05EA  E8 A6 00         call    0x693
05ED  BB B4 0D         mov     bx, 0xdb4
05F0  E8 A0 00         call    0x693
05F3  BD 05 0D         mov     bp, 0xd05
05F6  BA 84 0E         mov     dx, 0xe84
05F9  B8 00 3D         mov     ax, 0x3d00
05FC  CD 21            int     0x21
05FE  0F 82 56 FB      jb      0x158
0602  A3 6C 0E         mov     word ptr [0xe6c], ax
0605  66 33 C0         xor     eax, eax
0608  66 A3 6E 0E      mov     dword ptr [0xe6e], eax
060C  BB 7D 0D         mov     bx, 0xd7d
060F  E8 81 00         call    0x693
0612  66 A1 72 0E      mov     eax, dword ptr [0xe72]
0616  8B 1E 6C 0E      mov     bx, word ptr [0xe6c]
061A  66 2B 06 6E 0E   sub     eax, dword ptr [0xe6e]
061F  66 B9 00 40 00 00 mov     ecx, 0x4000
0625  BA 00 60         mov     dx, 0x6000
0628  66 3B C1         cmp     eax, ecx
062B  77 02            ja      0x62f
062D  8B C8            mov     cx, ax
062F  B8 00 3F         mov     ax, 0x3f00
0632  CD 21            int     0x21
0634  BD CB 0C         mov     bp, 0xccb
0637  0F 82 1D FB      jb      0x158
063B  3B C1            cmp     ax, cx
063D  0F 85 17 FB      jne     0x158
0641  66 8B 1E 6E 0E   mov     ebx, dword ptr [0xe6e]
0646  BF 00 A0         mov     di, 0xa000
0649  66 0F B7 F0      movzx   esi, ax
064D  E8 CF 00         call    0x71f
0650  BD 08 0E         mov     bp, 0xe08
0653  0F 85 01 FB      jne     0x158
0657  66 03 36 6E 0E   add     esi, dword ptr [0xe6e]
065C  66 89 36 6E 0E   mov     dword ptr [0xe6e], esi
0661  66 8B C6         mov     eax, esi
0664  BE 00 60         mov     si, 0x6000
0667  FC               cld     
0668  F3 A6            repe cmpsb byte ptr [si], byte ptr es:[di]
066A  BD EC 0D         mov     bp, 0xdec
066D  0F 85 E7 FA      jne     0x158
0671  66 3B 06 72 0E   cmp     eax, dword ptr [0xe72]
0676  72 94            jb      0x60c
0678  8B 1E 6C 0E      mov     bx, word ptr [0xe6c]
067C  B8 00 3E         mov     ax, 0x3e00
067F  CD 21            int     0x21
0681  C7 06 6C 0E 00 00 mov     word ptr [0xe6c], 0
0687  BB 80 0D         mov     bx, 0xd80
068A  E8 06 00         call    0x693
068D  BD CD 0D         mov     bp, 0xdcd
0690  E9 C5 FA         jmp     0x158
0693  60               pushaw  
0694  8B F3            mov     si, bx
0696  2E 8A 04         mov     al, byte ptr cs:[si]
0699  B4 0E            mov     ah, 0xe
069B  BB 07 00         mov     bx, 7
069E  CD 10            int     0x10
06A0  46               inc     si
06A1  80 3C 24         cmp     byte ptr [si], 0x24
06A4  75 F0            jne     0x696
06A6  61               popaw   
06A7  C3               ret     
06A8  24 0F            and     al, 0xf
06AA  3C 0A            cmp     al, 0xa
06AC  72 02            jb      0x6b0
06AE  04 07            add     al, 7
06B0  04 30            add     al, 0x30
06B2  C3               ret     
06B3  51               push    cx
06B4  B1 00            mov     cl, 0
06B6  EB 03            jmp     0x6bb
06B8  51               push    cx
06B9  B1 84            mov     cl, 0x84
06BB  2E 8B 16 68 0E   mov     dx, word ptr cs:[0xe68]
06C0  2E 80 3E 6A 0E 02 cmp     byte ptr cs:[0xe6a], 2
06C6  B2 40            mov     dl, 0x40
06C8  72 0C            jb      0x6d6
06CA  B2 FD            mov     dl, 0xfd
06CC  EC               in      al, dx
06CD  24 20            and     al, 0x20
06CF  0A C1            or      al, cl
06D1  34 80            xor     al, 0x80
06D3  EE               out     dx, al
06D4  B2 E8            mov     dl, 0xe8
06D6  EC               in      al, dx
06D7  24 39            and     al, 0x39
06D9  0A C1            or      al, cl
06DB  8A E0            mov     ah, al
06DD  EE               out     dx, al
06DE  EC               in      al, dx
06DF  32 C1            xor     al, cl
06E1  59               pop     cx
06E2  24 04            and     al, 4
06E4  C3               ret     
06E5  B1 00            mov     cl, 0
06E7  51               push    cx
06E8  B5 08            mov     ch, 8
06EA  8A C1            mov     al, cl
06EC  24 80            and     al, 0x80
06EE  0A C4            or      al, ah
06F0  0C 40            or      al, 0x40
06F2  EE               out     dx, al
06F3  0C 02            or      al, 2
06F5  D0 E1            shl     cl, 1
06F7  EE               out     dx, al
06F8  FE CD            dec     ch
06FA  75 EE            jne     0x6ea
06FC  24 3D            and     al, 0x3d
06FE  EE               out     dx, al
06FF  59               pop     cx
0700  C3               ret     
0701  B9 00 08         mov     cx, 0x800
0704  80 CA 02         or      dl, 2
0707  D0 E1            shl     cl, 1
0709  EC               in      al, dx
070A  C0 E8 07         shr     al, 7
070D  0A C8            or      cl, al
070F  8A C4            mov     al, ah
0711  80 E2 FC         and     dl, 0xfc
0714  0C 02            or      al, 2
0716  EE               out     dx, al
0717  24 3D            and     al, 0x3d
0719  EE               out     dx, al
071A  FE CD            dec     ch
071C  75 E6            jne     0x704
071E  C3               ret     
071F  60               pushaw  
0720  E8 90 FF         call    0x6b3
0723  B1 03            mov     cl, 3
0725  75 52            jne     0x779
0727  E8 BD FF         call    0x6e7
072A  66 53            push    ebx
072C  59               pop     cx
072D  59               pop     cx
072E  E8 B6 FF         call    0x6e7
0731  8A CF            mov     cl, bh
0733  E8 B1 FF         call    0x6e7
0736  8A CB            mov     cl, bl
0738  E8 AC FF         call    0x6e7
073B  2E 80 3E 6A 0E 02 cmp     byte ptr cs:[0xe6a], 2
0741  72 29            jb      0x76c
0743  B2 FE            mov     dl, 0xfe
0745  EC               in      al, dx
0746  FE CA            dec     dl
0748  EC               in      al, dx
0749  A8 20            test    al, 0x20
074B  75 0C            jne     0x759
074D  FE C2            inc     dl
074F  EC               in      al, dx
0750  26 88 05         mov     byte ptr es:[di], al
0753  47               inc     di
0754  4E               dec     si
0755  75 F8            jne     0x74f
0757  EB 1D            jmp     0x776
0759  EC               in      al, dx
075A  A8 10            test    al, 0x10
075C  75 FB            jne     0x759
075E  FE C2            inc     dl
0760  EC               in      al, dx
0761  26 88 05         mov     byte ptr es:[di], al
0764  47               inc     di
0765  4E               dec     si
0766  B2 FD            mov     dl, 0xfd
0768  75 EF            jne     0x759
076A  EB 0A            jmp     0x776
076C  E8 92 FF         call    0x701
076F  26 88 0D         mov     byte ptr es:[di], cl
0772  47               inc     di
0773  4E               dec     si
0774  75 F6            jne     0x76c
0776  E8 3F FF         call    0x6b8
0779  61               popaw   
077A  C3               ret     
077B  E8 35 FF         call    0x6b3
077E  B1 05            mov     cl, 5
0780  75 0E            jne     0x790
0782  E8 62 FF         call    0x6e7
0785  E8 79 FF         call    0x701
0788  E8 2D FF         call    0x6b8
078B  80 E1 01         and     cl, 1
078E  75 EB            jne     0x77b
0790  C3               ret     
0791  51               push    cx
0792  E8 1E FF         call    0x6b3
0795  B1 06            mov     cl, 6
0797  E8 4D FF         call    0x6e7
079A  E8 1B FF         call    0x6b8
079D  59               pop     cx
079E  C3               ret     
079F  E8 11 FF         call    0x6b3
07A2  B1 90            mov     cl, 0x90
07A4  75 12            jne     0x7b8
07A6  E8 3E FF         call    0x6e7
07A9  E8 39 FF         call    0x6e5
07AC  E8 36 FF         call    0x6e5
07AF  E8 33 FF         call    0x6e5
07B2  E8 4C FF         call    0x701
07B5  E8 00 FF         call    0x6b8
07B8  C3               ret     
07B9  60               pushaw  
07BA  E8 E2 FF         call    0x79f
07BD  75 35            jne     0x7f4
07BF  80 FB FF         cmp     bl, 0xff
07C2  75 0A            jne     0x7ce
07C4  90               nop     
07C5  90               nop     
07C6  EC               in      al, dx
07C7  0C 08            or      al, 8
07C9  EE               out     dx, al
07CA  33 C0            xor     ax, ax
07CC  EB 26            jmp     0x7f4
07CE  E8 C0 FF         call    0x791
07D1  80 F9 BF         cmp     cl, 0xbf
07D4  75 0B            jne     0x7e1
07D6  E8 DA FE         call    0x6b3
07D9  B1 50            mov     cl, 0x50
07DB  E8 09 FF         call    0x6e7
07DE  E8 D7 FE         call    0x6b8
07E1  E8 CF FE         call    0x6b3
07E4  B1 01            mov     cl, 1
07E6  E8 FE FE         call    0x6e7
07E9  8A CB            mov     cl, bl
07EB  E8 F9 FE         call    0x6e7
07EE  E8 C7 FE         call    0x6b8
07F1  E8 87 FF         call    0x77b
07F4  61               popaw   
07F5  C3               ret     
07F6  60               pushaw  
07F7  E8 A5 FF         call    0x79f
07FA  0F 85 89 00      jne     0x887
07FE  80 F9 BF         cmp     cl, 0xbf
        ; ---- gap 0801..0800 (-1 B) ----
0800  BF 74 47         mov     di, 0x4774
        ; ---- gap 0803..0801 (-2 B) ----
0801  74 47            je      0x84a
0803  F7 C3 FF 7F      test    bx, 0x7fff
0807  75 41            jne     0x84a
0809  0B F6            or      si, si
080B  74 06            je      0x813
080D  81 FE 00 80      cmp     si, 0x8000
0811  72 37            jb      0x84a
0813  66 53            push    ebx
0815  5B               pop     bx
0816  58               pop     ax
0817  8B FB            mov     di, bx
0819  8A D8            mov     bl, al
081B  E8 73 FF         call    0x791
081E  E8 92 FE         call    0x6b3
0821  B1 D8            mov     cl, 0xd8
0823  75 62            jne     0x887
0825  E8 BF FE         call    0x6e7
0828  8A CB            mov     cl, bl
082A  E8 BA FE         call    0x6e7
082D  8A CF            mov     cl, bh
082F  E8 B5 FE         call    0x6e7
0832  E8 B0 FE         call    0x6e5
0835  E8 80 FE         call    0x6b8
0838  E8 40 FF         call    0x77b
083B  81 EE 00 80      sub     si, 0x8000
083F  74 46            je      0x887
0841  66 81 C3 00 80 00 00 add     ebx, 0x8000
0848  EB C3            jmp     0x80d
084A  66 53            push    ebx
084C  81 C6 FF 0F      add     si, 0xfff
0850  5B               pop     bx
0851  5A               pop     dx
0852  8A DF            mov     bl, bh
0854  C1 EE 0C         shr     si, 0xc
0857  8A FA            mov     bh, dl
0859  75 03            jne     0x85e
085B  BE 10 00         mov     si, 0x10
085E  E8 30 FF         call    0x791
0861  E8 4F FE         call    0x6b3
0864  B1 20            mov     cl, 0x20
0866  75 1F            jne     0x887
0868  E8 7C FE         call    0x6e7
086B  8A CF            mov     cl, bh
086D  E8 77 FE         call    0x6e7
0870  8A CB            mov     cl, bl
0872  80 E1 F0         and     cl, 0xf0
0875  E8 6F FE         call    0x6e7
0878  E8 6A FE         call    0x6e5
087B  E8 3A FE         call    0x6b8
087E  E8 FA FE         call    0x77b
0881  83 C3 10         add     bx, 0x10
0884  4E               dec     si
0885  75 D7            jne     0x85e
0887  61               popaw   
0888  C3               ret     
0889  60               pushaw  
088A  66 53            push    ebx
088C  5D               pop     bp
088D  5D               pop     bp
088E  E8 0E FF         call    0x79f
0891  0F 85 9B 00      jne     0x930
0895  80 F9 BF         cmp     cl, 0xbf
0898  75 3E            jne     0x8d8
089A  E8 F4 FE         call    0x791
089D  E8 13 FE         call    0x6b3
08A0  B1 AF            mov     cl, 0xaf
08A2  E8 42 FE         call    0x6e7
08A5  8B CD            mov     cx, bp
08A7  E8 3D FE         call    0x6e7
08AA  8A CF            mov     cl, bh
08AC  E8 38 FE         call    0x6e7
08AF  8A CB            mov     cl, bl
08B1  EB 05            jmp     0x8b8
08B3  E8 FD FD         call    0x6b3
08B6  B1 AF            mov     cl, 0xaf
08B8  E8 2C FE         call    0x6e7
08BB  26 8A 0D         mov     cl, byte ptr es:[di]
08BE  E8 26 FE         call    0x6e7
08C1  E8 F4 FD         call    0x6b8
08C4  47               inc     di
08C5  E8 B3 FE         call    0x77b
08C8  4E               dec     si
08C9  75 E8            jne     0x8b3
08CB  E8 E5 FD         call    0x6b3
08CE  B1 04            mov     cl, 4
08D0  E8 14 FE         call    0x6e7
08D3  E8 E2 FD         call    0x6b8
08D6  EB 58            jmp     0x930
08D8  E8 B6 FE         call    0x791
08DB  E8 D5 FD         call    0x6b3
08DE  B1 02            mov     cl, 2
08E0  E8 04 FE         call    0x6e7
08E3  8B CD            mov     cx, bp
08E5  E8 FF FD         call    0x6e7
08E8  8A CF            mov     cl, bh
08EA  E8 FA FD         call    0x6e7
08ED  8A CB            mov     cl, bl
08EF  E8 F5 FD         call    0x6e7
08F2  2E 80 3E 6A 0E 02 cmp     byte ptr cs:[0xe6a], 2
08F8  72 18            jb      0x912
08FA  26 8A 05         mov     al, byte ptr es:[di]
08FD  B2 FE            mov     dl, 0xfe
08FF  47               inc     di
0900  EE               out     dx, al
0901  FE CA            dec     dl
0903  43               inc     bx
0904  EC               in      al, dx
0905  A8 10            test    al, 0x10
0907  75 FB            jne     0x904
0909  4E               dec     si
090A  74 1A            je      0x926
090C  0A DB            or      bl, bl
090E  75 EA            jne     0x8fa
0910  EB 0F            jmp     0x921
0912  26 8A 0D         mov     cl, byte ptr es:[di]
0915  47               inc     di
0916  E8 CE FD         call    0x6e7
0919  43               inc     bx
091A  4E               dec     si
091B  74 09            je      0x926
091D  0A DB            or      bl, bl
091F  75 F1            jne     0x912
0921  0B DB            or      bx, bx
0923  75 01            jne     0x926
0925  45               inc     bp
0926  E8 8F FD         call    0x6b8
0929  E8 4F FE         call    0x77b
092C  0B F6            or      si, si
092E  75 A8            jne     0x8d8
0930  61               popaw   
0931  C3               ret     
```

---

*报告结束。所有结论来自静态分析 + 自写解释器执行验证，未上机实跑。*
