#include <stdio.h>
#include <stdlib.h>
#include "memory.h"
#include "alu.h"

//1 to print instructions as they run
#define TRACE 1
#define NUM_REGISTERS 32
#define MEMORY_WORDS 1024	//this is just NUM_WORDS from memory.c
#define STACK_SIZE 50

extern word32 op1, op2, result, memoryHead, data, address;
extern int opcode;

static bit halted, needsLoad, lessThan, equal;
static word32 pc, registers[NUM_REGISTERS], stack[STACK_SIZE];
static word16 currInstruct, nextInstruct;
static int stackTop;	//items on stack

static void fetch();
static void decode();
static void execute();
static void stored();

static void copy32(word32 from, word32 to) {
	for(int i = 0; i < 32; i++)
		setNbit32(i, getNbit32(i, from), to);
}

static void copy16(word16 from, word16 to) {
	for(int i = 0; i < 16; i++)
		setNbit16(i, getNbit16(i, from), to);
}

static void clear32(word32 w) {
	for(int i = 0; i < 32; i++)
		setNbit32(i, false, w);
}

static void clear16(word16 w) {
	for(int i = 0; i < 16; i++)
		setNbit16(i, false, w);
}

static void setOne32(word32 w) {
	clear32(w);
	setNbit32(0, true, w);
}

static int wordToInt(word32 w) {
	int x = 0;
	for(int i = 0; i < 32; i++) {
		if(getNbit32(i, w)) x |= 1 << i;
	}
	return x;
}

static void fail(const char *msg) {
	fprintf(stderr, "CPU error: %s\n", msg);
	exit(1);
}

//points to mdmory address at index
static void setAddress(word32 index) {
	int i = wordToInt(index);
	if(i < 0 || i >= MEMORY_WORDS) fail("memory address out of range");
	address = memoryHead + i * 32;
}

//instruction helper
static int getField(int low, int count) {
	int x = 0;
	for(int i = 0; i < count; i++) {
		if(getNbit16(low + i, currInstruct)) x |= 1 << i;
	}
	return x;
}

//opcode is first 5 bits
static char getOpcode() {
	return (char)getField(11, 5);
}

static bit isImmediate() {
	return getNbit16(10, currInstruct);
}

static int getSourceRegister() {
	return getField(5, 5);
}

static int getDestinationRegister() {
	return getField(0, 5);
}

//puts bits 9-5 into a word32 when immediate
static void signExtend(int low, int count, word32 out) {
	for(int i = 0; i < count; i++) {
		setNbit32(i, getNbit16(low + i, currInstruct), out);
	}

	bit sign = getNbit16(low + count - 1, currInstruct);
	for(int i = count; i < 32; i++) {
		setNbit32(i, sign, out);
	}
}

static void getSourceValue(word32 out) {
	if(isImmediate()) signExtend(5, 5, out);
	else copy32(registers[getSourceRegister()], out);
}

static bit shouldBranch(char op) {
	switch(op) {
	case 12:	return or(lessThan, equal);				//ble
	case 13:	return lessThan;						//blt
	case 14:	return not(lessThan);					//bge
	case 15:	return and(not(lessThan), not(equal));	//bgt
	case 16:	return equal;							//beq
	case 17:	return not(equal);						//bne
	default:	return false;
	}
}

static void push(word32 w) {
	if(stackTop >= STACK_SIZE) fail("stack overflow)");
	copy32(w, stack[stackTop]);
	stackTop++;
}

static void pop(word32 w) {
	if(stackTop <= 0) fail("return with an empty stack");
	stackTop--;
	copy32(stack[stackTop], w);
}

//syscall 32
static void printMemory() {
	word32 index = create32();
	printf("memory:\n");
	for(int i = 0; i < MEMORY_WORDS; i++) {
		if(i % 8 == 0) printf("%4d:", i);

		clear32(index);
		for(int b = 0; b < 32; b++) setNbit32(b, (i >> b) & 1, index);
		setAddress(index);
		load();
		printf(" %08x", (unsigned)wordToInt(data));

		if(i % 8 == 7) printf("\n");
	}
	free(index);
}

void initCPU(char *file) {
	initMemory();
	initALU();
	loadFile(file);

	halted = false;
	needsLoad = true;
	lessThan = false;
	equal = false;

	pc = create32();
	clear32(pc);

	currInstruct = create16();
	nextInstruct = create16();
	clear16(currInstruct);
	clear16(nextInstruct);

	for(int i = 0; i < NUM_REGISTERS; i++) {
		registers[i] = create32();
		clear32(registers[i]);
	}

	for(int i = 0; i < STACK_SIZE; i++) {
		stack[i] = create32();
		clear32(stack[i]);
	}
	stackTop = 0;
}

void loop() {
	while(!halted) {
		fetch();
		decode();
		execute();
		stored();
	}
}

static void fetch() {
	bit pcIsOdd = getNbit32(0, pc);

	if(pcIsOdd && needsLoad) {
		copy16(nextInstruct, currInstruct);
		needsLoad = false;

		// address = memoryHead + wordToInt(pc) * 32; //reads pc
		// load();

		// getTopHalf(data, currInstruct); //first instruct
		// getBottomHalf(data, nextInstruct); //second instruct
		// needsLoad = false; //finished loading instructs, reset bool flag

		
	}
	else {
		//memory word = pc / 2 using alu
		copy32(pc, op1);
		setOne32(op2);
		opcode = 7;		//rightShift
		aluCalculate();
		setAddress(result);
		load();

		if(pcIsOdd) {
			getBottomHalf(data, currInstruct);
			needsLoad = false;
		}
		else {
			getTopHalf(data, currInstruct); //first instruct
			getBottomHalf(data, nextInstruct); //second instruct
			needsLoad = true; //finished loading instructs, reset bool flag
		}
	}

	//pc = pc + 1
	copy32(pc, op1);
	setOne32(op2);
	opcode = 1;
	aluCalculate();
	copy32(result, pc);

//prints instructions
#if TRACE
	char *bits = toString16(currInstruct);
	fprintf(stderr, "instruction: %s\t <-- opcode: %d\n", bits, getOpcode());
	free(bits);
#endif
}

static void decode() {
	switch(getOpcode()) {
	case 0:		/*halt*/		break;

	case 1:		/*add*/
	case 2:		/*and*/
	case 3: 	/*multiply*/
	case 4: 	/*leftShift*/
	case 5: 	/*subtract*/
	case 6:		/*or*/
	case 7:		/*rightShift*/
	case 11: 	/*compare*/
	case 18:	/*load*/
		//address = destination + source
		copy32(registers[getDestinationRegister()], op1);
		getSourceValue(op2);
		break;

	case 8:		/*syscall*/		break;

	case 9:		/*call*/
	case 12:	/*ble*/
	case 13:	/*blt*/
	case 14:	/*bge*/
	case 15:	/*bgt*/
	case 16:	/*beq*/
	case 17:	/*bne*/
		//target = pc + offset
		copy32(pc, op1);
		signExtend(0, 11, op2);
		break;

	case 10:	/*return*/		break;

	case 19:	/*store*/
		//memory[destination] = source
		setAddress(registers[getDestinationRegister()]);
		copy32(registers[getSourceRegister()], data);
		break;

	case 20:	/*copy*/
		getSourceValue(op2);
		break;

	default:					break;
	}
}

static void execute() {
	char op = getOpcode();
	switch(op) {
	case 0:		/*halt*/
		halted = true;
		break;

	case 1:		/*add*/
	case 2:		/*and*/
	case 3:		/*multiply*/
	case 4:		/*leftShift*/
	case 5:		/*subtract*/
	case 6:		/*or*/
	case 7:		/*rightShift*/
	case 9:		/*call*/		//pc + offset
	case 11:	/*compare*/		//destination - source
	case 12:	/*ble*/			//pc + offset
	case 13:	/*blt*/
	case 14:	/*bge*/
	case 15:	/*bgt*/
	case 16:	/*beq*/
	case 17:	/*bne*/
		opcode = op;
		aluCalculate();
		break;

	case 8: {	/*syscall*/
		int number = getField(0, 11);
		if(number >= 0 && number < NUM_REGISTERS) {
			printf("r%d = %d\n", number, wordToInt(registers[number]));
		}
		else if(number == 32) {
			printMemory();
		}
		break;
	}

	case 10:	/*return*/		break;

	case 18:	/*load*/
		opcode = op;
		aluCalculate();
		setAddress(result);
		load();
		break;

	case 19:	/*store*/		break;
	case 20:	/*copy*/		break;	//nothing to calculate
	default:					break;
	}
}

static void stored() {
	char op = getOpcode();
	switch(op) {
	case 0:		/*halt*/		break;

	case 1:		/*add*/
	case 2:		/*and*/
	case 3:		/*multiply*/
	case 4:		/*leftShift*/
	case 5:		/*subtract*/
	case 6:		/*or*/
	case 7:		/*rightShift*/
		copy32(result, registers[getDestinationRegister()]);
		break;

	case 8:		/*syscall*/		break;

	case 9:		/*call*/
		push(pc);
		copy32(result, pc);
		needsLoad = false;
		break;

	case 10:	/*return*/
		pop(pc);
		needsLoad = false;
		break;

	case 11:	/*compare*/
		//no longer set flags only
		//negative = sign bit is 1. 0 = no bits set
		lessThan = getNbit32(31, result);
		bit set = false;
		for(int i = 0; i < 32; i++) set = or(set, getNbit32(i, result));
		equal = not(set);
		break;

	case 12:	/*ble*/
	case 13:	/*blt*/
	case 14:	/*bge*/
	case 15:	/*bgt*/
	case 16:	/*beq*/
	case 17:	/*bne*/
		if(shouldBranch(op)) {
			copy32(result, pc);
			needsLoad = false;
		}
		break;

	case 18:	/*load*/
		copy32(data, registers[getDestinationRegister()]);
		break;

	case 19:	/*store*/
		store();	//store() from memory.c
		break;

	case 20:	/*copy*/
		copy32(op2, registers[getDestinationRegister()]);
		break;

	default:					break;
	}
}
