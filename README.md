# CPU Simulator
 
A **CPU emulator written in C** that runs programs written in assembly language.  
Every value is stored **bit by bit**, and all arithmetic, including the program counter, runs through a hand-built **ALU** made from logic gates. An included **assembler** turns `.asm` source into the binary machine code the CPU runs.
 
---
 
## Features
 
- Custom two-part toolchain: a hand-written assembler plus the CPU that runs its output
- Bit-level data types: `bit`, `word16` (instructions) and `word32` (data, registers, memory)
- ALU built from `and`/`or`/`xor`/`not` gates: add, subtract, multiply, and, or, left/right shift
- 1024 words of memory, loaded directly from assembled program files
- Classic **fetch → decode → execute → store** loop that runs until `halt`
- Fetches two instructions per memory read and reuses the bottom half on the next cycle
- 32 general-purpose registers, register and 5-bit signed immediate operands
- Condition flags (less than, equal) set by `compare`, used by six conditional branches
- `call` / `return` backed by a 50-entry stack
- `syscall` output for printing registers and dumping all of memory
- Makefile that builds the assembler and CPU, assembles every test, and checks results automatically
 
---
 
## Examples
 
### Assembly Source
 
`tests/loop.asm` sums 1 through 10, then counts down from 5:
 
```
copy 0 r1
copy 1 r2
add r2 r1
add 1 r2
compare 10 r2
ble -4
syscall 1
copy 5 r4
syscall 4
subtract 1 r4
compare 0 r4
bgt -4
halt
```
 
### Assembling
 
The custom assembler turns each line into one 16-bit binary instruction:
 
```
$ ./assembler/assembler tests/loop.asm
Successfully wrote tests/loop.asm.out
```
 
```
1010010000000001
1010010000100010
0000100001000001
...
```
 
Mistakes are reported with the line number, and no partial output file is left behind:
 
```
$ ./assembler/assembler bad.asm
Error on line 3: Not a valid instruction: 'Add'
```
 
### Running a Program
 
```
$ ./cpu tests/loop.asm.out
r1 = 55
r4 = 5
r4 = 4
r4 = 3
r4 = 2
r4 = 1
```
 
### Function Calls
 
`tests/call.asm` calls a function that doubles `r1` and then calls a nested function that adds 1:
 
```
$ ./cpu tests/call.asm.out
r1 = 7
r1 = 15
r2 = 1
```
 
### Instruction Trace
 
With `#define TRACE 1` in `src/cpu.c`, every instruction is printed as it runs (to stderr, so tests still pass):
 
```
instruction: 1010010001100001	 <-- opcode: 20
instruction: 0100100000000110	 <-- opcode: 9
instruction: 0000100000100001	 <-- opcode: 1
instruction: 0100100000000001	 <-- opcode: 9
instruction: 0000110000100001	 <-- opcode: 1
```
 
### Memory Dump
 
`syscall 32` prints all 1024 words of memory in hex. The program itself sits at the start, and stored data appears where it was written:
 
```
memory:
   0: a4212541 2c21a7e2 98412c21 a5e39861 40200000 00000000 00000000 00000000
   8: 00000000 00000000 00000000 00000000 00000000 00000000 00000000 00000000
 ...
1016: 00000000 00000000 00000000 00000000 00000000 00000000 0000000f ffffffff
```
 
### Test Suite
 
```
$ make test
PASS  tests/alu
PASS  tests/branch
PASS  tests/calc
PASS  tests/call
PASS  tests/copy
PASS  tests/halt
PASS  tests/loop
PASS  tests/memdump
PASS  tests/memory
```
 
---
 
## Technical Implementation
 
### Project Structure
 
```
├── Makefile
├── main.c              entry point: initCPU() then loop()
├── include/            header files
├── src/
│   ├── bit.c           logic gates
│   ├── word16.c        16-bit words (instructions)
│   ├── word32.c        32-bit words (data)
│   ├── alu.c           arithmetic logic unit
│   ├── memory.c        memory and program loading
│   └── cpu.c           fetch / decode / execute / store
├── assembler/
│   └── Assembler.c     .asm → binary machine code
└── tests/              test programs and expected output
```
 
### Instruction Format
 
Every instruction is 16 bits:
 
| Bits  | Field                                                        |
|-------|--------------------------------------------------------------|
| 15–11 | Opcode                                                       |
| 10    | 1 = immediate, 0 = register                                  |
| 9–5   | Source register, or 5-bit signed immediate (−16 to 15)       |
| 4–0   | Destination register                                         |
| 10–0  | 11-bit offset or number (`syscall`, `call`, branches)        |
 
### Custom Assembler
 
`assembler/Assembler.c` is a standalone, single-file assembler written for this instruction set:
 
- **Instruction table**: All 21 instructions are listed with their operand format, and the table index is the opcode
- **Operand formats**: no operands (`halt`, `return`), register or immediate (`add`, `copy`, `load`, ...), registers only (`store`), signed 11-bit offset (`call`, branches), unsigned 11-bit number (`syscall`)
- **Encoding**: Packs the opcode, immediate flag, source and destination into 16 bits with shifts and masks, and two's-complement encodes negative immediates and offsets
- **Validation**: Rejects unknown instructions, the wrong number of operands, values out of range, a number where a register is expected, and immediates on `store`. Each error names the line and the bad word
- **Output**: Writes `<file>.out` with one 16-bit binary string per line, ready for the CPU's memory loader. Blank lines are skipped, and on any error the partial output file is deleted
 
### Pipeline Stages
 
- **Fetch**: Reads one 32-bit memory word holding two instructions, caches the second, and increments the PC through the ALU
- **Decode**: Loads operands into the ALU (`op1`, `op2`) or sets up a memory address and value
- **Execute**: Runs the ALU, performs memory loads, handles `syscall` and `halt`
- **Store**: Writes results to registers or memory, sets flags, and updates the PC for branches, calls and returns
 
### Key Design Decisions
 
- **Shared scratch space**: The ALU's `op1`, `op2` and `result` carry values between stages instead of per-instruction variables
- **Grouped cases**: Instructions that do the same work share a `case`. For example, all seven ALU operations and `compare` decode identically
- **Flags from subtraction**: `compare` subtracts with the ALU. The sign bit gives *less than*, and a result of zero gives *equal*
- **Instruction-level PC**: The PC counts instructions, so branches and returns can land on either half of a memory word
 
### Instruction Set
 
| Opcode | Instruction  | Operation                                   |
|--------|--------------|---------------------------------------------|
| 0      | `halt`       | Stop the CPU                                |
| 1–7    | ALU ops      | `dest = dest (op) source`                   |
| 8      | `syscall n`  | `n` = 0–31 prints register `n`; 32 dumps memory |
| 9      | `call n`     | Push return address, jump by `n`            |
| 10     | `return`     | Pop return address into PC                  |
| 11     | `compare`    | Set flags from `dest − source`              |
| 12–17  | Branches     | `ble`, `blt`, `bge`, `bgt`, `beq`, `bne`    |
| 18     | `load`       | `dest = memory[dest + source]`              |
| 19     | `store`      | `memory[dest] = source`                     |
| 20     | `copy`       | `dest = source`                             |
 
ALU ops: `add` (1), `and` (2), `multiply` (3), `leftShift` (4), `subtract` (5), `or` (6), `rightShift` (7).
 
---
 
## Running the Program
 
1. Build the assembler, the CPU, and all test programs:
   ```
   make
   ```
2. Run an assembled program:
   ```
   ./cpu tests/loop.asm.out
   ```
3. Run every test and compare against expected output:
   ```
   make test
   ```
4. Remove all build files:
   ```
   make clean
   ```
 
> Always run the `.asm.out` file, not the `.asm` source. `make` assembles any new `.asm` file in `tests/` automatically.
 
---
 
## Writing Your Own Program
 
Create a file in `tests/`, for example `tests/mine.asm`:
 
```
copy 6 r1
multiply 7 r1
syscall 1
halt
```
 
Then:
 
```
make
./cpu tests/mine.asm.out
```
 
```
r1 = 42
```
 
To add it to the test suite, create `tests/mine.expected` containing the exact output it should produce.
 
---
 
## Assumptions
 
- Immediates are 5-bit signed (−16 to 15). Larger values are built with `multiply` or `leftShift`
- Memory is word-addressed, from 0 to 1023
- Branch and call offsets count instructions, relative to the instruction after the branch
- `compare src dest` compares `dest` against `src`, so `compare 5 r1` then `blt` branches if `r1 < 5`
- Registers and memory start at 0
- The program stops with an error on stack overflow, a `return` with an empty stack, or an out-of-range memory address
- Instruction names are case-sensitive. Use `add`, not `Add`
 
---
 
### Author
 
Vladislav Lamakin  
<lamakinvladislav@gmail.com>
