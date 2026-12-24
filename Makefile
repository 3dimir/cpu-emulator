
CC = gcc
CFLAGS = -Wall -g -Iinclude
SRCS = main.c $(wildcard src/*.c)
ASM = assembler/assembler
TESTS = $(wildcard tests/*.asm)

all: $(ASM) cpu $(TESTS:.asm=.asm.out)

cpu: $(SRCS) $(wildcard include/*.h)
	$(CC) $(CFLAGS) -o cpu $(SRCS)

$(ASM): assembler/Assembler.c
	$(CC) -Wall -g -o $(ASM) assembler/Assembler.c

%.asm.out: %.asm $(ASM)
	./$(ASM) $<

# runs every test program and compares its output to tests/<name>.expected
test: all
	@for t in $(TESTS:.asm=); do \
		if ./cpu $$t.asm.out | diff -u $$t.expected - > /dev/null; \
		then echo "PASS  $$t"; \
		else echo "FAIL  $$t"; ./cpu $$t.asm.out | diff -u $$t.expected -; fi; \
	done

clean:
	rm -rf cpu cpu.dSYM $(ASM) $(ASM).dSYM tests/*.asm.out

.PHONY: all test clean
