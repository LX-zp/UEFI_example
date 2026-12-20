; DEMO for CH366/CH367/CH368
;
; App-Demo 演示版应用程序
;
; for Boot ROM module V4.0
;
;
;   HZ_LIB.EXE   从汇编源程序中找出汉字并生成专用小字库, 同时支持其它语种(需更换BOOTFONT.BIN点阵字库文件)
;                用法: " HZ_LIB   DEMO40.ASM ", 生成压缩后的专用字库文件: DEMO40.ZF, 可以直接包含到源程序中
;   BRM20MK.COM  将链接后的可执行目标文件并转换成ROM格式二进制数据镜像文件, 同时根据需要压缩指定的数据
;                用法: " BRM20MK  DEMO40.EXE ", 生成标准ROM格式数据文件: DEMO40.BIN, 可以直接编程到ROM芯片中
;   BRM20RUN.COM 在DOS下以ISA总线扩展ROM卡的方式模拟运行ROM程序, 可用来检测ROM程序, 或在Windows 98下截取界面图片
;                用法: " BRM20RUN DEMO40.BIN ", 在提示ROM初始化后, 有可能直接进入应用程序或者在按回车键后进入
;
;   编译/链接工具 TASM 3.0,  TLINK 2.0  (MASM工具的操作方法与此类似)
;       编译:    TASM     DEMO40.ASM                         生成  DEMO40.OBJ
;       链接:    TLINK    DEMO40.OBJ, , , BRM_LIB.LIB        生成  DEMO40.EXE
;       压缩:    BRM20MK  DEMO40.EXE                         生成  DEMO40.BIN
;       模拟:    BRM10RUN DEMO40.BIN                         在DOS下模拟ROM程序,或者CH362RUN.COM
;       DEMO40.BIN 可以直接下载或者编程到ROM芯片中
;
;   上述操作的批处理文件是BRM.BAT，使用方法:  BRM  DEMO40
;
;
; 用户可定义常量
CONST_VENDOR_ID	EQU   1C00H            ;PCI/PCIE卡扩展ROM的厂商ID
;CONST_VENDOR_ID	EQU   0000H            ;PCI/PCIE卡扩展ROM的厂商ID
;上面两行必须二选一，选择第一行则可以在WINDOWS下发现PCI/PCIE卡新硬件，安装驱动后可以实现WINDOWS下的控制，
;                    选择第二行则插上PCI/PCIE卡后，WINDOWS下不会提示发现新硬件，但在极个别主板上也不会正常工作，
;   建议是默认选择第一行，保证主板兼容性，但在进入扩展ROM程序后，调用_CH367_WR_CFG修改VID为0000H，避免WINDOWS发现新硬件
CONST_DEVICE_ID	EQU   5031H            ;PCI/PCIE卡扩展ROM的设备ID
;CONST_VEN_ID_EX	EQU   CONST_VENDOR_ID  ;ROM中提供的外部ID的厂商ID
CONST_CLASS_ID	EQU   01H              ;PCI/PCIE卡的主分类代码,海量存储控制器
CONST_CLASS_SID	EQU   80H              ;PCI/PCIE卡的子分类代码,其它未定义的子类
CONST_THIS_SIG	EQU   'omeD'           ;ROM标识字符串'Demo',最长4个字符,也可以是四字节数据,用于区分和识别各种ROM
CONST_THIS_VER	EQU   40H              ;ROM当前版本号,高4位为主版本,低4位为子版本
CONST_THIS_INF	EQU   'This is a Demo !' ;ROM信息字符串,最长30个字符,仅仅是放在ROM中
;
WINDOWS_WIDTH	EQU   30H              ;主窗口宽度,仿WINDOWS界面窗口的宽度,不必定义
MAX_WIN_WIDTH	EQU   3CH              ;主窗口的最大宽度,仿WINDOWS界面窗口的宽度,不必定义
;
CONST_CHIP_NAME	EQU   366H             ;PCI/PCIE芯片的名称CH366
;CONST_ROM_LEN	EQU   6000H            ;定义基本ROM数据的总长度,不定义时则为默认值,优先使用小值,但不小于BRM20MK工具产生BIN文件时提示的终止地址
;
;*******************************************************************************************************************
;
; TASM 3.0 / TLINK 2.0 / TLIB 2.0
;
; BROM库, 提供: 标准的ROM头定义,常用常量和结构定义,常用功能子程序及其变量(以下划线开头)
; 需要应用程序初始化的变量: _WIN_LAST_TITLE, _WIN_LAST_WIDTH, _BUTTON_CONFIRM, _DISK_INF_BUF
INCLUDE			BRM_LIB.ASM
; 默认情况下,链接时包含了所有用到的和未用到的子程序代码,所以目标文件较大,浪费了闪存ROM容量,
; 避免浪费的方法是:用BRM_LIB.ASM文件的副本,从其中删除或者注释掉未用到的子程序的声明,那么链接时将自动去掉这些未用到的子程序代码
;
; 应用程序限制在48KB长度, 程序和数据在同一个段组内, 该段组分为三个不同功能的段, 三个段使用相同的段地址, 在内存中的排放顺序是
; 1. SYSTEM_SEG   系统段存放不能压缩的程序和数据, 例如ROM头和初始化程序, 通常应用程序需要加密压缩, 不宜放在这个段
; 2. COMPRESS_SEG 压缩段存放可以压缩的程序和数据, 例如功能子程序和应用程序, 压缩段的程序和数据也可以放到系统段, 反之则不一定行
; 3. BUFFER_SEG   缓冲段存放已经通过外部工具软件压缩后的程序和数据, 以及无需初始化的缓冲区和变量, 例如字库和临时缓冲区
;
;   |-----------------------RAM_LENGTH------------------------|    应用程序可用空间, ROM的内存映象RAM, 48KB
;   |-SYSTEM_SEG-|-------COMPRESS_SEG-------|--BUFFER_SEG--|       汇编链接后, 即压缩前的数据排放, <48KB
;   |-SYSTEM_SEG-|-COMPRESS_SEG-|-LIB-|     |--BUFFER_SEG--|       工具软件处理后, 即压缩后的数据排放, <32KB
;   |-------------ROM_LENGTH------------|                          最终产生的ROM, 32KB
;
;   其中LIB为存放于BUFFER_SEG的已压缩字库,被工具软件处理后复制到已压缩数据的尾部
;
;*******************************************************************************************************************
;
;
; 系统段
SYSTEM_SEG		SEGMENT BYTE PUBLIC 'CODE' USE16
;
				DB    '$Zip$',00H       ;标志字符串用于工具程序定位随后的压缩数据表
				DW    OFFSET COMPRESS_START ;指定压缩后数据的存放地址偏移,通常是压缩段的起始地址
;
ROM_ZIP_TABLE	LABEL BYTE
; 压缩段起始地址, 压缩段终止地址, 无段校正同址输出, 压缩存储, 解压缩输出
				ZIP_DATA_RECORD <OFFSET COMPRESS_START,OFFSET COMPRESS_END,OFFSET COMPRESS_START,80H,0C0H>
; 英文字库数据起始地址, 终止地址, 段校正输出到堆栈段(下移32KB), 解压缩输出
				ZIP_DATA_RECORD <OFFSET ZIP_ASC_START,OFFSET ZIP_ASC_END,CONST_ASC_FONT,80H-08H,40H>
; 汉字库数据起始地址, 终止地址, 段校正输出到堆栈段(下移32KB), 解压缩输出
				ZIP_DATA_RECORD <OFFSET ZIP_HZ_START,OFFSET ZIP_HZ_END,CONST_HZ_FONT,80H-08H,40H>
				DW    0FFFFH           ;压缩数据表终止标志
;
SYSTEM_SEG		ENDS
;
;
; 缓冲段
BUFFER_SEG		SEGMENT DWORD PUBLIC 'CODE' USE16
;
; 下面调入界面程序所用到的英文字库,已经压缩好
ZIP_ASC_START	LABEL BYTE
INCLUDE			BRM10ASC.ZF            ;压缩后的英文点阵字库,包含所有能显示的英文字符,这是通用英文字库
ZIP_ASC_END		LABEL BYTE
;
; 下面调入界面程序所用到的汉字库,已经压缩好
ZIP_HZ_START	LABEL BYTE
INCLUDE			CH366DM.ZF             ;压缩后的汉字点阵字库,仅仅包含这个应用程序用到的汉字字符,由工具软件HZ_LIB.EXE自动生成
ZIP_HZ_END		LABEL BYTE
				DB    00H              ;结束字符
;
;
; 存放检测到的逻辑盘的参数信息, 如果用到硬盘存取以及文件输入输出功能子程序就可能会用到
DISK_INFORM_BUF	DB    10H DUP ( SIZE LOGIC_DISK_PARA DUP (?) ) ;所有逻辑盘的参数缓冲区域,至少能存放16个记录
;
; 临时非初始化变量, 如果在ROM长度之外则不会被初始化
BUFFER			DB    1000H DUP (?)    ;通用缓冲区,长度4KB,与程序和数据在同一个段,所以使用方便,不同于THIS_BUF_SEG段址所指的缓冲区
THIS_ROM_ID		DD    ?                ;用于接收ROM的ID号,如果调用_INIT_ROM_ID子程序
;
;
BUFFER_SEG		ENDS
;
;
; 系统段
SYSTEM_SEG		SEGMENT BYTE PUBLIC 'CODE' USE16
;
;
STR_ROM_INIT1   DB    0DH,'ROM init-mode ',00H
STR_ROM_INIT2   DB    '#',0DH,0AH,07H,00H
;
; ROM初始化入口
BOOT_ROM_INIT:	PUSH  DX               ;保存寄存器
				PUSH  BX
;				MOV   DX,0003H         ;指定3号初始化方式
				MOV   DX,00FFH         ;根据外部引脚设定
BOOT_ROM_INIT0:	NOP
;############################ 以下到####为止的这段代码，仅用于CH366/CH367/CH368芯片的Flash-ROM在线编程，
; 可以用于频繁修改ROM程序的研发调试过程中，当程序员无意中修改代码出错导致ROM程序死机等无法进入操作系统时(从而无法再升级)，
; 可以插上GPI1/DIN引脚的跳线临时跳过ROM程序从而进入操作系统升级新的ROM程序，确保能够再修改再调试，正式产品中可以去掉这段代码
				PUSHA
				MOV   BX,AX            ;BIOS传送来的总线/设备/功能编号
				MOV   AX,0B109H
				MOV   DI,PC_BASE_ADDR0
				INT   1AH              ;I/O基址
				MOV   DX,CX
				MOV   DL,CH367_GPIR
				IN    AL,DX            ;读取外部引脚的状态信息
				AND   AL,02H           ;检查位1即GPI1/DIN引脚
				JNZ   SHORT BOOT_ROM_NORMAL ;GPI1/DIN引脚是默认的高电平,说明没有跳线,正常继续
				MOV   BX,OFFSET OFFSET STR_SKIP_ROM
				CALL  _PUT_TEXT        ;提示已经检测到跳线，但是仍然需要在此之前按下Ctrl键才能生效
				PUSH  DS
				XOR   AX,AX
				MOV   DS,AX
				TEST  BYTE PTR DS:[0417H],04H ;检测Ctrl键
				POP   DS
				JZ    SHORT BOOT_ROM_NORMAL ;Ctrl键未按下,用户选择正常继续
				POPA
				POP   BX
				POP   DX
				RETF                   ;检测到跳线和Ctrl键，所以临时禁止ROM程序，确保能够进操作系统
STR_SKIP_ROM	DB    0DH,0AH,'Press Ctrl to skip BootROM',0DH,0AH,00H
BOOT_ROM_NORMAL:	POPA
;############################ 以下到****为止的这段代码，用于演示在解压缩之前包括扩展ROM初始化期间读写外部的EEPROM 24CXX
; 以下是读写I2C存储器24C02芯片的例子
;				PUSHA
;				MOV   AL,57H           ;待写的数据
;				MOV   BX,0019H         ;指定写入地址,向地址0019H的单元写入数据
;				CALL  _CH363X_I2C7_BYTE_W ;向11位地址的I2C存储设备写入数据,支持24C01/02/04/08/16
;				MOV   BX,0023H         ;指定读取地址,从地址0023H的单元读取数据
;				CALL  _CH363X_I2C7_BYTE_R ;从11位地址的I2C存储设备读取数据,支持24C01/02/04/08/16
;				MOV   AH,AL            ;从23H地址EEPROM中读取的数据
;				POPA
;****************************
;############################ 以下到****为止的这段代码，用于演示在解压缩之前包括扩展ROM初始化期间读写CH366/CH367/CH368芯片的Flash-ROM
;				PUSH  ES
;				PUSHA
;				MOV   BX,AX
;;;				MOV   AX,0B109H
;;;				MOV   DI,PC_BASE_ADDR0
;;;				INT   1AH              ;读取I/O基址,可以由_INIT_ROM子程序实现
;;;				AND   CL,0F0H
;;;				MOV   CS:IO_BASE_ADDR,CX ;保存PCI/PCIE芯片的I/O基址
;				MOV   EBX,00001234H    ;从起始地址00001234H开始读出若干个字节
;				MOV   SI,0056H         ;读取的字节数
;				MOV   DI,789AH
;				MOV   ES,DI
;				MOV   DI,0BCDEH        ;ES:DI 读出后的存放缓冲区
;				CALL  _CH364X_FLASH_READ ;解压缩之前,从Flash-ROM存储器读取数据块
;				JNZ   FLASH_ERROR      ;失败(存储器可能被完全锁定)
;				MOV   AX,ES:[DI]       ;已读出的数据
;				POPA
;				POP   ES
;****************************
;				MOV   CS:_STR_ROM_HD_FAIL,00H ;将该字符串首字节清0则ROM_INT19不检查硬盘是否就绪
				MOV   BX,OFFSET _ROM_INT19 ;指定新INT19程序的偏移地址_ROM_INT19,这里使用库本身提供的处理程序
						       ;库本身提供的_ROM_INT19在初始化完成后将调用用户应用程序MAIN_ENTRY
				CALL  _INIT_ROM        ;使用库本身提供的ROM初始化程序,返回DL为实际使用的初始化方式
;
; 显示初始化方式
				PUSH  AX
				MOV   BX,OFFSET OFFSET STR_ROM_INIT1
				CALL  _PUT_TEXT        ;这是应用系统的处理例子,提示字符串
				MOV   AL,DL
				ADD   AL,30H           ;初始化模式0/1/2/3
				MOV   AH,0EH
				MOV   BX,0007H
				INT   10H              ;这是应用系统的处理例子,显示初始化方式
				MOV   BX,OFFSET OFFSET STR_ROM_INIT2
				CALL  _PUT_TEXT        ;这是应用系统的处理例子,提示字符串
				POP   AX
;
				POP   BX
				POP   DX
				RETF                   ;ROM初始化完成后返回,必须是远程返回
;
;
; 加载剩余ROM数据的子程序入口, 必须定义
LOAD_MORE_ROM:	RET                    ;加载完剩余ROM数据后必须返回
;
;
; 这里是其它不能压缩的程序或者数据
;               ......
;
SYSTEM_SEG		ENDS
;
;
; 压缩段
COMPRESS_SEG	SEGMENT BYTE PUBLIC 'CODE' USE16
;
;
; 以下是用户应用程序和数据
; 变量
LIST_BOX1       DB    00H
LIST_BOX2       DB    02H                                               ;list_box初始选项值
CHECK_BOX1      DB    01H                                               ;Check_box初始值,0禁止,1选取
EDIT_BOX_BUF    DB    ' English !',00H                                  ;edit_box初始值
;
STR_SHOW_ID     DB    'Show ROM ID 1 seconds:  ',00H
STR_GROUP_1		DB    ' 分组暗线框 ',00H
STR_PARAMETER1  DB    '您想知道什么? : &          ',00H
				DB    04H,' 作者的姓 ',00H,' 作者的名 ',00H,' 作者生日 ',00H,' PCIE芯片 ',00H
STR_PARA1_ITEM  DB    04H,' 敝人姓W  ',00H,' 简称WCH  ',00H,'   保密   ',00H,'  CH366   ',00H  ;首字节为选项数
STR_INFORM1     DB    18H                                               ;18H为动态调色命令/灰色
				DB    '这是您要的信息: ',12H,'&         ',00H            ;12H为动态调色命令/绿色
STR_PARAMETER2  DB    '这是List_Box  : &          ',00H                 ;&为输出定位符
				DB    05H,'  First   ',00H,'  第2项   ',00H,'  第3项   ',00H   ;首字节为选项数
				DB    '  第4项   ',00H,'  第5项   ',00H
STR_PARAMETER3  DB    '    这是一个Check_Box样例  ',00H                 ;Check_BOX空两格放"钩"符
STR_PARAMETER4  DB    '这是Edit_Box :  &          ',00H                 ;&为输出定位符
STR_EDIT_BOX    DB    '这是EDIT_BOX中的数据:',00H
STR_PARA_KEY    DB    11H,'空格键/PgUp/PgDn',10H,' 修改   ',11H,'TAB',10H,' 下一个',00H  ;11H为动态调色命令/蓝色,10为黑色
STR_YES_NO      DB    02H,' 确定 ',00H,' 取消 ',00H
;
STR_TITLE       DB    '单芯片BootROM演示版 V4.0',00H                          ;窗口标题
STR_CONFIRM     DB    01H,' 确定 ',00H                                  ;如果需要仿WINDOWS界面的弹出式窗口应用就必须初始化这个确认字符串
;
NAME_PICTURE    DB    'C:\DEMO_PIC.BMP',00H                             ;例子图片文件名
NAME_SAVE_FILE  DB    'C:\EDIT_BOX.TXT',00H                             ;可以带子目录,例如C:\WINDOWS\SYSTEM\FILE.TXT
;
STR_MENU_LEN    DB    06H              ;以下供5个菜单项
STR_MENU_BMP    DB    ' 显示硬盘上的C:\DEMO_PIC.BMP图片 ',00H
STR_MENU_WRITE  DB    '保存EDIT_BOX内容到C:\EDIT_BOX.TXT',00H
STR_MENU_DISK   DB    '   分析第一物理硬盘并显示信息    ',00H
STR_MENU_WIN    DB    '    在仿WINDOWS界面中设定参数    ',00H
STR_MENU_EXIT   DB    '   退出 (或按ESC键查看芯片说明)  ',00H
STR_MENU_ZIPBMP	DB    '显示FlashROM后32KB压缩过的BMP图片',00H
;
STR_EXIT        DB    '您真的想退出本程序吗?',0DH,0AH                     ;0DH回车,0AH转行
				DB    '   欢迎您下次再来 !',00H
				DB    12H,' 确定 ',00H,' 取消 ',00H                      ;首字节高4位为默认选项号1,低4位为选项数
;
STR_SELF		DB    'PCIE芯片CH366是带Flash-ROM内存的CH367',0DH,0AH
				DB    '专用于扩展ROM卡(还原卡/保护卡/隔离卡)',0DH,0AH
				DB    'Flash容量为64K到1M字节,支持在线电擦写',0DH,0AH
				DB    'CH366的特点: 专业,美观,保密,便宜,省心',0DH,0AH,11H
				DB    '网站: http://wch.cn 邮件: tech@wch.cn',0DH,0AH
				DB    '当前CH366设定:INT#=&,GPI1/DIN=&,SDA=&',0DH,0AH,10H
				DB    '按任意键直接返回,如需完全锁定FlashROM',0DH,0AH
				DB    '即禁止读写,请按TAB键,锁定后须重启解锁',0DH,0AH
				DB    '如需改VID为0防止提示新硬件,请按回车键',00H
;
STR_LOCK_OK     DB    'Flash-ROM已被锁定,除非重启否则无法读写',00H,0FFH                            ;最后的0FFH表示使用默认的确认按钮
STR_VID0_OK     DB    'VendorID已改为0,进入Windows不提示新硬件',00H,0FFH                            ;最后的0FFH表示使用默认的确认按钮
;
STR_SHUTDOWN    DB    '如何退出?',00H
				DB    03H,' 返回 ',00H,' 重启 ',00H,' 关机 ',00H         ;首字节高4位为默认选项号1,低4位为选项数
;
STR_FLASH_ERR	DB    'Flash-ROM存取失败,可能是被完全锁定,',0DH,0AH
				DB    '复位或者重新启动后将自动解锁',00H,0FFH                            ;最后的0FFH表示使用默认的确认按钮
;
STR_WAIT        DB    '分析硬盘 ...',00H,00H                             ;最后的00H表示不等待按键
STR_HD_TABLE    DB    14H,'引导',10H,'  分区  文件系统  容量(MB)  剩余(MB)',00H    ;首字节14H为动态调色命令/红色,10为黑色
STR_HD_STYLE    DB    '      &:    &        $6        $6     ',00H       ;&和$为输出定位符,$6表示输出6位数
STR_HD_KEY      DB    11H,'空格键',10H,'      修改',00H                  ;首字节11H为动态调色命令/蓝色,10H为动态调色命令/黑色
STR_HD_BUTTON   DB    12H,' 返回 ',00H,' 取消 ',00H                      ;首字节高4位为默认选项号1,低4位为选项数
STR_HD_FAT      DB    05H,' ??? ',00H,'FAT12',00H,'FAT16',00H,'FAT32',00H,'NTFS ',00H      ;首字节为选项数
STR_HD_SAVE     DB    14H,'您不能确认,太危险了',00H,0FFH                  ;最后的0FFH表示使用默认的确认按钮
;
STR_PASSWORD    DB    '请输入密码(任意): ',00H
STR_RIGHT       DB    '密码正确,您太聪明了!',07H,00H,0FFH                 ;最后的0FFH表示使用默认的确认按钮
;
STR_SAVE_NOW    DB    '正在保存',00H,00H                                 ;最后的00H表示不等待按键
STR_SAVE_OK     DB    '文件已经保存',00H,0FFH                            ;最后的0FFH表示使用默认的确认按钮
;
;
; 用户应用程序
; 分析硬盘并显示其信息
ANALYZE_HD      PROC  NEAR
				PUSHAD
				MOV   AL,MAX_WIN_WIDTH ;最宽的窗口
				MOV   BX,OFFSET STR_MENU_DISK
				MOV   DX,0717H
				CALL  _PUT_WINDOWS     ;显示窗口
				MOV   AX,0700H         ;字符背景色7白色,前景色0黑色
				MOV   BX,OFFSET STR_WAIT
				MOV   DX,0F80H
				CALL  _PUT_STRING      ;提示稍等
				MOV   CX,0000H         ;没有多重引导信息
				CALL  _ANALYZE_HD      ;详细分析硬盘
;
;                               JC    ERROR            ;出错
;
				MOV   AL,00H
				CALL  _PUT_WINDOWS     ;恢复窗口
				MOV   AX,0700H
				MOV   BX,OFFSET STR_HD_TABLE
				MOV   DX,0980H
				CALL  _PUT_STRING      ;显示参数名称
				MOV   BX,OFFSET STR_HD_KEY
				MOV   DX,1380H
				CALL  _PUT_STRING      ;按键提示
				MOV   CH,00H           ;首次进入清0以显示所有逻辑盘的参数,为0则为非焦点状态,80H为焦点状态
SHOW_ALL_DISK:  MOV   CL,00H           ;逻辑盘计数
SHOW_ONE_DISK:  MOV   SI,OFFSET STR_HD_STYLE
				MOV   DI,OFFSET BUFFER
				CALL  _COPY_STRING     ;复制逻辑盘参数格式
				MOV   BX,DI
				MOVZX AX,CL
				IMUL  AX,SIZE LOGIC_DISK_PARA ;计算当前逻辑盘参数的偏移地址
				ADD   AX,OFFSET DISK_INFORM_BUF
				MOV   DI,AX            ;计算当前组逻辑盘参数的地址
				MOV   SI,OFFSET BUFFER+200H ;临时缓冲区
				MOV   AL,[DI].LOGIC_CHAR ;当前逻辑盘符
				MOV   [SI],AL
				MOV   BYTE PTR [SI+01H],00H ;临时缓冲区存放逻辑盘符和结束符
				CALL  _EMBED_STRING    ;在定位符处嵌入字符串,输出盘符
				MOV   SI,OFFSET STR_HD_FAT
				MOV   AL,[DI].LOGIC_FAT_CODE
				CALL  _SELECT_ITEM     ;搜索当前选项
				CALL  _EMBED_STRING    ;输出逻辑盘的FAT格式
				MOV   EAX,[DI].LOGIC_LENGTH ;逻辑盘总扇区数
				SHR   EAX,0BH          ;换算为MB单位
				CALL  _DATA_STRING     ;输出逻辑盘总容量
				MOV   EAX,[DI].LOGIC_FREE
				SHR   EAX,0BH          ;逻辑盘剩余扇区数换算为MB单位的容量
				CALL  _DATA_STRING     ;输出剩余容量
				MOV   AL,[DI].LOGIC_BOOT
				OR    AL,CH            ;可引导标志
				MOV   DH,CL
				ADD   DH,0BH           ;显示行号
				CALL  _PUT_CHECK_BOX   ;输出保护复选框
				MOV   [DI].LOGIC_BOOT,AL ;保护选项
				CMP   AH,80H
				JZ    ANALY_HD_RET     ;ESC键返回
				CMP   AH,00H
				JZ    ANALY_HD_SAVE    ;回车键保存
				CMP   AH,0FFH
				JNZ   SHORT SHOW_NEXT_DISK ;非UP键则继续下一个逻辑盘
				DEC   CL               ;UP键则回退
				CMP   CL,0FFH
				JZ    SHORT SHOW_NEXT_DISK ;已退到第一个复选框
				DEC   CL               ;回退
SHOW_NEXT_DISK: INC   CL
				CMP   CL,_DISK_TOTAL   ;检测到的逻辑盘总数
				JB    SHOW_ONE_DISK    ;继续下一个逻辑盘
				MOV   AL,CH
				MOV   BX,OFFSET STR_HD_BUTTON ;确认按钮
				MOV   DH,15H
				CALL  _PUT_BUTTON      ;显示确认和取消按钮
				MOV   CH,80H           ;置为焦点状态,首先将所有信息显示一遍,然后依次置焦点状态进行操作
				CMP   AH,80H
				JZ    ANALY_HD_RET     ;ESC键返回
				CMP   AH,00H
				JNZ   SHOW_ALL_DISK    ;不是回车键则继续,刷新显示
				CMP   AL,00H
				JNZ   ANALY_HD_RET     ;取消
ANALY_HD_SAVE:  MOV   AX,0080H
				MOV   BX,OFFSET STR_HD_SAVE
				CALL  _PUT_MESSAGE     ;提示确认信息
ANALY_HD_RET:   POPAD
				RET
ANALYZE_HD      ENDP
;
; 设置参数
SET_PARAMETER   PROC  NEAR
				PUSHA
				MOV   AL,WINDOWS_WIDTH
				MOV   BX,OFFSET STR_MENU_WIN
				MOV   DX,051AH
				CALL  _PUT_WINDOWS     ;显示系统参数设置主界面
				MOV   AX,0700H
				MOV   BX,OFFSET STR_PARA_KEY
				MOV   DX,1580H
				CALL  _PUT_STRING      ;按键提示
				MOV   AL,WINDOWS_WIDTH-04H
				MOV   BX,OFFSET STR_GROUP_1
				MOV   DX,070BH         ;窗口起始行号/终止行号
				CALL  _PUT_GROUP       ;画分组暗线框
				MOV   CH,00H           ;首次进入清0以显示所有参数,为0则为非焦点状态,80H为焦点状态
NEXT_PARAMETER: MOV   AL,LIST_BOX1     ;原选项
				OR    AL,CH            ;焦点状态
				MOV   BX,OFFSET STR_PARAMETER1 ;LIST_BOX1
				MOV   DH,08H
				CALL  _PUT_LIST_BOX    ;显示项目名称及其当前选项
				MOV   LIST_BOX1,AL     ;新选项
				CMP   AH,80H
				JZ    SET_PARA_RET     ;ESC返回
				CMP   AH,00H
				JZ    SET_PARA_SAVE    ;回车键保存
				CMP   LIST_BOX1,03H
				MOV   BX,OFFSET STR_INFORM1 ;返回信息,灰色显示
				MOV   AL,80H           ;单选框无效并且未选中
				JZ    SHORT PARA_HIDE_LIST ;禁止下一选项
				INC   BX               ;没有禁止下一选项,跳过首字节,灰色命令
				MOV   AL,01H           ;单选框有效并且选中
PARA_HIDE_LIST:	MOV   DX,0A20H
				CALL  _OUT_RADIO_BOX   ;显示高亮单选框
				MOV   AX,0703H
				MOV   DX,0A80H         ;第7行自动对中显示
				CALL  _PUT_STRING      ;显示项目名称,DX返回定位符所在位置
				MOV   AL,LIST_BOX1
				MOV   SI,OFFSET STR_PARA1_ITEM
				CALL  _SELECT_ITEM     ;在多选项字符串中选择指定的选项字符串
				MOV   BX,SI
				MOV   AX,0704H
				CALL  _PUT_STRING      ;显示当前选项
				MOV   AL,LIST_BOX2
				OR    AL,CH            ;焦点状态
				MOV   BX,OFFSET STR_PARAMETER2 ;LIST_BOX2
				MOV   DH,0DH
				CALL  _PUT_LIST_BOX    ;显示项目名称及其当前选项
				MOV   LIST_BOX2,AL
				CMP   AH,80H
				JZ    SET_PARA_RET     ;ESC返回
				CMP   AH,00H
				JZ    SET_PARA_SAVE    ;回车键保存
PARA_BOX_BACK1: MOV   AL,CHECK_BOX1
				OR    AL,CH
				MOV   BX,OFFSET STR_PARAMETER3 ;CHECK_BOX1
				MOV   DH,0FH
				CALL  _PUT_CHECK_BOX   ;显示项目名称及其当前选项
				MOV   CHECK_BOX1,AL
				CMP   AH,80H
				JZ    SET_PARA_RET     ;ESC返回
				CMP   AH,00H
				JZ    SET_PARA_SAVE    ;回车键保存
				CMP   AH,0FFH
				JZ    SHORT PARA_BOX_BACK1 ;UP键回退
				MOV   AX,0700H
				MOV   BX,OFFSET STR_PARAMETER4
				MOV   DX,1180H         ;第7行自动对中显示
				CALL  _PUT_STRING      ;显示项目名称,DX返回定位符所在位置
				MOV   AL,0AH           ;最大字符长度
				OR    AL,CH
				MOV   BX,OFFSET EDIT_BOX_BUF ;编辑缓冲区
				PUSH  CX
;
;                               MOV   CX,6020H         ;可接受字符上下限,不能接收小写字符
;
				MOV   CX,7E20H         ;可接受字符上下限,接收所有字符
				CALL  _PUT_EDIT_BOX    ;确认新密码
				POP   CX
				CMP   AH,80H
				JZ    SET_PARA_RET     ;ESC返回
				CMP   AH,00H
				JZ    SET_PARA_SAVE    ;回车键保存
				MOV   AL,00H
				CALL  _STRING_DECIMAL  ;如果输入的字符是数字则转换为数据
				PUSH  AX               ;转换后得到的数据
				MOV   AX,0703H
				MOV   BX,OFFSET STR_EDIT_BOX
				MOV   DX,1384H         ;保留4个字符位对中显示
				CALL  _PUT_STRING      ;提示信息
				MOV   AX,080FH         ;灰底白字
				POP   BX               ;数据
				MOV   DX,_CURSOR_LOCATE ;在当前光标位置显示,即接着上面的提示信息
				CALL  _SHOW_DATA       ;显示数据
				MOV   AL,CH
				MOV   BX,OFFSET STR_YES_NO
				MOV   DH,17H
				CALL  _PUT_BUTTON      ;显示确认和取消按钮
				MOV   CH,80H           ;再次进入置为80H以置操作焦点
				CMP   AH,80H
				JZ    SET_PARA_RET ;ESC返回
				CMP   AH,00H
				JNZ   NEXT_PARAMETER   ;TAB键继续
				CMP   AL,00H
				JNZ   SET_PARA_RET     ;取消
SET_PARA_SAVE:
SET_PARA_RET:   POPA
				RET
SET_PARAMETER   ENDP
;
; 用户的应用程序主入口, 必须定义
MAIN_ENTRY:		NOP
;
				MOV   _WIN_LAST_TITLE,OFFSET STR_TITLE ;如果需要仿WINDOWS界面的应用,就必须初始化成默认的窗口标题字符串
				MOV   _WIN_LAST_WIDTH,WINDOWS_WIDTH ;如果需要仿WINDOWS界面的应用,就必须初始化成默认的窗口宽度
				MOV   _BUTTON_CONFIRM,OFFSET STR_CONFIRM ;如果需要仿WINDOWS界面的弹出式窗口应用,就必须初始化成默认的确认单按钮字符串
				MOV   _DISK_INF_BUF,OFFSET DISK_INFORM_BUF ;如果需要硬盘分析及存取操作,就必须初始化指向一个逻辑盘信息缓冲区
;
				MOV   BX,OFFSET BUFFER ;存放插件程序
				CALL  _INIT_PLUG_IN    ;初始化插件程序,可选功能,建议使用该功能,用以随时软件升级,修正错误
;
				MOV   BX,OFFSET BUFFER ;存放ROM的ID号字符串
				CALL  _INIT_ROM_ID     ;初始化ROM的ID号,可选功能,用于防盗版的一卡一号功能
				MOV   THIS_ROM_ID,EAX  ;保存ROM的ID号
; 初始化完毕
				MOV   BX,OFFSET STR_SHOW_ID
				CALL  _PUT_TEXT        ;在文本方式下显示ROM信息
				MOV   BX,OFFSET BUFFER
				CALL  _PUT_TEXT        ;在文本方式下显示ROM的ID号
				MOV   AX,03E8H
				CALL  _DO_DELAY        ;延时1000毫秒
;
; 以下是读写I2C存储器24C02芯片的例子
;				MOV   AL,57H           ;待写的数据
;				MOV   BX,0019H         ;指定写入地址,向地址0019H的单元写入数据
;				CALL  _CH363_I2C7_BYTE_W ;向11位地址的I2C存储设备写入数据,支持24C01/02/04/08/16
;				MOV   BX,0023H         ;指定读取地址,从地址0023H的单元读取数据
;				CALL  _CH363_I2C7_BYTE_R ;从11位地址的I2C存储设备读取数据,支持24C01/02/04/08/16
;				MOV   AH,AL            ;从23H地址EEPROM中读取的数据
;
;
				CALL  _ENTER_GRAPH     ;进入图形显示方式
;
SHOW_MENU:		MOV   AL,WINDOWS_WIDTH
				MOV   BX,OFFSET STR_TITLE
				MOV   DX,0816H
				CALL  _PUT_WINDOWS     ;显示窗口
				MOV   BP,04H           ;初始选项值
				MOV   AX,BP
				MOV   BX,OFFSET STR_MENU_LEN
				CALL  _PUT_MENU        ;进行菜单选择
				MOVZX BP,AL            ;保存选项值
				CMP   AH,00H
				JZ    MENU_SELECTED ;确认选择
; 不是确认选择,显示说明
				MOV   AL,WINDOWS_WIDTH
				MOV   BX,OFFSET STR_TITLE
				MOV   DX,0A15H
				CALL  _PUT_WINDOWS     ;显示窗口

				MOV   DX,IO_BASE_ADDR
				MOV   DL,CH367_GPIR
				IN    AL,DX            ;读取外部引脚的状态信息
				MOV   CL,AL

				MOV   SI,OFFSET STR_SELF
				MOV   DI,OFFSET BUFFER+10H
				CALL  _COPY_STRING     ;复制源字符串
				MOV   BX,DI
				MOV   SI,OFFSET BUFFER
				XOR   AX,AX
				BT    CX,03H           ;测试CH36X设定状态值的位3,对应PIN_INT#
				ADC   AL,30H
				MOV   [SI],AX          ;高电平对应1,低电平对应0
				CALL  _EMBED_STRING    ;将结果输出到源字符串中
				XOR   AX,AX
				BT    CX,01H           ;测试CH36X设定状态值的位1,对应PIN_GPI1/DIN
				ADC   AL,30H
				MOV   [SI],AX          ;高电平对应1,低电平对应0
				CALL  _EMBED_STRING    ;将结果输出到源字符串中
				XOR   AX,AX
				BT    CX,00H           ;测试CH36X设定状态值的位0,对应PIN_SDA
				ADC   AL,30H
				MOV   [SI],AX          ;高电平对应1,低电平对应0
				CALL  _EMBED_STRING    ;将结果输出到源字符串中
				MOV   AX,0700H
				MOV   DX,0C80H
				CALL  _PUT_STRING      ;接着显示当前设定值
				MOV   AX,0FFFFH
				CALL  _GET_KEY		   ;等待按键
				CMP   AL,09H
				JZ    SHORT MENU_HELP_TAB ;TAB键
				CMP   AL,0DH
				JNZ   SHORT SHOW_MENU   ;不是回车键则直接返回
				MOV   BX,0000H         ;配置空间0地址
				MOV   EAX,CONST_DEVICE_ID SHL 10H ;新的VendorID/DeviceID
				CALL  _CH367_WR_CFG    ;写PCIE的配置空间寄存器,只有在重新启动后才能恢复原值
				MOV   AX,0080H
				MOV   BX,OFFSET STR_VID0_OK
				CALL  _PUT_MESSAGE     ;弹出子窗口提示
				JMP   SHOW_MENU
MENU_HELP_TAB:	MOV   BL,0FFH
				CALL  _CH364_FLASH_LOCK ;完全锁定Flash-ROM，完全禁止所有读写操作，只有在重新启动后才能解锁
				MOV   AX,0080H
				MOV   BX,OFFSET STR_LOCK_OK
				CALL  _PUT_MESSAGE     ;弹出子窗口提示
				JMP   SHOW_MENU
;
MENU_SELECTED:  CMP   AL,00H
				JNZ   SHORT MENU_SEL1  ;不是选第1项
SHOW_PICTURE:   MOV   SI,OFFSET NAME_PICTURE
				MOV   BX,1000H
				PUSH  ES
				MOV   ES,BX            ;从1000:0000开始的78000H长度为文件缓冲区,图片文件较大
				MOV   BX,0000H
				MOV   ECX,00078000H    ;缓冲区长度
				CALL  _READ_HD_FILE    ;读取硬盘上的图片文件
				MOV   DI,OFFSET BUFFER ;保存原调色板数据
				CALL  _PUT_PICTURE     ;显示图片
				POP   ES
				MOV   AH,64H           ;等待时间100*55mS
				CALL  _GET_KEY         ;等待按键或者5秒超时
				CALL  _PUT_PIC_PALETT  ;恢复调色板
SHOW_PIC_ERR:   JMP   SHOW_MENU
MENU_SEL1:      CMP   AL,01H
				JNZ   MENU_SEL2        ;不是选第2项
				CALL  SAVE_FILE        ;保存文件
				JMP   SHOW_MENU
MENU_SEL2:      CMP   AL,02H
				JNZ   MENU_SEL3        ;不是选第3项
				CALL  ANALYZE_HD       ;分析硬盘并显示信息
				JMP   SHOW_MENU
MENU_SEL3:      CMP   AL,03H
				JNZ   MENU_SEL4        ;不是选第4项
				CALL  SET_PARAMETER    ;在仿WIN窗口中设置参数
				JMP   SHOW_MENU
MENU_SEL4:		CMP   AL,05H
				JZ    MENU_SEL5        ;不是选第5项
				NOP                    ;退出
				MOV   AX,00C0H         ;不清除原窗口,允许ESC键
				MOV   BX,OFFSET STR_EXIT
				CALL  _PUT_MESSAGE     ;弹出子窗口提示退出
				CMP   AH,00H
				JNZ   SHOW_MENU        ;不是确认选择
				CMP   AL,00H
				JNZ   SHOW_MENU        ;没有确认
				MOV   AX,0000H         ;先清屏
				MOV   BX,OFFSET STR_SHUTDOWN
				CALL  _PUT_MESSAGE     ;弹出子窗口提示如何退出
				CMP   AH,00H
				JNZ   SHOW_MENU        ;不是确认选择
				CALL  _QUIT_GRAPH      ;退出图形显示方式
				CMP   AL,01H
				JZ    REBOOT           ;选择重启
				CMP   AL,02H
				JZ    POWER_OFF        ;选择关机
; 直接返回DOS
				JMP   MAIN_RETURN
REBOOT:			CALL  _REBOOT_SYSTEM   ;重新启动
POWER_OFF:		CALL  _POWER_OFF       ;关闭计算机
;
MAIN_RETURN:	RET                    ;应用程序返回
;
; 本例只演示压缩及显示较简单和文件较小的图片，如果需用更复杂的应用，可以参考DEMO3X.ASM中的说明，例如两次压缩并分割为多块存放等等
;
; 将600x460x256色(最大为800x600x256色)的BMP格式的图片文件CH366DM.BMP, 用WZIP21.EXE压缩后, 产生CH366DM.ZB文件,
; 如果CH366DM.ZB文件较大, 可以改名后再次压缩, 从而确保文件较小可以直接放到ROM芯片中
; 本例子中，原BMP文件277078字节，压缩后为28263字节（如果再次压缩后为19141字节，有关两次压缩可参考DEMO40.ASM程序），
; 将该文件放置到64KB容量Flash-ROM的后32KB，程序运行后可以通过解压获得原始BMP数据并显示
;   BRM     CH366DM
;   WZIP21  CH366DM.BMP
;   COPY  /Y  CH366DM.BIN  /B  +  CH366DM.ZB  /B    CH366DM.64K
;              32K 主程序      +   32K 图片         (实际两者都不足32K)
;   将组合后最终产生的CH366DM.64K文件用CH364PGM.EXE工具程序在线写入CH366芯片的Flash-ROM中
;
; 以下是写FlashROM的步骤,先解锁/再擦除/最后写数据/可选地再进行写保护锁定:
;    _CH364_FLASH_LOCK(BL=00H,解除写保护)
;    _CH364_FLASH_ERASE(可选操作，如果之前已擦除过)
;    _CH364_FLASH_WRITE
;    _CH364_FLASH_LOCK(BL=8CH)(可选操作，可以不做写保护)
;
MENU_SEL5:		PUSH  ES
				MOV   AX,6000H
				MOV   ES,AX
				MOV   DI,0000H         ;缓冲区地址ES:DI是6000H:0000H
				MOV   EBX,00008000H    ;要复制的数据在Flash-ROM中的起始地址,跳过前32KB的主程序后为图片数据
				MOV   SI,8000H         ;要复制的数据长度,复制32K字节
				CALL  _CH364_FLASH_READ ;复制Flash-ROM中的数据到ES:DI
				MOV   AX,ES
				POP   ES
				JNZ   FLASH_READ_ERR   ;操作失败,可能是Flash-ROM被完全锁定
				PUSH  ES
				MOV   ES,AX
				MOV   BX,DI            ;ES:BX指向BMP格式的图片文件数据,可以超过64KB连续跨段存放,V3.8及更高BRM也可以指向Wzip压缩后的BMP文件数据
				MOV   DI,OFFSET BUFFER ;DS:DI保存原调色板数据
				CALL  _PUT_PICTURE     ;显示图片,因为图片文件较大,完全解压缩后占用490KB内存,所以建议由该子程序边解压边显示
				POP   ES
				MOV   AH,64H           ;等待时间100*55mS
				CALL  _GET_KEY         ;等待按键或者5秒超时
				CALL  _PUT_PIC_PALETT  ;恢复调色板
				JMP   SHOW_MENU
FLASH_READ_ERR:	MOV   AX,0080H
				MOV   BX,OFFSET STR_FLASH_ERR
				CALL  _PUT_MESSAGE     ;弹出子窗口提示FLASH失败
				JMP   SHOW_MENU
;
; 保存文件到硬盘
SAVE_FILE		PROC  NEAR
				PUSHAD          
				MOV   AL,WINDOWS_WIDTH
				MOV   BX,OFFSET STR_MENU_WRITE
				MOV   DX,0816H
				CALL  _PUT_WINDOWS     ;显示窗口
				MOV   AX,0700H
				MOV   BX,OFFSET STR_PASSWORD
				MOV   DX,0D88H         ;附加8位密码,对中显示
				CALL  _PUT_STRING      ;提示请输入新密码
				MOV   AL,08H           ;输入字符数
				MOV   BX,OFFSET BUFFER
				MOV   DX,_CURSOR_LOCATE ;上次显示结束坐标
				CALL  _HIDE_INPUT      ;用隐藏回显方式输入密码
				MOV   AX,0080H         ;不清屏
				MOV   BX,OFFSET STR_RIGHT
				CALL  _PUT_MESSAGE     ;弹出子窗口提示密码正确
				MOV   AL,00H
				CALL  _PUT_WINDOWS     ;恢复窗口
				MOV   AX,0700H
				MOV   BX,OFFSET STR_SAVE_NOW
				MOV   DX,0E80H
				CALL  _PUT_STRING      ;提示正在保存
				MOV   AX,03E8H
				CALL  _DO_DELAY        ;延时1秒
				MOV   SI,OFFSET NAME_SAVE_FILE
				MOV   BX,OFFSET EDIT_BOX_BUF ;缓冲区起始地址
				CALL  _STRING_LENGTH   ;计算缓冲区内的字符串长度
				MOVZX ECX,AX           ;字符串长度即可保存的文件长度,长度为0则删除该文件
				XOR   EDX,EDX          ;由库自动生成文件的保存日期和时间
				CALL  _WRITE_HD_FILE   ;保存文件到硬盘
				JC    SAVE_FILE_RET    ;保存文件失败
				MOV   AX,03E8H
				CALL  _DO_DELAY        ;延时1秒
				MOV   AX,0080H
				MOV   BX,OFFSET STR_SAVE_OK
				CALL  _PUT_MESSAGE     ;弹出子窗口提示保存正确
SAVE_FILE_RET:  POPAD
				RET
SAVE_FILE       ENDP
;
;
; **********************************************************************************************************************
; 以下是无用的填充数据，实际应用中请去掉（否则程序较大时ROM溢出），这些填充数据没有任何意义，只是为了填满32K数据，便于检查Flash-ROM的完整性
;
STR_FILL_ONLY2	DB   00H,00H,00H,00H
		DB    078H,0FCH,05EH,0B9H,0D7H,0AFH,085H,0F3H
		DB    075H,072H,0DFH,05FH,0AAH,017H,0ECH,095H
		DB    038H,05CH,086H,0DEH,045H,010H,024H,0F3H
		DB    0FBH,055H,07EH,0D8H,05FH,0BCH,098H,00EH
		DB    03FH,034H,08EH,0CFH,03AH,087H,064H,049H
		DB    018H,0CAH,0C6H,033H,091H,08CH,0F3H,063H
		DB    0B4H,019H,00AH,016H,042H,0ADH,090H,0B7H
		DB    064H,036H,099H,00CH,0F6H,043H,0ADH,092H
		DB    0CFH,064H,0BAH,019H,04AH,076H,052H,0E5H
		DB    094H,0FDH,065H,0BEH,019H,06FH,0C6H,06AH
		DB    0B1H,09AH,0BCH,066H,0B8H,099H,0AFH,086H
		DB    072H,0A9H,09CH,0DEH,067H,03CH,0D9H,0ECH
		DB    026H,07BH,0EDH,0A0H,0A7H,068H,02DH,01AH
		DB    00CH,026H,083H,011H,0A2H,0A1H,069H,035H
		DB    01AH,04EH,026H,09AH,0C9H,0A6H,0C3H,069H
		DB    0B4H,01AH,08FH,016H,0B2H,0D5H,0ACH,0C3H
		DB    06BH,031H,09AH,0CDH,086H,0B3H,0DDH,0ACH
		DB    0FAH,06BH,0B5H,01FH,0EFH,0F0H,007H,0A0H
		DB    000H,060H,000H,024H,040H,008H,0C3H,0B8H
		DB    058H,040H,000H,01CH,03FH,0DFH,0C0H,001H
		DB    0C4H,003H,0F2H,000H,000H,060H,004H,006H
		DB    080H,001H,0A0H,000H,0ECH,00AH,009H,0EEH
		DB    001H,0C8H,07FH,0C4H,002H,007H,060H,051H
		DB    09DH,00FH,080H,0A0H,034H,07EH,0FCH,010H
		DB    001H,008H,040H,080H,010H,000H,004H,004H
		DB    07FH,0BFH,080H,082H,000H,040H,080H,030H
		DB    040H,003H,010H,000H,028H,000H,011H,000H
		DB    079H,010H,041H,002H,000H,040H,040H,010H
		DB    000H,004H,0DFH,0CFH,0A0H,010H,050H,088H
		DB    010H,020H,006H,0DFH,0C3H,004H,043H,041H
		DB    010H,011H,008H,004H,012H,001H,003H,000H
		DB    040H,0A0H,073H,046H,042H,001H,000H,0F8H
		DB    040H,022H,011H,00AH,08FH,0E2H,0A2H,020H
		DB    0AAH,008H,02BH,022H,00AH,094H,002H,050H
		DB    02AH,014H,002H,002H,001H,041H,080H,048H
		DB    090H,063H,083H,080H,000H,000H,040H,000H
		DB    010H,07CH,07FH,092H,001H,005H,003H,0F1H
		DB    060H,010H,044H,07FH,099H,001H,005H,080H
		DB    089H,000H,07EH,0F0H,068H,084H,002H,034H
		DB    002H,050H,008H,0C6H,048H,004H,000H,009H
		DB    000H,002H,042H,000H,097H,0C4H,002H,0C3H
		DB    0ECH,006H,084H,001H,0A1H,080H,088H,080H
		DB    042H,020H,000H,030H,000H,060H,003H,0E4H
		DB    02FH,001H,008H,000H,042H,024H,04AH,090H
		DB    000H,003H,081H,0FBH,000H,024H,010H,004H
		DB    088H,000H,030H,04AH,003H,040H,001H,048H
		DB    000H,091H,080H,044H,01CH,061H,002H,061H
		DB    0BFH,042H,024H,000H,028H,080H,032H,018H
		DB    070H,081H,083H,0EFH,000H,080H,043H,060H
		DB    030H,004H,00BH,0D6H,0F8H,008H,010H,07FH
		DB    07EH,001H,021H,094H,022H,000H,010H,084H
		DB    007H,0EFH,08CH,08BH,0F8H,0C0H,0F8H,001H
		DB    000H,000H,050H,000H,012H,012H,000H,050H
		DB    010H,002H,084H,01FH,011H,004H,044H,088H
		DB    001H,018H,00AH,084H,002H,043H,011H,001H
		DB    024H,081H,08BH,0F8H,0E9H,080H,010H,0EBH
		DB    0F0H,040H,090H,010H,024H,00FH,06FH,0E4H
		DB    080H,000H,022H,0F8H,03EH,082H,002H,020H
		DB    080H,08BH,0E0H,02AH,008H,00CH,0C0H,02CH
		DB    00FH,084H,001H,002H,000H,021H,000H,07EH
		DB    021H,011H,00FH,0C2H,042H,010H,090H,084H
		DB    004H,0A0H,013H,0F0H,010H,084H,038H,0C4H
		DB    03FH,081H,00FH,0EFH,0E2H,000H,011H,000H
		DB    008H,000H,008H,007H,0EFH,00AH,033H,008H
		DB    088H,002H,02FH,000H,08CH,056H,08AH,040H
		DB    00CH,078H,0BFH,000H,010H,02CH,030H,080H
		DB    008H,080H,017H,0F3H,0F8H,088H,010H,080H
		DB    011H,001H,010H,048H,044H,021H,021H,01FH
		DB    0D0H,09AH,001H,002H,001H,0A0H,0FCH,000H
		DB    008H,020H,007H,006H,06EH,000H,095H,073H
		DB    0BEH,01EH,040H,080H,092H,040H,024H,050H
		DB    009H,008H,002H,045H,000H,0A2H,030H,02AH
		DB    004H,014H,000H,008H,0F0H,07EH,010H,004H
		DB    007H,0DFH,082H,000H,000H,0BDH,0E0H,048H
		DB    008H,023H,0DEH,000H,080H,080H,03DH,0E0H
		DB    004H,000H,003H,0DEH,000H,0C1H,000H,048H
		DB    080H,021H,040H,010H,0C8H,003H,0C1H,0F5H
		DB    083H,0F2H,002H,010H,05EH,0FEH,010H,049H
		DB    00BH,000H,084H,01CH,041H,001H,03BH,080H
		DB    040H,048H,080H,014H,080H,094H,040H,02AH
		DB    028H,00CH,011H,002H,0F9H,00BH,0F5H,03FH
		DB    061H,01EH,0C2H,08DH,085H,070H,000H,000H
		DB    0FEH,0FCH,020H,001H,009H,0EEH,042H,040H
		DB    090H,090H,024H,027H,0BBH,000H,011H,04FH
		DB    000H,02FH,080H,090H,021H,0FEH,010H,00AH
		DB    028H,007H,004H,001H,0A2H,080H,0A2H,010H
		DB    029H,003H,092H,0EFH,0C0H,0D0H,020H,025H
		DB    000H,021H,039H,003H,0E0H,000H,041H,0EDH
		DB    0F8H,048H,000H,014H,0DFH,005H,020H,041H
		DB    088H,010H,053H,07CH,012H,000H,004H,0F7H
		DB    0E1H,034H,028H,06CH,052H,015H,0DFH,084H
		DB    04AH,000H,02EH,054H,0F8H,045H,0F9H,021H
		DB    03CH,010H,0FDH,07CH,004H,041H,003H,090H
		DB    040H,0D5H,0F0H,055H,022H,014H,049H,009H
		DB    011H,084H,080H,030H,080H,044H,09CH,011H
		DB    042H,062H,027H,0D0H,000H,084H,003H,0F1H
		DB    000H,010H,042H,005H,0DFH,0C1H,004H,026H
		DB    040H,021H,0D0H,023H,0C4H,008H,041H,002H
		DB    000H,088H,080H,0C8H,0FFH,090H,0FEH,018H
		DB    002H,008H,000H,084H,083H,0FBH,0F3H,011H
		DB    0A3H,088H,077H,001H,020H,000H,048H,000H
		DB    021H,000H,010H,030H,078H,058H,0BFH,040H
		DB    048H,081H,022H,004H,0DFH,0CFH,0C2H,000H
		DB    041H,000H,031H,004H,00EH,0DFH,005H,050H
		DB    081H,050H,048H,090H,026H,004H,052H,001H
		DB    061H,000H,040H,0A0H,017H,0B3H,07EH,010H
		DB    000H,01EH,007H,0E8H,001H,000H,000H,040H
		DB    004H,01FH,0BFH,0A0H,014H,000H,020H,004H
		DB    009H,0DFH,082H,040H,040H,090H,010H,044H
		DB    080H,014H,03CH,05FH,0C9H,0BFH,004H,003H
		DB    0DFH,081H,022H,040H,04AH,048H,0B9H,011H
		DB    010H,004H,044H,002H,045H,001H,020H,080H
		DB    008H,000H,029H,044H,00AH,014H,084H,081H
		DB    020H,01DH,0C1H,060H,0FEH,028H,050H,090H
		DB    077H,010H,090H,087H,029H,027H,004H,058H
		DB    001H,020H,000H,018H,014H,0BCH,080H,008H
		DB    020H,002H,02FH,000H,090H,081H,0F8H,040H
		DB    009H,0BEH,002H,044H,080H,0F1H,020H,064H
		DB    048H,069H,012H,003H,0EFH,0E8H,093H,050H
		DB    004H,042H,007H,0ECH,0A7H,0F0H,0DBH,02CH
		DB    020H,00AH,0A2H,002H,088H,081H,022H,024H
		DB    009H,02BH,002H,047H,000H,090H,080H,028H
		DB    020H,00AH,014H,003H,005H,000H,09AH,03BH
		DB    015H,0C5H,089H,01FH,020H,001H,008H,0ECH
		DB    04CH,041H,09CH,000H,050H,049H,000H,009H
		DB    062H,01EH,0AFH,082H,001H,000H,08BH,0E0H
		DB    022H,010H,07EH,0CAH,051H,018H,084H,007H
		DB    021H,002H,0A8H,040H,0A2H,010H,048H,0DAH
		DB    05DH,009H,004H,082H,041H,0C8H,05FH,000H
		DB    008H,00FH,0EFH,000H,044H,0ADH,030H,041H
		DB    002H,000H,05FH,000H,080H,040H,050H,010H
		DB    012H,081H,0D1H,002H,080H,040H,0C0H,020H
		DB    08CH,013H,0D4H,0FEH,008H,00BH,0BFH,02CH
		DB    0DAH,092H,042H,00FH,090H,080H,044H,078H
		DB    021H,042H,010H,051H,00FH,092H,040H,008H
		DB    000H,021H,060H,000H,054H,024H,024H,049H
		DB    012H,0AEH,0C2H,001H,000H,020H,05EH,048H
		DB    0B8H,080H,020H,027H,008H,00EH,04FH,084H
		DB    010H,0A2H,009H,0FCH,07AH,00AH,009H,00FH
		DB    082H,070H,083H,0E4H,0F8H,021H,008H,009H
		DB    042H,002H,027H,0F0H,0A8H,020H,035H,008H
		DB    00AH,02CH,0DFH,084H,003H,0F1H,03AH,011H
		DB    092H,073H,090H,02CH,089H,093H,000H,030H
		DB    0A0H,034H,027H,031H,008H,080H,042H,000H
		DB    060H,081H,025H,07CH,040H,042H,010H,008H
		DB    084H,002H,0F7H,0E0H,008H,040H,002H,010H
		DB    038H,084H,002H,021H,020H,0BDH,0FCH,022H
		DB    080H,0F1H,010H,080H,048H,020H,028H,008H
		DB    011H,0F6H,06FH,0C0H,081H,037H,0F0H,048H
		DB    008H,012H,002H,03FH,0DFH,081H,021H,000H
		DB    058H,048H,01BH,07FH,00CH,084H,00DH,021H
		DB    000H,04DH,0F8H,015H,002H,050H,009H,0E5H
		DB    0F9H,05BH,0E0H,0FCH,037H,0C1H,0EEH,00EH
		DB    020H,030H,040H,092H,0D9H,088H,030H,040H
		DB    030H,00CH,062H,0BFH,0C4H,000H,037H,084H
		DB    002H,0E2H,0F7H,070H,007H,040H,000H,08CH
		DB    000H,021H,080H,00AH,046H,028H,00BH,010H
		DB    0BBH,027H,076H,042H,020H,07FH,015H,0CFH
		DB    090H,00DH,005H,0D0H,098H,000H,0E1H,09CH
		DB    007H,0E4H,03FH,080H,090H,084H,040H,060H
		DB    0C0H,020H,018H,010H,002H,000H,000H,00CH
		DB    000H,080H,080H,027H,07FH,03DH,000H,042H
		DB    091H,020H,088H,020H,034H,004H,018H,000H
		DB    00AH,037H,0C5H,008H,0C0H,009H,011H,0DFH
		DB    0B5H,0F8H,000H,024H,000H,07FH,03EH,002H
		DB    042H,001H,0D0H,080H,06CH,0F8H,02BH,008H
		DB    00AH,042H,004H,094H,060H,0D0H,098H,04FH
		DB    017H,03FH,048H,0E0H,042H,000H,049H,020H
		DB    011H,008H,004H,092H,001H,042H,080H,07DH
		DB    0E1H,06CH,03CH,084H,004H,022H,011H,009H
		DB    0EEH,042H,000H,073H,013H,0FEH,088H,03EH
		DB    03FH,00AH,0A0H,082H,0A9H,040H,0ACH,020H
		DB    03EH,014H,026H,00CH,0A0H,062H,0B0H,010H
		DB    0A8H,0F8H,03EH,022H,008H,008H,080H,002H
		DB    020H,001H,06DH,0FDH,000H,010H,044H,008H
		DB    024H,060H,092H,091H,00FH,089H,083H,0A8H
		DB    080H,0A0H,040H,044H,03EH,040H,0C0H,027H
		DB    0C0H,001H,010H,018H,044H,038H,011H,004H
		DB    00BH,04FH,0F8H,07AH,081H,000H,000H,088H
		DB    055H,0DCH,09DH,0ECH,00AH,07FH,0C4H,01FH
		DB    09FH,0C4H,004H,091H,041H,0ACH,048H,05DH
		DB    010H,01FH,0DFH,0C0H,088H,00BH,090H,082H
		DB    020H,03CH,008H,000H,0A5H,002H,0ACH,035H
		DB    0A4H,0E4H,07FH,0EDH,0D6H,07FH,07FH,010H
		DB    065H,039H,0CBH,0B7H,042H,011H,00CH,084H
		DB    081H,0A1H,040H,029H,066H,046H,0A7H,0E9H
		DB    0FCH,048H,098H,022H,028H,01FH,0CCH,000H
		DB    012H,010H,0F8H,084H,022H,01FH,008H,080H
		DB    003H,0E2H,020H,089H,001H,0E7H,0C6H,001H
		DB    011H,004H,05CH,08DH,0F0H,024H,08FH,0F0H
		DB    080H,042H,0CBH,09BH,0FDH,0FDH,040H,0E2H
		DB    012H,081H,000H,040H,03FH,07CH,04BH,03CH
		DB    080H,01BH,007H,0E0H,00BH,083H,0BEH,030H
		DB    07BH,0CDH,03FH,08FH,0D8H,01AH,083H,0D8H
		DB    001H,060H,049H,01FH,0B1H,0B6H,03FH,07CH
		DB    06EH,038H,078H,0C6H,0FDH,00CH,08EH,024H
		DB    06FH,0CAH,07FH,042H,04AH,04FH,002H,050H
		DB    008H,07DH,0F9H,062H,0D2H,0CCH,0B8H,090H
		DB    008H,024H,002H,011H,000H,088H,078H,0DFH
		DB    0A0H,0F0H,08BH,0FAH,0E0H,072H,01EH,022H
		DB    03CH,031H,082H,008H,048H,088H,014H,022H
		DB    006H,025H,0A2H,080H,040H,080H,0E9H,067H
		DB    0E0H,010H,003H,0FDH,000H,022H,000H,008H
		DB    0DFH,083H,0E0H,020H,089H,008H,022H,044H
		DB    00FH,091H,013H,00FH,0D2H,080H,088H,040H
		DB    03EH,028H,038H,089H,004H,024H,070H,00FH
		DB    038H,0AFH,0C9H,031H,096H,09AH,020H,008H
		DB    004H,005H,0EEH,0E6H,008H,012H,083H,0C1H
		DB    0EEH,00CH,0C0H,0AEH,020H,0FEH,040H,033H
		DB    0F8H,0F0H,010H,048H,004H,044H,002H,037H
		DB    0E0H,094H,048H,07DH,012H,029H,060H,016H
		DB    000H,060H,014H,07AH,024H,013H,00BH,031H
		DB    067H,0E1H,080H,05BH,082H,0D2H,028H,0C0H
		DB    080H,050H,022H,027H,0EDH,07CH,0E4H,002H
		DB    048H,00BH,0C5H,06DH,01FH,090H,020H,064H
		DB    021H,030H,0E5H,000H,010H,01EH,012H,099H
		DB    0EDH,08BH,084H,042H,001H,050H,085H,0C1H
		DB    004H,018H,006H,090H,07FH,089H,081H,0CAH
		DB    017H,037H,0AFH,051H,075H,01AH,020H,008H
		DB    030H,038H,0C4H,0FCH,0C2H,0F4H,003H,0B9H
		DB    097H,0E1H,016H,076H,009H,040H,02FH,001H
		DB    00EH,032H,06DH,000H,084H,000H,040H,0E7H
		DB    0A0H,000H,027H,030H,065H,0C6H,057H,0AAH
		DB    000H,0A1H,000H,030H,0B0H,00FH,0E0H,07FH
		DB    08CH,030H,064H,052H,088H,040H,004H,01EH
		DB    0D8H,01FH,09CH,033H,05FH,0E4H,040H,0FBH
		DB    0FAH,0C4H,069H,09DH,0F8H,0A4H,098H,0BDH
		DB    089H,008H,082H,077H,0E0H,088H,088H,021H
		DB    040H,008H,018H,002H,011H,080H,0BAH,0E5H
		DB    0BEH,040H,024H,090H,005H,044H,000H,042H
		DB    011H,0FEH,0FEH,00CH,082H,005H,088H,082H
		DB    052H,020H,020H,088H,07FH,024H,02CH,020H
		DB    0CBH,0BFH,044H,019H,0E8H,0FCH,040H,011H
		DB    012H,004H,014H,081H,0C5H,040H,080H,040H
		DB    021H,07EH,01FH,040H,089H,011H,020H,046H
		DB    041H,018H,046H,000H,042H,082H,000H,0C1H
		DB    060H,02EH,086H,0E7H,08FH,0FCH,082H,091H
		DB    000H,020H,0C0H,009H,040H,003H,0B1H,083H
		DB    09DH,000H,001H,0F1H,037H,0F8H,0BFH,0D1H
		DB    021H,07DH,0E9H,065H,0C7H,038H,0BBH,0CCH
		DB    05EH,060H,01FH,032H,0FFH,043H,0E4H,040H
		DB    021H,01DH,0C8H,04CH,022H,014H,090H,092H
		DB    067H,0D0H,084H,0C3H,021H,0C4H,038H,040H
		DB    042H,011H,080H,084H,014H,025H,0C0H,086H
		DB    0A7H,0E8H,004H,020H,040H,00FH,090H,004H
		DB    026H,001H,009H,040H,0C4H,048H,049H,011H
		DB    081H,044H,028H,0DBH,0B9H,04AH,0C8H,079H
		DB    0D9H,07CH,084H,00CH,031H,023H,00AH,090H
		DB    001H,04BH,065H,042H,0A1H,048H,098H,062H
		DB    046H,018H,064H,0F5H,0E6H,09FH,0C2H,008H
		DB    000H,062H,000H,009H,030H,0E3H,090H,032H
		DB    004H,000H,081H,000H,040H,040H,012H,010H
		DB    008H,064H,004H,009H,002H,013H,00EH,0D2H
		DB    005H,0C9H,0FEH,065H,06BH,08BH,055H,0C6H
		DB    06CH,0F8H,083H,098H,001H,004H,020H,001H
		DB    008H,020H,082H,008H,0C0H,07EH,0B8H,0FFH
		DB    090H,0DFH,083H,029H,019H,060H,038H,0CBH
		DB    070H,04CH,056H,0EDH,08BH,0CCH,09BH,0D4H
		DB    002H,085H,000H,0C4H,020H,026H,0B8H,04FH
		DB    0EEH,0E5H,06CH,03AH,090H,037H,072H,0FBH
		DB    000H,0D9H,01FH,021H,012H,006H,025H,000H
		DB    089H,081H,000H,040H,031H,0BEH,004H,040H
		DB    080H,054H,0C9H,04CH,044H,008H,071H,002H
		DB    004H,070H,00BH,000H,037H,01FH,0F9H,021H
		DB    060H,001H,003H,0FCH,040H,024H,03FH,008H
		DB    090H,084H,012H,022H,090H,088H,014H,024H
		DB    002H,005H,001H,041H,040H,050H,020H,022H
		DB    014H,010H,085H,008H,016H,035H,020H,05BH
		DB    0BDH,044H,001H,025H,01CH,0BCH,033H,08EH
		DB    05CH,085H,0E2H,041H,0FDH,0D1H,061H,092H
		DB    0DEH,0F8H,040H,000H,008H,006H,01FH,0CEH
		DB    000H,002H,000H,088H,080H,014H,020H,03FH
		DB    0CFH,0C0H,082H,041H,0FCH,090H,008H,024H
		DB    002H,089H,002H,092H,041H,021H,010H,088H
		DB    044H,00EH,065H,0F6H,0D9H,07DH,097H,006H
		DB    0C0H,08DH,010H,000H,0A0H,010H,028H,002H
		DB    00AH,000H,044H,080H,012H,020H,004H,008H
		DB    008H,050H,008H,01EH,066H,01BH,013H,0E4H
		DB    001H,091H,020H,026H,0FCH,001H,04DH,029H
		DB    0DEH,0EFH,0EBH,037H,0F2H,070H,044H,001H
		DB    011H,010H,048H,044H,02CH,00FH,05CH,0DFH
		DB    0E3H,080H,010H,042H,004H,010H,0C1H,004H
		DB    01CH,0C4H,040H,020H,082H,010H,021H,04AH
		DB    084H,024H,008H,00AH,003H,003H,001H,020H
		DB    00FH,032H,0DFH,09AH,0BEH,0CAH,0DDH,0BAH
		DB    071H,0E7H,036H,03CH,080H,0C0H,040H,002H
		DB    08AH,010H,0A0H,092H,04FH,0BCH,0A8H,0F9H
		DB    0FAH,0FEH,093H,0D5H,024H,0F4H,043H,0CAH
		DB    097H,044H,082H,001H,0EAH,080H,048H,060H
		DB    001H,0A7H,0ACH,02FH,08FH,0F1H,08DH,0FEH
		DB    0F4H,07DH,0E2H,007H,020H,082H,018H,038H
		DB    0D1H,07FH,01AH,0EAH,0CBH,087H,007H,0BEH
		DB    001H,001H,000H,0C0H,042H,0E8H,012H,088H
		DB    09AH,003H,0E1H,083H,087H,0FCH,0A1H,030H
		DB    080H,041H,041H,033H,01FH,050H,04AH,075H
		DB    027H,00DH,05EH,08DH,00CH,0D4H,0DCH,092H
		DB    013H,085H,0B7H,0F2H,000H,020H,088H,00FH
		DB    0C5H,05AH,08CH,0E6H,078H,069H,039H,09FH
		DB    04CH,0CBH,01FH,000H,030H,090H,020H,03FH
		DB    016H,076H,0F2H,0EEH,022H,037H,037H,0FEH
		DB    07AH,0BEH,0C0H,018H,052H,0B4H,0C0H,092H
		DB    0E2H,044H,080H,041H,0FAH,090H,049H,028H
		DB    0E9H,0FEH,0E4H,0A0H,0C8H,00BH,052H,009H
		DB    010H,082H,064H,020H,094H,008H,004H,0B2H
		DB    0BFH,035H,0D7H,097H,007H,029H,0D6H,0E4H
		DB    043H,090H,01DH,081H,03DH,0D5H,0FEH,02BH
		DB    0F6H,04AH,0CEH,0EBH,097H,086H,02FH,0BBH
		DB    00FH,088H,007H,0F7H,022H,0F1H,020H,08DH
		DB    0FCH,03EH,012H,008H,0A0H,007H,000H,052H
		DB    020H,088H,088H,02FH,022H,03CH,010H,084H
		DB    03CH,05EH,0FCH,0C3H,0F7H,018H,041H,0E7H
		DB    04BH,0FEH,020H,05CH,0E9H,09BH,0C0H,000H
		DB    018H,09BH,0ACH,09CH,003H,00EH,000H,0EBH
		DB    000H,01EH,080H,003H,0E6H,05EH,070H,000H
		DB    056H,08CH,0E5H,0A3H,04DH,068H,0E6H,05AH
		DB    03BH,056H,08FH,0D5H,0AAH,095H,06AH,0ABH
		DB    05AH,0ACH,056H,0ABH,0D5H,0ABH,011H,06AH
		DB    0C8H,05BH,02AH,016H,0CAH,0A5H,0B2H,0BDH
		DB    06CH,0C1H,05BH,0AAH,016H,0EBH,055H,0BAH
		DB    0F5H,06EH,0D6H,05BH,0BCH,057H,00BH,045H
		DB    0C3H,011H,070H,0F1H,05CH,03DH,097H,00FH
		DB    075H,0CAH,091H,072H,0ABH,05CH,0AEH,0D7H
		DB    02DH,0C5H,0CBH,089H,072H,0FBH,05CH,0BFH
		DB    057H,04CH,0D5H,0D3H,03DH,074H,0F3H,05DH
		DB    0A9H,017H,06AH,075H,0DAH,0D5H,076H,0BBH
		DB    05DH,0B6H,017H,06EH,015H,0DBH,0C9H,078H
		DB    0B4H,05EH,02FH,017H,08CH,0C5H,0E3H,091H
		DB    078H,0ECH,05EH,03FH,017H,08FH,0E5H,0EAH
		DB    0A1H,07AH,0ABH,05EH,0BCH,017H,0AFH,065H
		DB    0EBH,0E1H,07CH,0A9H,05FH,02BH,057H,0CDH
		DB    0D5H,0FAH,0A1H,07EH,0AAH,05FH,0B1H,097H
		DB    0ECH,095H,0FBH,055H,07EH,0D8H,060H,03BH
		DB    058H,02AH,026H,00AH,0F5H,082H,0BFH,060H
		DB    0B2H,0D8H,02EH,0E6H,013H,0ADH,086H,0DCH
		DB    061H,0BAH,0D8H,06FH,0C6H,022H,0B1H,088H
		DB    0CFH,062H,037H,018H,0ACH,0C6H,02BH,091H
		DB    08CH,0C6H,063H,03DH,018H,0EBH,006H,03BH
		DB    041H,08EH,0E5H,063H,0BAH,0D8H,0EFH,086H
		DB    03BH,0F5H,090H,0A1H,064H,02AH,0D9H,00BH
		DB    076H,043H,00DH,090H,0CFH,064H,037H,059H
		DB    00EH,076H,043H,0ADH,090H,0EDH,064H,0AFH
		DB    099H,02CH,0F6H,04BH,0A1H,092H,0FAH,065H
		DB    028H,0D9H,04AH,076H,052H,0C5H,094H,0BCH
		DB    065H,02FH,059H,04BH,0E6H,053H,01DH,094H
		DB    0D4H,065H,039H,019H,04FH,0D6H,05AH,0C1H
		DB    096H,0BEH,065H,0BDH,059H,06FH,096H,062H
		DB    0ADH,098H,0F8H,066H,0AAH,019H,0AAH,0C6H
		DB    06AH,0CDH,09AH,0CBH,066H,0BAH,099H,0CAH
		DB    0A6H,072H,0C9H,09CH,0B4H,067H,031H,019H
		DB    0CDH,0E6H,073H,0CDH,09CH,0F6H,067H,0A8H
		DB    099H,0EBH,056H,07BH,009H,09EH,0C8H,067H
		DB    0B5H,019H,0EDH,066H,07BH,079H,09EH,0F2H
		DB    067H,0BEH,0DAH,00AH,016H,082H,09DH,0A0H
		DB    0B4H,068H,030H,09AH,00CH,056H,083H,035H
		DB    0A0H,0D0H,068H,037H,09AH,00EH,086H,083H
		DB    0C9H,0A0H,0F8H,068H,0A8H,05AH,02EH,096H
		DB    092H,0A9H,0A4H,0BBH,069H,031H,09AH,04DH
		DB    016H,093H,051H,0A4H,0F2H,069H,03FH,09AH
		DB    06BH,026H,09BH,00DH,0A6H,0C5H,069H,0B2H
		DB    05AH,06DH,006H,09BH,069H,0A6H,0E0H,069H
		DB    0BCH,09AH,08AH,0D6H,0A2H,0C5H,0A8H,0D9H
		DB    06AH,036H,09AH,08DH,0D6H,0A3H,0C5H,0AAH
		DB    0DFH,06AH,0B8H,09AH,0AEH,066H,0ABH,0EDH
		DB    0AAH,0FDH,06BH,029H,01AH,0CAH,076H,0B2H
		DB    0B9H,0ACH,0B8H,06BH,02EH,05AH,0CBH,0B6H
		DB    0B3H,00DH,0ACH,0C6H,06BH,034H,01AH,0CDH
		DB    056H,0B3H,061H,0ACH,0DAH,06BH,03AH,01AH
		DB    0EAH,016H,0BAH,0A1H,0AEH,0B0H,06BH,0B5H
		DB    01AH,0EDH,066H,0BBH,071H,0AEH,0E3H,06BH
		DB    0BDH,0DFH,0EFH,0F0H,000H,000H,003H,000H
		DB    020H,034H,000H,00DH,000H,007H,060H,050H
		DB    04FH,070H,00EH,043H,0FEH,020H,010H,03BH
		DB    002H,08CH,0E8H,07CH,000H,000H,00CH,001H
		DB    004H,080H,081H,020H,040H,048H,020H,012H
		DB    010H,004H,088H,000H,0C8H,000H,004H,000H
		DB    002H,018H,001H,009H,000H,082H,040H,040H
		DB    090H,020H,024H,000H,00FH,000H,004H,007H
		DB    080H,040H,003H,0F7H,0E0H,080H,008H,042H
		DB    004H,000H,080H,000H,020H,023H,0FDH,0FCH
		DB    004H,010H,002H,004H,001H,082H,000H,018H
		DB    080H,001H,040H,000H,088H,003H,0C1H,080H
		DB    000H,000H,010H,020H,004H,004H,001H,000H
		DB    000H,04DH,0FCH,0FAH,001H,005H,008H,081H
		DB    002H,000H,06DH,0FCH,030H,044H,034H,011H
		DB    001H,010H,080H,041H,020H,010H,030H,004H
		DB    00AH,007H,034H,064H,02FH,010H,00FH,084H
		DB    002H,021H,010H,0A8H,0FEH,02AH,022H,00AH
		DB    0A0H,082H,0B2H,020H,0A9H,040H,025H,002H
		DB    0A1H,040H,020H,020H,014H,018H,004H,089H
		DB    006H,038H,03AH,097H,0F0H,001H,010H,00FH
		DB    0DEH,000H,021H,000H,008H,040H,012H,018H
		DB    00CH,085H,082H,021H,031H,010H,044H,084H
		DB    086H,050H,082H,080H,040H,040H,000H,000H
		DB    001H,000H,080H,05BH,0F0H,014H,008H,009H
		DB    040H,008H,0CDH,0F0H,032H,020H,014H,008H
		DB    089H,0F7H,0F4H,038H,0B8H,002H,025H,000H
		DB    091H,020H,028H,04EH,00CH,011H,000H,000H
		DB    001H,001H,040H,040H,048H,017H,0BFH,084H
		DB    004H,001H,03BH,0F1H,0F8H,044H,013H,0BFH
		DB    004H,098H,001H,088H,002H,002H,0F7H,0F0H
		DB    088H,020H,021H,008H,008H,04EH,010H,0FFH
		DB    016H,060H,004H,000H,002H,03AH,0E4H,013H
		DB    090H,000H,0A2H,000H,048H,060H,022H,00CH
		DB    010H,081H,008H,03CH,0A0H,07CH,012H,000H
		DB    004H,084H,001H,02FH,088H,005H,082H,098H
		DB    00DH,008H,003H,043H,001H,011H,000H,084H
		DB    040H,000H,060H,000H,0C0H,007H,0C8H,01FH
		DB    008H,000H,001H,007H,0C0H,011H,010H,0FEH
		DB    044H,000H,012H,004H,044H,080H,0A1H,041H
		DB    0FEH,0C8H,000H,011H,007H,0C4H,021H,011H
		DB    008H,044H,062H,011H,015H,007H,0C4H,081H
		DB    014H,04FH,081H,008H,000H,042H,024H,081H
		DB    052H,000H,000H,070H,03FH,060H,004H,082H
		DB    000H,091H,000H,006H,011H,040H,068H,000H
		DB    029H,000H,012H,030H,008H,083H,08CH,020H
		DB    04CH,037H,0C8H,000H,041H,000H,07DH,0E1H
		DB    088H,03BH,020H,002H,014H,001H,030H,080H
		DB    0B0H,09CH,0C1H,042H,003H,082H,000H,003H
		DB    000H,005H,000H,07EH,0A9H,0E4H,024H,00BH
		DB    0AAH,000H,08AH,042H,0FBH,0F8H,0A0H,020H
		DB    02BH,0A8H,00EH,0A2H,040H,0BAH,090H,0E8H
		DB    0A4H,02BH,0AAH,00AH,0A2H,084H,0A8H,040H
		DB    04EH,0B2H,062H,033H,0A3H,07CH,020H,021H
		DB    07CH,046H,04BH,0C1H,0F0H,000H,013H,0AFH
		DB    004H,08AH,041H,07AH,0F0H,060H,040H,070H
		DB    011H,023H,0BDH,0C0H,021H,028H,008H,089H
		DB    00DH,080H,0F0H,0F9H,0A7H,0F0H,041H,0FDH
		DB    0F8H,004H,08EH,050H,088H,000H,042H,010H
		DB    01FH,0BEH,032H,02FH,0E3H,023H,0F2H,006H
		DB    0D4H,000H,004H,084H,08EH,014H,004H,000H
		DB    0A1H,007H,0C4H,041H,014H,073H,088H,086H
		DB    002H,0A1H,000H,090H,0C4H,040H,049H,020H
		DB    064H,04FH,082H,000H,081H,0D7H,0F3H,0C4H
		DB    008H,011H,080H,017H,0EBH,0F0H,022H,004H
		DB    01CH,000H,006H,0AFH,0C2H,0A4H,087H,024H
		DB    08BH,0F2H,047H,0A8H,080H,02FH,00BH,0F2H
		DB    023H,048H,001H,002H,040H,04DH,0F8H,0FCH
		DB    020H,004H,008H,081H,077H,0F0H,060H,020H
		DB    030H,008H,035H,0DFH,0C1H,020H,080H,046H
		DB    000H,042H,001H,003H,084H,087H,0FAH,065H
		DB    010H,082H,032H,001H,01FH,0BEH,004H,020H
		DB    080H,008H,000H,082H,004H,0D8H,004H,0FEH
		DB    0FCH,0B2H,03EH,078H,020H,012H,014H,005H
		DB    005H,001H,044H,020H,062H,004H,015H,05EH
		DB    0C4H,082H,001H,020H,080H,04FH,07EH,01AH
		DB    008H,005H,012H,081H,008H,098H,044H,022H
		DB    010H,058H,011H,07EH,008H,000H,0A6H,01FH
		DB    00AH,001H,03BH,0F8H,042H,008H,020H,082H
		DB    008H,045H,023H,0A2H,091H,0AEH,0BCH,028H
		DB    082H,00AH,020H,082H,090H,040H,0A8H,0A4H
		DB    03BH,0BFH,08AH,004H,02AH,0BFH,020H,024H
		DB    006H,008H,000H,088H,010H,002H,0FEH,005H
		DB    001H,002H,044H,081H,022H,001H,0C0H,040H
		DB    010H,010H,004H,00AH,001H,002H,082H,041H
		DB    098H,020H,04DH,017H,0F1H,083H,025H,02FH
		DB    080H,004H,0A1H,040H,021H,042H,080H,049H
		DB    020H,022H,008H,008H,0BEH,002H,0A0H,080H
		DB    0CCH,002H,0C2H,0E9H,000H,011H,01FH,0A2H
		DB    008H,0B7H,004H,047H,0F8H,0C0H,020H,050H
		DB    008H,025H,0DFH,0C1H,00AH,0FDH,0A3H,078H
		DB    0FFH,008H,004H,001H,002H,000H,021H,002H
		DB    0BEH,072H,0FFH,0C0H,017H,084H,041H,0D9H
		DB    05FH,008H,002H,002H,0EFH,0C9H,050H,020H
		DB    083H,020H,021H,04EH,0F8H,0A0H,071H,020H
		DB    020H,04EH,0F8H,010H,000H,004H,000H,041H
		DB    0FBH,0F8H,041H,089H,09FH,010H,082H,003H
		DB    021H,089H,02AH,0E0H,000H,00CH,08CH,078H
		DB    0A6H,080H,011H,0FBH,0E3H,020H,073H,0FCH
		DB    03FH,080H,040H,087H,0F4H,020H,020H,008H
		DB    010H,012H,008H,084H,084H,011H,021H,0FDH
		DB    048H,008H,052H,052H,001H,0FEH,091H,000H
		DB    080H,0F4H,023H,0E0H,039H,098H,09FH,010H
		DB    011H,00FH,0C7H,0E2H,012H,010H,084H,084H
		DB    021H,081H,008H,044H,043H,0F0H,090H,084H
		DB    024H,021H,001H,028H,004H,0FCH,004H,021H
		DB    00EH,030H,01FH,024H,00FH,09FH,084H,098H
		DB    05FH,0C4H,08DH,080H,024H,099H,090H,00FH
		DB    0EFH,0C0H,041H,002H,04EH,0B9H,000H,003H
		DB    061H,0FEH,098H,05FH,0C4H,000H,022H,000H
		DB    010H,000H,095H,047H,044H,021H,011H,000H
		DB    045H,0E0H,011H,092H,09AH,029H,000H,031H
		DB    0E4H,07FH,080H,01EH,003H,0FCH,0CAH,05EH
		DB    065H,06FH,00DH,099H,068H,072H,01DH,042H
		DB    010H,023H,063H,07EH,0D8H,008H,000H,088H
		DB    001H,07FH,03FH,088H,081H,008H,001H,010H
		DB    011H,004H,084H,042H,012H,011H,0FDH,011H
		DB    080H,04FH,016H,07EH,040H,020H,00CH,022H
		DB    08DH,00EH,0FCH,030H,010H,005H,018H,086H
		DB    030H,082H,000H,0C0H,080H,010H,084H,004H
		DB    040H,081H,03BH,0F0H,045H,029H,07EH,044H
		DB    000H,070H,066H,0E0H,009H,058H,0C7H,07CH
		DB    03CH,081H,001H,024H,080H,048H,0A0H,012H
		DB    010H,004H,08AH,001H,044H,060H,054H,008H
		DB    028H,000H,011H,0E2H,07CH,008H,000H,001H
		DB    0D8H,067H,0C4H,071H,081H,002H,000H,077H
		DB    0C0H,010H,021H,040H,020H,088H,001H,008H
		DB    004H,00CH,00EH,00BH,027H,0E0H,044H,004H
		DB    0A9H,072H,005H,057H,088H,001H,005H,0F7H
		DB    072H,010H,048H,004H,010H,050H,00DH,092H
		DB    0D1H,08CH,07FH,0E6H,0CFH,0E5H,09DH,080H
		DB    000H,0A6H,000H,048H,060H,062H,006H,060H
		DB    080H,0ADH,02DH,0E4H,000H,01FH,098H,00FH
		DB    084H,001H,001H,0F7H,0E0H,080H,000H,02FH
		DB    078H,012H,002H,008H,0F7H,080H,020H,020H
		DB    00FH,078H,001H,000H,000H,0F7H,080H,030H
		DB    044H,020H,011H,0FCH,005H,004H,01FH,051H
		DB    004H,024H,041H,011H,010H,040H,028H,010H
		DB    00AH,004H,031H,001H,030H,0A0H,0F0H,044H
		DB    011H,0E4H,0CFH,0D8H,049H,008H,0BEH,002H
		DB    040H,087H,0F8H,040H,028H,0A0H,01CH,010H
		DB    006H,092H,081H,0CAH,040H,0E4H,0BBH,0F0H
		DB    035H,08BH,0F1H,009H,0D8H,0DFH,080H,010H
		DB    012H,000H,005H,014H,060H,091H,080H,0C4H
		DB    01CH,0C1H,002H,077H,0C3H,07EH,035H,040H
		DB    000H,078H,079H,00AH,008H,004H,053H,009H
		DB    030H,031H,080H,030H,01EH,070H,001H,001H
		DB    0F0H,01FH,040H,020H,0F8H,09FH,0B0H,042H
		DB    07FH,07EH,079H,062H,007H,08BH,01DH,0C2H
		DB    07DH,081H,0B8H,001H,008H,084H,004H,020H
		DB    0E6H,010H,013H,011H,07BH,030H,0D5H,01FH
		DB    0DBH,043H,0B1H,03CH,020H,010H,01FH,00FH
		DB    0C4H,042H,012H,021H,006H,050H,03DH,008H
		DB    009H,045H,002H,052H,078H,096H,022H,025H
		DB    011H,00FH,04AH,082H,014H,038H,082H,0EDH
		DB    00FH,090H,003H,0E7H,0C1H,042H,040H,08BH
		DB    02BH,05EH,049H,028H,009H,03EH,0E4H,008H
		DB    008H,003H,0EEH,000H,080H,003H,030H,047H
		DB    060H,07EH,0CDH,0F8H,044H,019H,030H,061H
		DB    0C6H,003H,036H,055H,068H,006H,01BH,048H
		DB    041H,002H,011H,082H,0C0H,0F8H,040H,03EH
		DB    0F8H,0B6H,05AH,01FH,078H,06CH,00BH,044H
		DB    0F7H,003H,0FAH,0EDH,0A1H,0FBH,08BH,000H
		DB    05DH,0F9H,068H,0A1H,0E3H,09AH,055H,0A0H
		DB    00BH,08AH,00EH,023H,07CH,004H,000H,003H
		DB    080H,00FH,012H,0E9H,041H,00FH,0E7H,0FAH
		DB    010H,010H,084H,00CH,021H,003H,088H,041H
		DB    054H,000H,092H,010H,088H,087H,0E0H,021H
		DB    008H,008H,0D6H,03FH,0F6H,00FH,041H,002H
		DB    001H,080H,061H,09EH,0E6H,0B2H,0DFH,020H
		DB    077H,056H,01AH,00FH,0B1H,0FEH,010H,000H
		DB    01EH,007H,0E8H,00DH,0D3H,07CH,000H,0C9H
		DB    057H,0B4H,07CH,044H,080H,014H,03CH,087H
		DB    0F0H,082H,002H,063H,092H,024H,009H,0BFH
		DB    09FH,0C0H,040H,090H,010H,02CH,004H,00DH
		DB    0BFH,006H,040H,046H,090H,000H,025H,080H
		DB    008H,053H,018H,08FH,0C8H,083H,040H,000H
		DB    010H,090H,077H,089H,036H,0B9H,014H,0E0H
		DB    08BH,000H,024H,000H,005H,093H,0E8H,0B6H
		DB    048H,00FH,0DCH,078H,0D4H,001H,010H,081H
		DB    0FBH,017H,07EH,000H,0C5H,03FH,090H,000H
		DB    084H,076H,021H,013H,040H,00AH,009H,020H
		DB    04CH,00FH,048H,012H,007H,0F8H,0B7H,0C2H
		DB    001H,001H,07BH,0B9H,080H,004H,000H,04AH
		DB    075H,0B9H,028H,0D0H,08DH,087H,0F0H,001H
		DB    040H,000H,048H,000H,010H,02DH,06AH,080H
		DB    088H,003H,0FBH,086H,0D9H,020H,044H,050H
		DB    01FH,014H,004H,002H,000H,038H,088H,0F0H
		DB    052H,001H,0A3H,0A9H,07AH,058H,03BH,0F8H
		DB    084H,084H,03FH,04AH,091H,0A0H,052H,002H
		DB    010H,088H,0A4H,022H,025H,009H,048H,083H
		DB    094H,0C1H,05EH,036H,079H,0E1H,0BFH,000H
		DB    021H,037H,0C0H,068H,010H,031H,008H,034H
		DB    042H,001H,005H,004H,006H,0ACH,00EH,0F1H
		DB    03EH,010H,010H,004H,084H,002H,021H,000H
		DB    08CH,048H,04AH,056H,03EH,08EH,001H,021H
		DB    000H,08DH,0F8H,042H,010H,03EH,08EH,004H
		DB    025H,060H,00CH,048H,01AH,010H,038H,084H
		DB    084H,039H,013H,0E2H,000H,020H,06DH,0FCH
		DB    008H,0B1H,0E4H,044H,023H,0B9H,036H,0BBH
		DB    0E0H,0C3H,0D5H,0CFH,0C2H,06AH,081H,0FAH
		DB    010H,009H,002H,006H,0AFH,061H,080H,010H
		DB    0B0H,000H,02AH,012H,012H,024H,080H,089H
		DB    042H,058H,03CH,083H,07BH,08FH,0F8H,09CH
		DB    020H,039H,03EH,010H,042H,088H,027H,0F1H
		DB    0E8H,028H,024H,03EH,009H,0C2H,00FH,093H
		DB    0E0H,084H,020H,025H,008H,008H,09FH,0C2H
		DB    0A0H,080H,0D4H,020H,028H,0D6H,02FH,0E1H
		DB    022H,000H,088H,090H,023H,07EH,019H,008H
		DB    00AH,049H,064H,022H,002H,024H,088H,0BBH
		DB    088H,01EH,000H,039H,0B7H,0F7H,0DBH,0E0H
		DB    010H,048H,091H,006H,048H,01DH,0BEH,001H
		DB    004H,004H,05BH,0E2H,053H,0F1H,000H,06FH
		DB    030H,0B1H,028H,010H,011H,0F4H,07FH,061H
		DB    0FDH,0F0H,091H,004H,01CH,0C2H,003H,045H
		DB    004H,095H,054H,080H,07EH,061H,086H,052H
		DB    08EH,01BH,08DH,0FDH,0C2H,0FFH,0ACH,02FH
		DB    0DAH,07FH,00FH,0CCH,001H,042H,032H,073H
		DB    0C0H,0B3H,002H,079H,04BH,092H,05EH,0C1H
		DB    06FH,0E0H,084H,0C8H,07CH,062H,004H,028H
		DB    082H,012H,020H,080H,082H,022H,04DH,00CH
		DB    099H,0D8H,003H,044H,005H,0EEH,02BH,0E2H
		DB    002H,014H,081H,0F1H,07BH,0F2H,0E7H,0BAH
		DB    0E2H,010H,008H,084H,093H,039H,098H,00FH
		DB    011H,008H,004H,093H,024H,05AH,07FH,0B8H
		DB    02FH,0E6H,0A2H,077H,06AH,0F4H,0BEH,009H
		DB    099H,066H,088H,041H,084H,079H,01BH,0E1H
		DB    000H,044H,0C5H,076H,01FH,008H,083H,007H
		DB    0E1H,020H,010H,086H,009H,080H,084H,000H
		DB    082H,00BH,0F2H,05BH,080H,080H,038H,020H
		DB    070H,009H,02CH,0FFH,084H,000H,081H,037H
		DB    0F0H,04AH,04CH,0DBH,0FDH,0F8H,012H,010H
		DB    005H,084H,081H,0B7H,0F0H,0C8H,040H,0D2H
		DB    010H,004H,0DFH,081H,050H,025H,000H,09EH
		DB    062H,07EH,0E8H,0B6H,003H,078H,063H,046H
		DB    03CH,061H,033H,000H,028H,000H,011H,080H
		DB    0CBH,07CH,0C1H,031H,080H,002H,004H,001H
		DB    0C1H,007H,0C2H,042H,064H,06AH,010H,07FH
		DB    040H,028H,070H,020H,01AH,00FH,00AH,05EH
		DB    002H,080H,081H,022H,039H,0ADH,0B0H,0EBH
		DB    001H,0F9H,03CH,081H,0FCH,064H,04FH,090H
		DB    00DH,005H,0D0H,098H,002H,041H,0FDH,0D4H
		DB    0FEH,0D8H,0CAH,010H,088H,00CH,018H,004H
		DB    003H,002H,009H,052H,05AH,0C4H,09FH,04FH
		DB    079H,09BH,0ACH,08AH,071H,03BH,0F9H,0E8H
		DB    002H,014H,089H,004H,041H,001H,0A0H,020H
		DB    0C0H,000H,051H,0BEH,035H,017H,0A4H,047H
		DB    07DH,081H,078H,0FFH,07DH,049H,0B5H,011H
		DB    0BEH,004H,044H,087H,0D4H,002H,0D0H,0C8H
		DB    08DH,0F0H,03CH,099H,073H,090H,008H,080H
		DB    0FCH,0C1H,0FDH,0A8H,03BH,090H,0DDH,0C9H
		DB    0B2H,064H,0DBH,072H,06FH,080H,014H,006H
		DB    073H,0FFH,0C6H,01FH,030H,01EH,03FH,07CH
		DB    009H,009H,01BH,000H,08AH,095H,003H,010H
		DB    0C0H,08AH,022H,0C4H,017H,017H,0F9H,06FH
		DB    0F9H,0D0H,0BEH,08BH,06DH,0BFH,0E4H,007H
		DB    063H,09FH,005H,03AH,059H,008H,000H,004H
		DB    000H,019H,082H,0EFH,086H,0C8H,0BCH,0ADH
		DB    07CH,015H,08CH,00FH,058H,000H,049H,04EH
		DB    070H,05AH,004H,020H,000H,0AEH,0CBH,0B2H
		DB    08FH,0C0H,001H,003H,0ECH,02FH,0DBH,0DBH
		DB    010H,084H,007H,0A1H,003H,028H,041H,04AH
		DB    0FCH,012H,001H,004H,082H,041H,03BH,0D0H
		DB    048H,004H,01EH,001H,004H,092H,07FH,0F3H
		DB    003H,0E4H,020H,012H,024H,048H,028H,064H
		DB    012H,0C0H,080H,0C0H,081H,0DEH,01EH,078H
		DB    0E8H,05FH,017H,0C2H,000H,070H,080H,0F1H
		DB    062H,045H,050H,0FEH,053H,002H,014H,041H
		DB    0D1H,000H,068H,048H,028H,012H,00AH,005H
		DB    012H,01FH,0C4H,000H,082H,000H,02EH,017H
		DB    0F8H,0CCH,0F8H,0FDH,0F0H,0C0H,092H,0DEH
		DB    03EH,07CH,008H,091H,014H,002H,03EH,064H
		DB    008H,096H,018H,03FH,088H,00FH,0E2H,002H
		DB    048H,0A0H,0D6H,024H,02EH,088H,00FH,0F2H
		DB    036H,0CFH,0F6H,0FDH,061H,03CH,00AH,050H
		DB    02AH,094H,00AH,088H,084H,09CH,0ABH,0FEH
		DB    03AH,087H,09FH,0DFH,084H,081H,021H,010H
		DB    088H,05FH,07AH,05DH,026H,072H,005H,020H
		DB    0DAH,09FH,040H,004H,011H,002H,044H,0C1H
		DB    011H,040H,0FEH,060H,000H,090H,087H,0C4H
		DB    021H,010H,0F8H,044H,000H,01FH,011H,004H
		DB    048H,00FH,03EH,030H,008H,088H,022H,0E5H
		DB    0C9H,07FH,010H,07FH,074H,0F1H,07FH,0CCH
		DB    0FDH,0C2H,041H,001H,009H,040H,081H,011H
		DB    039H,086H,07DH,043H,0F9H,0F8H,028H,004H
		DB    00AH,001H,00FH,0E0H,042H,0A8H,010H,0AAH
		DB    07CH,02AH,091H,00AH,0E4H,003H,009H,000H
		DB    082H,040H,03FH,090H,008H,024H,022H,009H
		DB    008H,0FFH,070H,0FFH,089H,017H,0E0H,082H
		DB    04EH,018H,088H,044H,024H,011H,008H,00FH
		DB    06FH,0C5H,052H,010H,054H,088H,015H,012H
		DB    005H,045H,001H,0E0H,080H,048H,050H,00DH
		DB    0CBH,09FH,090H,08AH,084H,098H,007H,0E3H
		DB    02BH,060H,0FBH,0F2H,0CAH,0A5H,0B1H,079H
		DB    008H,060H,042H,020H,011H,00FH,022H,07CH
		DB    020H,010H,006H,00CH,02EH,0D0H,031H,0F2H
		DB    008H,0B7H,0BBH,036H,095H,0C8H,014H,010H
		DB    022H,004H,00BH,0AEH,07BH,0F0H,05EH,011H
		DB    07FH,05CH,0DEH,043H,0C4H,047H,086H,033H
		DB    081H,009H,011H,002H,084H,040H,0C2H,010H
		DB    021H,033H,07FH,007H,058H,0FFH,020H,010H
		DB    009H,003H,077H,0E0H,040H,080H,083H,07CH
		DB    018H,008H,002H,0F7H,0F0H,020H,001H,030H
		DB    085H,004H,018H,0DFH,002H,020H,044H,096H
		DB    0F0H,040H,08BH,041H,0F1H,03CH,0B2H,0D0H
		DB    01BH,0E1H,0C1H,003H,0E2H,000H,005H,00BH
		DB    0D0H,018H,0ADH,0F0H,032H,0C8H,07CH,011H
		DB    030H,0F3H,000H,00AH,001H,002H,040H,0C0H
		DB    088H,040H,021H,020H,008H,010H,002H,012H
		DB    000H,088H,060H,024H,00CH,00AH,001H,019H
		DB    0C5H,046H,0ECH,07EH,0FDH,07FH,002H,040H
		DB    004H,092H,024H,000H,08AH,020H,004H,020H
		DB    07DH,008H,001H,045H,000H,051H,040H,074H
		DB    088H,0E5H,042H,011H,040H,001H,0D8H,01FH
		DB    09AH,038H,0A0H,004H,040H,001H,01BH,0F0H
		DB    07CH,004H,011H,021H,024H,05AH,0A2H,02EH
		DB    013H,0E2H,021H,000H,0F8H,0A0H,0E2H,024H
		DB    010H,091H,0C0H,03FH,00CH,037H,0F3H,097H
		DB    0F8H,03DH,0C1H,099H,07FH,0CEH,0C7H,0E0H
		DB    042H,003H,0F8H,0F0H,010H,048H,004H,066H
		DB    00FH,062H,051H,021H,0F4H,048H,0A5H,080H
		DB    058H,001H,080H,051H,0E8H,090H,04CH,02CH
		DB    0E1H,0A1H,0F9H,002H,062H,00AH,07CH,078H
		DB    06BH,05DH,07BH,081H,088H,050H,080H,018H
		DB    09AH,025H,0F2H,00FH,0C0H,00BH,0C2H,061H
		DB    00FH,071H,077H,008H,084H,002H,0A1H,00BH
		DB    09CH,008H,033H,01BH,00FH,0EEH,0AFH,0C1H
		DB    023H,000H,092H,043H,068H,076H,040H,093H
		DB    079H,01FH,0E2H,024H,064H,031H,0BFH,09FH
		DB    0D1H,07FH,080H,009H,009H,008H,024H,042H
		DB    005H,026H,051H,061H,047H,0E1H,089H,009H
		DB    073H,09FH,0CDH,050H,0E7H,03CH,05AH,0C9H
		DB    070H,0FEH,000H,002H,01EH,0D8H,084H,0A2H
		DB    021H,028H,0A9H,090H,00BH,0FDH,0E9H,0B0H
		DB    049H,028H,088H,05AH,022H,033H,01BH,09CH
		DB    0B9H,0DFH,008H,000H,077H,06AH,0FDH,033H
		DB    0E1H,000H,0BCH,004H,038H,0A7H,0D0H,008H
		DB    040H,004H,00EH,07AH,048H,0DDH,09BH,05DH
		DB    0DCH,0D1H,054H,011H,0FEH,0B0H,00FH,0E2H
		DB    07FH,0F1H,0A4H,00CH,08CH,051H,008H,000H
		DB    083H,000H,028H,01DH,0EBH,08FH,0A1H,0F8H
		DB    00DH,008H,03CH,002H,001H,000H,08FH,0F6H
		DB    0A0H,010H,028H,015H,00AH,01DH,05AH,094H
		DB    006H,00CH,00AH,005H,082H,082H,054H,0A1H
		DB    011H,009H,002H,0D2H,087H,0F4H,03FH,094H
		DB    00BH,047H,0F9H,0A4H,0BCH,0B9H,0C1H,003H
		DB    003H,085H,0CAH,0FEH,067H,034H,07EH,099H
		DB    0A5H,091H,0DFH,0D7H,035H,019H,047H,064H
		DB    088H,001H,0A0H,090H,041H,010H,090H,000H
		DB    0CEH,0CFH,0F4H,002H,080H,07EH,022H,004H
		DB    0A0H,041H,03BH,0F8H,048H,002H,012H,000H
		DB    009H,02FH,0C1H,04CH,0C5H,034H,052H,004H
		DB    022H,081H,010H,0B6H,037H,0F1H,0C4H,0F8H
		DB    002H,072H,04BH,075H,049H,01FH,020H,001H
		DB    008H,009H,0A1H,0DCH,084H,010H,078H,08AH
		DB    064H,0DDH,04BH,0F9H,0D9H,097H,019H,093H
		DB    0E6H,0B1H,0C2H,022H,001H,088H,040H,082H
		DB    00CH,040H,0C9H,029H,0B7H,03EH,00FH,070H
		DB    066H,02AH,075H,015H,0F9H,0E7H,08CH,040H
		DB    009H,078H,002H,040H,001H,050H,001H,08EH
		DB    010H,0CEH,07EH,0E0H,004H,020H,029H,069H
		DB    00DH,0C1H,042H,028H,05FH,0CFH,009H,0AFH
		DB    0D0H,080H,088H,01CH,045H,07AH,014H,000H
		DB    009H,036H,023H,0E8H,0A8H,013H,06AH,00EH
		DB    08AH,08DH,036H,0A0H,048H,0A8H,012H,022H
		DB    004H,099H,097H,067H,0E2H,049H,000H,054H
		DB    040H,004H,044H,0F8H,064H,010H,02CH,044H
		DB    012H,091H,001H,004H,043H,0F9H,021H,067H
		DB    004H,028H,050H,00CH,022H,00CH,0F7H,093H
		DB    0F0H,000H,071H,011H,036H,01CH,028H,004H
		DB    05FH,08FH,0D8H,0D5H,01CH,081H,006H,0AFH
		DB    0C2H,089H,051H,020H,050H,099H,00EH,0A4H
		DB    082H,009H,020H,098H,07BH,034H,07FH,004H
		DB    084H,087H,0FBH,0A2H,001H,051H,003H,0F6H
		DB    040H,081H,011H,090H,008H,0FEH,000H,0ECH
		DB    00FH,0C3H,0F8H,080H,04EH,0FEH,022H,000H
		DB    089H,020H,047H,08BH,0F8H,024H,020H,013H
		DB    011H,009H,04FH,0E7H,0D4H,096H,010H,013H
		DB    0F0H,034H,084H,071H,021H,008H,057H,01DH
		DB    0F0H,040H,01CH,038H,038H,070H,05EH,06FH
		DB    047H,0C8H,041H,013H,0FBH,017H,0F3H,000H
		DB    074H,082H,041H,004H,020H,0A6H,02DH,0BCH
		DB    0E4H,037H,08EH,0C9H,060H,06CH,06AH,0BFH
		DB    034H,02DH,000H,000H,014H,007H,0C5H,001H
		DB    012H,000H,048H,0CAH,043H,0EAH,0B0H,022H
		DB    0B0H,008H,028H,00BH,02BH,002H,092H,0A0H
		DB    0A8H,0A8H,028H,088H,00BH,0A2H,027H,090H
		DB    088H,099H,013H,0E0H,037H,0C1H,000H,020H
		DB    030H,099H,0F6H,080H,0DFH,000H,022H,043H
		DB    0C8H,091H,074H,0A3H,009H,064H,00AH,068H
		DB    015H,014H,02EH,04FH,0FAH,0D2H,074H,048H
		DB    05FH,07AH,05CH,05DH,009H,0EEH,04CH,0E2H
		DB    0C5H,040H,0F0H,01FH,09CH,00FH,0C8H,002H
		DB    009H,068H,024H,084H,003H,0E6H,067H,0C2H
		DB    027H,07EH,010H,044H,08FH,091H,001H,004H
		DB    040H,001H,010H,006H,084H,04EH,02DH,017H
		DB    0C8H,040H,081H,094H,0DBH,0A4H,004H,008H
		DB    001H,002H,01EH,06FH,0C9H,0B7H,0ABH,042H
		DB    06FH,07EH,090H,009H,083H,002H,05AH,0DEH
		DB    0FFH,087H,00FH,0E4H,080H,0FDH,0D6H,0B6H
		DB    0F5H,097H,077H,0B1H,040H,04DH,077H,050H
		DB    087H,00CH,048H,0F8H,041H,000H,00CH,080H
		DB    0FBH,024H,020H,010H,020H,004H,008H,002H
		DB    002H,000H,090H,080H,043H,024H,0F3H,042H
		DB    06BH,01AH,040H,0DDH,0CFH,0C8H,0FCH,01FH
		DB    0BEH,004H,002H,001H,07BH,000H,042H,000H
		DB    010H,0BEH,005H,0E0H,008H,005H,07EH,017H
		DB    0C0H,004H,010H,012H,007H,016H,0FFH,09EH
		DB    056H,077H,004H,078H,0EEH,0EFH,018H,0E5H
		DB    090H,064H,0A0H,0EBH,025H,0F8H,017H,099H
		DB    02CH,0DEH,072H,075H,08EH,0CCH,084H,033H
		DB    000H,020H,020H,0F0H,0B2H,0FFH,07CH,0B9H
		DB    0CFH,098H,070H,08BH,088H,05DH,0A9H,0D4H
		DB    000H,021H,004H,010H,041H,018H,02FH,07CH
		DB    000H,082H,01BH,0F0H,065H,02DH,02CH,007H
		DB    026H,095H,0C1H,01FH,0F7H,02DH,079H,082H
		DB    03AH,080H,050H,0A0H,018H,084H,02FH,053H
		DB    0F0H,0ACH,01CH,008H,0B8H,002H,020H,007H
		DB    0E8H,002H,068H,082H,0FEH,01CH,084H,00AH
		DB    0B0H,002H,091H,095H,05EH,012H,080H,010H
		DB    0A4H,0CDH,07CH,005H,0C3H,074H,0BEH,060H
		DB    050H,010H,000H,0A2H,084H,028H,024H,093H
		DB    0EFH,028H,05FH,01CH,01FH,0D8H,013H,05EH
		DB    0D9H,090H,068H,0FEH,025H,0C0H,0C2H,000H
		DB    0C4H,0A0H,0F0H,08CH,0DEH,036H,030H,041H
		DB    004H,07BH,0B8H,006H,0F3H,0F5H,0B1H,0F2H
		DB    011H,008H,083H,042H,060H,050H,0A1H,09FH
		DB    03DH,0EBH,07CH,002H,0FCH,07EH,082H,002H
		DB    024H,08CH,080H,04FH,0B8H,002H,084H,00CH
		DB    001H,0C5H,003H,0C1H,040H,041H,011H,003H
		DB    0AEH,03BH,0E0H,083H,0EBH,0F0H,08AH,008H
		DB    024H,082H,009H,02FH,082H,08EH,000H,0A4H
		DB    050H,021H,015H,010H,045H,028H,01AH,044H
		DB    005H,010H,081H,004H,09CH,041H,098H,00FH
		DB    0E3H,086H,0DCH,0CAH,01EH,0B6H,021H,0E3H
		DB    0B7H,00DH,093H,0F0H,001H,000H,084H,048H
		DB    018H,094H,002H,026H,004H,001H,002H,0E3H
		DB    02AH,00AH,092H,052H,022H,004H,038H,0B3H
		DB    08CH,0EEH,031H,07FH,0E7H,07EH,033H,053H
		DB    058H,0F5H,0CDH,07DH,0EFH,039H,0F9H,0CEH
		DB    0A4H,0C6H,029H,0FEH,020H,012H,01FH,084H
		DB    048H,042H,00CH,0DBH,068H,028H,048H,004H
		DB    00AH,002H,082H,080H,0A0H,040H,044H,028H
		DB    021H,00AH,010H,02CH,06BH,066H,0D7H,00DH
		DB    0D4H,040H,012H,058H,0EBH,0C2H,06BH,096H
		DB    008H,007H,0E2H,0A3H,04FH,0F6H,0A3H,041H
		DB    017H,04BH,0F9H,0EFH,0F8H,030H,0FEH,070H
		DB    000H,010H,004H,053H,013H,017H,0F9H,0F8H
		DB    010H,048H,03FH,092H,001H,004H,080H,051H
		DB    020H,052H,048H,024H,022H,011H,008H,081H
		DB    0CCH,085H,0F9H,005H,033H,048H,07BH,0DEH
		DB    028H,0CDH,0F8H,030H,000H,014H,001H,009H
		DB    03BH,095H,01CH,0D2H,0CFH,07CH,0DFH,0CAH
		DB    01FH,042H,004H,084H,094H,002H,0FFH,052H
		DB    060H,00EH,004H,011H,085H,008H,039H,096H
		DB    0FCH,060H,0BFH,07EH,0DFH,09AH,018H,04CH
		DB    05FH,081H,013H,02DH,07BH,0E1H,0FEH,078H
		DB    0E0H,0C0H,002H,01FH,0F3H,0D0H,0F8H,084H
		DB    020H,02AH,050H,01BH,008H,00AH,095H,080H
		DB    0B8H,05CH,028H,060H,00AH,0C2H,002H,083H
		DB    000H,0A1H,010H,023H,09AH,0CFH,009H,0E6H
		DB    07BH,0F7H,00AH,0D3H,0FBH,0F8H,092H,022H
		DB    042H,091H,003H,023H,00BH,0DDH,0ECH,084H
		DB    0F9H,03EH,022H,044H,046H,000H,02BH,08CH
		DB    066H,07EH,088H,0B9H,050H,08BH,0E4H,0FFH
		DB    0DCH,0A7H,0C5H,0EFH,0C9H,063H,069H,001H
		DB    004H,0DFH,074H,080H,080H,041H,0EBH,07DH
		DB    0FBH,0AAH,0A9H,020H,080H,0FBH,07EH,004H
		DB    044H,082H,005H,041H,008H,040H,0F9H,012H
		DB    001H,0E7H,005H,0A1H,0C3H,003H,081H,020H
		DB    043H,006H,062H,01FH,0C8H,003H,029H,0BFH
		DB    0FCH,0FBH,014H,088H,0F7H,07FH,05CH,087H
		DB    0E6H,044H,022H,000H,088H,088H,024H,022H
		DB    016H,007H,0ADH,04FH,082H,008H,00FH,0C9H
		DB    0F6H,0A9H,021H,040H,049H,008H,012H,081H
		DB    0C4H,0D7H,0A4H,0C9H,091H,010H,006H,024H
		DB    001H,049H,001H,0D2H,083H,094H,020H,044H
		DB    012H,007H,0F1H,023H,0F2H,0ACH,078H,06AH
		DB    0FFH,078H,09BH,092H,0C7H,022H,04CH,00DH
		DB    035H,04FH,01FH,05FH,0E7H,0F9H,080H,037H
		DB    0D4H,09FH,020H,004H,0EFH,078H,080H,0F0H
		DB    07EH,004H,050H,081H,022H,043H,0F0H,060H
		DB    010H,030H,00EH,054H,003H,041H,0F1H,050H
		DB    084H,090H,062H,004H,044H,081H,009H,0F3H
		DB    050H,05FH,01CH,0B0H,04FH,041H,064H,039H
		DB    05DH,0ACH,007H,0EFH,008H,005H,0CFH,02FH
		DB    0B8H,0E6H,034H,03FH,06CH,07EH,040H,079H
		DB    008H,010H,043H,09FH,01EH,0DCH,04DH,088H
		DB    000H,082H,008H,040H,085H,034H,004H,024H
		DB    008H,00AH,003H,003H,001H,020H,00FH,025H
		DB    0FEH,0DDH,0FEH,07EH,08DH,0CEH,09EH,073H
		DB    090H,052H,021H,010H,049H,03FH,0EAH,00AH
		DB    05EH,058H,06DH,0AFH,09EH,012H,004H,087H
		DB    0C4H,0EEH,054H,040H,067H,07EH,014H,000H
		DB    084H,0B7H,0E1H,022H,000H,0CDH,000H,042H
		DB    092H,000H,084H,064H,023H,00AH,089H,078H
		DB    08DH,0F7H,0ECH,0E7H,074H,020H,020H,010H
		DB    004H,001H,0BDH,0F8H,0A1H,020H,008H,060H
		DB    004H,045H,080H,00DH,0F6H,098H,071H,028H
		DB    0FFH,078H,05EH,0EDH,04BH,07FH,035H,0E7H
		DB    0F9H,0FEH,0FEH,0BFH,002H,004H,001H,0EFH
		DB    080H,044H,081H,04BH,0E4H,04AH,022H,077H
		DB    0F3H,08FH,000H,06CH,02FH,0F4H,0CBH,03FH
		DB    0E7H,06BH,0FEH,01AH,02FH,0E0H,05FH,0C7H
		DB    087H,0F9H,0DFH,0ECH,0C8H,07CH,04EH,0FEH
		DB    092H,07CH,020H,013H,0A9H,004H,08AH,041H
		DB    022H,0A0H,048H,0A8H,01FH,0A4H,01CH,001H
		DB    002H,01AH,0C8H,018H,04AH,000H,0DEH,08FH
		DB    0E6H,09CH,0A2H,010H,000H,08AH,04AH,0F8H
		DB    0A0H,010H,028H,004H,06CH,00AH,020H,040H
		DB    011H,012H,004H,084H,062H,04EH,0C2H,0FFH
		DB    00BH,03FH,0E7H,001H,062H,019H,057H,0A0H
		DB    043H,001H,0E2H,0D6H,0FEH,068H,02FH,0A7H
		DB    080H,0B7H,006H,0DDH,0CFH,0FEH,0F8H,0B9H
		DB    08EH,01BH,017H,0D2H,062H,046H,013H,09BH
		DB    009H,0D0H,0FCH,02EH,084H,007H,0EEH,009H
		DB    0CCH,0ECH,0BCH,0D9H,001H,033H,0DBH,0D0H
		DB    0C0H,040H,050H,010H,027H,0BCH,02FH,01BH
		DB    0F8H,0F4H,0FDH,001H,035H,01FH,082H,0F0H
		DB    000H,040H,004H,010H,078H,088H,031H,0D7H
		DB    0BEH,03BH,09BH,009H,004H,033H,08CH,0FEH
		DB    0F1H,03DH,0B8H,00FH,0F3H,001H,0DEH,052H
		DB    046H,001H,08BH,037H,0EFH,0F6H,000H,020H
		DB    0FCH,07FH,024H,012H,059H,007H,0F1H,040H
		DB    060H,020H,02CH,014H,012H,088H,0D8H,085H
		DB    0F9H,09BH,0F8H,027H,033H,0DBH,0CBH,0D9H
		DB    0D8H,0FBH,098H,043H,0F0H,000H,0E0H,03EH
		DB    040H,0C6H,026H,077H,059H,0D7H,004H,0EBH
		DB    094H,044H,07CH,0CCH,08EH,089H,0A6H,06EH
		DB    063H,029H,08AH,03EH,0A4H,07FH,051H,0B2H
		DB    03FH,0C7H,09BH,03BH,0C6H,084H,018H,060H
		DB    078H,04CH,097H,0F5H,0C8H,0FEH,068H,096H
		DB    0DBH,035H,00DH,080H,001H,080H,001H,084H
		DB    0D8H,042H,057H,03EH,034H,0FBH,008H,0CCH
		DB    060H,05FH,0A0H,020H,088H,008H,028H,0FEH
		DB    00CH,000H,006H,02FH,0C6H,08CH,0CEH,09CH
		DB    022H,0FCH,080H,030H,021H,0C6H,04AH,0FEH
		DB    093H,038H,0C4H,097H,0A2H,077H,049H,0FEH
		DB    031H,0C3H,0BEH,0AFH,06FH,0C6H,0A0H,042H
		DB    000H,030H,040H,010H,00CH,018H,025H,09FH
		DB    0DAH,0F7H,0C5H,0D1H,0F8H,0C1H,018H,052H
		DB    08FH,0C0H,093H,07CH,091H,020H,010H,07EH
		DB    0A4H,012H,009H,008H,082H,047H,0FBH,092H
		DB    083H,020H,02DH,048H,024H,042H,009H,090H
		DB    082H,05DH,06AH,0BFH,0E3H,03FH,0BCH,0FEH
		DB    0FFH,0BCH,04FH,088H,024H,0AAH,091H,052H
		DB    00FH,0A2H,080H,040H,0C0H,020H,0BFH,0ABH
		DB    0A3H,088H,066H,040H,000H,040H,038H,008H
		DB    070H,030H,031H,097H,0F8H,0E0H,07EH,0C0H
		DB    0B8H,00BH,0D3H,0EFH,01EH,076H,0F1H,042H
		DB    079H,0D8H,07FH,08DH,000H,08EH,006H,011H
		DB    073H,061H,004H,028H,050H,009H,014H,004H
		DB    03DH,0DFH,081H,022H,021H,04DH,0A8H,052H
		DB    024H,040H,019H,088H,0AEH,0D8H,03CH,018H
		DB    001H,00AH,040H,049H,0A0H,074H,070H,064H
		DB    02AH,001H,022H,061H,0D4H,0ECH,07FH,01AH
		DB    0C7H,0C9H,089H,008H,04DH,0D1H,064H,0CBH
		DB    0EAH,056H,070H,001H,022H,05BH,0FFH,0CEH
		DB    0D3H,078H,0F6H,04FH,085H,053H,0E6H,022H
		DB    040H,0C8H,000H,00CH,0BBH,0F0H,041H,000H
		DB    090H,048H,015H,0BFH,001H,004H,000H,0C1H
		DB    000H,052H,0F8H,025H,062H,044H,0C0H,040H
		DB    000H,028H,040H,018H,0A0H,01AH,010H,018H
		DB    0A3H,000H,036H,036H,09FH,098H,068H,0F0H
		DB    086H,01EH,079H,082H,0E6H,094H,0ECH,06FH
		DB    0DFH,09DH,048H,017H,041H,0FBH,01BH,0BCH
		DB    0ABH,097H,018H,0FFH,084H,001H,003H,00BH
		DB    0D8H,06FH,011H,098H,042H,066H,003H,033H
		DB    03DH,041H,024H,002H,058H,0A9H,03EH,051H
		DB    07BH,08FH,0DFH,071H,08BH,07DH,08DH,0F1H
		DB    048H,001H,08FH,017H,0F2H,069H,0E2H,054H
		DB    022H,0FEH,009H,020H,006H,048H,002H,0A2H
		DB    041H,030H,0F8H,0BEH,097H,0CBH,060H,07EH
		DB    060H,00FH,07AH,05FH,0D8H,000H,031H,035H
		DB    0ADH,038H,006H,01CH,001H,0D6H,000H,03DH
		DB    00AH,000H,016H,08EH,065H,0A3H,0B5H,072H
		DB    0D8H,05CH,0BFH,057H,06FH,0A5H,0FAH,0A1H
		DB    080H,0A9H,062H,036H,098H,0EEH,0B6H,04BH
		DB    065H,096H,0D1H,065H,0BDH,0D9H,08AH,0C6H
		DB    06AH,0A1H,09CH,0BBH,067H,03CH,0DAH,0ABH
		DB    096H,0B3H,00DH,0AEH,0B4H,07FH,0BFH,0C0H
		DB    000H,000H,010H,000H,004H,004H,07FH,0BFH
		DB    080H,080H,000H,040H,000H,016H,0F8H,008H
		DB    004H,001H,07BH,0F8H,040H,000H,011H,0BEH
		DB    004H,040H,08AH,003H,015H,0BEH,006H,040H
		DB    06FH,041H,0E0H,080H,048H,080H,022H,018H
		DB    012H,004H,080H,077H,000H,000H,000H,003H
		DB    07CH,010H,002H,003H,005H,000H,042H,027H
		DB    0C0H,044H,087H,091H,020H,026H,0F8H,009H
		DB    012H,002H,059H,002H,09AH,005H,045H,00BH
		DB    007H,0E0H,084H,000H,020H,080H,008H,020H
		DB    004H,001H,001H,077H,0E0H,0C0H,000H,052H
		DB    004H,024H,081H,012H,00EH,06CH,032H,0A8H
		DB    002H,002H,040H,0FBH,0F8H,021H,013H,0E0H
		DB    000H,041H,00DH,0F8H,032H,004H,004H,081H
		DB    000H,039H,015H,06EH,000H,045H,074H,088H
		DB    008H,091H,0CEH,0A0H,014H,028H,006H,021H
		DB    001H,034H,085H,0F1H,0FBH,0E0H,040H,008H
		DB    010H,002H,007H,0EFH,081H,010H,080H,044H
		DB    020H,017H,0E0H,00AH,03FH,07FH,009H,011H
		DB    002H,042H,080H,090H,060H,045H,007H,021H
		DB    080H,094H,03EH,024H,024H,061H,07FH,023H
		DB    07CH,03EH,0F0H,008H,004H,039H,000H,0C2H
		DB    08FH,0FAH,07FH,020H,002H,00AH,000H,082H
		DB    041H,020H,080H,028H,085H,05AH,089H,00CH
		DB    042H,0C9H,021H,040H,0C9H,008H,002H,042H
		DB    000H,0A0H,070H,032H,00FH,0F8H,000H,003H
		DB    000H,001H,0C0H,000H,0E0H,018H,070H,007H
		DB    058H,000H,0F4H,000H,01FH,011H,073H,090H
		DB    020H,026H,0FCH,018H,010H,00AH,004H,004H
		DB    085H,0A5H,039H,096H,058H,002H,063H,087H
		DB    074H,0AAH,098H,03DH,0CCH,0BEH,0C5H,0F8H
		DB    002H,08FH,0DFH,0C2H,044H,040H,090H,0A0H
		DB    024H,018H,011H,041H,0C8H,069H,063H,0F7H
		DB    003H,0F1H,0FBH,080H,004H,020H,001H,04BH
		DB    0A3H,092H,0AEH,000H,007H,0BCH,003H,001H
		DB    001H,040H,040H,09EH,0F0H,044H,043H,0F8H
		DB    03DH,0E1H,0D7H,02FH,0D9H,05CH,0EFH,08CH
		DB    056H,06EH,040H,038H,082H,0DCH,0E8H,0EFH
		DB    043H,0B7H,019H,0FEH,060H,030H,080H,042H
		DB    087H,0E2H,04CH,088H,00FH,0B8H,036H,090H
		DB    006H,06FH,08CH,0E5H,07EH,013H,0D0H,00CH
		DB    024H,008H,0B0H,0FFH,088H,058H,010H,004H
		DB    044H,00FH,0F1H,020H,044H,07DH,033H,0D9H
		DB    0C0H,004H,026H,020H,00EH,088H,01EH,022H
		DB    002H,008H,090H,00FH,003H,0F0H,0CEH,008H
		DB    008H,0CDH,090H,05FH,0A0H,020H,088H,008H
		DB    028H,0FEH,00CH,000H,006H,02FH,0C6H,08DH
		DB    0B7H,09CH,05BH,0F9H,0C6H,043H,0FFH,01CH
		DB    0D5H,068H,006H,054H,05CH,061H,084H,050H
		DB    005H,004H,021H,040H,024H,090H,009H,055H
		DB    0FEH,043H,0E7H,0F7H,0F7H,01DH,054H,0C8H
		DB    038H,0D8H,0E7H,020H,018H,000H,01CH,00FH
		DB    0D8H,017H,04DH,05AH,0BFH,097H,04BH,080H
		DB    01EH,0B4H,0EBH,0CCH,086H,084H,026H,060H
		DB    0B8H,098H,000H,00AH,003H,089H,09FH,020H
		DB    010H,03DH,00FH,04DH,07FH,066H,006H,068H
		DB    00EH,039H,04EH,084H,025H,030H,094H,050H
		DB    085H,004H,012H,040H,024H,01FH,087H,0FBH
		DB    0B0H,078H,024H,008H,011H,07FH,004H,090H
		DB    003H,024H,001H,051H,020H,098H,07CH,067H
		DB    024H,0D0H,083H,0F3H,039H,02BH,0F2H,096H
		DB    070H,0C4H,0B2H,0D3H,080H,061H,0C0H,01DH
		DB    060H,003H,0D0H,000H,07CH,0D4H,0CEH,000H
		DB    048H,008H,028H,000H,05AH,0BFH,0C4H,04EH
		DB    0C6H,0ACH,0C1H,01CH,020H,008H,0B9H,03CH
		DB    090H,000H,050H,07FH,020H,0FCH,0C0H,008H
		DB    008H,05CH,00FH,0EEH,022H,0BAH,0C5H,08EH
		DB    061H,04FH,088H,059H,080H,019H,004H,0A8H
		DB    020H,082H,008H,0C0H,07EH,0DDH,01FH,0E0H
		DB    002H,080H,001H,010H,000H,043H,000H,014H
		DB    0C0H,077H,088H,006H,0AFH,0CFH,0AFH,0C2H
		DB    028H,020H,092H,008H,024H,0BEH,00AH,038H
		DB    002H,091H,040H,084H,054H,041H,014H,0A0H
		DB    069H,010H,014H,042H,004H,012H,071H,005H
		DB    009H,067H,0FCH,01EH,0E0H,008H,010H,007H
		DB    0EFH,083H,008H,021H,043H,02AH,0D4H,00CH
		DB    010H,00CH,088H,00CH,04CH,000H,063H,000H
		DB    062H,0A0H,003H,024H,003H,008H,0E3H,01CH
		DB    00FH,080H,008H,004H,022H,040H,0C4H,0A0H
		DB    011H,030H,020H,008H,006H,039H,032H,0A0H
		DB    0A8H,0C9H,011H,002H,01CH,058H,09AH,018H
		DB    019H,076H,013H,04FH,0F6H,013H,041H,000H
		DB    003H,084H,03FH,082H,001H,072H,095H,044H
		DB    000H,002H,004H,0B0H,010H,0BBH,0F8H,061H
		DB    006H,0C9H,00CH,0E0H,00DH,040H,010H,03FH
		DB    029H,0FDH,010H,03FH,097H,0E0H,02FH,07CH
		DB    008H,004H,002H,012H,000H,081H,000H,02FH
		DB    07EH,048H,07DH,048H,008H,010H,004H,008H
		DB    085H,001H,021H,040H,049H,008H,012H,081H
		DB    0BCH,074H,0F9H,080H,026H,057H,036H,0B5H
		DB    02EH,094H,0C3H,0F7H,084H,002H,0C4H,05CH
		DB    000H,0E3H,040H,040H,0FDH,099H,0F2H,000H
		DB    000H,080H,078H,024H,012H,0DFH,084H,0A2H
		DB    045H,000H,09EH,0A0H,00CH,09EH,0FEH,024H
		DB    010H,009H,00AH,003H,0C4H,038H,083H,0B5H
		DB    023H,0FCH,073H,0DDH,0E6H,007H,020H,082H
		DB    018H,032H,007H,0E4H,042H,0C3H,0A8H,010H
		DB    000H,004H,008H,003H,0DFH,000H,080H,080H
		DB    060H,020H,02FH,078H,012H,026H,00CH,092H
		DB    002H,0ECH,077H,0D7H,0F9H,000H,010H,050H
		DB    03FH,092H,001H,004H,080H,044H,0C7H,00CH
		DB    020H,040H,07FH,090H,004H,004H,081H,041H
		DB    020H,0FCH,030H,090H,05AH,060H,07CH,024H
		DB    081H,078H,0C8H,0FFH,081H,006H,0D0H,0B9H
		DB    006H,08AH,009H,01EH,0A9H,000H,0FCH,0A2H
		DB    02FH,020H,06EH,045H,0F8H,083H,013H,07FH
		DB    003H,061H,001H,052H,0B0H,017H,00BH,085H
		DB    00CH,001H,058H,040H,050H,060H,014H,022H
		DB    004H,072H,0CFH,084H,0F2H,097H,0ECH,083H
		DB    09FH,0DFH,0C4H,091H,012H,014H,088H,019H
		DB    018H,05CH,077H,062H,0BEH,04AH,058H,091H
		DB    011H,080H,00AH,0E2H,0CEH,0F9H,008H,080H
		DB    032H,099H,030H,080H,088H,000H,04BH,07FH
		DB    0F9H,09EH,011H,000H,044H,044H,012H,011H
		DB    042H,048H,031H,002H,022H,040H,080H,060H
		DB    020H,030H,00BH,0CCH,08FH,0C0H,020H,083H
		DB    0FAH,020H,002H,008H,0A0H,011H,0FEH,02FH
		DB    060H,083H,0C0H,01EH,011H,004H,003H,0A3H
		DB    07EH,097H,0ECH,0FEH,0F3H,0C5H,015H,0FFH
		DB    032H,0E1H,0DBH,07FH,010H,0CFH,09CH,087H
		DB    06EH,02EH,0B1H,052H,030H,098H,0F0H,024H
		DB    02EH,012H,0B3H,030H,0FBH,007H,0E1H,038H
		DB    039H,008H,028H,01FH,093H,00AH,059H,052H
		DB    0ACH,058H,02CH,096H,00BH,045H,083H,0B1H
		DB    062H,0D5H,058H,0BAH,096H,04BH,0B5H,093H
		DB    0A5H,066H,0B5H,05AH,029H,096H,08CH,0E5H
		DB    0A3H,0B5H,068H,0FDH,05AH,0AFH,016H,0ACH
		DB    045H,0ABH,021H,06CH,0A8H,05BH,02BH,0D6H
		DB    0CEH,005H,0BAH,0F5H,06EH,0C0H,05CH,031H
		DB    017H,02AH,0B5H,0CBH,061H,072H,0E2H,05CH
		DB    0BEH,0D7H,02FH,0D5H,0D3H,0CDH,076H,0D8H
		DB    05DH,0BEH,097H,08BH,045H,0E3H,019H,078H
		DB    0ECH,05EH,03FH,017H,0AFH,085H,0FAH,0A9H
		DB    07EH,0D8H,060H,03BH,058H,02AH,026H,00AH
		DB    0F5H,084H,0EBH,061H,0B7H,018H,06EH,0B6H
		DB    032H,0C5H,08EH,0B0H,063H,0BAH,0D9H,00AH
		DB    0B6H,042H,0DDH,090H,0CFH,064H,039H,0D9H
		DB    00EH,0B6H,04BH,03DH,092H,0FAH,065H,030H
		DB    099H,04DH,046H,053H,091H,096H,0B0H,065H
		DB    0B8H,0D9H,0AAH,086H,06AH,0B1H,09CH,0B1H
		DB    067H,037H,099H,0CFH,016H,073H,0CDH,09EH
		DB    0C2H,067H,0BCH,09AH,00AH,076H,083H,009H
		DB    0A0H,0D0H,068H,037H,09AH,00EH,086H,08AH
		DB    085H,0A4H,0AAH,069H,031H,09AH,04FH,0D6H
		DB    0A3H,065H,0A8H,0DAH,06AH,03CH,05AH,0CAH
		DB    0E6H,0B3H,061H,0AEH,0A1H,07FH,0BFH,0C0H
		DB    000H,000H,00CH,000H,080H,0D0H,000H,034H
		DB    000H,01DH,081H,041H,03DH,0C0H,039H,00FH
		DB    0F8H,080H,040H,0ECH,00AH,033H,0A1H,0FFH
		DB    050H,000H,0C2H,000H,042H,000H,001H,004H
		DB    004H,080H,0A0H,0B4H,07EH,0FCH,010H,001H
		DB    008H,040H,080H,010H,000H,004H,004H,07FH
		DB    0BFH,080H,082H,000H,040H,080H,030H,040H
		DB    003H,010H,000H,028H,000H,011H,000H,078H
		DB    030H,000H,000H,002H,004H,000H,080H,080H
		DB    020H,000H,009H,0BFH,09FH,040H,020H,0A1H
		DB    010H,020H,040H,00DH,0BFH,086H,008H,086H
		DB    082H,020H,022H,010H,008H,024H,002H,006H
		DB    000H,081H,040H,0E6H,08CH,0A3H,0FCH,000H
		DB    044H,003H,0F7H,080H,008H,040H,002H,010H
		DB    004H,086H,003H,021H,060H,088H,04CH,044H
		DB    011H,021H,021H,014H,020H,0A0H,010H,010H
		DB    000H,000H,001H,000H,010H,036H,0FEH,004H
		DB    001H,008H,008H,042H,002H,010H,0BEH,0F4H
		DB    020H,021H,008H,028H,042H,012H,010H,088H
		DB    084H,024H,021H,00AH,010H,01EH,042H,042H
		DB    010H,043H,090H,0BEH,000H,008H,004H,002H
		DB    06FH,080H,080H,001H,0F8H,000H,008H,001H
		DB    006H,0EFH,0E1H,0C1H,000H,0A8H,040H,028H
		DB    094H,012H,024H,080H,091H,012H,09BH,042H
		DB    02CH,008H,0A0H,089H,030H,002H,000H,001H
		DB    019H,072H,001H,0C8H,000H,051H,000H,024H
		DB    030H,011H,006H,008H,040H,084H,01EH,06FH
		DB    0F8H,021H,0A1H,090H,0C8H,061H,0C2H,006H
		DB    00FH,0BCH,002H,001H,00DH,080H,0F0H,039H
		DB    0A9H,0B0H,041H,0FDH,0F8H,004H,000H,002H
		DB    040H,001H,010H,000H,084H,020H,03FH,07CH
		DB    010H,002H,090H,002H,022H,000H,030H,060H
		DB    0FCH,000H,080H,020H,020H,006H,008H,000H
		DB    088H,010H,002H,0FEH,005H,001H,002H,044H
		DB    081H,021H,001H,0C0H,040H,010H,010H,004H
		DB    00AH,001H,002H,080H,042H,010H,010H,082H
		DB    004H,0C0H,0E8H,0BFH,048H,050H,008H,075H
		DB    0F8H,020H,048H,008H,012H,007H,0B7H,0F2H
		DB    040H,000H,011H,07CH,01FH,041H,001H,010H
		DB    040H,045H,0F0H,015H,004H,006H,060H,014H
		DB    000H,000H,004H,010H,001H,004H,080H,09BH
		DB    0F0H,040H,040H,024H,010H,001H,004H,040H
		DB    0BBH,0F8H,060H,010H,028H,004H,012H,0EFH
		DB    0E0H,080H,043H,010H,082H,090H,008H,01CH
		DB    021H,07EH,024H,0C4H,012H,018H,087H,0EFH
		DB    001H,000H,050H,040H,004H,00FH,0BFH,024H
		DB    04AH,009H,022H,0DEH,041H,0F8H,010H,040H
		DB    000H,070H,062H,01FH,0C8H,002H,002H,021H
		DB    0F8H,0FCH,042H,090H,05EH,043H,002H,010H
		DB    088H,087H,0E1H,021H,008H,048H,042H,002H
		DB    050H,009H,0F8H,008H,042H,01CH,060H,03EH
		DB    048H,01FH,03FH,009H,022H,009H,018H,0B5H
		DB    0B6H,000H,083H,0B2H,001H,0FDH,0F8H,008H
		DB    020H,001H,020H,004H,003H,020H,0FEH,046H
		DB    0F8H,010H,0FEH,0FEH,020H,001H,010H,000H
		DB    080H,004H,08AH,03AH,021H,008H,088H,002H
		DB    02FH,000H,08CH,080H,0D1H,048H,001H,08FH
		DB    05BH,0E4H,000H,001H,000H,0F8H,040H,000H
		DB    011H,000H,02FH,0E7H,0F1H,010H,021H,000H
		DB    022H,002H,020H,090H,088H,042H,042H,03FH
		DB    0A1H,0B4H,002H,004H,003H,042H,0FDH,08DH
		DB    0B0H,03BH,0C2H,0C8H,098H,095H,000H,002H
		DB    040H,003H,011H,007H,017H,0E0H,008H,010H
		DB    00CH,008H,00CH,084H,000H,019H,024H,027H
		DB    0EBH,013H,0C0H,000H,01DH,084H,07BH,027H
		DB    020H,000H,020H,040H,00EH,0F8H,002H,004H
		DB    028H,004H,011H,000H,021H,000H,081H,082H
		DB    02FH,0C0H,008H,003H,0E1H,000H,088H,040H
		DB    024H,001H,009H,0EFH,0E2H,082H,000H,090H
		DB    088H,024H,03FH,008H,088H,08AH,001H,034H
		DB    022H,00AH,020H,082H,008H,020H,08DH,05FH
		DB    050H,0E6H,008H,093H,02AH,03FH,0B1H,0C7H
		DB    024H,0F4H,010H,018H,002H,008H,000H,084H
		DB    083H,0FBH,0F3H,011H,0A3H,088H,0DBH,001H
		DB    045H,04CH,018H,08CH,01EH,010H,07EH,001H
		DB    000H,008H,041H,001H,010H,060H,024H,020H
		DB    009H,010H,050H,0DDH,081H,05AH,001H,084H
		DB    0D2H,010H,040H,084H,060H,01FH,058H,07FH
		DB    00FH,0BEH,002H,032H,023H,0C3H,0EFH,00DH
		DB    081H,068H,09CH,00AH,040H,004H,08CH,006H
		DB    020H,0E6H,008H,012H,087H,0EDH,000H,005H
		DB    0E4H,0CFH,000H,002H,00FH,01CH,0C5H,0ADH
		DB    000H,014H,002H,002H,001H,040H,000H,08FH
		DB    060H,0FCH,020H,000H,03CH,00FH,0D0H,002H
		DB    009H,03CH,0E3H,0F7H,0F4H,002H,0C8H,0B8H
		DB    013H,0BFH,004H,080H,081H,020H,020H,089H
		DB    000H,028H,079H,01FH,0F6H,008H,0ACH,03FH
		DB    090H,000H,084H,076H,021H,013H,040H,00AH
		DB    009H,020H,001H,00FH,0EFH,0C2H,004H,02FH
		DB    0D9H,0FFH,008H,0C4H,00BH,0F6H,01FH,046H
		DB    021H,001H,0C8H,040H,0AAH,010H,028H,084H
		DB    012H,030H,016H,011H,009H,004H,082H,041H
		DB    0CAH,0FFH,000H,048H,0E7H,07FH,010H,090H
		DB    087H,0E9H,012H,034H,00AH,040H,042H,011H
		DB    014H,084H,044H,0A1H,029H,010H,072H,093H
		DB    02FH,020H,06EH,045H,0F8H,083H,013H,07FH
		DB    023H,01CH,088H,0F7H,07FH,066H,072H,0C2H
		DB    004H,000H,094H,09BH,0F0H,0C5H,00AH,0E2H
		DB    04FH,0C2H,00AH,000H,082H,081H,0FAH,010H
		DB    009H,002H,006H,0AFH,061H,080H,010H,0B0H
		DB    000H,02AH,012H,012H,024H,080H,089H,042H
		DB    04CH,008H,010H,02FH,017H,0E2H,000H,080H
		DB    09CH,020H,039H,03EH,010H,042H,088H,027H
		DB    0F1H,0E8H,028H,024H,03EH,009H,0C2H,00FH
		DB    093H,0E0H,084H,020H,025H,008H,008H,09FH
		DB    0C2H,0A0H,080H,0D4H,020H,028H,0B4H,07EH
		DB    06BH,070H,001H,093H,073H,0B0H,05CH,083H
		DB    041H,001H,082H,05BH,000H,081H,001H,028H
		DB    0BCH,080H,027H,07FH,03DH,000H,042H,091H
		DB    020H,088H,020H,034H,004H,018H,000H,00AH
		DB    037H,0C5H,008H,0C0H,009H,011H,0DFH,081H
		DB    0F8H,04DH,0F8H,0FAH,024H,008H,089H,002H
		DB    037H,0C0H,088H,090H,0FAH,080H,05AH,019H
		DB    011H,0BEH,007H,092H,099H,0C8H,004H,040H
		DB    07EH,02AH,0FFH,015H,04FH,00CH,0B6H,01AH
		DB    0E4H,076H,0DAH,019H,0B0H,09CH,080H,0CDH
		DB    06FH,0E2H,05EH,060H,03CH,07EH,0F8H,012H
		DB    012H,036H,001H,015H,02AH,006H,021H,081H
		DB    010H,062H,00AH,024H,0DFH,080H,002H,007H
		DB    0D7H,0C5H,0A6H,0F9H,027H,061H,001H,0E8H
		DB    040H,0CAH,010H,052H,0BFH,004H,080H,041H
		DB    020H,090H,04EH,0F4H,012H,001H,007H,080H
		DB    041H,024H,0B7H,0FAH,05FH,03FH,0BFH,088H
		DB    040H,024H,048H,090H,050H,0C8H,025H,081H
		DB    001H,081H,003H,0BCH,0A2H,031H,008H,023H
		DB    020H,011H,0FCH,08BH,0F0H,020H,080H,01CH
		DB    020H,03CH,056H,08AH,0A1H,0FCH,0A6H,004H
		DB    028H,083H,0A2H,000H,0D0H,090H,050H,024H
		DB    014H,00AH,009H,001H,004H,040H,080H,010H
		DB    040H,005H,0D8H,07FH,0B6H,0BBH,0A3H,0EDH
		DB    017H,087H,0DEH,015H,023H,069H,094H,042H
		DB    018H,023H,082H,02AH,0C8H,018H,030H,002H
		DB    011H,02AH,0A4H,07CH,008H,011H,047H,038H
		DB    0FAH,000H,0F0H,005H,004H,008H,081H,002H
		DB    0EAH,09FH,020H,010H,009H,002H,079H,063H
		DB    0E0H,037H,0C3H,080H,080H,02FH,092H,083H
		DB    020H,01CH,011H,040H,062H,0B7H,0C0H,0C8H
		DB    010H,022H,081H,0FAH,0FDH,0C4H,0E6H,088H
		DB    002H,001H,001H,07BH,0B9H,082H,004H,0A0H
		DB    0F0H,07BH,083H,037H,07BH,088H,013H,08FH
		DB    0B7H,0F1H,0E0H,020H,090H,008H,088H,004H
		DB    06FH,0C1H,028H,090H,0FAH,024H,052H,0C0H
		DB    02CH,000H,0C0H,028H,0F4H,048H,026H,016H
		DB    060H,0BEH,040H,018H,066H,047H,0C8H,00FH
		DB    009H,020H,0E1H,005H,005H,080H,0B0H,0A8H
		DB    040H,034H,008H,009H,002H,001H,080H,06CH
		DB    04BH,0FDH,000H,081H,01FH,0CFH,0E1H,012H
		DB    013H,020H,012H,012H,010H,048H,084H,00AH
		DB    021H,001H,008H,040H,0A3H,0F0H,0C4H,084H
		DB    0B5H,0BFH,098H,081H,0CDH,02AH,0D4H,04DH
		DB    061H,0BFH,017H,08AH,008H,080H,0FCH,002H
		DB    0C0H,0F6H,07FH,084H,004H,001H,044H,096H
		DB    0C1H,004H,090H,0B1H,003H,080H,040H,027H
		DB    070H,008H,044H,018H,000H,084H,005H,02DH
		DB    021H,0B8H,028H,078H,00FH,0F9H,0C2H,035H
		DB    0FAH,010H,011H,003H,088H,0AFH,042H,080H
		DB    004H,008H,081H,007H,020H,041H,0ABH,0F0H
		DB    0A2H,054H,048H,014H,025H,05FH,0A4H,082H
		DB    009H,020H,098H,07AH,0CCH,0FDH,0C0H,0F5H
		DB    03FH,0CBH,013H,070H,0FCH,0BEH,0DCH,0CEH
		DB    038H,0C2H,04DH,0F8H,00DH,0F0H,040H,008H
		DB    00CH,014H,001H,009H,013H,0E0H,022H,043H
		DB    002H,004H,041H,0BBH,0F8H,0A0H,044H,048H
		DB    011H,002H,00CH,040H,082H,090H,022H,014H
		DB    008H,085H,032H,040H,040H,0A0H,010H,031H
		DB    063H,0FEH,0E4H,073H,09CH,090H,0E4H,0A4H
		DB    0E2H,018H,060H,004H,010H,080H,004H,020H
		DB    082H,008H,023H,004H,0C1H,066H,010H,000H
		DB    004H,008H,001H,0EFH,000H,0C0H,080H,04CH
		DB    0E0H,0CAH,046H,058H,00EH,04BH,0DBH,082H
		DB    05BH,0DDH,0A5H,079H,028H,0EAH,001H,042H
		DB    080H,062H,010H,0B8H,0CFH,0D9H,08DH,0D1H
		DB    07EH,065H,0A2H,002H,018H,041H,0DEH,0F2H
		DB    0B3H,080H,01BH,03FH,0F3H,004H,0DCH,0B0H
		DB    0C8H,084H,077H,027H,05BH,0A1H,0ABH,0F0H
		DB    084H,080H,070H,000H,081H,0FEH,020H,012H
		DB    01FH,084H,048H,042H,00CH,0B7H,0A0H,0A1H
		DB    020H,010H,02AH,01AH,00AH,002H,081H,001H
		DB    010H,0A0H,084H,028H,040H,0B1H,0ACH,09FH
		DB    082H,001H,087H,0F3H,080H,000H,080H,022H
		DB    096H,0E2H,0FFH,03FH,002H,009H,007H,0F2H
		DB    040H,020H,090H,00AH,024H,00AH,049H,004H
		DB    084H,042H,021H,010H,039H,093H,0FEH,008H
		DB    004H,002H,0DFH,097H,036H,092H,004H,032H
		DB    0FFH,012H,03AH,0F8H,010H,084H,005H,04AH
		DB    003H,061H,001H,052H,0B0H,017H,00BH,085H
;
;
COMPRESS_SEG	ENDS
;
;
END				BOOT_ROM_INIT
;
;结束
;
