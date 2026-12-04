; Multiply 6 x 7 using repeated addition, store result at address 200
        LDI R0, 0       ; result
        LDI R1, 6       ; multiplicand
        LDI R2, 7       ; multiplier (loop counter)
loop:   ADD R0, R1
        DEC R2
        JNZ loop
        ST R0, 200
        LD R3, 200
        OUT R3
        HLT
