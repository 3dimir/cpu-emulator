#include <stdio.h>
#include <stdlib.h>
#include "cpu.h"

int main(int argc, char **argv) {
	if(argc < 2) {
		printf("usage: %s \'programName\'\n", argv[0]);
		exit(1);
	}
	initCPU(argv[1]);
	loop();
	return 0;
}