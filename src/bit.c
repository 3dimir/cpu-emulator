#include <stdlib.h>
#include "bit.h"

bit and(bit x, bit y) {
	if(x) {
		if(y) {
			return true;
		}
	}
	return false;
}

bit or(bit x, bit y) {
	if(!x) {
		if(!y) {
			return false;
		}
	}
	return true;
}

bit xor(bit x, bit y) {
	if(x) {
		if(!y) {
			return true;
		}
	}
	else {
		if(y) {
			return true;
		}
	}
	return false;
}

bit not(bit x) {
	if(x) {
		return false;
	}
	return true;
}

bit equals(bit x, bit y) {
	return not(xor(x, y));
}

char *toString(bit x) {
	//	malloc 2 bits because stirng contains 1 or 0 and \0
	char *result = malloc(2);
	if(x) {
		result[0] = '1';
	}
	else {
		result[0] = '0';
	}
	result[1] = '\0';
	return result;
}

