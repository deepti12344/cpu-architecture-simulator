; Print the first 10 Fibonacci numbers
        LDI R0, 0       ; a
        LDI R1, 1       ; b
        LDI R3, 10      ; counter
loop:   OUT R0
        MOV R2, R0      ; tmp = a
        ADD R2, R1      ; tmp = a + b
        MOV R0, R1      ; a = b
        MOV R1, R2      ; b = tmp
        DEC R3
        JNZ loop
        HLT
