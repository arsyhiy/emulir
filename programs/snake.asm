; ============================================================
; SNAKE - Intel 8080
; 8080 Home Computer
;
; Video:    F000h
; Screen:   64 x 16
; Keyboard: IN 00h - status
;           IN 01h - key
;
; Controls: W A S D
; ============================================================

        ORG 3000H

VIDEO   EQU 0F000H

; ============================================================
; START
; ============================================================

START:
        MVI A, 32
        STA HEAD_X

        MVI A, 8
        STA HEAD_Y

        ; 0=right, 1=down, 2=left, 3=up
        MVI A, 0
        STA DIRECTION

        CALL CLEAR_SCREEN
        CALL DRAW_HEAD

MAIN_LOOP:
        CALL READ_KEY
        CALL MOVE_HEAD
        CALL DRAW_HEAD
        CALL DELAY

        JMP MAIN_LOOP


; ============================================================
; READ KEYBOARD
; ============================================================

READ_KEY:
        IN 00H
        ORA A
        RZ

        IN 01H

        CPI 'w'
        JZ KEY_UP

        CPI 's'
        JZ KEY_DOWN

        CPI 'a'
        JZ KEY_LEFT

        CPI 'd'
        JZ KEY_RIGHT

        RET

KEY_UP:
        MVI A, 3
        STA DIRECTION
        RET

KEY_DOWN:
        MVI A, 1
        STA DIRECTION
        RET

KEY_LEFT:
        MVI A, 2
        STA DIRECTION
        RET

KEY_RIGHT:
        MVI A, 0
        STA DIRECTION
        RET


; ============================================================
; MOVE HEAD
; ============================================================

MOVE_HEAD:
        LDA HEAD_X
        MOV B, A

        LDA HEAD_Y
        MOV C, A

        LDA DIRECTION
        CPI 0
        JZ MOVE_RIGHT

        CPI 1
        JZ MOVE_DOWN

        CPI 2
        JZ MOVE_LEFT

        JMP MOVE_UP

MOVE_RIGHT:
        INR B
        JMP CHECK_POSITION

MOVE_DOWN:
        INR C
        JMP CHECK_POSITION

MOVE_LEFT:
        DCR B
        JMP CHECK_POSITION

MOVE_UP:
        DCR C

CHECK_POSITION:
        ; Check horizontal boundaries
        MOV A, B
        CPI 1
        JZ GAME_OVER

        CPI 63
        JZ GAME_OVER

        ; Check vertical boundaries
        MOV A, C
        CPI 1
        JZ GAME_OVER

        CPI 15
        JZ GAME_OVER

        ; Save new coordinates before ERASE_HEAD
        MOV A, B
        STA NEXT_X

        MOV A, C
        STA NEXT_Y

        ; Erase previous position
        CALL ERASE_HEAD

        ; Update head position
        LDA NEXT_X
        STA HEAD_X

        LDA NEXT_Y
        STA HEAD_Y

        RET


; ============================================================
; DRAW HEAD
; ============================================================

DRAW_HEAD:
        LDA HEAD_Y
        MOV B, A

        LDA HEAD_X
        MOV C, A

        CALL GET_VIDEO_ADDRESS

        MVI M, '@'
        RET


; ============================================================
; ERASE HEAD
; ============================================================

ERASE_HEAD:
        LDA HEAD_Y
        MOV B, A

        LDA HEAD_X
        MOV C, A

        CALL GET_VIDEO_ADDRESS

        MVI M, ' '
        RET


; ============================================================
; HL = VIDEO + Y * 64 + X
; B = Y
; C = X
; ============================================================

GET_VIDEO_ADDRESS:
        LXI H, VIDEO
        LXI D, 0040H

        MOV A, B
        ORA A
        JZ ADD_X

        MOV B, A

ROW_LOOP:
        DAD D
        DCR B
        JNZ ROW_LOOP

ADD_X:
        MOV E, C
        MVI D, 0
        DAD D

        RET


; ============================================================
; CLEAR SCREEN
; ============================================================

CLEAR_SCREEN:
        LXI H, VIDEO
        LXI B, 0400H

CLEAR_LOOP:
        MVI M, ' '
        INX H
        DCX B

        MOV A, B
        ORA C
        JNZ CLEAR_LOOP

        RET


; ============================================================
; GAME OVER
; ============================================================

GAME_OVER:
        CALL CLEAR_SCREEN

        LXI H, VIDEO

        MVI M, 'G'
        INX H
        MVI M, 'A'
        INX H
        MVI M, 'M'
        INX H
        MVI M, 'E'
        INX H
        MVI M, ' '
        INX H
        MVI M, 'O'
        INX H
        MVI M, 'V'
        INX H
        MVI M, 'E'
        INX H
        MVI M, 'R'

STOP:
        JMP STOP


; ============================================================
; DELAY
; ============================================================

DELAY:
        LXI B, 0800H

DELAY_LOOP:
        DCX B

        MOV A, B
        ORA C
        JNZ DELAY_LOOP

        RET


; ============================================================
; VARIABLES
; ============================================================

HEAD_X:
        DB 32

HEAD_Y:
        DB 8

DIRECTION:
        DB 0

NEXT_X:
        DB 0

NEXT_Y:
        DB 0

        END
