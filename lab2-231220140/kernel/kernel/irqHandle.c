#include "x86.h"
#include "device.h"
//#include "/home/zhx/oslab2/lab2/lib/lib.h"

extern int displayRow;
extern int displayCol;

extern uint32_t keyBuffer[MAX_KEYBUFFER_SIZE];
extern int bufferHead;
extern int bufferTail;

int tail=0;

void GProtectFaultHandle(struct TrapFrame *tf);

void KeyboardHandle(struct TrapFrame *tf);

void timerHandler(struct TrapFrame *tf);
void syscallHandle(struct TrapFrame *tf);
void sysWrite(struct TrapFrame *tf);
void sysPrint(struct TrapFrame *tf);
void sysRead(struct TrapFrame *tf);
void sysGetChar(struct TrapFrame *tf);
void sysGetStr(struct TrapFrame *tf);
void sysSetTimeFlag(struct TrapFrame *tf);
void sysGetTimeFlag(struct TrapFrame *tf);

int sysrtc(uint8_t reg);
static uint8_t bcdToBinary(uint8_t bcd);
void sysnow(struct TrapFrame* tf);

struct TimeInfo {
	int second;
	int minute;
	int hour;
	int m_day;
	int month;
	int year;
};

#define CMOS_ADDR 0x70
#define CMOS_DATA 0x71


#define RTC_SECOND 0x00
#define RTC_MINUTE 0x02
#define RTC_HOUR   0x04
#define RTC_DAY    0x07
#define RTC_MONTH  0x08
#define RTC_YEAR   0x09

void irqHandle(struct TrapFrame *tf) { // pointer tf = esp
	/*
	 * 中断处理程序
	 */
	/* Reassign segment register */
	asm volatile("movw %%ax, %%ds"::"a"(KSEL(SEG_KDATA)));

	switch(tf->irq) {
		// TODO: 填好中断处理程序的调用
		case -1:
			break;
		case 0x20:
			timerHandler(tf);
			break;
		case 0x21:
			KeyboardHandle(tf);
			break;
		case 0x80:
			syscallHandle(tf);
			break;
		case 0xd:
			GProtectFaultHandle(tf);
			break;
		default:assert(0);
	}
}

void GProtectFaultHandle(struct TrapFrame *tf){
	assert(0);
	return;
}

void KeyboardHandle(struct TrapFrame *tf){
	uint32_t code = getKeyCode();

	if(code == 0xe){ // 退格符
		//要求只能退格用户键盘输入的字符串，且最多退到当行行首
		
		if(displayCol>0&&displayCol>tail){
			bufferTail = (bufferTail - 1) % MAX_KEYBUFFER_SIZE;
			displayCol--;
			uint16_t data = 0 | (0x0c << 8);
			int pos = (80*displayRow+displayCol)*2;
			asm volatile("movw %0, (%1)"::"r"(data),"r"(pos+0xb8000));
		}
		/*if (displayCol <= tail)
		{
			bufferTail += 1;
		}*/
	}else if(code == 0x1c){ // 回车符
		//处理回车情况
		keyBuffer[bufferTail++]='\n';
		displayRow++;
		displayCol=0;
		tail=0;
		if(displayRow==25){
			scrollScreen();
			displayRow=24;
			displayCol=0;
		}
	}
	else if(code != 0x1d && code != 0x2a && code != 0x36 && code != 0x38 && code!=0x3a && code < 0x45){//发现有一些不可打印字符可能会占据keybuffer数组
		// TODO: 处理正常的字符
		char zifu = getChar(code);
		keyBuffer[bufferTail] = zifu;
		bufferTail = (bufferTail + 1) % MAX_KEYBUFFER_SIZE;
		uint16_t data = zifu | (0x0c << 8); 
		int pos = (80 * displayRow + displayCol) * 2; 
		asm volatile("movw %0, (%1)" ::"r"(data), "r"(pos + 0xb8000));
		displayCol += 1;
		if (displayCol == 80)
		{
			displayCol = 0;
			displayRow += 1;
			tail = 0;
			if (displayRow == 25)
			{
				displayRow = 24;
				scrollScreen();
			}
		}

	}
	updateCursor(displayRow, displayCol);

}

uint32_t timeflag = 0;

void timerHandler(struct TrapFrame *tf) {
	// TODO
	timeflag = 1;
	//outByte(0x20, 0x20);
}

void syscallHandle(struct TrapFrame *tf) {
	switch(tf->eax) { // syscall number
		case 0:
			sysWrite(tf);
			break; // for SYS_WRITE
		case 1:
			sysRead(tf);
			break; // for SYS_READ
		case 99:
			sysGetTimeFlag(tf);
			break;
		case 100:
			sysSetTimeFlag(tf);
			break;
		case 201:
			sysnow(tf);
			break;
		default:break;
	}
}

void sysWrite(struct TrapFrame *tf) {
	switch(tf->ecx) { // file descriptor
		case 0:
			sysPrint(tf);
			break; // for STD_OUT
		default:break;
	}
}

void sysPrint(struct TrapFrame *tf) {
	int sel =  USEL(SEG_UDATA);
	char *str = (char*)tf->edx;
	int size = tf->ebx;
	int i = 0;
	int pos = 0;
	char character = 0;
	uint16_t data = 0;
	asm volatile("movw %0, %%es"::"m"(sel));
	for (i = 0; i < size; i++) {
		asm volatile("movb %%es:(%1), %0":"=r"(character):"r"(str+i));
		// TODO: 完成光标的维护和打印到显存
		if (character == '\n')
		{
			displayCol = 0;
			displayRow += 1;
			tail = 0;
			if (displayRow == 25)
			{
				scrollScreen();
				displayRow = 24;
			}
		}
		else
		{
			data = character | (0x0c << 8);
			pos = (80 * displayRow + displayCol) * 2; 
			asm volatile("movw %0, (%1)" ::"r"(data), "r"(pos + 0xb8000));
			displayCol += 1;
		}
		if (displayCol == 80)
		{
			displayCol = 0;
			displayRow += 1;
			tail = 0;
			if (displayRow == 25)
			{
				displayRow = 24;
				scrollScreen();
			}
		}

	}
	tail=displayCol;
	updateCursor(displayRow, displayCol);
}

void sysRead(struct TrapFrame *tf){
	switch(tf->ecx){ //file descriptor
		case 0:
			sysGetChar(tf);
			break; // for STD_IN
		case 1:
			sysGetStr(tf);
			break; // for STD_STR
		default:break;
	}
}

void sysGetChar(struct TrapFrame *tf){
	// TODO: 自由实现
	
	/*int newtail=0;
	if (bufferTail - 1 < 0)
	{
		newtail = bufferTail;
	}
	else
	{
		newtail = bufferTail;
	}*/
	asm volatile("sti");
	while (bufferHead == bufferTail || keyBuffer[(bufferTail - 1) < 0 ? (bufferTail - 1 + MAX_KEYBUFFER_SIZE) : (bufferTail - 1)] != '\n')
	{
		asm volatile("hlt");
	}
	asm volatile("cli");
	tf->eax = keyBuffer[bufferHead];
	//bufferHead = (bufferHead+1) % MAX_KEYBUFFER_SIZE;
	bufferHead = bufferTail;//因为只取一个字符所以直接缓冲区清零
}

void sysGetStr(struct TrapFrame *tf){
	// TODO: 自由实现
	int sel = USEL(SEG_UDATA);
	char* str = (char*)tf->edx;
	int size = tf->ebx;
	int index = 0;
	asm volatile("movw %0, %%es"::"m"(sel));
	asm volatile("sti");
	while (bufferHead == bufferTail || keyBuffer[(bufferTail - 1) < 0 ? (bufferTail - 1 + MAX_KEYBUFFER_SIZE) : (bufferTail - 1)] != '\n')
	{
		asm volatile("hlt");
	}
	asm volatile("cli");
	
	while (index < size - 1)//预留一个字节给'\0'
	{
		if (keyBuffer[bufferHead] == '\n' || bufferHead == bufferTail)
		{
			break;
		}
		char zifu = keyBuffer[bufferHead];
		asm volatile("movb %0, %%es:(%1)"::"r"(zifu), "r"(str + index));
		bufferHead = (bufferHead + 1) % MAX_KEYBUFFER_SIZE;
		index += 1;
	}
	tf->eax = index;
	asm volatile("movb $0x00, %%es:(%0)"::"r"(str + index));
}

void sysGetTimeFlag(struct TrapFrame *tf) {
	// TODO: 自由实现
	tf->eax = timeflag;
}

void sysSetTimeFlag(struct TrapFrame *tf) {
	// TODO: 自由实现
	timeflag = 0;
}


int sysrtc(uint8_t reg) {
	outByte(0x70, reg); 
	return inByte(0x71); 
}

static uint8_t bcdToBinary(uint8_t bcd) {
	return (bcd & 0x0F) + ((bcd >> 4) * 10);
}

void sysnow(struct TrapFrame* tf) {

	int sel = USEL(SEG_UDATA);
	asm volatile("movw %0, %%es"::"m"(sel));
	// 等待 RTC 更新完成
	while (sysrtc(0x0A) & 0x80);
	struct TimeInfo* tm = (struct TimeInfo*)(tf->ecx);
	
	tm->second = bcdToBinary(sysrtc(RTC_SECOND));
	//printf("%d\n", tm->second);
	tm->minute = bcdToBinary(sysrtc(RTC_MINUTE));
	tm->hour = bcdToBinary(sysrtc(RTC_HOUR));
	tm->hour = (tm->hour + 8) % 24;//英国时间转换为中国
	tm->m_day = bcdToBinary(sysrtc(RTC_DAY));
	tm->month = bcdToBinary(sysrtc(RTC_MONTH));
	tm->year = bcdToBinary(sysrtc(RTC_YEAR));


	tm->year += 2000;

	asm volatile("movl %0, %%es:(%1)"::"r"(tm->second), "r"(&tm->second));
	asm volatile("movl %0, %%es:(%1)"::"r"(tm->minute), "r"(&tm->minute));
	asm volatile("movl %0, %%es:(%1)"::"r"(tm->hour), "r"(&tm->hour));
	asm volatile("movl %0, %%es:(%1)"::"r"(tm->m_day), "r"(&tm->m_day));
	asm volatile("movl %0, %%es:(%1)"::"r"(tm->month), "r"(&tm->month));
	asm volatile("movl %0, %%es:(%1)"::"r"(tm->year), "r"(&tm->year));
	//tf->eax = (uint32_t)tm;
}