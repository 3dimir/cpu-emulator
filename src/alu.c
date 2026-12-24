#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "word32.h"
#include "alu.h"

word32 op1, op2, result;
int opcode;

//testing helper functions
static int convertToInt(word32 w) {
	unsigned int x = 0;

	for(int i = 0; i < 32; i++) {
		if(getNbit32(i, w)) x |= 1u << i;
	}
	return x;
}
static word32 convertToBits(word32 w, int n) {
	unsigned int x = n;

	for(int i = 0; i < 32; i++) {
		setNbit32(i, (x >> i) & 1, w);
	}
	return w;
}

static void check(char *name, int x, int y, int got, int expected) {
	if(got != expected) {
		printf("%s FAILED: x=%d y=%d got=%d expected=%d\n", name, x, y, got, expected);
		printf("	result bits: %s\n", toString32(result));
		exit(1);
	}
}

void initALU() {
	op1 = create32();
	op2 = create32();
	result = create32();
}

static void addBits(word32 x, word32 y, bit cin, word32 out) {
	for(int i = 0; i < 32; i++) {
		bit a = getNbit32(i, x);
		bit b = getNbit32(i, y);

		bit ab = xor(a, b);
		bit sum = xor(ab, cin);

		setNbit32(i, sum, out);
		cin = or(and(a, b), and(ab, cin));
	}
}

static void leftShiftOnce(word32 w) {
	for(int i = 31; i > 0; i--) {
		bit x = getNbit32(i - 1, w);
		setNbit32(i, x, w);
	}
	setNbit32(0, false, w);
}

static void rightShiftOnce(word32 w) {
	for(int i = 0; i < 31; i++) {
		bit x = getNbit32(i + 1, w);
		setNbit32(i, x, w);
	}
	setNbit32(31, false, w);
}

static void copy(word32 source, word32 dest) {
	for(int i = 0; i < 32; i++) setNbit32(i, getNbit32(i, source), dest);
}

static void add() {
	addBits(op1, op2, false, result);
}

static void subtract() {
	word32 notOp2 = create32();
	not32(op2, notOp2);
	addBits(op1, notOp2, true, result);
	free(notOp2);
}

static void aluAnd() {
	and32(op1, op2, result);
}

static void aluOr() {
	or32(op1, op2, result);
}

static void leftShift() {
	copy(op1, result);
	for(int i = 0; i < 5; i++) {
		if(getNbit32(i, op2)){
			for(int j = 0; j < (1 << i); j++) leftShiftOnce(result);
		}
	}
}

static void rightShift() {
	copy(op1, result);
	for(int i = 0; i < 5; i++) {
		if(getNbit32(i, op2)){
			for(int j = 0; j < (1 << i); j++) rightShiftOnce(result);
		}
	}
}

static void multiply() {
	word32 shifted = create32();
	copy(op1, shifted);

	for(int i = 0; i < 32; i++) setNbit32(i, false, result);

	for(int i = 0; i < 32; i++) {
		if(getNbit32(i, op2)) addBits(result, shifted, false, result);
		leftShiftOnce(shifted);
	}
	free(shifted);
}

static void test() {
	initALU();
	
	int edgeCases[] = {0, 1, -1, 2, -2, 5, 10, 123456, -123456};
	int numEdges = sizeof(edgeCases) / sizeof(edgeCases[0]);

	for(int t = 0; t < 100000; t++) {
		int x, y;
		if(t < numEdges * numEdges) {
			x = edgeCases[t / numEdges];
			y = edgeCases[t % numEdges];
		} else {
			x = rand() - rand();
			y = rand() - rand();
		}

		convertToBits(op1, x);
		convertToBits(op2, y);

		add();
		check("add", x, y, convertToInt(result), (int)((unsigned)x + (unsigned)y));

		subtract();
		check("subtract", x, y, convertToInt(result), (int)((unsigned)x - (unsigned)y));

		multiply();
		check("multiply", x, y, convertToInt(result), (int)((unsigned)x * (unsigned)y));

		aluAnd();
		check("and", x, y, convertToInt(result), x & y);

		aluOr();
		check("and", x, y, convertToInt(result), x | y);
	}
	printf("add, subtract, multiply, and, or passed\n");

	for(int t = 0; t < 2000; t++) {
		int x = (t < numEdges) ? edgeCases[t] : rand() - rand();

		for(int y = 0; y < 32; y++) {
			convertToBits(op1, x);
			convertToBits(op2, y);

			leftShift();
			check("leftShift", x, y, convertToInt(result), (int)((unsigned)x << y));

			rightShift();
			check("rightShift", x, y, convertToInt(result), (int)((unsigned)x >> y));
		}
	}
	printf("shifts passed\n");
}

//document says "alu()" but alu.h uses "aluCalculate()"
void aluCalculate() {
	switch(opcode) {
	case 1:		add();			break;	//add
	case 2:		aluAnd();		break;	//and
	case 3:		multiply();		break;	//multiply
	case 4:		leftShift();	break;	//leftshift
	case 5: 	subtract();		break;	//subtract
	case 6:		aluOr();		break;	//or
	case 7:		rightShift();	break;	//rightshift
	case 11:	subtract();		break;	//compare

	case 9:								//call
	case 12:	case 13:	case 14:	//ble, blt, bge
	case 15:	case 16:	case 17:	//bgt, beq, bne
	case 18:	add();			break;	//load

	default:	break;					//halt, syscall, return, store, copy
	}
}
