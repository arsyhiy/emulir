# Example Programs

Place your .bin programs here.

## Loading

In the BASIC interpreter:

```
> LOAD "programs/hello.txt"
> RUN
```

## Creating Programs

For now, any binary file will be loaded at address 0x3000.

Future: Use assembler to create 8080 machine code:

```asm
; example.asm
START:  MVI A, 0x41      ; Load 'A' into accumulator
        OUT 0x01         ; Write to video port
        HLT              ; Halt
```

Assemble to .bin and load!
