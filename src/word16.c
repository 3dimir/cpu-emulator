#include <stdlib.h>
#include "bit.h"
#include "word16.h"

word16 create16() {
	word16 result = malloc(sizeof(bit)*16);
	return result;
}

void setNbit16(int n, bit m, word16 x) {
	if(n < 0 || n > 15) exit(1);
	x[n] = m;
}

bit getNbit16(int n, word16 x) {
	if(n < 0 || n > 15) exit(1);
	return x[n];
}

bit equals16(word16 x, word16 y) {
	for(int i = 0; i < 16; i++) {
		if(!equals(getNbit16(i, x), getNbit16(i, y))) return false;
	}
	return true;
}

void and16(word16 x, word16 y, word16 result) {
	for(int i = 0; i < 16; i++) {
		setNbit16(i, and(getNbit16(i, x), getNbit16(i, y)), result);
	}
}

void or16(word16 x, word16 y, word16 result) {
	for(int i = 0; i < 16; i++) {
		setNbit16(i, or(getNbit16(i, x), getNbit16(i, y)), result);
	}
}

void xor16(word16 x, word16 y, word16 result) {
	for(int i = 0; i < 16; i++) {
		setNbit16(i, xor(getNbit16(i, x), getNbit16(i, y)), result);
	}
}

void not16(word16 x, word16 result) {
	for(int i = 0; i < 16; i++) {
		setNbit16(i, not(getNbit16(i, x)), result);
	}
}

char *toString16(word16 x) {
	//	malloc 17 to include null terminator
	char *result = malloc(17);
	for(int i = 0; i < 16; i++) {
		//	prints backwards
		result[i] = getNbit16(15 - i, x) ? '1' : '0';
	}
	result[16] = '\0';
	return result;
}
