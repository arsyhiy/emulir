; ============================================================
; UART TEST
; Intel 8080
;
; IN  50H - UART status
; IN  51H - UART RX data
; OUT 51H - UART TX data
; ============================================================

.8080

        ORG 0000H

START:
        ; Send startup marker
        MVI A,'U'
        OUT 51H

; Wait for incoming byte
WAIT_RX:
        IN 50H
        ANI 01H
        JZ WAIT_RX

        ; Read received byte
        IN 51H

        ; Echo received byte
        OUT 51H

        JMP WAIT_RX
