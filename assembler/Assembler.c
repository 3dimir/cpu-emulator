#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef unsigned short word16;

#define MASK_5 0x1f				//5 bit mask
#define MASK_11 0x7ff			//11 bit mask
#define NUM_INSTRUCTIONS 21

int row = 0;
char *name = NULL;

enum format {
	NO_ARG,
	R2_OR_IM,
	R2_ONLY,
	SIGNED_11,
	UNSIGNED_11
};

struct instruction {
	const char *name;
	enum format fmt;
};

const struct instruction TABLE[] = {
	{"halt", NO_ARG},			//0
	{"add", R2_OR_IM},			//1
	{"and", R2_OR_IM},			//2
	{"multiply", R2_OR_IM},		//3
	{"leftShift", R2_OR_IM},	//4
	{"subtract", R2_OR_IM},		//5
	{"or", R2_OR_IM},			//6
	{"rightShift", R2_OR_IM},	//7
	{"syscall", UNSIGNED_11},	//8
	{"call", SIGNED_11},		//9
	{"return", NO_ARG},			//10
	{"compare", R2_OR_IM},		//11
	{"ble", SIGNED_11},			//12
	{"blt", SIGNED_11},			//13
	{"bge", SIGNED_11},			//14
	{"bgt", SIGNED_11},			//15
	{"beq", SIGNED_11},			//16
	{"bne", SIGNED_11},			//17
	{"load", R2_OR_IM},			//18
	{"store", R2_ONLY},			//19
	{"copy", R2_OR_IM}			//20
};

void fail(const char *msg, const char *word) {
	fprintf(stderr, "Error on line %d: %s '%s'\n", row, msg, word);
	if (name != NULL) remove(name);
	exit(1);
}

int parseNumber(const char *s, int min, int max) {
	int i = (s[0] == '-');		//negative
	int value = 0;

	if (s[i] == '\0') fail("Not a number:", s);

	for (; s[i] != '\0'; i++) {
		if (s[i] < '0' || s[i] > '9' || value > 100000) fail("Not a valid number:", s);
		value = value * 10 + (s[i] - '0');
	}

	if (s[0] == '-') value = -value;
	if (value < min || value > max) fail("Value out of range:", s);
	return value;
}

int parseRegister(const char *s) {
	if (s[0] != 'r') fail("Expected a register, got", s);
	return parseNumber(s + 1, 0, 31);
}

int assemble(char *line, word16 *out) {
	char *w[4];			//4 words per line
	int count = 0;
	int op = -1;

	for (char *t = strtok(line, " \t\r\n"); t != NULL; t = strtok(NULL, " \t\r\n")) {
		if (count == 4) fail("Too many arguments", t);
		w[count++] = t;
	}
	if (count == 0) return 0;

	for (int i = 0; i < NUM_INSTRUCTIONS; i++) {
		if (strcmp(w[0], TABLE[i].name) == 0) op = i;
	}
	if (op == -1) fail("Not a valid instruction:", w[0]);

	enum format fmt = TABLE[op].fmt;
	//NO_ARGS -> 0 args, SIGNED OR UNSIGNED -> 1 arg, else 2 args
	int args = (fmt == NO_ARG) ? 0 : (fmt == SIGNED_11 || fmt == UNSIGNED_11) ? 1 : 2;
	if (count - 1 != args) fail("Incorrect number of operands:", w[0]);

	*out = (word16)(op << 11);
	if (fmt == SIGNED_11) *out |= parseNumber(w[1], -1024, 1023) & MASK_11;
	if (fmt == UNSIGNED_11) *out |= parseNumber(w[1], 0, 2047);
	if (fmt == R2_OR_IM || fmt == R2_ONLY) {
		*out |= parseRegister(w[2]);			//destination
		if(w[1][0] == 'r') {
			*out |= parseRegister(w[1]) << 5;	//2R
		}
		else {
			if (fmt == R2_ONLY) fail("This OPCODE only accepts registers", w[0]);
			*out |= 1 << 10;					//immediate
			*out |= (parseNumber(w[1], -16, 15) & MASK_5) << 5;
		}
	}
	return 1;
}

int main(int argc, char **argv) {
	if (argc != 2) {
		fprintf(stderr, "Incorrect usage, try: %s <assembly file>\n", argv[0]);
		return 1;
	}

	FILE *in = fopen(argv[1], "r");
	if (in == NULL) {
		fprintf(stderr, "Could not open %s\n", argv[1]);
		return 1;
	}

	//file name + .out + \0
	name = malloc(strlen(argv[1]) + 5);
	strcpy(name, argv[1]);
	strcat(name, ".out");
	FILE *out = fopen(name, "w");
	if (out == NULL) {
		fprintf(stderr, "Could not create %s\n", name);
		return 1;
	}

	//binary print
	char line[256];
	word16 word;
	while (fgets(line, sizeof(line), in) != NULL) {
		row++;
		if (!assemble(line, &word)) continue;
		for (int bit = 15; bit >=0; bit--) {
			fputc((word & (1 << bit)) ? '1' : '0', out);
		}
		fputc('\n', out);
	}
	fclose(in);
	fclose(out);
	printf("Successfully wrote %s\n", name);
	free(name);
	return 0;
}