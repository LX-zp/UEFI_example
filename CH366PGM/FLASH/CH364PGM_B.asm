; =====================================================================
; CH364PGM_B.COM  --  SST25VF080B (B 系列) 页写烧写器 for CH366
;
; 与原 CH364PGM.COM 的区别:
;   原程序对 SST 芯片用 0xAF (AAI) 编程,SST25VF080B 不支持 AAI,导致
;   写入被静默忽略(读回全 0xFF)。本程序统一改用标准 0x02 页写。
;
; 寄存器/端口(mode 2 = CH366/367/368,与原程序一致):
;   位操作端口 = I/O base + 0xE8  (bit1=SCL, bit2=SCS, bit6=SDX方向, bit7=SDX数据)
;   读输入端口 = I/O base + 0xEA  (bit7 = SDX 输入)
;   SPICR      = I/O base + 0xFD  (未用,本程序全走位操作)
;   SPIDR      = I/O base + 0xFE  (未用)
;
; 用法:
;   CH364PGM_B  <data_file>
;   写入:读文件 -> 解锁 -> 擦除(0x20 4KB) -> 0x02 页写 -> 0x03 回读校验
;
; 汇编(FreeDOS/Windows 下均可):
;   nasm -f bin -o CH364PGM_B.COM CH364PGM_B.asm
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

    ; 解锁块保护(WREN + WRSR 0x00)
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
    mov ebx, [flash_addr] ; 地址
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
; 出参:CF=0 且 io_base/mode 已填;CF=1 未找到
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

; 写入:EBX=地址,SI=字节数,ES:DI=源缓冲。
; SST25VF080B 的 0x02 是 Byte-Program(每次只写 1 字节),
; 所以每字节都要重发 0x02 + 地址(不能一页连续写)。
spi_write:
    pusha
spi_write_byte:
    call spi_wren
    call spi_enter
    jnz spi_write_done
    mov al, 0x02         ; Byte-Program
    call spi_send_byte
    call spi_send_addr
    mov al, [es:di]
    inc di
    call spi_send_byte   ; 数据字节(位操作)
    call spi_exit
    call spi_wait_wip
    inc ebx
    dec si
    jnz spi_write_byte
spi_write_done:
    popa
    ret

; 读取:EBX=地址,SI=字节数,ES:DI=目标缓冲。0x03 读
spi_read:
    pusha
    call spi_enter
    jnz spi_read_done
    mov al, 0x03         ; Read
    call spi_send_byte
    call spi_send_addr
spi_read_byte:
    call spi_recv_byte
    mov [es:di], cl
    inc di
    dec si
    jnz spi_read_byte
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
filename:   times 64 db 0

banner:      db 13,10,'CH364PGM_B - SST25VF080B page-program writer for CH366',13,10,'$'
msg_usage:   db 13,10,'Usage: CH364PGM_B <data_file>',13,10,'$'
msg_notfound:db 13,10,'* CH36X ROM card not found',13,10,'$'
msg_found:   db 'Card found, I/O base = ','$'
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
