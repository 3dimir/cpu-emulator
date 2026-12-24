#include "memory.h"
#include <stdio.h>
#include <stdlib.h>
#include "word32.h"
 
#define NUM_WORDS 1024
 
word32 memoryHead = NULL;
word32 data = NULL;
word32 address = NULL;
 
void initMemory() {
    memoryHead = calloc(NUM_WORDS * 32, sizeof(bit));
    data = create32();
    address = memoryHead;
}
 
static void copy(word32 from, word32 to) {
    for (int i = 0; i < 32; i++) {
        setNbit32(i, getNbit32(i, from), to);
    }
}
 
static void checkAddress() {
    if (address < memoryHead || address >= memoryHead + NUM_WORDS * 32 || (address - memoryHead) % 32 != 0) {
        fprintf(stderr, "Memory error: invalid address\n");
        exit(1);
    }
}
 
static word16 parseLine(char *buffer) {
    word16 instruction = create16();
    for (int i = 0; i < 16; i++) {
        setNbit16(15 - i, buffer[i] == '1', instruction);
    }
    return instruction;
}
 
static void setHalf(word16 half, bit top) {
    int offset = top ? 16 : 0;
    for (int i = 0; i < 16; i++) {
        setNbit32(i + offset, getNbit16(i, half), data);
    }
}
 
void load() {
    checkAddress();
    copy(address, data);
}
 
void store() {
    checkAddress();
    copy(data, address);
}
 
void loadFile(char *path) {
    if (memoryHead == NULL) {
        initMemory();
    }
 
    FILE *inFile = fopen(path, "r");
    if (inFile == NULL) {
        perror("Error opening input file");
        exit(1);
    }
 
    char buffer[256];
    int lineNumber = 0;
 
    address = memoryHead;
 
    while (fgets(buffer, sizeof(buffer), inFile) != NULL) {
        if (buffer[0] != '0' && buffer[0] != '1') {
            continue;
        }
 
        word16 newInstruction = parseLine(buffer);
 
        if (lineNumber % 2 == 0) {
            setHalf(newInstruction, true);
        } else {
            setHalf(newInstruction, false);
            store();
            address += 32;
        }
 
        free(newInstruction);
        lineNumber++;
    }
 
    if (lineNumber % 2 == 1) {
        for (int i = 0; i < 16; i++) {
            setNbit32(i, false, data);
        }
        store();
        address += 32;
    }
 
    fclose(inFile);
}
 
void freeMemory() {
    free(memoryHead);
    free(data);
    memoryHead = NULL;
    data = NULL;
    address = NULL;
}

//testing
word32 getBeginningOfMemory() {
    return memoryHead;
}

static int convertToInt(word32 w) {
    unsigned int x = 0;
    for (int i = 0; i < 32; i++) {
        if (getNbit32(i, w)) x |= 1u << i;
    }
    return x;
}
 
static void convertToBits(word32 w, int n) {
    unsigned int x = n;
    for (int i = 0; i < 32; i++) {
        setNbit32(i, (x >> i) & 1, w);
    }
}
 
static void check(char *name, int slot, int got, int expected) {
    if (got != expected) {
        printf("%s FAILED: slot=%d got=%d expected=%d\n", name, slot, got, expected);
        printf("    data bits: %s\n", toString32(data));
        exit(1);
    }
}
 
static void checkFile(char *path) {
    loadFile(path);
 
    FILE *inFile = fopen(path, "r");
    char buffer[256];
    int lineNumber = 0;
 
    while (fgets(buffer, sizeof(buffer), inFile) != NULL) {
        if (buffer[0] != '0' && buffer[0] != '1') continue;
 
        address = memoryHead + (lineNumber / 2) * 32;
        load();
        int base = (lineNumber % 2 == 0) ? 16 : 0;
 
        for (int j = 0; j < 16; j++) {
            if (getNbit32(base + (15 - j), data) != (buffer[j] == '1')) {
                printf("loadFile FAILED: %s line %d, character %d\n", path, lineNumber + 1, j);
                printf("    data bits: %s\n", toString32(data));
                exit(1);
            }
        }
        lineNumber++;
    }
    fclose(inFile);
 
    if (lineNumber % 2 == 1) {
        address = memoryHead + (lineNumber / 2) * 32;
        load();
        for (int i = 0; i < 16; i++) {
            if (getNbit32(i, data)) {
                printf("loadFile FAILED: %s last word's bottom half isn't 0\n", path);
                printf("    data bits: %s\n", toString32(data));
                exit(1);
            }
        }
    }
    printf("loadFile passed: %s (%d instructions)\n", path, lineNumber);
}
 
static void test() {
    initMemory();
 
    for (int x = 0; x < NUM_WORDS; x++) {
        address = memoryHead + x * 32;
        convertToBits(data, x);
        store();
    }
    for (int x = 0; x < NUM_WORDS; x++) {
        address = memoryHead + x * 32;
        load();
        check("store x", x, convertToInt(data), x);
    }
    printf("store x passed\n");
 
    for (int x = 0; x < NUM_WORDS; x++) {
        address = memoryHead + x * 32;
        convertToBits(data, x * x);
        store();
    }
    for (int x = 0; x < NUM_WORDS; x++) {
        address = memoryHead + x * 32;
        load();
        check("store x^2", x, convertToInt(data), x * x);
    }
    printf("store x^2 passed\n");
 
    checkFile("odd.out");
    checkFile("even.out");
 
    freeMemory();
}
