
        ORG 3000H

START:
        MVI A, 01H       ; A = 1
        MVI B, 02H       ; B = 2

        ADD B            ; A = A + B = 3

        STA 4000H        ; RAM[4000H] = 3

        ADI 30H          ; A = ASCII '3'

        STA 0F300H       ; Вывести '3' в строку 12 экрана

        HLT              ; Остановить CPU
