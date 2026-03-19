# TODO: This is lab1.1
/* Real Mode Hello World */
.code16

.global start
start:
	movw %cs, %ax
	movw %ax, %ds
	movw %ax, %es
	movw %ax, %ss
	movw $0x7f00, %ax
	movw %ax, %sp # setting stack pointer to 0x7d00


	# TODO:通过中断输出Hello World, 并且间隔1000ms打印新的一行
        #pushw $13 # pushing the size to print into stack
        #pushw $message # pushing the address of message into stack
        #callw displayStr # calling the display function


            # 发送命令字节到控制寄存器端口0x43
        movw $0x36, %ax         #方式3 ， 用于定时产生中断00110110b
        movw $0x43, %dx
        out %al, %dx 
            # 计算计数值， 产生20 毫秒的时钟中断， 时钟频率为1193180 赫兹
            # 计数值 = ( 时钟频率/ 每秒中断次数) − 1
            #       = (1193180 / (1 / 0.02 ) ) − 1= 23863
        movw $59658, %ax
            # 将计数值分为低字节和高字节， 发送到计数器0的数据端口（ 端口0x40 ）
        movw $0x40, %dx
        out %al, %dx 
        mov %ah, %al
        out %al, %dx


        movw $clock_handle, 0x70          
        movw $0, 0x72

# 初始化计数器
        movw $0, counter   # 将计数器初始化为 0

    # 初始化字符串索引
        movw $0, str_index # 将字符串索引初始化为 0

       # 初始化行号
      # movw $0, current_row  # 将当前行号初始化为 0
        sti

loop: 
	jmp loop

message:
	.string "Hello, World!\n\r\0"

# 计数器变量
counter:
        .word 0            # 用于计数中断次数

# 字符串索引变量
str_index:
        .word 0            # 用于记录当前打印的字符索引


# 定时器中断处理程序
clock_handle:
    pusha              # 保存所有通用寄存器

    # 设置段寄存器
   # movw %cs, %ax      # 将代码段寄存器 %cs 的值复制到 %ax
   # movw %ax, %ds      # 将 %ax 的值复制到数据段寄存器 %ds
   # movw %ax, %es      # 将 %ax 的值复制到附加段寄存器 %es

    # 增加计数器
    incw counter       # 计数器加 1
    # 检查计数器是否达到 20（1 秒）
    cmpw $20, counter
    jne finish           # 如果计数器 < 20，跳过打印
    # 重置计数器
    movw $0, counter
    call printchar
    jmp finish
finish:
# 发送 EOI 信号
   #  movb $0x20, %al
   # outb %al, $0x20   
    popa
    iret

printchar:
    # 逐字符打印字符串
    movw $message, %si # 将字符串地址加载到 %si
innerloop:
    #addw str_index, %si # 加上当前字符索引
    movb (%si), %al    # 加载当前字符到 %al
    orb %al, %al     # 检查是否为空字符
    je reset          # 如果是空字符，重置索引
 
    # 打印当前字符
    movb $0x0e, %ah    # BIOS 功能：显示字符
    movb $0x0c, %bl    # 字符属性（红色前景）
    int $0x10          # 调用 BIOS 中断

    # 更新字符索引
    incw %si     # 字符索引加 1
    jmp innerloop
reset:
    # 重置字符索引
    movw $0, str_index
    ret
