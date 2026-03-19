#include "x86.h"
#include "device.h"

extern TSS tss;
extern ProcessTable pcb[MAX_PCB_NUM];
extern int current;

extern int displayRow;
extern int displayCol;

void GProtectFaultHandle(struct StackFrame *sf);

void timerHandle(struct StackFrame *sf);

void syscallHandle(struct StackFrame *sf);

void sysWrite(struct StackFrame *sf);
void sysPrint(struct StackFrame *sf);

void sysFork(struct StackFrame *sf);
void sysExec(struct StackFrame *sf);
void sysSleep(struct StackFrame *sf);
void sysExit(struct StackFrame *sf);
void sysGetPid(struct StackFrame *sf);

uint32_t schedule();
void contextSwitch(int prev, int new);
uint32_t loadUMain(uint32_t first_sector, uint32_t sector_count, uint32_t pid);

/*
kernel is loaded to location 0x100000, i.e., 1MB
size of kernel is not greater than 200*512 bytes, i.e., 100KB
user program is loaded to location 0x200000, i.e., 2MB
size of user program is not greater than 200*512 bytes, i.e., 100KB
*/
uint32_t loadUMain(uint32_t first_sector, uint32_t sector_count, uint32_t pid)
{
	int i = 0;
	// int phoff = 0x34;					 // program header offset
	int offset = 0x1000;				 // .text section offset
	uint32_t elf = 0x100000 * (pid + 1); // physical memory addr to load
	uint32_t uMainEntry = 0x100000 * (pid + 1);

	for (i = 0; i < sector_count; i++)
	{
		readSect((void *)(elf + i * 512), first_sector + i);
	}

	uMainEntry = ((struct ELFHeader *)elf)->entry; // entry address of the program
	// phoff = ((struct ELFHeader *)elf)->phoff;
	// offset = ((struct ProgramHeader *)(elf + phoff))->off;

	for (i = 0; i < sector_count * 512; i++)
	{
		*(uint8_t *)(elf + i) = *(uint8_t *)(elf + i + offset);
	}

	return uMainEntry;
}

void putStr(char* ch) {
	while (ch && (*ch) && (*ch) != '\0') {
		putChar(*ch);
		ch++;
	}
}

void putNum(int num) {
	if (num == 0) { putChar('0'); return; }
	if (num < 0) { putChar('-'); num = -num; }
	while (num) {
		char ch = (num % 10) + '0';
		putChar(ch);
		num /= 10;
	}
}

/*
 * Schedules the next process to run
 *
 * Returns:
 *   pid_t - The process ID of the scheduled process
 *           Returns -1 if no process is available for scheduling
 */
uint32_t schedule() {
	// TODO: Select the next process and perform context switching


	putStr("enter schedule\n");
	// int newidx=-1;
	// for (int i = 0; i < MAX_PCB_NUM; ++i)
	// {
	// 	if (i != current && pcb[i].state == STATE_RUNNABLE)
	// 	{
	// 		newidx = i;
	// 		break;
	// 	}
	// }
	// if (newidx == -1)
	// {
	// 	newidx = 0;
	// }
	int newidx = (current + 1) % MAX_PCB_NUM;
	while (newidx != current)
	{
		if (newidx != 0 && pcb[newidx].state == STATE_RUNNABLE)
		{
			break;
		}
		newidx = (newidx + 1) % MAX_PCB_NUM;
	}
	if (pcb[newidx].state != STATE_RUNNABLE)
	{
		newidx = 0;
	}



	return newidx;
}

void contextSwitch(int prev, int new)
{
	ProcessTable *cur_pt = pcb + new;
	cur_pt->state = STATE_RUNNING;
	current = new;
	uint32_t tmp = pcb[current].stackTop;
	pcb[current].stackTop = pcb[current].prevStackTop;
	//tss.esp0 = pcb[current].stackTop;
	tss.esp0=(uint32_t)&(pcb[current].stackTop);
	asm volatile("movl %0, %%esp" ::"m"(tmp));
	asm volatile("popl %%gs\n\t"	  // 恢复 GS
				 "popl %%fs\n\t"	  // 恢复 FS
				 "popl %%es\n\t"	  // 恢复 ES
				 "popl %%ds\n\t"	  // 恢复 DS
				 "popal\n\t"		  // 恢复通用寄存器（EAX, EBX...）
				 "addl $4, %%esp\n\t" // intr
				 "addl $4, %%esp\n\t" // error node
				 "iret"				  // 中断返回
				 ::
					 : "memory", "cc");
}

void irqHandle(struct StackFrame *sf)
{
	// pointer sf = esp
	/* Reassign segment register */
	asm volatile("movw %%ax, %%ds" ::"a"(KSEL(SEG_KDATA)));
	/*XXX Save esp to stackTop */
	uint32_t tmpStackTop = pcb[current].stackTop;
	pcb[current].prevStackTop = pcb[current].stackTop;
	pcb[current].stackTop = (uint32_t)sf;

	switch (sf->irq) {
	case -1:
		break;
	case 0xd:
		GProtectFaultHandle(sf);
		break;
	case 0x20:
		timerHandle(sf);
		break;
	case 0x80:
		syscallHandle(sf);
		break;
	default:
		assert(0);
	}
	/*XXX Recover stackTop */
	pcb[current].stackTop = tmpStackTop;
}

void GProtectFaultHandle(struct StackFrame *sf)
{
	assert(0);
	return;
}

void timerHandle(struct StackFrame* sf)
{
	// TODO
	//putChar('@');
	putStr("enter timerhandler\n");

	for (int i = 0; i < MAX_PCB_NUM; i++) {
		if (pcb[i].state == STATE_BLOCKED) {
			pcb[i].sleepTime--;
			if (pcb[i].sleepTime == 0) {
				pcb[i].state = STATE_RUNNABLE;  // ���ѽ���
			}
		}
	}

	if (pcb[current].state == STATE_RUNNING)
	{
		//putChar('%');
		pcb[current].timeCount += 1;
		if (pcb[current].timeCount > MAX_TIME_COUNT)
		{
			//putChar('$');
			pcb[current].timeCount = 0;
			pcb[current].state = STATE_RUNNABLE;

		}
	}


	if (pcb[current].state != STATE_RUNNING)
	{
		//putChar('#');
		uint32_t res = schedule();
		putStr("current:"); putNum(current);
		putChar('\n');
		putStr("pid change to:"); putNum(res);
		putChar('\n');
		if (res != -1)
		{
			contextSwitch(current,res);
			// pcb[current].state = STATE_RUNNABLE;
			// pcb[current].timeCount = 0;
			// current = res;
			// pcb[current].state = STATE_RUNNING;
			// pcb[current].timeCount = 1;
			// //putChar('&');
			// putStr("child process eax:"); putNum(pcb[current].regs.eax);
			// putChar('\n');
			// uint32_t tmpStackTop = pcb[current].stackTop;
			// pcb[current].stackTop = pcb[current].prevStackTop;
			// tss.esp0 = (uint32_t) & (pcb[current].stackTop);
			// asm volatile("movl %0, %%esp"::"m"(tmpStackTop)); // switch kernel stack
			// asm volatile("popl %gs");
			// asm volatile("popl %fs");
			// asm volatile("popl %es");
			// asm volatile("popl %ds");
			// asm volatile("popal");
			// asm volatile("addl $8, %esp");
			// asm volatile("iret");
		}

		//sf->eax=res;

	}
}

void syscallHandle(struct StackFrame *sf)
{
	switch (sf->eax)
	{ // syscall number
	case 0:
		sysWrite(sf);
		break; // for SYS_WRITE
	/*TODO Add Fork, Sleep, Exit, Exec... */
	case 1:
		sysFork(sf);
		break;
	case 2:
		sysExec(sf);
		break;
	case 3:
		sysSleep(sf);
		break;
	case 4:
		sysExit(sf);
		break;
	case 5:
		sysGetPid(sf);
		break;
	default:
		break;
	}
}

void sysWrite(struct StackFrame *sf)
{
	switch (sf->ecx)
	{ // file descriptor
	case 0:
		sysPrint(sf);
		break; // for STD_OUT
	default:
		break;
	}
}

void sysPrint(struct StackFrame *sf)
{
	int sel = sf->ds; // segment selector for user data, need further modification
	char *str = (char *)sf->edx;
	int size = sf->ebx;
	int i = 0;
	int pos = 0;
	char character = 0;
	uint16_t data = 0;
	asm volatile("movw %0, %%es" ::"m"(sel));
	for (i = 0; i < size; i++)
	{
		asm volatile("movb %%es:(%1), %0" : "=r"(character) : "r"(str + i));
		if (character == '\n')
		{
			displayRow++;
			displayCol = 0;
			if (displayRow == 25)
			{
				displayRow = 24;
				displayCol = 0;
				scrollScreen();
			}
		}
		else
		{
			data = character | (0x0c << 8);
			pos = (80 * displayRow + displayCol) * 2;
			asm volatile("movw %0, (%1)" ::"r"(data), "r"(pos + 0xb8000));
			displayCol++;
			if (displayCol == 80)
			{
				displayRow++;
				displayCol = 0;
				if (displayRow == 25)
				{
					displayRow = 24;
					displayCol = 0;
					scrollScreen();
				}
			}
		}
		// asm volatile("int $0x20"); //XXX Testing irqTimer during syscall
		// asm volatile("int $0x20":::"memory"); //XXX Testing irqTimer during syscall
	}

	updateCursor(displayRow, displayCol);
	// take care of return value
	return;
}

void sysFork(struct StackFrame* sf)
{
	// TODO: finish fork
	putStr("\nenter sysfork\n");
	// int sel = sf->ds;
	// asm volatile("movw %0, %%es" ::"m"(sel));
	// int emptypcb = -1;
	// for (int i = 0; i < MAX_PCB_NUM;++i)
	// {
	// 	if (pcb[i].state == STATE_DEAD)
	// 	{
	// 		emptypcb = i;
	// 		break;
	// 	}
	// }
	int emptypcb = (current + 1) % MAX_PCB_NUM;
	while (emptypcb != current)
	{
		if (pcb[emptypcb].state == STATE_DEAD)
		{
			break;
		}
		emptypcb = (emptypcb + 1) % MAX_PCB_NUM;
	}

	
	putStr("current:"); putNum(current);
	putStr(" emptypcb:"); putNum(emptypcb);
	putChar('\n');

	if (emptypcb != -1)//�ҵ��˿յ�pcb
	{
		//disableInterrupt();

		for (int j = 0; j < 0x100000; ++j)
		{
			*(uint8_t*)(j + (emptypcb + 1) * 0x100000) = *(uint8_t*)(j + (current + 1) * 0x100000);

		}
		for (int i = 0; i < 1024; ++i)
		{
			pcb[emptypcb].stack[i] = pcb[current].stack[i];
		}

		//putChar('6');
		// pcb[emptypcb].stackTop = pcb[current].stackTop + (uint32_t)(&(pcb[emptypcb])) - (uint32_t)(&pcb[current]);
		// pcb[emptypcb].prevStackTop = pcb[current].prevStackTop + (uint32_t)(&(pcb[emptypcb])) - (uint32_t)(&pcb[current]);
		pcb[emptypcb].stackTop = (uint32_t) & (pcb[emptypcb].stackTop) - ((uint32_t) & (pcb[current].stackTop) - (uint32_t)pcb[current].stackTop);
		pcb[emptypcb].prevStackTop = (uint32_t) & (pcb[emptypcb].prevStackTop) - ((uint32_t) & (pcb[current].prevStackTop) - (uint32_t)pcb[current].prevStackTop);
		// 	uint32_t offset1 = (uint32_t)&(pcb[current].stackTop) - pcb[current].stackTop;
		// pcb[emptypcb].stackTop = (uint32_t)&(pcb[emptypcb].stackTop) - offset1;
		// uint32_t offset2= (uint32_t)&(pcb[current].prevStackTop) - pcb[current].prevStackTop;
		// pcb[emptypcb].prevStackTop = (uint32_t)&(pcb[emptypcb].prevStackTop) - offset2;
			// pcb[emptypcb].stackTop=(uint32_t)&(pcb[emptypcb].regs);
			// pcb[emptypcb].prevStackTop=(uint32_t)&(pcb[emptypcb].stackTop);
		putStr("emptypcb.stacktop:"); putNum(pcb[emptypcb].stackTop);
		putChar('\n');
		putStr("current.stacktop:"); putNum(pcb[current].stackTop); putChar('\n');
		putStr("emptypcbaddr:"); putNum((uint32_t)(&pcb[emptypcb])); putChar('\n');
		putStr("currentaddr:"); putNum((uint32_t)(&pcb[current])); putChar('\n');
		pcb[emptypcb].state = STATE_RUNNABLE;
		pcb[emptypcb].timeCount = 0;
		pcb[emptypcb].sleepTime = 0;
		pcb[emptypcb].pid = emptypcb;

		pcb[emptypcb].regs.ss = USEL(2 + 2 * emptypcb);
		pcb[emptypcb].regs.cs = USEL(1 + 2 * emptypcb);
		pcb[emptypcb].regs.ds = USEL(2 + 2 * emptypcb);
		pcb[emptypcb].regs.es = USEL(2 + 2 * emptypcb);
		pcb[emptypcb].regs.fs = USEL(2 + 2 * emptypcb);
		pcb[emptypcb].regs.gs = USEL(2 + 2 * emptypcb);

		//pcb[emptypcb].regs=*sf;
		//pcb[emptypcb].regs.eip=pcb[current].regs.eip;
		// pcb[emptypcb].regs.esp=pcb[current].regs.esp;

		// pcb[emptypcb].regs.irq = pcb[current].regs.irq;
		// pcb[emptypcb].regs.error = pcb[current].regs.error;
		pcb[emptypcb].regs.eip = pcb[current].regs.eip;
		pcb[emptypcb].regs.esp = pcb[current].regs.esp;
		pcb[emptypcb].regs.eflags = pcb[current].regs.eflags;
		//pcb[emptypcb].regs.eip = sf->eip;
		//pcb[emptypcb].regs.esp = sf->esp;
		putStr("emptypcb.eip:"); putNum(pcb[emptypcb].regs.eip);
		putChar('\n');
		pcb[emptypcb].regs.ecx = pcb[current].regs.ecx;
		pcb[emptypcb].regs.edx = pcb[current].regs.edx;
		pcb[emptypcb].regs.ebx = pcb[current].regs.ebx;
		pcb[emptypcb].regs.xxx = pcb[current].regs.xxx;
		pcb[emptypcb].regs.ebp = pcb[current].regs.ebp;
		pcb[emptypcb].regs.esi = pcb[current].regs.esi;
		pcb[emptypcb].regs.edi = pcb[current].regs.edi;
		// pcb[emptypcb].regs.ecx = sf->ecx;
		// pcb[emptypcb].regs.edx = sf->edx;
		// pcb[emptypcb].regs.ebx = sf->ebx;
		// pcb[emptypcb].regs.xxx = sf->xxx;
		// pcb[emptypcb].regs.ebp = sf->ebp;
		// pcb[emptypcb].regs.esi = sf->esi;
		// pcb[emptypcb].regs.edi = sf->edi;

		pcb[current].regs.eax = emptypcb;
		pcb[emptypcb].regs.eax = 0;
		sf->eax = emptypcb;

		putStr("parent process eax:"); putNum(pcb[current].regs.eax);
		putChar('\n');
		putStr("child process eax:"); putNum(pcb[emptypcb].regs.eax);
		putChar('\n');
		//sf->eax=0;
	}
	else
	{
		//putChar('7');
		pcb[current].regs.eax = -1;
		sf->eax = -1;
	}

	//putChar('8');
	//asm volatile("int $0x20");
}



void sysExec(struct StackFrame* sf)
{
	// TODO: finish exec
	putStr("enter sysexec\n");
	int start = sf->ecx;
	int num = sf->edx;
	int pidnow = pcb[current].pid;

	// int i = 0;
	// int phoff = 0x34; // program header offset
	// int offset = 0x1000; // .text section offset
	// uint32_t elf = 0x100000 * (pidnow + 1); // physical memory addr to load
	// //uint32_t uMainEntry = 0x100000*(pidnow+1);

	// for (i = 0; i < num; i++) {
	// 	readSect((void*)(elf + i * 512), start + i);
	// }

	// //uMainEntry = ((struct ELFHeader *)elf)->entry; // entry address of the program
	// phoff = ((struct ELFHeader*)elf)->phoff;
	// offset = ((struct ProgramHeader*)(elf + phoff))->off;

	// for (i = 0; i < num * 512; i++) {
	// 	*(uint8_t*)(elf + i) = *(uint8_t*)(elf + i + offset);
	// }

	uint32_t entryaddr=loadUMain(start,num,pidnow);
	putNum(entryaddr);
	putChar('\n');
	pcb[current].regs.eip = entryaddr;
	sf->eip = entryaddr;


}


void sysSleep(struct StackFrame* sf)
{
	// TODO: finish sleep
	//asm volatile("cli");
	
		pcb[current].state = STATE_BLOCKED;
		pcb[current].sleepTime = sf->ecx;
		//pcb[current].timeCount=MAX_TIME_COUNT;
		asm volatile("int $0x20");
	
	//asm volatile("sti");
}

void sysExit(struct StackFrame* sf)
{
	// TODO: finish exit
	pcb[current].state = STATE_DEAD;
	asm volatile("int $0x20");
}

void sysGetPid(struct StackFrame* sf)
{
	// TODO: finish getpid
	sf->eax = pcb[current].pid;

}