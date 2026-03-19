#include "x86.h"
#include "device.h"

#define INTERRUPT_GATE_32   0xE
#define TRAP_GATE_32        0xF

/* IDT表的内容 */
struct GateDescriptor idt[NR_IRQ]; // NR_IRQ=256, defined in x86/cpu.h

/* 初始化一个中断门(interrupt gate) */
static void setIntr(struct GateDescriptor *ptr, uint32_t selector, uint32_t offset, uint32_t dpl) {
	// TODO: 初始化interrupt gate
    ptr->offset_15_0 = offset & 0xFFFF;
	//ptr->segment = selector;
	ptr->segment = selector<<3;//段选择子计算
	ptr->pad0 = 0;
	ptr->type = INTERRUPT_GATE_32;
	ptr->system = 0;
	ptr->privilege_level = dpl;
	ptr->present = 1;
	ptr->offset_31_16 = (offset >> 16) & 0xFFFF;        


}

/* 初始化一个陷阱门(trap gate) */
static void setTrap(struct GateDescriptor *ptr, uint32_t selector, uint32_t offset, uint32_t dpl) {
	// TODO: 初始化trap gate
    ptr->offset_15_0 = offset & 0xFFFF;
	//ptr->segment = selector;
	ptr->segment = selector<<3;//段选择子计算
	ptr->pad0 = 0;
	ptr->type = TRAP_GATE_32;
	ptr->system = 0;
	ptr->privilege_level = dpl;
	ptr->present = 1;
	ptr->offset_31_16 = (offset >> 16) & 0xFFFF;


}

/* 声明函数，这些函数在汇编代码里定义 */
void irqEmpty();
void irqErrorCode();

void irqDoubleFault(); // 0x8
void irqInvalidTSS(); // 0xa
void irqSegNotPresent(); // 0xb
void irqStackSegFault(); // 0xc
void irqGProtectFault(); // 0xd
void irqPageFault(); // 0xe
void irqAlignCheck(); // 0x11
void irqSecException(); // 0x1e
void irqKeyboard(); 
void irqTimer(); // 0x20

void irqSyscall();


//256 interrupt vector
void initIdt() {
	int i;
	/* 为了防止系统异常终止，所有irq都有处理函数(irqEmpty)。 */
	for (i = 0; i < NR_IRQ; i ++) {
		setTrap(idt + i, SEG_KCODE, (uint32_t)irqEmpty, DPL_KERN);
	}
	/*init your idt here 初始化 IDT 表, 为中断设置中断处理函数*/

	// TODO: 参考上面第48行代码填好剩下的表项
	// 0x8: 双重故障
	setTrap(idt + 0x8, SEG_KCODE, (uint32_t)irqDoubleFault, DPL_KERN);

	// 0xA: 无效 TSS
	setTrap(idt + 0xA, SEG_KCODE, (uint32_t)irqInvalidTSS, DPL_KERN);

	// 0xB: 段不存在
	setTrap(idt + 0xB, SEG_KCODE, (uint32_t)irqSegNotPresent, DPL_KERN);

	// 0xC: 堆栈段故障
	setTrap(idt + 0xC, SEG_KCODE, (uint32_t)irqStackSegFault, DPL_KERN);

	// 0xD: 一般保护故障
	setTrap(idt + 0xD, SEG_KCODE, (uint32_t)irqGProtectFault, DPL_KERN);

	// 0xE: 页故障
	setTrap(idt + 0xE, SEG_KCODE, (uint32_t)irqPageFault, DPL_KERN);

	// 0x11: 对齐检查
	setTrap(idt + 0x11, SEG_KCODE, (uint32_t)irqAlignCheck, DPL_KERN);

	// 0x1E: 安全异常
	setTrap(idt + 0x1E, SEG_KCODE, (uint32_t)irqSecException, DPL_KERN);

	// 0x20: 时钟中断
	setIntr(idt + 0x20, SEG_KCODE, (uint32_t)irqTimer, DPL_KERN);

	// 0x21: 键盘中断
	setIntr(idt + 0x21, SEG_KCODE, (uint32_t)irqKeyboard, DPL_KERN);

	// 0x80: 系统调用
	setIntr(idt + 0x80, SEG_KCODE, (uint32_t)irqSyscall, DPL_USER); 

	/* 写入IDT */
	saveIdt(idt, sizeof(idt));//use lidt
}
