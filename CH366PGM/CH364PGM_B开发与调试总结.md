# CH364PGM_B.COM 开发与调试总结

> 目标:为 **CH366 + SST25VF080B(1MB)** 组合写一个能正确烧写的 FreeDOS 工具,替代原版 `CH364PGM.COM`。
> 产物:
> - `FLASH/CH364PGM_B.COM`(1594 字节)— **单字节 0x02 Byte-Program 版**(首版,已验证)
> - `FLASH/CH364PB2.COM`(3370 字节)— **升级版**:先读芯片 ID 再选写命令(080B→`0xAD` AAI-Word / 010A→`0xAF` AAI-Byte)、读回用 SPIDR 快通道,并带回读存文件功能 (**080B 已上机验证通过**)
> 结果:**烧写 + 校验成功,option ROM 开机加载并显示图片**。

---

## 1. 问题背景

用原版 `CH364PGM.COM`(DOS 工具)烧 **SST25VF080B** 时:
- 写入报"成功",但**验证报错**;
- 用原版读出 128KB 存到 `CH364PGM.BIN`,**整片全是 `0xFF`**;
- 插到 PCIe 开机**无任何反应**。

对照:同一块板、同一个工具、FreeDOS 系统,**SST25VF010A(128KB)能烧能验**。
→ 环境/接线/工具都没问题,问题出在 **080B 与原工具的兼容性**。

---

## 2. 关键发现(反汇编报告 + 实测)

读 `CH364PGM.COM反汇编分析.md` 得到原版的核心逻辑:

| 项目 | 原版做法 |
|---|---|
| 找卡 | WCH 私有 `INT 1Ah(AH=B1h)` + PCIe 能力链表签名(CH366/367/368) |
| SPI 方式 | 位操作模拟(CS/SCL/SDX) |
| 厂商识别 | RDID(0x90) 首字节 `0xBF` = SST |
| **SST 写入** | **`0xAF` AAI 编程** |
| 非 SST 写入 | `0x02` 页编程 |
| 擦除 | SST 用 `0x20`(4KB 扇区);非 SST 用 `0xD8`(32KB 块) |
| 解锁 | WREN + EWSR(`0x50`)+ WRSR(`0x01`) |
| 校验 | `0x03` 读回 + 比较 |

**结论**:原版把所有 SST 芯片(0xBF)都当 010A 处理,一律走 `0xAF` AAI。
- **SST25VF080B(B 系列)不支持 `0xAF` AAI**(其 AAI 命令码是 `0xAD`),所以写入命令被静默忽略 → 读回全 `0xFF`。

**实测又进一步确认**:080B 的 `0x02` 是 **Byte-Program(每次只写 1 字节)**,不是页编程。

---

## 3. 设计思路

**核心原则:复用原版已被 010A 验证过的 SPI 原语,只改"写入"为 080B 适用。**

1. **SPI 层完全照搬反汇编**——找卡、位操作收发、等待 WIP、擦除、读、解锁,全部按原版逐条转录(这些在 010A 上已被证明可用)。
2. **写入改用 `0x02` Byte-Program**:每字节重发 `WREN + 0x02 + 地址 + 数据 + 等 WIP`。
3. **CH366(mode 2)真实寄存器**(反汇编揭示,与手册不同):
   - 位操作端口:`I/O base + 0xE8`(bit1=SCL、bit2=SCS、bit6=SDX方向、bit7=SDX数据)
   - 读输入端口:`I/O base + 0xEA`(bit7 = SDX 输入)
   - SPICR:`base + 0xFD`(前导 `and 0x20 / or cl / xor 0x80`)
   - SPIDR:`base + 0xFE`(原版 mode2 用它加速数据;首版 `CH364PGM_B` 未用,全走位操作;升级版 `CH364PB2` 的读回已改用它做快通道)
4. **汇编**:NASM(`nasm -f bin`),入口 `org 0x100`。
   - ⚠️ 路径含中文时 NASM 打不开输出文件 → 先复制到 ASCII 临时目录汇编再拷回。

---

## 4. 实现要点

### SPI 位操作原语(与反汇编逐条对应)
- `spi_enter/spi_exit`:片选(CL=0 进入 / 0x84 退出),内含 SPICR 前导与 `and 0x39` 保存基值到 AH。
- `spi_send_byte`:8 位 MSB 先,`SCL 低→置 SDX→SCL 高`。
- `spi_recv_byte`:读 `base+0xEA` bit7 → 移入 CL;同时用 `base+0xE8` 翻转 SCL。
- `spi_send_addr`:发 24 位地址 A23-A0。
- `spi_wait_wip`:`0x05` 读状态,轮询 bit0(WIP)。
- `spi_wren`:`0x06`。

### 三个存储/写操作
- **解锁** `spi_unlock`:`WREN` + `EWSR(0x50)` + `WRSR(0x01, 0x00)` + 等 WIP。
- **擦除** `spi_erase`:按 4KB 扇区 `0x20` 擦,`for 每个扇区: WREN→0x20→地址→等WIP`。
- **写入** `spi_write`(最终版):**每字节** `WREN→0x02→地址→1字节→等WIP`。
- **读取** `spi_read`:`0x03`+地址,`spi_recv_byte` 连续读。

### 校验
`0x03` 读回 → 与源文件逐字节比较;第一块 dump 前 16 字节、失配时打印地址与期望/实际值。

---

## 5. 调试过程(三阶段)

### 阶段一:擦除卡死
**现象**:打印 `Erasing` 后一直不动。
**定位**:`spi_erase` 里用了 `loop` 指令(靠 CX 计数),但 `spi_recv_byte` 会执行 `mov cx,0x0800` **破坏 CX**,导致 `loop` 计数器被反复清零 → 死循环(不停擦除)。
**修复**:
- `spi_erase` 改用内存计数器 `sector_count` + `dec dword / jnz`(不再用 `loop`)。
- 顺带修 `spi_send_addr`:原来 `shr eax,16` 会破坏 AH(位操作基值),改用原版的 `push ebx / pop cx / pop cx` 取高字。
- 给擦除加进度点(`.`/扇区)。

### 阶段二:擦写完成但校验失败
**现象**:`Error verifying data`。
**加诊断**:校验第一块打印 `src:`/`rd :` 前 16 字节;失配打印 `Mismatch @地址 expect=XX got=YY`。
**实测输出**:
```
src: 55 aa 08 00 f1 0e 00 00 0b 00 64 86 01 00 00 00
rd : 55 ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff
mismatch @00000001 expect=aa got=ff
```
**定位**:**byte0(0x55)写对了,byte1 起全 0xFF**。
→ 说明 `0x02` 在 080B 上是 **Byte-Program(单字节)**,一次 `0x02`+多字节只有第一字节被编程,其余被丢弃。
**修复**:`spi_write` 改成**每字节重发** `WREN→0x02→地址→1字节→CS高→等WIP`。

### 阶段三:成功
重新烧写 → `Verifying` 通过(`OK! written & verified`)→ 插机 option ROM 加载,**图片显示**。
(图片只显示约 1 秒后被启动流程覆盖,这是正常行为——`Start()` 返回后 BIOS 继续启动。)

---

## 6. 关键时刻一览

| 阶段 | 现象 | 根因 | 修复 |
|---|---|---|---|
| 1 | `Erasing` 卡死 | `loop` 的 CX 被 `spi_recv_byte` 破坏 → 死循环 | 改内存计数器 |
| (顺带) | 地址发送可能错 | `shr eax,16` 破坏 AH 基值 | `push ebx/pop cx/pop cx` |
| 2 | 校验失败,只有 byte0 对 | `0x02` 是单字节 Byte-Program | 每字节重发 0x02+地址 |
| 3 | 成功 | — | 烧写+校验通过,开机显示 |

---

## 7. 经验与避坑

1. **SST25VF080B 不支持 `0xAF` AAI**(原版失败的原因);其 AAI 命令码是 `0xAD`(AAI-Word-Program),`0x02` 是单字节 Byte-Program。
2. **SST25VF080B 的 `0x02` 是单字节写**,不是页写;批量写用 `0xAD` AAI-Word(见下第 9 节)。
3. **SPI 位操作寄存器**:CH366(mode 2)位操作在 `base+0xE8`、读输入 `base+0xEA`、SPICR `base+0xFD`、SPIDR `base+0xFE`(和 CH366 手册里的 GPOR@0x00 不是同一套,以反汇编/实测为准)。
4. **CX 易被破坏**:`spi_recv_byte` 会 `mov cx,0x0800`,任何 `loop` 计数都要避开 CX。
5. **AH 是位操作基值**:发送期间必须保持,任何 32 位运算(如 `shr eax`)都可能破坏它。
6. **NASM + 中文路径**:先复制到 ASCII 临时目录汇编再拷回。
7. **单字节写很慢**:4KB 约几秒,128KB 约 2 分钟,1MB 约 15 分钟以上。→ 升级版 `CH364PB2` 用 AAI-Word 提速。
8. **上电默认全片写保护**:SST25VF080B 上电后 BP3/BP2/BP1/BP0 = 111(全保护),必须先 `EWSR(50H)+WRSR(01H,00)` 清保护位才能擦/写。

---

## 8. 文件清单

| 文件 | 说明 |
|---|---|
| `FLASH/CH364PGM_B.COM` | 首版成品(1594 字节):`0x02` 单字节写,写+校验 |
| `FLASH/CH364PGM_B.asm` | 首版 NASM 源码 |
| `FLASH/CH364PB2.COM` | 升级版(3370 字节):**芯片 ID 识别 + 按型号选写命令(080B `0xAD` / 010A `0xAF`) + SPIDR 快读 + 读存文件** |
| `FLASH/CH364PB2.asm` | 升级版 NASM 源码 |
| `CH364PGM.COM反汇编分析.md` | 原版分析(本工具设计依据) |

**用法(CH364PGM_B)**:
```
CH364PGM_B  <data_file>
```
流程:读文件 → 解锁 → `0x20` 4KB 擦除 → `0x02` 单字节写 → `0x03` 回读校验。

**用法(CH364PB2)**:
```
CH364PB2            ← 看帮助
CH364PB2  file.bin  ← 写(自动按芯片ID选 AAI 命令: 080B=0xAD / 010A=0xAF)
CH364PB2  .         ← 读 64KB 存 CH364PGM.BIN
CH364PB2  .4        ← 读 1MB(n=4)存 CH364PGM.BIN
```

---

## 9. 升级版 CH364PB2(AAI-Word 写 + SPIDR 快读 + 读存文件)

目标:解决首版两个短板——写太慢(单字节)、无读回功能(或读回太慢)。

### 9.1 写入:`0xAD` AAI-Word-Program(替代 0x02 单字节)

依据 SST25VF080B 手册 §4.4.4 / Table 4-4 / Fig 4-9:
- 首字:`WREN(06H) → CS低 → 0xAD + 24位地址(须偶对齐 A0=0)+ 2 字节 → CS高 → 等WIP`
- 续字:`CS低 → 0xAD + 2 字节(不再发地址,自动+2) → CS高 → 等WIP`
- 收尾:全部写完 → `WRDI(04H)` 退出 AAI 模式
- 奇数剩余字节:退出 AAI 后用 `0x02` Byte-Program 补写 1 字节

实现(`spi_write`):`cmp si,2` 不足 2 字节直接走单字节;否则 `spi_wren` 一次 → 首字带地址 → 循环续字;每字后 `add ebx,2`;收尾 `spi_wren`→`0x04`；剩 1 字节再 `0x02` 补写。新增 `spi_send_word`(发 2 字节、`sub si,2`)。

效果:命令/地址开销和 WIP 等待都从"每字节一次"降到"每 2 字节一次",比首版快约 3–4 倍。

### 9.2 读回:`SPIDR` 快通道(速度与原版一致)

依据 **CH368 手册**(mode 2 的 CH366/367/368 共用)的 SPICR/SPIDR 定义:
- `SPICR(base+0xFD)`:bit4=SPI 传输进行中(1=忙)、bit5=SPI 时钟选择(0=31.3MHz/1=15.6MHz)、bit6=数据输入引脚(0=SDX)、bit7=读 SPIDR 后启动新传输
- `SPIDR(base+0xFE)`:SPI 数据寄存器

读法照原版 `0x71F` 的 mode 2 路径:
```
CS低 → 位操作发 0x03 + 24位地址
  → mov dl,0xFE; in al,dx (读 SPIDR 启动,丢弃)
  → dec dl (SPICR); in al,dx; test al,0x20
      bit5=0(快): inc dl(SPIDR) → 循环 in al,dx 存字节直到 si=0
      bit5=1(慢): 等 SPICR bit4=0 → in SPIDR 存字节 → 回 SPICR → 循环
→ CS高
```
`spi_read` 里按 `mode` 分叉:mode 2 走上述 SPIDR 快通道;mode<2 保留位操作 `spi_recv_byte` 路径。命令/地址仍走位操作(与 SST25 卡片上的三线 SPI 一致),只有数据字节走 SPIDR 硬件移位器。

#### 位定义与时序二次核对(对照 CH368 手册 + 原版反汇编)

- `SPICR` 完整位定义:bit0~3 = 硬件计数高位(只读,与 CNTR 合成 12 位);bit4 = 传输进行中(1=忙);bit5 = SPI 时钟选择(0=31.3MHz/1=15.6MHz);bit6 = 数据输入引脚(0=SDX/1=ADDR);bit7 = **读 SPIDR 后启动新传输**(0=读后空闲/1=读后启动)。复位值 `0000xxxx` → bit5=0(31.3MHz)、bit7=0。
- 片选前导(`spi_enter/spi_exit` 与原版 `0x6b3/0x6b8` 逐指令相同):
  ```
  in  al,dx (SPICR) ; and al,0x20   ; 只保留 bit5(时钟选择),清 bit6/bit7
                    ; or  al,cl     ; 进入 cl=0x00 / 退出 cl=0x84
                    ; xor al,0x80   ; 进入 bit7=1 / 退出 bit7=0
                    ; out dx,al
  ```
  → **进入片选时把 bit7 置 1** 是"每读一次 SPIDR 就自动链式启动下一字节传输"的前提(bit6=0 选 SDX 输入);退出时清 bit7 回空闲。若 bit7=0,连读 SPIDR 只会重复拿到同一字节。
- 数据流语义:`in al,dx(SPIDR)` 一次 = **取回上一字节 + 启动下一字节**;所以首次读丢弃、随后 N 次读正好得到 N 字节(N+1 次 `in`)。快/慢两条路径只是"是否每字节等 bit4(忙)清零";bit5 判断来自 SPICR 回读,原版与本程序都不改 bit5,保持复位值 0 → 走快路径。
- **字节级核对**:`CH364PB2.COM` 中 `spi_read` 的 mode-2 段(原址 `0x627–0x65C`)与原版 `0x743–0x77A` 机器码**逐字节一致**,仅两条相对 `call` 位移因目标地址不同而不同:
  ```
  B2FE EC FECA EC A820 750C FEC2 EC 268805 47 4E 75F8 EB1D
  EC A810 75FB FEC2 EC 268805 47 4E B2FD 75EF EB0A
  E8xx xx 26880D 47 4E 75F6 E8xx xx 61 C3
  ```
- 原语层(`spi_enter/spi_exit/spi_send_byte/spi_recv_byte`、地址发送)与原版 `0x6b3/0x6b8/0x6e7/0x701` **逐条等价**;唯一差异是 NASM 选择的等价编码(`or al,cl`:原 `0A C1` / 本 `08 C8`;`mov al,ah`:原 `8A C4` / 本 `88 E0`)与入参寄存器(原版命令/地址经 CL 传,本程序经 AL 传,算法同)。
- 结论:位定义与时序与原版 `CH364PGM.COM` 一致;核对后仅补注释重汇编,`CH364PB2.COM` 字节未变(SHA256 `FE5CB1E2…C6427CDC0`,2446 B)。

效果:读回速度与原版 `CH364PGM.COM` 一致(不再逐位点 GPIO)。

### 9.3 读存文件模式(与 CH364PGM.COM 一致)

参数以 `.` 开头即进入读模式:
- 块数 = `2 << n`(n=参数[1]-'0',仅当在 `'0'..'5'`;否则 n=0),每块 32KB:`.` = 2 块 = 64KB;`.4` = 32 块 = 1MB。
- 流程:先探活读 16 字节(失败打印 `FlashROM read error, maybe locked`)→ 建 `CH364PGM.BIN` → 循环读 32KB/块写入文件(每块一个 `.`)→ 关文件 → `OK!  read & saved`。
- 输出文件名 `CH364PGM.BIN`,与原版一致。

### 9.4 帮助文本(无参数)

```
* It read or write FlashROM of CH36X (SST25VF010A / SST25VF080B) under DOS/FreeDOS
* To write binary data into FlashROM, COMMAND:  CH364PB2  data_file_name
* To read 64KB FlashROM and save to file CH364PGM.BIN, COMMAND:  CH364PB2  .
* To read 2^n *64KB (n=4 for 1MB) FlashROM and save, COMMAND:  CH364PB2  .n
* (Chip ID is read first; write command auto-selected: 010A=AAI 0xAF, 080B=AAI 0xAD)
```

### 9.5 关键消息对照(原版风格)

| 场景 | 打印 |
|---|---|
| 开始读 | `* Start reading 64KB FlashROM` |
| 开始存 | `* Start saving data to file CH364PGM.BIN` |
| 读失败 | `* FlashROM read error, maybe locked` |
| 建成文件失败 | `* Error create file CH364PGM.BIN` |
| 存文件失败 | `* Error saving data into file CH364PGM.BIN` |
| 读完 | `* OK!  read & saved` |
| 写完 | `* OK! written & verified` |

---

## 10. 芯片 ID 识别与多芯片兼容(CH364PB2, 3370 字节)

### 10.1 为什么要按芯片 ID 分派

两颗芯片的 **AAI 编程命令不同**,这是不能"一套命令通吃"的原因:

| 项目 | SST25VF010A(128KB) | SST25VF080B(1MB) |
|---|---|---|
| RDID(90H) 厂商/设备 | `BF` / `49H` | `BF` / `8EH` |
| **AAI 编程** | **`AFH`,每片选 1 个数据字节** | **`ADH`,每片选 2 个数据字节** |
| Byte-Program `02H` | 有 | 有 |
| 4KB 扇区擦 `20H` | 有 | 有 |
| EWSR `50H` + WRSR `01H` | 有 | 有 |
| `04H` WRDI | 有 | 有(兼清 AAI) |
| 读 `03H` | 有(20MHz) | 有(25MHz) |
| 上电写保护 | BP1,BP0 = `11`(全保护) | BP3..BP0 = `1111`(全保护) |

原版 `CH364PGM.COM` 的 SST 分支用 `AFH`(1 字节/片选)→ 010A 能烧、080B 静默忽略(读回全 `FF`)——
这就是§1 中 080B "写不进"的根因。反过来,本工具原先的 `ADH` 只对 080B 有效,010A 同样不认。

已收录的识别表(厂商 ID 必须 = `BF`(SST) 才查表):

| 设备 ID | 型号 | 容量 | 写入命令 |
|---|---|---|---|
| `8EH` | SST25VF080B | 1MB | AAI-Word `0xAD` |
| `49H` | SST25VF010A | 128KB | AAI-Byte `0xAF` |
| `8CH` | SST25VF020B | 256KB | Byte-Program `0x02` |
| `8DH` | SST25VF040B | 512KB | Byte-Program `0x02` |
| `41H` | SST25VF016B | 2MB | Byte-Program `0x02` |
| `4AH` | SST25VF032B | 4MB | Byte-Program `0x02` |
| 其它 | unknown model | 0(不检查) | Byte-Program `0x02` |

### 10.2 实现

1. **`spi_rdid`**:进入片选 → 位操作发 `90H` → 3×`00H`(地址 0) → 位操作连续收 2 字节 → 存 `chip_mfr`/`chip_dev` → 退出片选;CF=1 表示片选失败。
   (两颗芯片手册都写明:同一片选内厂商 ID 之后**连续**输出设备 ID,所以读 2 次即可)
2. **`show_chip_id`**:找卡之后、读/写分派之前调用——**打印 ID 并选定写命令集**(表驱动):
   ```
   Flash ID = BF 8E  SST25VF080B (1MB), write: AAI-Word 0xAD
   Flash ID = BF 49  SST25VF010A (128KB), write: AAI-Byte 0xAF
   Flash ID = BF 8C  SST25VF020B (256KB), write: Byte-Program 0x02
   Flash ID = BF xx  unknown model, write: Byte-Program 0x02
   ```
   查表逻辑:`chip_mfr != 0xBF` → 直接 unknown;否则顺序查 `chip_tbl`,每项 8 字节
   (`db 设备ID, db 命令集, dd 容量, dw 型号串偏移`),`设备ID=0` 为结束标记;
   命中 → 填 `chip_kind`(0=ADH,1=AFH,2=02)、`chip_cap` 并打印该型号串;未命中 → unknown。
3. **`spi_write` 入口按 `chip_kind` 分派**:
   - `spi_write_adh`(080B):原 `ADH` AAI-Word 逻辑(奇数尾字节用 `0x02` 补写);
   - `spi_write_afh`(010A):照原版 `0x89A` 的时序——
     `WREN 一次 → 首字节 AFH+24位地址+1字节 → 之后每字节 AFH+1字节(不再发地址) → 每字节后等 WIP → 收尾 WRDI(04H)`;
   - `spi_write_02`(kind=2:020B/040B/016B/032B 及未知):每字节 `WREN + 0x02 + 24位地址 + 1 字节 + 等 WIP`(最保守)。
4. **容量保护**:
   - 写模式:文件长度 > `chip_cap` → 打印 `* Data length exceeds Flash capacity` 并退出(否则写到 128KB 会回卷);
   - 读模式:`.n` 请求超过容量时把 32KB 块数夹到容量上限(010A→4 块=128KB;080B→32 块=1MB)。

### 10.3 运行输出示例

```
CH364PB2 - CH366 SPI Flash writer (SST25VF010A/080B)

Card found, I/O base = 0000C000
Flash ID = BF 8E  SST25VF080B (1MB), write: AAI-Word 0xAD
Data length = 00010000
Erasing ................
Writing  ................
Verifying................
* OK! written & verified
```

换成 020B 时同一位置会打印(写入统一走 `0x02`):

```
Flash ID = BF 8C  SST25VF020B (256KB), write: Byte-Program 0x02
```

### 10.4 验证

- NASM 汇编通过,`CH364PB2.COM` = **3370 字节**;`CH364PGM_B.COM` 未改动(1594 字节)。
- 反汇编核对关键操作码:`0x90`×1(RDID)、`0xAD`×2(080B 首字/续字)、`0xAF`×2(010A 首字节/续字节)、`0x02`×2(080B 尾字节 + `spi_write_02`)、`0x04`×2(两条 AAI 退出)。
- 解码 `chip_tbl` 逐项核对 7 条表项(6 个型号 + 结束标记)的 设备ID / 命令集 / 容量 / 型号串全部对应正确。
- **上机实测(2026-12-20)**:
  - **SST25VF080B(1MB)通过** ✅ — `Flash ID = BF 8E` 识别正确,`AAI-Word 0xAD` 写入、回读校验均 OK,SPIDR 快通道读回与原版 `CH364PGM.COM` 速度一致。
  - 待上机:010A 用 `AFH` 写+校验;020B/040B/016B/032B 应打印对应型号并走 `0x02` 写。若打印的 ID 与实际丝印不符,改 `CH364PB2.asm` 中 `chip_tbl` 对应表项的 `设备ID` 字节后重新汇编即可。
