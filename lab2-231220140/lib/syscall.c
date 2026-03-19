#include "lib.h"
#include "types.h"

typedef char *  va_list;
#define _INTSIZEOF(n)   ( (sizeof(n) + sizeof(int) - 1) & ~(sizeof(int) - 1) )
#define va_start(ap, format) ( ap = (va_list)&format+ _INTSIZEOF(format) )
#define va_arg(ap, type) ( *(type*)((ap += _INTSIZEOF(type)) -_INTSIZEOF(type)) )
#define va_end(ap)  ( ap = (va_list)0 )

/*
 * io lib here
 * 库函数写在这
 */
#define CMOS_ADDR 0x70
#define CMOS_DATA 0x71


#define RTC_SECOND 0x00
#define RTC_MINUTE 0x02
#define RTC_HOUR   0x04
#define RTC_DAY    0x07
#define RTC_MONTH  0x08
#define RTC_YEAR   0x09

#define SYS_SETTIMEFLAG 100
#define SYS_GETTIMEFLAG 99
#define SYS_READ_RTC  200
#define SYS_GET_TIME  201

//static inline int32_t syscall(int num, uint32_t a1,uint32_t a2,
int32_t syscall(int num, uint32_t a1,uint32_t a2,
		uint32_t a3, uint32_t a4, uint32_t a5)
{
	int32_t ret = 0;
	//Generic system call: pass system call number in AX
	//up to five parameters in DX,CX,BX,DI,SI
	//Interrupt kernel with T_SYSCALL
	//
	//The "volatile" tells the assembler not to optimize
	//this instruction away just because we don't use the
	//return value
	//
	//The last clause tells the assembler that this can potentially
	//change the condition and arbitrary memory locations.

	/*
		 Note: ebp shouldn't be flushed
	    May not be necessary to store the value of eax, ebx, ecx, edx, esi, edi
	*/
	uint32_t eax, ecx, edx, ebx, esi, edi;
	uint16_t selector;
	
	asm volatile("movl %%eax, %0":"=m"(eax));
	asm volatile("movl %%ecx, %0":"=m"(ecx));
	asm volatile("movl %%edx, %0":"=m"(edx));
	asm volatile("movl %%ebx, %0":"=m"(ebx));
	asm volatile("movl %%esi,  %0":"=m"(esi));
	asm volatile("movl %%edi,  %0":"=m"(edi));
	asm volatile("movl %0, %%eax": :"m"(num));
	asm volatile("movl %0, %%ecx"::"m"(a1));
	asm volatile("movl %0, %%edx"::"m"(a2));
	asm volatile("movl %0, %%ebx"::"m"(a3));
	asm volatile("movl %0, %%esi" ::"m"(a4));
	asm volatile("movl %0, %%edi" ::"m"(a5));
	asm volatile("int $0x80");
	asm volatile("movl %%eax, %0":"=m"(ret));
	asm volatile("movl %0, %%eax"::"m"(eax));
	asm volatile("movl %0, %%ecx"::"m"(ecx));
	asm volatile("movl %0, %%edx"::"m"(edx));
	asm volatile("movl %0, %%ebx"::"m"(ebx));
	asm volatile("movl %0, %%esi"::"m"(esi));
	asm volatile("movl %0, %%edi"::"m"(edi));
	
	asm volatile("movw %%ss, %0":"=m"(selector)); //%ds is reset after iret
	//selector = 16;
	asm volatile("movw %%ax, %%ds"::"a"(selector));
	
	return ret;
}

char getChar(){ // 对应SYS_READ STD_IN
	// TODO: 实现getChar函数，方式不限
	char c;
	int32_t ans = syscall(SYS_READ, STD_IN, 0, 0, 0, 0);
	c = (char)ans;
	return c;
}

void getStr(char *str, int size){ // 对应SYS_READ STD_STR
	// TODO: 实现getStr函数，方式不限
	syscall(SYS_READ, STD_STR, (uint32_t)str, (uint32_t)size, 0, 0);
}

int dec2Str(int decimal, char *buffer, int size, int count);
int hex2Str(uint32_t hexadecimal, char *buffer, int size, int count);
int str2Str(char *string, char *buffer, int size, int count);

void printf(const char *format,...){
	int i=0; // format index
	char buffer[MAX_BUFFER_SIZE];
	int count=0; // buffer index
	int index=0; // parameter index
	void *paraList=(void*)&format; // address of format in stack
	int state=0; // 0: legal character; 1: '%'; 2: illegal format
	int decimal=0;
	uint32_t hexadecimal=0;
	char *string=0;
	char character=0;
	while(format[i]!=0){
		// TODO: support format %d %x %s %c
		if (state == 0 || state == 1)
		{
			buffer[count] = format[i];
			count += 1;
			if (format[i] == '%')
			{
				i += 1;
				count -= 1;//打印时%不输出
				if (format[i] == 'd')
				{
					index += 4;
					int* addrdec = (int*)(paraList + index);
					decimal = *addrdec;
					count = dec2Str(decimal, buffer, MAX_BUFFER_SIZE, count);
				}
				else if (format[i] == 'x')
				{
					index += 4;
					uint32_t* addrhex = (uint32_t*)(paraList + index);
					hexadecimal = *addrhex;
					count = hex2Str(hexadecimal, buffer, MAX_BUFFER_SIZE, count);
				}
				else if (format[i] == 's')
				{
					index += 4;
					string = *(char**)(paraList + index);
					count = str2Str(string, buffer, MAX_BUFFER_SIZE, count);
				}
				else if (format[i] == 'c')
				{
					index += 4;
					character = *(char*)(paraList + index);
					buffer[count] = character;
					count += 1;
				}
				else
				{
					state = 2;
					break;
				}
			}
		}
		else if (state == 2)
		{
			break;
		}
		if (count == MAX_BUFFER_SIZE)
		{
			syscall(SYS_WRITE, STD_OUT, (uint32_t)buffer, (uint32_t)count, 0, 0);
			count = 0;
		}
		i += 1;
	}
	if(count!=0)
		syscall(SYS_WRITE, STD_OUT, (uint32_t)buffer, (uint32_t)count, 0, 0);
}

void sleep(unsigned int seconds) {
	// TODO: 实现一个阻塞方式的sleep库函数
	int length = seconds * 20;
	for (int i = 1; i <= length; ++i)
	{
		//printf("aaaa\n");
		syscall(SYS_SETTIMEFLAG, 0, 0, 0, 0, 0);//100为settimeflag调用号
		while (syscall(SYS_GETTIMEFLAG, 0, 0, 0, 0, 0) == 0);//99为gettimeflag调用号
	}
}

//利用rdtsc来实现sleep

//#define CPU_FREQUENCY_MHZ 2000 // 例如：2.5 GHz
//
//
//static inline unsigned long long rdtsc() {
//	unsigned int low, high;
//	asm volatile("rdtsc" : "=a"(low), "=d"(high)); 
//	return ((unsigned long long)high << 32) | low; // 将高 32 位和低 32 位组合成 64 位值
//}
//
//// 高精度 sleep 函数
//void sleep(unsigned int microseconds) {
//	unsigned long long start = rdtsc(); 
//	unsigned long long end = start + (microseconds*1000000 * CPU_FREQUENCY_MHZ); // 计算目标 TSC 值
//		while (rdtsc() < end); // 等待直到达到目标 TSC 值
//}



void now(struct TimeInfo* tm_info) {
	syscall(SYS_GET_TIME, (uint32_t)tm_info, (uint32_t)tm_info, sizeof(struct TimeInfo), 0, 0);
}

//int get_update_in_progress_flag() {
//	outByte(CMOS_ADDR, 0x0A);
//	return (inByte(CMOS_DATA) & 0x80);
//}
//
//static uint8_t readRTC(uint8_t reg) {
//	/*printf("hhhh\n");
//	printf("%x %x", CMOS_ADDR, reg);*/
//	outByte(CMOS_ADDR, reg); // 向 CMOS 地址端口写入寄存器地址
//
//	//printf("yyyy\n");
//
//	return inByte(CMOS_DATA); // 从 CMOS 数据端口读取数据
//	//return 1;
//}
//
//// 将 BCD 格式转换为二进制
//static uint8_t bcdToBinary(uint8_t bcd) {
//	return (bcd & 0x0F) + ((bcd >> 4) * 10);
//}
//
//void now(struct TimeInfo *tm_info) {
//	 //TODO: 实现now函数，使用RTC方式
//
//	while (get_update_in_progress_flag());
//	//printf("%d\n", bcdToBinary(readRTC(RTC_SECOND)));
//	tm_info->second = bcdToBinary(readRTC(RTC_SECOND));
//	tm_info->minute = bcdToBinary(readRTC(RTC_MINUTE));
//	tm_info->hour = bcdToBinary(readRTC(RTC_HOUR));
//	tm_info->m_day = bcdToBinary(readRTC(RTC_DAY));
//	tm_info->month = bcdToBinary(readRTC(RTC_MONTH));
//	tm_info->year = bcdToBinary(readRTC(RTC_YEAR));
//
//	// 处理年份（RTC 返回的是两位数的年份，需要加上 2000）
//	tm_info->year += 2000;
//	/*tm_info->second = 1;
//	tm_info->minute = 1;
//	tm_info->hour = 1;
//	tm_info->m_day = 1;
//	tm_info->month = 1;
//	tm_info->year = 1;*/
//
//	
//}
int dec2Str(int decimal, char *buffer, int size, int count) {
	int i=0;
	int temp;
	int number[16];

	if(decimal<0){
		buffer[count]='-';
		count++;
		if(count==size) {
			syscall(SYS_WRITE, STD_OUT, (uint32_t)buffer, (uint32_t)size, 0, 0);
			count=0;
		}
		temp=decimal/10;
		number[i]=temp*10-decimal;
		decimal=temp;
		i++;
		while(decimal!=0){
			temp=decimal/10;
			number[i]=temp*10-decimal;
			decimal=temp;
			i++;
		}
	}
	else{
		temp=decimal/10;
		number[i]=decimal-temp*10;
		decimal=temp;
		i++;
		while(decimal!=0){
			temp=decimal/10;
			number[i]=decimal-temp*10;
			decimal=temp;
			i++;
		}
	}

	while(i!=0){
		buffer[count]=number[i-1]+'0';
		count++;
		if(count==size) {
			syscall(SYS_WRITE, STD_OUT, (uint32_t)buffer, (uint32_t)size, 0, 0);
			count=0;
		}
		i--;
	}
	return count;
}

int hex2Str(uint32_t hexadecimal, char *buffer, int size, int count) {
	int i=0;
	uint32_t temp=0;
	int number[16];

	temp=hexadecimal>>4;
	number[i]=hexadecimal-(temp<<4);
	hexadecimal=temp;
	i++;
	while(hexadecimal!=0){
		temp=hexadecimal>>4;
		number[i]=hexadecimal-(temp<<4);
		hexadecimal=temp;
		i++;
	}

	while(i!=0){
		if(number[i-1]<10)
			buffer[count]=number[i-1]+'0';
		else
			buffer[count]=number[i-1]-10+'a';
		count++;
		if(count==size) {
			syscall(SYS_WRITE, STD_OUT, (uint32_t)buffer, (uint32_t)size, 0, 0);
			count=0;
		}
		i--;
	}
	return count;
}

int str2Str(char *string, char *buffer, int size, int count) {
	int i=0;
	while(string[i]!=0){
		buffer[count]=string[i];
		count++;
		if(count==size) {
			syscall(SYS_WRITE, STD_OUT, (uint32_t)buffer, (uint32_t)size, 0, 0);
			count=0;
		}
		i++;
	}
	return count;
}

