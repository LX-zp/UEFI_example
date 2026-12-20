; =====================================================================
; CH364PB2.COM  --  SST25VF080B (B 系列) AAI-Word 烧写器 for CH366
;
; 与 CH364PGM_B.COM 的区别:
;   B 版用 0x02 Byte-Program(单字节),慢;
;   本版用 0xAD AAI-Word-Program(每次 2 字节、地址自动递增),快得多。
;
; 依据 SST25VF080B 手册 §4.4.4 / Table 4-4 / Fig 4-9:
;   - WREN 一次 -> 首字: ADH + 地址 + 2字节 -> 等WIP
;   - 续字: ADH + 2字节(地址自动+2) -> 等WIP
;   - 写完: WRDI(0x04) 退出 AAI 模式
;   - 起始地址需偶对齐(A0=0);若字节数为奇数,末字节用 0x02 补写
;
; 寄存器/端口(mode 2 = CH366/367/368,与原程序一致):
;   位操作端口 = I/O base + 0xE8  (bit1=SCL, bit2=SCS, bit6=SDX方向, bit7=SDX数据)
;   读输入端口 = I/O base + 0xEA  (bit7 = SDX 输入)
;   SPICR      = I/O base + 0xFD  (bit4=传输忙 bit5=时钟0=31.3M bit6=输入脚 bit7=读后启动)
;   SPIDR      = I/O base + 0xFE  (数据寄存器,读一次收一字节并启动下一字节传输)
;   写(发送)全程位操作;读(接收)在 mode 2 走 SPIDR 快通道,时序同 CH364PGM.COM 0x71F
;
; 芯片兼容: 每次操作前先发 0x90 RDID 读厂商ID+设备ID, 按 ID 查表选写入命令
;   BF 8E = SST25VF080B (1MB)   -> AAI-Word 0xAD (每片选 2 字节, 地址自动+2)
;   BF 49 = SST25VF010A (128KB) -> AAI-Byte 0xAF (每片选 1 字节, 地址自动+1)
;   BF 8C = SST25VF020B (256KB) -> 打印型号, 统一 Byte-Program 0x02
;   BF 8D = SST25VF040B (512KB) -> 打印型号, 统一 Byte-Program 0x02
;   BF 41 = SST25VF016B (2MB)   -> 打印型号, 统一 Byte-Program 0x02
;   BF 4A = SST25VF032B (4MB)   -> 打印型号, 统一 Byte-Program 0x02
;   其它  = 未识别型号         -> 打印 unknown model, 用 Byte-Program 0x02 (每字节重发命令+地址)
;   公共命令: 0x03 读 / 0x20 4KB扇区擦 / 0x50 EWSR + 0x01 WRSR 清保护 / 0x04 WRDI
;
; 用法:
;   CH364PB2  <data_file>   写入:读ID -> 读文件 -> 解锁 -> 擦除(0x20 4KB) -> AAI 写 -> 0x03 回读校验
;   CH364PB2  .[n]          读回:读 2^n*64KB(缺省 64KB) -> 存 CH364PGM.BIN
;
; 汇编:
;   nasm -f bin -o CH364PB2.COM CH364PB2.asm
; =====================================================================

    org 0x100
    bits 16

%define FILE_BUF    0x6000     ; 源文件数据缓冲 (16KB)
%define VERIFY_BUF  0xA000     ; 回读校验缓冲 (16KB)
%define CHUNK       0x4000     ; 每次读写 16KB

; ---------------------------------------------------------------------
; 入口
; ---------------------------------------------------------------------
start:
    mov ax, cs
    mov ds, ax
    mov es, ax

    mov si, banner
    call print

    ; 解析命令行文件名
    call parse_arg
    cmp byte [filename], 0
    je usage

    ; 找卡
    call find_card
    jc notfound

    mov si, msg_found
    call print
    xor eax, eax
    mov ax, [io_base]
    call print_hex32
    call crlf

    ; 读芯片 ID 并打印; 按 ID 确定写入命令集(chip_kind / chip_cap)
    call show_chip_id

    ; 分派: 参数以 '.' 开头 -> 读模式,否则写模式
    cmp byte [filename], '.'
    je read_mode

    ; 打开源文件
    mov ax, 0x3d00
    mov dx, filename
    int 0x21
    jc openerr
    mov [file_handle], ax

    ; 取文件大小(seek 到结尾)
    mov ax, 0x4202
    mov bx, [file_handle]
    xor cx, cx
    xor dx, dx
    int 0x21
    jc ioerr
    mov [file_size], ax
    mov [file_size+2], dx

    mov si, msg_size
    call print
    mov eax, [file_size]
    call print_hex32
    call crlf

    ; 容量检查(仅已知型号): 数据不能超过芯片容量,否则写入会回卷
    mov eax, [chip_cap]
    test eax, eax
    jz size_ok
    cmp dword [file_size], eax
    jbe size_ok
    mov si, msg_toobig
    call print
    jmp exit1
size_ok:

    ; 解锁块保护(上电默认 BP=111 全保护,必须先清)
    call spi_unlock

    ; 擦除 [0, file_size) 按 4KB 扇区
    mov si, msg_erase
    call print
    mov eax, [file_size]
    add eax, 0x0fff
    shr eax, 12
    jnz erase_go
    mov eax, 1
erase_go:
    mov ecx, eax          ; 扇区数
    xor ebx, ebx          ; 起始地址 0
    call spi_erase

    ; 回卷文件
    mov ax, 0x4200
    mov bx, [file_handle]
    xor cx, cx
    xor dx, dx
    int 0x21

    ; 写入
    mov si, msg_write
    call print
    mov dword [flash_addr], 0
write_loop:
    mov ax, 0x3f00
    mov bx, [file_handle]
    mov cx, CHUNK
    mov dx, FILE_BUF
    int 0x21
    jc ioerr
    test ax, ax
    jz write_done
    mov [chunk_size], ax
    mov si, ax            ; 长度
    mov ebx, [flash_addr] ; 地址(块起点,偶对齐)
    mov di, FILE_BUF      ; ES:DI = 缓冲
    call spi_write
    movzx eax, word [chunk_size]
    add dword [flash_addr], eax
    mov al, '.'
    call putc
    jmp write_loop
write_done:
    call crlf

    ; 回卷文件,准备校验
    mov ax, 0x4200
    mov bx, [file_handle]
    xor cx, cx
    xor dx, dx
    int 0x21

    ; 校验
    mov si, msg_verify
    call print
    mov dword [flash_addr], 0
verify_loop:
    mov ax, 0x3f00
    mov bx, [file_handle]
    mov cx, CHUNK
    mov dx, FILE_BUF
    int 0x21
    jc ioerr
    test ax, ax
    jz verify_done
    mov [chunk_size], ax
    mov si, ax
    mov ebx, [flash_addr]
    mov di, VERIFY_BUF
    call spi_read          ; 读 Flash -> VERIFY_BUF

    ; 第一块时把源数据与回读的前 16 字节都打出来
    cmp dword [flash_addr], 0
    jne verify_nodump
    call crlf
    mov si, msg_src_hdr
    call print
    mov si, FILE_BUF
    mov cx, 16
    call dump_hex
    call crlf
    mov si, msg_rd_hdr
    call print
    mov si, VERIFY_BUF
    mov cx, 16
    call dump_hex
    call crlf
verify_nodump:
    mov cx, [chunk_size]
    mov si, FILE_BUF
    mov di, VERIFY_BUF
    xor bp, bp
cmp_loop:
    cmpsb
    jne verify_err
    inc bp
    loop cmp_loop
    movzx eax, word [chunk_size]
    add dword [flash_addr], eax
    mov al, '.'
    call putc
    jmp verify_loop
verify_done:
    call crlf

    ; 关闭文件
    mov ax, 0x3e00
    mov bx, [file_handle]
    int 0x21

    mov si, msg_ok
    call print
    mov ax, 0x4c00
    int 0x21

; ---------------------------------------------------------------------
; 错误/提示出口
; ---------------------------------------------------------------------
usage:
    mov si, msg_usage
    call print
    jmp exit1
notfound:
    mov si, msg_notfound
    call print
    jmp exit1
openerr:
    mov si, msg_openerr
    call print
    jmp exit1
ioerr:
    mov si, msg_ioerr
    call print
    jmp exit1
verify_err:
    ; SI/DI 已自增,失配字节在 [SI-1]/[DI-1];BP = 块内偏移
    mov al, [si-1]
    mov [exp_byte], al
    mov al, [di-1]
    mov [act_byte], al
    movzx eax, bp
    add eax, [flash_addr]
    mov [mismatch_addr], eax
    call crlf
    mov si, msg_mismatch
    call print
    mov eax, [mismatch_addr]
    call print_hex32
    mov si, msg_exp
    call print
    mov al, [exp_byte]
    call print_hex8
    mov si, msg_got
    call print
    mov al, [act_byte]
    call print_hex8
    call crlf
    jmp exit1
exit1:
    mov ax, 0x4c01
    int 0x21

; ---------------------------------------------------------------------
; 读模式: 参数以 '.' 开头(与 CH364PGM.COM 一致)
;   .   -> 读 64KB 存 CH364PGM.BIN
;   .n  -> 读 2^n * 64KB (n=0..5),存 CH364PGM.BIN
; ---------------------------------------------------------------------
read_mode:
    ; 计算 32KB 块数 blocks = 2 << n
    mov al, 1
    mov cl, [filename+1]
    cmp cl, '0'
    jb read_n_ok
    cmp cl, '5'
    ja read_n_ok
    sub cl, '0'
    shl al, cl
read_n_ok:
    shl al, 1
    mov [read_blocks], al

    ; 若已知芯片容量且请求长度超过容量, 夹到容量上限(按 32KB 块对齐)
    mov eax, [chip_cap]
    test eax, eax
    jz read_cap_ok
    movzx ecx, byte [read_blocks]
    shl ecx, 15
    cmp ecx, eax
    jbe read_cap_ok
    shr eax, 15
    mov [read_blocks], al
read_cap_ok:

    mov si, msg_reading
    call print

    ; 探活: 读 16 字节(检测 Flash 是否可读)
    mov ebx, 0
    mov si, 0x10
    mov di, FILE_BUF
    call spi_read
    jnz read_probe_err

    mov si, msg_saving
    call print

    ; 创建输出文件 CH364PGM.BIN
    mov ax, 0x3c00
    xor cx, cx
    mov dx, out_filename
    int 0x21
    jc read_create_err
    mov [file_handle], ax

    ; 循环读 32KB 块并写入文件
    mov dword [flash_addr], 0
read_loop:
    mov ebx, [flash_addr]
    mov si, 0x8000
    mov di, FILE_BUF
    call spi_read
    jnz read_probe_err
    add dword [flash_addr], 0x8000

    mov bx, [file_handle]
    mov cx, 0x8000
    mov dx, FILE_BUF
    mov ax, 0x4000
    int 0x21
    jc read_save_err
    cmp ax, cx
    jne read_save_err

    mov al, '.'
    call putc
    dec byte [read_blocks]
    jnz read_loop

    ; 关闭文件
    mov ax, 0x3e00
    mov bx, [file_handle]
    int 0x21
    mov word [file_handle], 0
    call crlf
    mov si, msg_read_ok
    call print
    mov ax, 0x4c00
    int 0x21

read_probe_err:
    mov si, msg_read_err
    call print
    jmp exit1
read_create_err:
    mov si, msg_create_err
    call print
    jmp exit1
read_save_err:
    mov si, msg_save_err
    call print
    jmp exit1

; ---------------------------------------------------------------------
; 命令行解析:PSP 0x81 起,复制到 filename,遇空格/CR/0 结束
; ---------------------------------------------------------------------
parse_arg:
    mov si, 0x81
    mov di, filename
parse_skip:
    lodsb
    cmp al, ' '
    je parse_skip
    cmp al, 9
    je parse_skip
    cmp al, 0x0d
    je parse_zero
    cmp al, 0
    je parse_zero
    dec si               ; 回退到首个非空字符
parse_copy:
    lodsb
    cmp al, ' '
    je parse_zero
    cmp al, 9
    je parse_zero
    cmp al, 0x0d
    je parse_zero
    cmp al, 0
    je parse_zero
    stosb
    jmp parse_copy
parse_zero:
    mov byte [di], 0
    ret

; ---------------------------------------------------------------------
; 找卡:WCH 私有 INT 1Ah (AH=0B1h) 读配置,PCIe 能力链表签名(CH366/367/368)
; ---------------------------------------------------------------------
find_card:
    xor bx, bx
find_scan:
    mov ax, 0xb109       ; 读配置字
    mov di, 6            ; Status
    int 0x1a
    cmp cx, 0x0400
    je find_next         ; 老 PCI 芯片(CH363/364),跳过

    or bl, bl
    jne find_next        ; 只完整校验 device 0(与原程序一致)

    mov ax, 0xb109
    mov di, 0x60
    int 0x1a
    cmp cx, 0x6801
    jne find_next

    mov ax, 0xb109
    mov di, 0x62
    int 0x1a
    cmp cx, 0xc9c3
    jne find_next

    mov ax, 0xb109
    mov di, 0x80
    int 0x1a
    cmp cx, 0x0010
    jne find_next

    mov ax, 0xb109
    mov di, 0x82
    int 0x1a
    cmp cl, 0x12
    jne find_next

    mov ax, 0xb109
    mov di, 0x34
    int 0x1a
    cmp cx, 0x0060
    jne find_next

    ; 找到:读 BAR0
    mov ax, 0xb109
    mov di, 0x10
    int 0x1a
    test cl, 1           ; I/O 空间?
    jz find_next
    and cx, 0xfffe
    mov [io_base], cx
    mov byte [mode], 2

    ; 打开 I/O 空间(Command |= 1)
    mov ax, 0xb109
    mov di, 4
    int 0x1a
    or cx, 1
    mov ax, 0xb10c       ; 写配置字
    int 0x1a

    clc
    ret
find_next:
    add bx, 8
    cmp bx, 0x1800
    jb find_scan
    stc
    ret

; ---------------------------------------------------------------------
; SPI 位操作原语(mode 2)
;   DX = I/O base + 0xE8 (位操作写端口)
;   读输入 = I/O base + 0xEA (bit7 = SDX)
;   AH = 进入时的基值(SCS/SCL 等状态),由 spi_enter 设置
; ---------------------------------------------------------------------

; 片选公共例程:CL=0 进入,CL=0x84 退出。ZF=1 成功
spi_enter:
    push cx
    mov cl, 0
    jmp spi_cs_common
spi_exit:
    push cx
    mov cl, 0x84
spi_cs_common:
    mov dx, [io_base]
    cmp byte [mode], 2
    mov dl, 0x40
    jb spi_cs_port
    mov dl, 0xfd         ; SPICR 前导
    in al, dx
    and al, 0x20
    or al, cl
    xor al, 0x80
    out dx, al
    mov dl, 0xe8
spi_cs_port:
    in al, dx
    and al, 0x39
    or al, cl
    mov ah, al           ; 保存基值
    out dx, al
    in al, dx
    xor al, cl
    pop cx
    and al, 0x04         ; ZF = bit2
    ret

; 发送 1 字节(AL),MSB 先。DX=位操作端口,AH=基值
spi_send_byte:
    push cx
    mov ch, 8
    mov cl, al
spi_send_bit:
    mov al, cl
    and al, 0x80
    or al, ah
    or al, 0x40
    out dx, al
    or al, 0x02
    shl cl, 1
    out dx, al
    dec ch
    jnz spi_send_bit
    and al, 0x3d
    out dx, al
    pop cx
    ret

; 发送 0x00
spi_send_zero:
    mov al, 0
    jmp spi_send_byte

; 接收 1 字节,返回在 CL。DX=位操作端口,AH=基值
spi_recv_byte:
    mov cx, 0x0800       ; ch=8, cl=0
spi_recv_bit:
    or dl, 0x02          ; 读端口 -> base+0xEA
    shl cl, 1
    in al, dx
    shr al, 7
    or cl, al
    mov al, ah
    and dl, 0xfc         ; 写端口 -> base+0xE8
    or al, 0x02          ; SCL 高
    out dx, al
    and al, 0x3d         ; SCL 低
    out dx, al
    dec ch
    jnz spi_recv_bit
    ret

; 发送 24 位地址 A23-A0(EBX),须在 spi_enter 之后调用;不破坏 AH/EBX
spi_send_addr:
    push ebx
    pop cx               ; CX = BX(低 16 位)
    pop cx               ; CX = 高 16 位(A31-A16)
    mov al, cl           ; AL = A23-A16
    call spi_send_byte
    mov al, bh           ; A15-A8
    call spi_send_byte
    mov al, bl           ; A7-A0
    call spi_send_byte
    ret

; ---------------------------------------------------------------------
; 芯片 ID: 0x90 RDID -> chip_mfr(厂商) / chip_dev(设备)
; 先读厂商 ID(A0=0), 同一片选内继续读设备 ID(A0=1) (两芯片手册都如此)
; 返回: CF=0 成功, CF=1 片选失败
; ---------------------------------------------------------------------
spi_rdid:
    pusha
    call spi_enter
    jnz spi_rdid_fail
    mov al, 0x90
    call spi_send_byte
    call spi_send_zero          ; A23-A16 = 0
    call spi_send_zero          ; A15-A8  = 0
    call spi_send_zero          ; A7-A0   = 0
    call spi_recv_byte          ; CL = 厂商 ID
    mov [chip_mfr], cl
    call spi_recv_byte          ; CL = 设备 ID
    mov [chip_dev], cl
    call spi_exit
    popa
    clc
    ret
spi_rdid_fail:
    popa
    stc
    ret

; ---------------------------------------------------------------------
; 打印芯片 ID, 并按 ID 查表(数据区 chip_tbl)决定写入命令集:
;   BF 8E SST25VF080B -> kind 0: ADH AAI-Word   1MB
;   BF 49 SST25VF010A -> kind 1: AFH AAI-Byte   128KB
;   BF 8C/8D/41/4A    -> kind 2: 0x02 Byte-Program (020B/040B/016B/032B)
;   其它(含非 0xBF 厂商) -> kind 2: 0x02, 打印 unknown model
; ---------------------------------------------------------------------
show_chip_id:
    pusha
    call spi_rdid
    jc show_id_err
    mov si, msg_flashid
    call print
    mov al, [chip_mfr]
    call print_hex8
    mov al, ' '
    call putc
    mov al, [chip_dev]
    call print_hex8
    cmp byte [chip_mfr], 0xBF   ; 仅 SST 厂商查表
    jne show_id_unknown
    mov si, chip_tbl
show_id_scan:
    mov al, [si]                ; 表项第 0 字节 = 设备 ID
    or al, al
    jz show_id_unknown          ; 0 = 表结束
    cmp al, [chip_dev]
    je show_id_found
    add si, 8                   ; 每项 8 字节
    jmp show_id_scan
show_id_found:
    mov al, [si+1]              ; 写入命令集编号
    mov [chip_kind], al
    mov eax, [si+2]             ; 芯片容量(字节)
    mov [chip_cap], eax
    mov si, [si+6]              ; 型号提示串
    call print
    jmp show_id_done
show_id_unknown:
    mov byte [chip_kind], 2
    mov dword [chip_cap], 0
    mov si, msg_chip_unknown
    call print
show_id_done:
    popa
    ret
show_id_err:
    mov si, msg_id_err
    call print
    jmp exit1

; ---------------------------------------------------------------------
; Flash 操作
; ---------------------------------------------------------------------

; WREN (0x06)
spi_wren:
    push cx
    call spi_enter
    mov al, 0x06
    jnz spi_wren_done
    call spi_send_byte
    call spi_exit
spi_wren_done:
    pop cx
    ret

; 等待 WIP 清零(RDSR 0x05,轮询 bit0)
spi_wait_wip:
    call spi_enter
    mov al, 0x05
    jnz spi_wait_wip_done
    call spi_send_byte
    call spi_recv_byte
    call spi_exit
    and cl, 1
    jnz spi_wait_wip
spi_wait_wip_done:
    ret

; 解锁块保护:WREN + EWSR(0x50,SST 需要)+ WRSR(0x01) 状态 0x00
spi_unlock:
    pusha
    call spi_wren         ; WREN 0x06
    ; EWSR 0x50
    call spi_enter
    jnz spi_unlock_done
    mov al, 0x50
    call spi_send_byte
    call spi_exit
    ; WRSR 0x01 + 状态 0x00
    call spi_enter
    jnz spi_unlock_done
    mov al, 0x01         ; WRSR
    call spi_send_byte
    mov al, 0x00         ; 状态 = 0(清 BP)
    call spi_send_byte
    call spi_exit
    call spi_wait_wip
spi_unlock_done:
    popa
    ret

; 擦除:从 EBX 起擦 ECX 个 4KB 扇区(0x20)
; 注意:不能用 loop 指令(CX)——子程序 spi_recv_byte 会破坏 CX
spi_erase:
    pusha
    mov dword [sector_count], ecx
spi_erase_loop:
    call spi_wren
    call spi_enter
    jnz spi_erase_done
    mov al, 0x20         ; Sector Erase 4KB
    call spi_send_byte
    call spi_send_addr
    call spi_exit
    call spi_wait_wip
    add ebx, 0x1000
    mov al, '.'
    call putc
    dec dword [sector_count]
    jnz spi_erase_loop
spi_erase_done:
    popa
    ret

; 写入入口: 按芯片类型分派(见 show_chip_id)
;   chip_kind=1 (010A) -> AFH AAI-Byte(每片选 1 字节)
;   chip_kind=2 (未知) -> 0x02 Byte-Program
;   其它 / 0 (080B)    -> ADH AAI-Word(每片选 2 字节)
spi_write:
    cmp byte [chip_kind], 1
    je spi_write_afh
    cmp byte [chip_kind], 2
    je spi_write_02

; ---- 080B: ADH AAI-Word-Program ----
; 写入:EBX=地址(须偶对齐),SI=字节数,ES:DI=源缓冲。
; 用 ADH AAI-Word-Program(每次 2 字节、地址自动递增);
; 若 SI 为奇数,末字节用 0x02 Byte-Program 补写。
spi_write_adh:
    pusha
    test si, si
    jz spi_write_done
    cmp si, 2
    jb spi_write_only_byte    ; 只剩 1 字节 -> 走单字节

    call spi_wren             ; WREN(整个 AAI 过程只需一次)
    ; 首个字:ADH + 地址 + 2 字节
    call spi_enter
    jnz spi_write_done
    mov al, 0xAD
    call spi_send_byte
    call spi_send_addr
    call spi_send_word
    call spi_exit
    call spi_wait_wip
    add ebx, 2

spi_write_more_word:
    cmp si, 2
    jb spi_write_exit_aai
    call spi_enter
    jnz spi_write_done
    mov al, 0xAD
    call spi_send_byte
    call spi_send_word
    call spi_exit
    call spi_wait_wip
    add ebx, 2
    jmp spi_write_more_word

spi_write_exit_aai:
    ; WRDI(0x04) 退出 AAI 模式
    call spi_enter
    jnz spi_write_done
    mov al, 0x04
    call spi_send_byte
    call spi_exit
    cmp si, 0
    je spi_write_done

spi_write_only_byte:
    call spi_wren
    call spi_enter
    jnz spi_write_done
    mov al, 0x02             ; Byte-Program
    call spi_send_byte
    call spi_send_addr
    mov al, [es:di]
    call spi_send_byte
    call spi_exit
    call spi_wait_wip

spi_write_done:
    popa
    ret

; ---- 010A: AFH AAI-Byte-Program (时序同原版 CH364PGM.COM 0x89A)----
; WREN 一次 -> 首字节 AFH+地址+数据 -> 后续每字节 AFH+数据(不再发地址)
; 每字节后等 WIP -> 全部写完 WRDI(0x04) 退出 AAI
spi_write_afh:
    pusha
    test si, si
    jz spi_write_afh_done
    call spi_wren
    ; 首字节(带 24 位地址)
    call spi_enter
    jnz spi_write_afh_done
    mov al, 0xAF
    call spi_send_byte
    call spi_send_addr
    mov al, [es:di]
    inc di
    call spi_send_byte
    call spi_exit
    call spi_wait_wip
    dec si
    jz spi_write_afh_exit
spi_write_afh_loop:
    call spi_enter
    jnz spi_write_afh_done
    mov al, 0xAF
    call spi_send_byte
    mov al, [es:di]
    inc di
    call spi_send_byte
    call spi_exit
    call spi_wait_wip
    dec si
    jnz spi_write_afh_loop
spi_write_afh_exit:
    ; WRDI(0x04) 退出 AAI 模式
    call spi_enter
    jnz spi_write_afh_done
    mov al, 0x04
    call spi_send_byte
    call spi_exit
spi_write_afh_done:
    popa
    ret

; ---- 未知芯片: 0x02 Byte-Program(两芯片手册都有,最保守)----
; 每字节: WREN -> 0x02 + 24位地址 + 1 字节 -> 等 WIP
spi_write_02:
    pusha
spi_write_02_loop:
    test si, si
    jz spi_write_02_done
    call spi_wren
    call spi_enter
    jnz spi_write_02_done
    mov al, 0x02
    call spi_send_byte
    call spi_send_addr
    mov al, [es:di]
    call spi_send_byte
    call spi_exit
    call spi_wait_wip
    inc di
    inc ebx
    dec si
    jmp spi_write_02_loop
spi_write_02_done:
    popa
    ret

; 发送 2 字节(ES:DI),DI+=2,SI-=2(调用前保证 SI>=2)
spi_send_word:
    mov al, [es:di]
    inc di
    call spi_send_byte
    mov al, [es:di]
    inc di
    call spi_send_byte
    sub si, 2
    ret

; 读取:EBX=地址,SI=字节数,ES:DI=目标缓冲。0x03 读
; mode 2 用 SPIDR 快通道(与原版 CH364PGM.COM 一致);mode<2 走位操作接收
spi_read:
    pusha
    call spi_enter
    jnz spi_read_done
    mov al, 0x03         ; Read
    call spi_send_byte
    call spi_send_addr

    cmp byte [mode], 2
    jb spi_read_bitbang  ; mode<2 -> 位操作接收

    ; ---- mode 2: SPIDR 快通道(命令/地址已由位操作发完)----
    mov dl, 0xfe         ; SPIDR
    in al, dx            ; 读一次 SPIDR 启动传输(丢弃)
    dec dl               ; SPICR (0xFD)
    in al, dx            ; 读 SPICR
    test al, 0x20        ; bit5: 0=31.3MHz, 1=15.6MHz
    jne spi_read_slow    ; bit5=1 -> 每字节等 busy

    ; bit5=0: 连续快读
    inc dl               ; SPIDR
spi_read_fast:
    in al, dx
    mov [es:di], al
    inc di
    dec si
    jnz spi_read_fast
    jmp spi_read_finish

spi_read_slow:
    ; 每字节等 SPICR bit4(busy)清零(此时 dl=0xFD)
spi_read_slow_wait:
    in al, dx
    test al, 0x10
    jne spi_read_slow_wait
    inc dl               ; SPIDR
    in al, dx
    mov [es:di], al
    inc di
    dec si
    mov dl, 0xfd         ; 回 SPICR
    jnz spi_read_slow_wait
    jmp spi_read_finish

spi_read_bitbang:
spi_read_byte:
    call spi_recv_byte
    mov [es:di], cl
    inc di
    dec si
    jnz spi_read_byte

spi_read_finish:
    call spi_exit
spi_read_done:
    popa
    ret

; ---------------------------------------------------------------------
; 字符/字符串输出(INT 10h 0Eh)
; ---------------------------------------------------------------------
putc:
    pusha
    mov ah, 0x0e
    mov bx, 7
    int 0x10
    popa
    ret

print:
    pusha
print_loop:
    lodsb
    cmp al, '$'
    je print_done
    mov ah, 0x0e
    mov bx, 7
    int 0x10
    jmp print_loop
print_done:
    popa
    ret

crlf:
    mov al, 13
    call putc
    mov al, 10
    call putc
    ret

; 打印 EAX 为 8 位十六进制
print_hex32:
    pusha
    mov edx, eax
    mov cx, 8
print_hex_loop:
    rol edx, 4
    mov al, dl
    and al, 0x0f
    cmp al, 10
    jb print_hex_digit
    add al, 'A'-10
    jmp print_hex_out
print_hex_digit:
    add al, '0'
print_hex_out:
    mov ah, 0x0e
    mov bx, 7
    int 0x10
    loop print_hex_loop
    popa
    ret

; AL = 一个十六进制位(0..15)
put_nib:
    pusha
    cmp al, 10
    jb put_nib_d
    add al, 'A'-10
    jmp put_nib_p
put_nib_d:
    add al, '0'
put_nib_p:
    mov ah, 0x0e
    mov bx, 7
    int 0x10
    popa
    ret

; AL = 字节,打印 2 位十六进制
print_hex8:
    pusha
    mov bl, al
    shr al, 4
    and al, 0x0f
    call put_nib
    mov al, bl
    and al, 0x0f
    call put_nib
    popa
    ret

; DS:SI = 缓冲,CX = 字节数,按十六进制打印(空格分隔)
dump_hex:
    pusha
dump_hex_loop:
    mov al, [si]
    call print_hex8
    mov al, ' '
    call putc
    inc si
    loop dump_hex_loop
    popa
    ret

; ---------------------------------------------------------------------
; 数据区
; ---------------------------------------------------------------------
io_base:    dw 0
mode:       db 2
file_handle:dw 0
file_size:  dd 0
flash_addr: dd 0
chunk_size: dw 0
sector_count: dd 0
exp_byte:   db 0
act_byte:   db 0
mismatch_addr: dd 0
read_blocks: db 0
chip_mfr:   db 0
chip_dev:   db 0
chip_kind:  db 0
chip_cap:   dd 0
out_filename: db 'CH364PGM.BIN',0
filename:   times 64 db 0

banner:      db 13,10,'CH364PB2 - CH366 SPI Flash writer (SST25VF010A/080B)',13,10,'$'
msg_usage:   db 13,10
             db '* It read or write FlashROM of CH36X (SST25VF010A / SST25VF080B) under DOS/FreeDOS',13,10
             db '* To write binary data into FlashROM, COMMAND:  CH364PB2  data_file_name',13,10
             db '* To read 64KB FlashROM and save to file CH364PGM.BIN, COMMAND:  CH364PB2  .',13,10
             db '* To read 2^n *64KB (n=4 for 1MB) FlashROM and save, COMMAND:  CH364PB2  .n',13,10
             db '* (Chip ID is read first; write command auto-selected: 010A=AAI 0xAF, 080B=AAI 0xAD)',13,10
             db 13,10,'$'
msg_notfound:db 13,10,'* CH36X ROM card not found',13,10,'$'
msg_found:   db 'Card found, I/O base = ','$'
msg_flashid: db 13,10,'Flash ID = ','$'
msg_chip_080b: db '  SST25VF080B (1MB), write: AAI-Word 0xAD',13,10,'$'
msg_chip_010a: db '  SST25VF010A (128KB), write: AAI-Byte 0xAF',13,10,'$'
msg_chip_020b: db '  SST25VF020B (256KB), write: Byte-Program 0x02',13,10,'$'
msg_chip_040b: db '  SST25VF040B (512KB), write: Byte-Program 0x02',13,10,'$'
msg_chip_016b: db '  SST25VF016B (2MB), write: Byte-Program 0x02',13,10,'$'
msg_chip_032b: db '  SST25VF032B (4MB), write: Byte-Program 0x02',13,10,'$'
msg_chip_unknown: db '  unknown model, write: Byte-Program 0x02',13,10,'$'

; 芯片识别表: 每项 8 字节 = db 设备ID, db 命令集, dd 容量(字节), dw 型号串偏移
;   命令集: 0 = ADH AAI-Word, 1 = AFH AAI-Byte, 2 = 0x02 Byte-Program
;   设备ID = 0 为表结束标记; 仅当厂商ID = 0xBF(SST) 时才查表
chip_tbl:
    db 0x8E, 0
    dd 0x100000                 ; SST25VF080B  1MB
    dw msg_chip_080b
    db 0x49, 1
    dd 0x020000                 ; SST25VF010A  128KB
    dw msg_chip_010a
    db 0x8C, 2
    dd 0x040000                 ; SST25VF020B  256KB
    dw msg_chip_020b
    db 0x8D, 2
    dd 0x080000                 ; SST25VF040B  512KB
    dw msg_chip_040b
    db 0x41, 2
    dd 0x200000                 ; SST25VF016B  2MB
    dw msg_chip_016b
    db 0x4A, 2
    dd 0x400000                 ; SST25VF032B  4MB
    dw msg_chip_032b
    db 0x00, 2
    dd 0
    dw msg_chip_unknown         ; 结束标记项(设备ID=0)
msg_id_err:  db 13,10,'* Flash ID read error',13,10,'$'
msg_toobig:  db 13,10,'* Data length exceeds Flash capacity',13,10,'$'
msg_size:    db 13,10,'Data length = ','$'
msg_erase:   db 'Erasing ','$'
msg_write:   db 'Writing  ','$'
msg_verify:  db 'Verifying','$'
msg_openerr: db 13,10,'* Error open source file',13,10,'$'
msg_ioerr:   db 13,10,'* Error read source file',13,10,'$'
msg_verify_err: db 13,10,'* Error verifying data',13,10,'$'
msg_src_hdr: db 'src: $'
msg_rd_hdr:  db 'rd : $'
msg_mismatch: db 13,10,'Mismatch @ ','$'
msg_exp:     db ' expect=','$'
msg_got:     db ' got=','$'
msg_ok:      db 13,10,'* OK! written & verified',13,10,'$'
msg_reading: db 13,10,'* Start reading 64KB FlashROM',13,10,'$'
msg_saving:  db 13,10,'* Start saving data to file CH364PGM.BIN',13,10,'$'
msg_read_ok: db 13,10,'* OK!  read & saved',13,10,'$'
msg_read_err: db 13,10,'* FlashROM read error, maybe locked',13,10,'$'
msg_create_err: db 13,10,'* Error create file CH364PGM.BIN',13,10,'$'
msg_save_err: db 13,10,'* Error saving data into file CH364PGM.BIN',13,10,'$'
