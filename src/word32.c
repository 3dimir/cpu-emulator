#include <stdlib.h>
#include "bit.h"
#include "word16.h"
#include "word32.h"

word32 create32() {
	word32 result = malloc(sizeof(bit)*32);
	return result;
}

void setNbit32(int n, bit m, word32 x) {
	if(n < 0 || n > 31) exit(1);
	x[n] = m;
}

bit getNbit32(int n, word32 x) {
	if(n < 0 || n > 31) exit(1);
	return x[n];
}

bit equals32(word32 x, word32 y) {
	for(int i = 0; i < 32; i++) {
		if(!equals(getNbit32(i, x), getNbit32(i, y))) return false;
	}
	return true;
}

void and32(word32 x, word32 y, word32 result) {
	for(int i = 0; i < 32; i++) {
		setNbit32(i, and(getNbit32(i, x), getNbit32(i, y)), result);
	}
}

void or32(word32 x, word32 y, word32 result) {
	for(int i = 0; i < 32; i++) {
		setNbit32(i, or(getNbit32(i, x), getNbit32(i, y)), result);
	}
}

void xor32(word32 x, word32 y, word32 result) {
	for(int i = 0; i < 32; i++) {
		setNbit32(i, xor(getNbit32(i, x), getNbit32(i, y)), result);
	}
}

void not32(word32 x, word32 result) {
	for(int i = 0; i < 32; i++) {
		setNbit32(i, not(getNbit32(i, x)), result);
	}
}

char *toString32(word32 x) {
	//	malloc 33 to include null terminator
	char *result = malloc(33);
	for(int i = 0; i < 32; i++) {
		//	prints backwards
		result[i] = getNbit32(31 - i, x) ? '1' : '0';
	}
	result[32] = '\0';
	return result;
}

void getBottomHalf(word32 x, word16 y) {
	for(int i = 0; i < 16; i++) {
		setNbit16(i, getNbit32(i, x), y);
	}
}

void getTopHalf(word32 x, word16 y) {
	for(int i = 0; i < 16; i++) {
		setNbit16(i, getNbit32(i + 16, x), y);
	}
}
