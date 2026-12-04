# CPU Architecture Simulator (C++)

**Year:** 2020 · **Language:** C++17

A simulator for a small 8-bit CPU that I designed to understand computer architecture: registers, an ALU with status flags, memory, an instruction set, and the fetch-decode-execute cycle. It includes a two-pass assembler, so programs are written in assembly instead of raw bytes.

## Architecture

| Part | Design |
|---|---|
| Word size | 8-bit |
| Registers | R0, R1, R2, R3 (general purpose), PC |
| Flags | Zero, Carry, Negative |
| Memory | 256 bytes, program loaded at address 0 |
| Execution | Fetch, decode, execute loop with cycle counter |

```
        +---------+      +-------------+
        |   PC    |----->|   Memory    |
        +---------+      |  256 bytes  |
             ^           +------+------+
             |                  | fetch
        +----+-----+     +------v------+
        | Control  |<----|  Decoder    |
        |  Unit    |     +------+------+
        +----+-----+            |
             |           +------v------+     +-------+
             +---------->|    ALU      |---->| Flags |
                         +------+------+     +-------+
                                |
                         +------v------+
                         | R0 R1 R2 R3 |
                         +-------------+
```

## Instruction set

| Mnemonic | Opcode | Meaning |
|---|---|---|
| `HLT` | 0x00 | Stop the CPU |
| `LDI r, n` | 0x01 | Load immediate value into register |
| `LD r, addr` | 0x02 | Load from memory |
| `ST r, addr` | 0x03 | Store to memory |
| `MOV d, s` | 0x04 | Copy register |
| `ADD d, s` / `SUB d, s` | 0x10 / 0x11 | Arithmetic, sets flags |
| `AND d, s` / `OR d, s` | 0x12 / 0x13 | Logic, sets flags |
| `INC r` / `DEC r` | 0x14 / 0x15 | Increment / decrement |
| `CMP a, b` | 0x16 | Compare (sets flags only) |
| `JMP a` / `JZ a` / `JNZ a` | 0x20-0x22 | Jumps |
| `OUT r` | 0x30 | Print register value |

## Build and run

```bash
make
./cpu fibonacci.asm
./cpu multiply.asm --trace   # show registers and flags each cycle
```

## Output

```
Assembled 28 bytes
OUT: 0
OUT: 1
OUT: 1
OUT: 2
OUT: 3
OUT: 5
OUT: 8
OUT: 13
OUT: 21
OUT: 34
Halted after 73 cycles
```

## What I learned

- How an instruction set maps to opcodes and operands
- How the ALU sets flags and how conditional jumps depend on them
- Why assemblers need two passes (forward references to labels)
- Overflow behaviour on an 8-bit machine
