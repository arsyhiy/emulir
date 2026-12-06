
; ============================================================
; UART ECHO TEST
; Intel 8080
;
; Port 50H - UART Status
; Port 51H - UART Data
; ============================================================

        .8080
        ORG 0000H

START:
        LXI SP,3FFFH

WAIT_RX:
        IN 50H
        ANI 01H
        JZ WAIT_RX

        ; Read received byte
        IN 51H
        MOV B,A

        ; Wait until TX ready
WAIT_TX:
        IN 50H
        ANI 02H
        JZ WAIT_TX

        ; Send received byte back
        MOV A,B
        OUT 51H

        JMP WAIT_RX

        END
