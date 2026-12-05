; ============================================================
; 8080 HOME COMPUTER
; ROM BASIC 0.1
;
; CPU:      Intel 8080
; Assembler: ZASM
; ============================================================

.8080

        ORG 0000H

LINEBUF EQU 3100H
VARS    EQU 3200H
BUFSZ   EQU 120

; ------------------------------------------------------------
; Entry point
; ------------------------------------------------------------

START:
        LXI SP,3FFFH

        CALL INIT_VARS

        LXI H,BANNER
        CALL PUTS

MAIN:
        LXI H,PROMPT
        CALL PUTS

        CALL READ_LINE

        LXI H,LINEBUF
        MOV A,M
        ORA A
        JZ MAIN

; ------------------------------------------------------------
; CLS
; ------------------------------------------------------------

CHECK_CLS:
        LXI H,LINEBUF

        MOV A,M
        CPI 'C'
        JNZ CHECK_LIST      ; ИСПРАВЛЕНО: теперь переход на LIST, а не на HELP

        INX H
        MOV A,M
        CPI 'L'
        JNZ CHECK_LIST

        INX H
        MOV A,M
        CPI 'S'
        JNZ CHECK_LIST

        INX H
        MOV A,M
        ORA A
        JNZ CHECK_LIST

        ; ANSI: ESC [ 2 J   ESC [ H
        MVI A,1BH
        CALL PUTCHAR
        MVI A,'['
        CALL PUTCHAR
        MVI A,'2'
        CALL PUTCHAR
        MVI A,'J'
        CALL PUTCHAR

        MVI A,1BH
        CALL PUTCHAR
        MVI A,'['
        CALL PUTCHAR
        MVI A,'H'
        CALL PUTCHAR

        JMP MAIN

; ------------------------------------------------------------
; LIST
; ------------------------------------------------------------

CHECK_LIST:
        LXI H,LINEBUF

        MOV A,M
        CPI 'L'
        JNZ CHECK_HELP

        INX H
        MOV A,M
        CPI 'I'
        JNZ CHECK_HELP

        INX H
        MOV A,M
        CPI 'S'
        JNZ CHECK_HELP

        INX H
        MOV A,M
        CPI 'T'
        JNZ CHECK_HELP

        INX H
        MOV A,M
        ORA A
        JNZ CHECK_HELP

        CALL DO_LIST
        JMP MAIN

; ------------------------------------------------------------
; DO_LIST - Вывод переменных A-Z
; ------------------------------------------------------------

DO_LIST:
        MVI C,0                 ; C = индекс 0..25 (A-Z)

LIST_LOOP:
        LXI H,VARS
        MVI B,0
        MOV B,C
        DAD B                   ; HL = VARS + C

        MOV A,M                 ; Загружаем значение переменной
        ORA A
        JZ LIST_NEXT            ; Если 0, пропускаем (не выводим)

        ; Вывод имени переменной ('A' + C)
        MOV A,C
        ADI 'A'
        CALL PUTCHAR

        ; Вывод '='
        MVI A,'='
        CALL PUTCHAR

        ; Вывод значения
        LXI H,VARS
        MVI B,0
        MOV B,C
        DAD B
        MOV A,M
        CALL PRINT_DECIMAL

        CALL PRINT_CRLF

LIST_NEXT:
        INR C
        MOV A,C
        CPI 26
        JC LIST_LOOP            ; Продолжаем, пока C < 26

        RET

; ------------------------------------------------------------
; HELP
; ------------------------------------------------------------

CHECK_HELP:
        LXI H,LINEBUF

        MOV A,M
        CPI 'H'
        JNZ CHECK_PRINT

        INX H
        MOV A,M
        CPI 'E'
        JNZ CHECK_PRINT

        INX H
        MOV A,M
        CPI 'L'
        JNZ CHECK_PRINT

        INX H
        MOV A,M
        CPI 'P'
        JNZ CHECK_PRINT

        INX H
        MOV A,M
        ORA A
        JNZ CHECK_PRINT

        LXI H,HELP_TEXT
        CALL PUTS

        JMP MAIN

; ------------------------------------------------------------
; PRINT
; ------------------------------------------------------------

CHECK_PRINT:
        LXI H,LINEBUF

        MOV A,M
        CPI 'P'
        JNZ CHECK_SHORT_PRINT

        INX H
        MOV A,M
        CPI 'R'
        JNZ SYNTAX_ERROR

        INX H
        MOV A,M
        CPI 'I'
        JNZ SYNTAX_ERROR

        INX H
        MOV A,M
        CPI 'N'
        JNZ SYNTAX_ERROR

        INX H
        MOV A,M
        CPI 'T'
        JNZ SYNTAX_ERROR

        INX H
        MOV A,M
        CPI ' '
        JNZ SYNTAX_ERROR

        INX H
        JMP PRINT_VALUE

; ------------------------------------------------------------
; ? shortcut
; ------------------------------------------------------------

CHECK_SHORT_PRINT:
        CPI '?'
        JNZ CHECK_LET

        INX H
        MOV A,M
        CPI ' '
        JNZ SYNTAX_ERROR

        INX H
        MOV A,M
        CPI '"'
        JNZ SYNTAX_ERROR

        JMP PRINT_STRING

; ------------------------------------------------------------
; PRINT value
; ------------------------------------------------------------

PRINT_VALUE:
        MOV A,M
        CPI '"'
        JZ PRINT_STRING

        ; Variable A-Z

        SUI 'A'
        CPI 26
        JNC SYNTAX_ERROR

        MOV E,A
        MVI D,0

        ; End of command?

        INX H
        MOV A,M
        ORA A
        JNZ SYNTAX_ERROR

        ; Load variable

        LXI H,VARS
        DAD D

        MOV A,M
        CALL PRINT_DECIMAL

        CALL PRINT_CRLF

        JMP MAIN

; ------------------------------------------------------------
; PRINT "STRING"
; ------------------------------------------------------------

PRINT_STRING:
        INX H                   ; skip opening quote

PRINT_STRING_LOOP:
        MOV A,M

        ORA A
        JZ SYNTAX_ERROR         ; unterminated string

        CPI '"'
        JZ PRINT_STRING_DONE

        CALL PUTCHAR

        INX H
        JMP PRINT_STRING_LOOP

PRINT_STRING_DONE:
        INX H                   ; skip closing quote

        MOV A,M
        ORA A
        JNZ SYNTAX_ERROR        ; junk after closing quote

        CALL PRINT_CRLF
        JMP MAIN

; ------------------------------------------------------------
; LET A=7
; ------------------------------------------------------------

CHECK_LET:
        LXI H,LINEBUF

        MOV A,M
        CPI 'L'
        JNZ SYNTAX_ERROR

        INX H
        MOV A,M
        CPI 'E'
        JNZ SYNTAX_ERROR

        INX H
        MOV A,M
        CPI 'T'
        JNZ SYNTAX_ERROR

        INX H
        MOV A,M
        CPI ' '
        JNZ SYNTAX_ERROR

        INX H

        ; Variable name

        MOV A,M
        SUI 'A'
        CPI 26
        JNC SYNTAX_ERROR

        MOV E,A
        MVI D,0

        INX H

        ; '='

        MOV A,M
        CPI '='
        JNZ SYNTAX_ERROR

        INX H

        ; One decimal digit

        MOV A,M
        CPI '0'
        JC SYNTAX_ERROR

        CPI 3AH
        JNC SYNTAX_ERROR

        SUI '0'
        MOV B,A

        INX H

        ; End of command

        MOV A,M
        ORA A
        JNZ SYNTAX_ERROR

        ; Store variable

        LXI H,VARS
        DAD D
        MOV M,B

        LXI H,OK_TEXT
        CALL PUTS

        JMP MAIN

; ------------------------------------------------------------
; Syntax error
; ------------------------------------------------------------

SYNTAX_ERROR:
        LXI H,ERROR_TEXT
        CALL PUTS

        LXI H,LINEBUF
        CALL PUTS

        CALL PRINT_CRLF

        JMP MAIN

; ============================================================
; UART
; ============================================================

GETCHAR:
WAIT_RX:
        IN 50H
        ANI 01H
        JZ WAIT_RX

        IN 51H
        RET

PUTCHAR:
        OUT 51H
        RET

PUTS:
PUTS_LOOP:
        MOV A,M
        ORA A
        RZ

        CALL PUTCHAR

        INX H
        JMP PUTS_LOOP

; ============================================================
; INPUT
; ============================================================

READ_LINE:
        LXI H,LINEBUF
        MVI B,BUFSZ

READ_LOOP:
        CALL GETCHAR

        CPI 0DH
        JZ READ_DONE

        CPI 08H
        JZ READ_BACKSPACE

        CPI 7FH
        JZ READ_BACKSPACE

        ; Ignore non-printable characters

        CPI 20H
        JC READ_LOOP

        ; ----------------------------------------
        ; Convert lowercase to uppercase!
        ; ----------------------------------------
        CPI 'a'
        JC CHECK_BUFFER
        CPI 'z'+1
        JNC CHECK_BUFFER
        SUI 20H

CHECK_BUFFER:
        ; Buffer full?

        MOV C,A
        MOV A,B
        ORA A
        JZ READ_LOOP

        MOV A,C
        MOV M,A

        INX H
        DCR B

        CALL PUTCHAR

        JMP READ_LOOP

READ_BACKSPACE:
        ; Are we at start of buffer?

        LXI D,LINEBUF

        MOV A,H
        CMP D
        JNZ BACKSPACE_VALID

        MOV A,L
        CMP E
        JZ READ_LOOP            ; already at LINEBUF

BACKSPACE_VALID:
        DCX H
        INR B

        MVI A,08H
        CALL PUTCHAR

        MVI A,' '
        CALL PUTCHAR

        MVI A,08H
        CALL PUTCHAR

        JMP READ_LOOP

READ_DONE:
        MVI M,0

        CALL PRINT_CRLF

        RET

; ============================================================
; OUTPUT HELPERS
; ============================================================

PRINT_CRLF:
        MVI A,0DH
        CALL PUTCHAR

        MVI A,0AH
        CALL PUTCHAR

        RET

; ------------------------------------------------------------
; Print unsigned byte in A as decimal (0..255)
; ------------------------------------------------------------

PRINT_DECIMAL:
        MVI B,0

DEC_HUNDREDS:
        CPI 100
        JC DEC_TENS

        SUI 100
        INR B
        JMP DEC_HUNDREDS

DEC_TENS:
        MVI C,0

DEC_TENS_LOOP:
        CPI 10
        JC DEC_UNITS

        SUI 10
        INR C
        JMP DEC_TENS_LOOP

DEC_UNITS:
        MOV D,A

        ; Hundreds

        MOV A,B
        ORA A
        JZ DEC_CHECK_TENS

        ADI '0'
        CALL PUTCHAR

DEC_CHECK_TENS:
        MOV A,B
        ORA A
        JNZ DEC_PRINT_TENS

        MOV A,C
        ORA A
        JZ DEC_PRINT_UNITS

DEC_PRINT_TENS:
        MOV A,C
        ADI '0'
        CALL PUTCHAR

DEC_PRINT_UNITS:
        MOV A,D
        ADI '0'
        CALL PUTCHAR

        RET

; ============================================================
; INITIALIZATION
; ============================================================

INIT_VARS:
        LXI H,VARS
        MVI B,26
        XRA A

INIT_VARS_LOOP:
        MOV M,A
        INX H
        DCR B
        JNZ INIT_VARS_LOOP

        RET

; ============================================================
; ROM STRINGS
; ============================================================

BANNER:
        DB 0DH,0AH
        DB '8080 HOME COMPUTER',0DH,0AH
        DB 'ROM BASIC 0.1',0DH,0AH
        DB 'COPYRIGHT 2026',0DH,0AH
        DB 'TYPE HELP FOR HELP',0DH,0AH
        DB 0

PROMPT:
        DB 'READY> ',0

HELP_TEXT:
        DB 0DH,0AH
        DB 'SUPPORTED COMMANDS:',0DH,0AH
        DB 'PRINT "TEXT"',0DH,0AH
        DB 'PRINT A',0DH,0AH
        DB 'LET A=7',0DH,0AH
        DB '? "TEXT"',0DH,0AH
        DB 'CLS',0DH,0AH
        DB 'HELP',0DH,0AH
        DB 'LIST',0DH,0AH
        DB 0

OK_TEXT:
        DB 'OK',0DH,0AH,0

ERROR_TEXT:
        DB '?SYNTAX ERROR',0DH,0AH,0

        END

;; ; ============================================================
;; ; 8080 HOME COMPUTER
;; ; ROM BASIC 0.1
;; ;
;; ; CPU:      Intel 8080
;; ; Assembler: ZASM
;; ; ============================================================
;; 
;; .8080
;; 
;;         ORG 0000H
;; 
;; LINEBUF EQU 3100H
;; VARS    EQU 3200H
;; BUFSZ   EQU 120
;; 
;; ; ------------------------------------------------------------
;; ; Entry point
;; ; ------------------------------------------------------------
;; 
;; START:
;;         LXI SP,3FFFH
;; 
;;         CALL INIT_VARS
;; 
;;         LXI H,BANNER
;;         CALL PUTS
;; 
;; MAIN:
;;         LXI H,PROMPT
;;         CALL PUTS
;; 
;;         CALL READ_LINE
;; 
;;         LXI H,LINEBUF
;;         MOV A,M
;;         ORA A
;;         JZ MAIN
;; 
;; ; ------------------------------------------------------------
;; ; CLS
;; ; ------------------------------------------------------------
;; 
;; CHECK_CLS:
;;         LXI H,LINEBUF
;; 
;;         MOV A,M
;;         CPI 'C'
;;         JNZ CHECK_HELP
;; 
;;         INX H
;;         MOV A,M
;;         CPI 'L'
;;         JNZ CHECK_HELP
;; 
;;         INX H
;;         MOV A,M
;;         CPI 'S'
;;         JNZ CHECK_HELP
;; 
;;         INX H
;;         MOV A,M
;;         ORA A
;;         JNZ CHECK_HELP
;; 
;;         ; ANSI: ESC [ 2 J   ESC [ H
;;         MVI A,1BH
;;         CALL PUTCHAR
;;         MVI A,'['
;;         CALL PUTCHAR
;;         MVI A,'2'
;;         CALL PUTCHAR
;;         MVI A,'J'
;;         CALL PUTCHAR
;; 
;;         MVI A,1BH
;;         CALL PUTCHAR
;;         MVI A,'['
;;         CALL PUTCHAR
;;         MVI A,'H'
;;         CALL PUTCHAR
;; 
;;         JMP MAIN
;; 
;; 
;; 
;; ; ------------------------------------------------------------
;; ; LIST
;; ; ------------------------------------------------------------
;; 
;; CHECK_LIST:
;;         LXI H,LINEBUF
;; 
;;         MOV A,M
;;         CPI 'L'
;;         JNZ CHECK_HELP
;; 
;;         INX H
;;         MOV A,M
;;         CPI 'I'
;;         JNZ CHECK_HELP
;; 
;;         INX H
;;         MOV A,M
;;         CPI 'S'
;;         JNZ CHECK_HELP
;; 
;;         INX H
;;         MOV A,M
;;         CPI 'T'
;;         JNZ CHECK_HELP
;; 
;;         INX H
;;         MOV A,M
;;         ORA A
;;         JNZ CHECK_HELP
;; 
;;         CALL DO_LIST
;;         JMP MAIN
;; 
;; ; ------------------------------------------------------------
;; ; DO_LIST - Вывод переменных A-Z
;; ; ------------------------------------------------------------
;; 
;; DO_LIST:
;;         MVI C,0                 ; C = индекс 0..25 (A-Z)
;; 
;; LIST_LOOP:
;;         LXI H,VARS
;;         MVI B,0
;;         MOV B,C
;;         DAD B                   ; HL = VARS + C
;; 
;;         MOV A,M                 ; Загружаем значение переменной
;;         ORA A
;;         JZ LIST_NEXT            ; Если 0, пропускаем (не выводим)
;; 
;;         ; Вывод имени переменной ('A' + C)
;;         MOV A,C
;;         ADI 'A'
;;         CALL PUTCHAR
;; 
;;         ; Вывод '='
;;         MVI A,'='
;;         CALL PUTCHAR
;; 
;;         ; Вывод значения
;;         LXI H,VARS
;;         MVI B,0
;;         MOV B,C
;;         DAD B
;;         MOV A,M
;;         CALL PRINT_DECIMAL
;; 
;;         CALL PRINT_CRLF
;; 
;; LIST_NEXT:
;;         INR C
;;         MOV A,C
;;         CPI 26
;;         JC LIST_LOOP            ; Продолжаем, пока C < 26
;; 
;;         RET
;; ; ------------------------------------------------------------
;; ; HELP
;; ; ------------------------------------------------------------
;; 
;; CHECK_HELP:
;;         LXI H,LINEBUF
;; 
;;         MOV A,M
;;         CPI 'H'
;;         JNZ CHECK_PRINT
;; 
;;         INX H
;;         MOV A,M
;;         CPI 'E'
;;         JNZ CHECK_PRINT
;; 
;;         INX H
;;         MOV A,M
;;         CPI 'L'
;;         JNZ CHECK_PRINT
;; 
;;         INX H
;;         MOV A,M
;;         CPI 'P'
;;         JNZ CHECK_PRINT
;; 
;;         INX H
;;         MOV A,M
;;         ORA A
;;         JNZ CHECK_PRINT
;; 
;;         LXI H,HELP_TEXT
;;         CALL PUTS
;; 
;;         JMP MAIN
;; 
;; ; ------------------------------------------------------------
;; ; PRINT
;; ; ------------------------------------------------------------
;; 
;; CHECK_PRINT:
;;         LXI H,LINEBUF
;; 
;;         MOV A,M
;;         CPI 'P'
;;         JNZ CHECK_SHORT_PRINT
;; 
;;         INX H
;;         MOV A,M
;;         CPI 'R'
;;         JNZ SYNTAX_ERROR
;; 
;;         INX H
;;         MOV A,M
;;         CPI 'I'
;;         JNZ SYNTAX_ERROR
;; 
;;         INX H
;;         MOV A,M
;;         CPI 'N'
;;         JNZ SYNTAX_ERROR
;; 
;;         INX H
;;         MOV A,M
;;         CPI 'T'
;;         JNZ SYNTAX_ERROR
;; 
;;         INX H
;;         MOV A,M
;;         CPI ' '
;;         JNZ SYNTAX_ERROR
;; 
;;         INX H
;;         JMP PRINT_VALUE
;; 
;; ; ------------------------------------------------------------
;; ; ? shortcut
;; ; ------------------------------------------------------------
;; 
;; CHECK_SHORT_PRINT:
;;         CPI '?'
;;         JNZ CHECK_LET
;; 
;;         INX H
;;         MOV A,M
;;         CPI ' '
;;         JNZ SYNTAX_ERROR
;; 
;;         INX H
;;         MOV A,M
;;         CPI '"'
;;         JNZ SYNTAX_ERROR
;; 
;;         JMP PRINT_STRING
;; 
;; ; ------------------------------------------------------------
;; ; PRINT value
;; ; ------------------------------------------------------------
;; 
;; PRINT_VALUE:
;;         MOV A,M
;;         CPI '"'
;;         JZ PRINT_STRING
;; 
;;         ; Variable A-Z
;; 
;;         SUI 'A'
;;         CPI 26
;;         JNC SYNTAX_ERROR
;; 
;;         MOV E,A
;;         MVI D,0
;; 
;;         ; End of command?
;; 
;;         INX H
;;         MOV A,M
;;         ORA A
;;         JNZ SYNTAX_ERROR
;; 
;;         ; Load variable
;; 
;;         LXI H,VARS
;;         DAD D
;; 
;;         MOV A,M
;;         CALL PRINT_DECIMAL
;; 
;;         CALL PRINT_CRLF
;; 
;;         JMP MAIN
;; 
;; ; ------------------------------------------------------------
;; ; PRINT "STRING"
;; ; ------------------------------------------------------------
;; 
;; PRINT_STRING:
;;         INX H                   ; skip opening quote
;; 
;; PRINT_STRING_LOOP:
;;         MOV A,M
;; 
;;         ORA A
;;         JZ SYNTAX_ERROR         ; unterminated string
;; 
;;         CPI '"'
;;         JZ PRINT_STRING_DONE
;; 
;;         CALL PUTCHAR
;; 
;;         INX H
;;         JMP PRINT_STRING_LOOP
;; 
;; PRINT_STRING_DONE:
;;         INX H                   ; skip closing quote
;; 
;;         MOV A,M
;;         ORA A
;;         JNZ SYNTAX_ERROR        ; junk after closing quote
;; 
;;         CALL PRINT_CRLF
;;         JMP MAIN
;; 
;; ; ------------------------------------------------------------
;; ; LET A=7
;; ; ------------------------------------------------------------
;; 
;; CHECK_LET:
;;         LXI H,LINEBUF
;; 
;;         MOV A,M
;;         CPI 'L'
;;         JNZ SYNTAX_ERROR
;; 
;;         INX H
;;         MOV A,M
;;         CPI 'E'
;;         JNZ SYNTAX_ERROR
;; 
;;         INX H
;;         MOV A,M
;;         CPI 'T'
;;         JNZ SYNTAX_ERROR
;; 
;;         INX H
;;         MOV A,M
;;         CPI ' '
;;         JNZ SYNTAX_ERROR
;; 
;;         INX H
;; 
;;         ; Variable name
;; 
;;         MOV A,M
;;         SUI 'A'
;;         CPI 26
;;         JNC SYNTAX_ERROR
;; 
;;         MOV E,A
;;         MVI D,0
;; 
;;         INX H
;; 
;;         ; '='
;; 
;;         MOV A,M
;;         CPI '='
;;         JNZ SYNTAX_ERROR
;; 
;;         INX H
;; 
;;         ; One decimal digit
;; 
;;         MOV A,M
;;         CPI '0'
;;         JC SYNTAX_ERROR
;; 
;;         CPI 3AH
;;         JNC SYNTAX_ERROR
;; 
;;         SUI '0'
;;         MOV B,A
;; 
;;         INX H
;; 
;;         ; End of command
;; 
;;         MOV A,M
;;         ORA A
;;         JNZ SYNTAX_ERROR
;; 
;;         ; Store variable
;; 
;;         LXI H,VARS
;;         DAD D
;;         MOV M,B
;; 
;;         LXI H,OK_TEXT
;;         CALL PUTS
;; 
;;         JMP MAIN
;; 
;; ; ------------------------------------------------------------
;; ; Syntax error
;; ; ------------------------------------------------------------
;; 
;; SYNTAX_ERROR:
;;         LXI H,ERROR_TEXT
;;         CALL PUTS
;; 
;;         LXI H,LINEBUF
;;         CALL PUTS
;; 
;;         CALL PRINT_CRLF
;; 
;;         JMP MAIN
;; 
;; ; ============================================================
;; ; UART
;; ; ============================================================
;; 
;; GETCHAR:
;; WAIT_RX:
;;         IN 50H
;;         ANI 01H
;;         JZ WAIT_RX
;; 
;;         IN 51H
;;         RET
;; 
;; PUTCHAR:
;;         OUT 51H
;;         RET
;; 
;; PUTS:
;; PUTS_LOOP:
;;         MOV A,M
;;         ORA A
;;         RZ
;; 
;;         CALL PUTCHAR
;; 
;;         INX H
;;         JMP PUTS_LOOP
;; 
;; ; ============================================================
;; ; INPUT
;; ; ============================================================
;; 
;; READ_LINE:
;;         LXI H,LINEBUF
;;         MVI B,BUFSZ
;; 
;; READ_LOOP:
;;         CALL GETCHAR
;; 
;;         CPI 0DH
;;         JZ READ_DONE
;; 
;;         CPI 08H
;;         JZ READ_BACKSPACE
;; 
;;         CPI 7FH
;;         JZ READ_BACKSPACE
;; 
;;         ; Ignore non-printable characters
;; 
;;         CPI 20H
;;         JC READ_LOOP
;; 
;;         ; ----------------------------------------
;;         ; Convert lowercase to uppercase!
;;         ; This fixes the ADM-3A terminal issue.
;;         ; ----------------------------------------
;;         CPI 'a'
;;         JC CHECK_BUFFER
;;         CPI 'z'+1
;;         JNC CHECK_BUFFER
;;         SUI 20H
;; 
;; CHECK_BUFFER:
;;         ; Buffer full?
;; 
;;         MOV C,A
;;         MOV A,B
;;         ORA A
;;         JZ READ_LOOP
;; 
;;         MOV A,C
;;         MOV M,A
;; 
;;         INX H
;;         DCR B
;; 
;;         CALL PUTCHAR
;; 
;;         JMP READ_LOOP
;; 
;; READ_BACKSPACE:
;;         ; Are we at start of buffer?
;; 
;;         LXI D,LINEBUF
;; 
;;         MOV A,H
;;         CMP D
;;         JNZ BACKSPACE_VALID
;; 
;;         MOV A,L
;;         CMP E
;;         JZ READ_LOOP            ; already at LINEBUF
;; 
;; BACKSPACE_VALID:
;;         DCX H
;;         INR B
;; 
;;         MVI A,08H
;;         CALL PUTCHAR
;; 
;;         MVI A,' '
;;         CALL PUTCHAR
;; 
;;         MVI A,08H
;;         CALL PUTCHAR
;; 
;;         JMP READ_LOOP
;; 
;; READ_DONE:
;;         MVI M,0
;; 
;;         CALL PRINT_CRLF
;; 
;;         RET
;; 
;; ; ============================================================
;; ; OUTPUT HELPERS
;; ; ============================================================
;; 
;; PRINT_CRLF:
;;         MVI A,0DH
;;         CALL PUTCHAR
;; 
;;         MVI A,0AH
;;         CALL PUTCHAR
;; 
;;         RET
;; 
;; ; ------------------------------------------------------------
;; ; Print unsigned byte in A as decimal (0..255)
;; ; ------------------------------------------------------------
;; 
;; PRINT_DECIMAL:
;;         MVI B,0
;; 
;; DEC_HUNDREDS:
;;         CPI 100
;;         JC DEC_TENS
;; 
;;         SUI 100
;;         INR B
;;         JMP DEC_HUNDREDS
;; 
;; DEC_TENS:
;;         MVI C,0
;; 
;; DEC_TENS_LOOP:
;;         CPI 10
;;         JC DEC_UNITS
;; 
;;         SUI 10
;;         INR C
;;         JMP DEC_TENS_LOOP
;; 
;; DEC_UNITS:
;;         MOV D,A
;; 
;;         ; Hundreds
;; 
;;         MOV A,B
;;         ORA A
;;         JZ DEC_CHECK_TENS
;; 
;;         ADI '0'
;;         CALL PUTCHAR
;; 
;; DEC_CHECK_TENS:
;;         MOV A,B
;;         ORA A
;;         JNZ DEC_PRINT_TENS
;; 
;;         MOV A,C
;;         ORA A
;;         JZ DEC_PRINT_UNITS
;; 
;; DEC_PRINT_TENS:
;;         MOV A,C
;;         ADI '0'
;;         CALL PUTCHAR
;; 
;; DEC_PRINT_UNITS:
;;         MOV A,D
;;         ADI '0'
;;         CALL PUTCHAR
;; 
;;         RET
;; 
;; ; ============================================================
;; ; INITIALIZATION
;; ; ============================================================
;; 
;; INIT_VARS:
;;         LXI H,VARS
;;         MVI B,26
;;         XRA A
;; 
;; INIT_VARS_LOOP:
;;         MOV M,A
;;         INX H
;;         DCR B
;;         JNZ INIT_VARS_LOOP
;; 
;;         RET
;; 
;; ; ============================================================
;; ; ROM STRINGS
;; ; ============================================================
;; 
;; BANNER:
;;         DB 0DH,0AH
;;         DB '8080 HOME COMPUTER',0DH,0AH
;;         DB 'ROM BASIC 0.1',0DH,0AH
;;         DB 'COPYRIGHT 2026',0DH,0AH
;;         DB 'TYPE HELP FOR HELP',0DH,0AH
;;         DB 0
;; 
;; PROMPT:
;;         DB 'READY> ',0
;; 
;; HELP_TEXT:
;;         DB 0DH,0AH
;;         DB 'SUPPORTED COMMANDS:',0DH,0AH
;;         DB 'PRINT "TEXT"',0DH,0AH
;;         DB 'PRINT A',0DH,0AH
;;         DB 'LET A=7',0DH,0AH
;;         DB '? "TEXT"',0DH,0AH
;;         DB 'CLS',0DH,0AH
;;         DB 'HELP',0DH,0AH
;;         DB 'LIST',0DH,0AH
;;         DB 0
;; 
;; OK_TEXT:
;;         DB 'OK',0DH,0AH,0
;; 
;; ERROR_TEXT:
;;         DB '?SYNTAX ERROR',0DH,0AH,0
;; 
;;         END


;; ; ============================================================
;; ; 8080 HOME COMPUTER
;; ; ROM BASIC 0.1
;; ;
;; ; CPU:      Intel 8080
;; ; Assembler: ZASM
;; ;
;; ; UART:
;; ;   IN  50H - status, bit 0 = RX ready
;; ;   IN  51H - receive byte
;; ;   OUT 51H - transmit byte
;; ;
;; ; Memory:
;; ;   0000H-2FFFH ROM
;; ;   3000H-FFFFH RAM
;; ;
;; ; RAM:
;; ;   3100H - input buffer
;; ;   3200H - variables A-Z
;; ; ============================================================
;; 
;; .8080
;; 
;;         ORG 0000H
;; 
;; LINEBUF EQU 3100H
;; VARS    EQU 3200H
;; 
;; BUFSZ   EQU 120
;; 
;; ; ------------------------------------------------------------
;; ; Entry point
;; ; ------------------------------------------------------------
;; 
;; START:
;;         LXI SP,3FFFH
;; 
;;         CALL INIT_VARS
;; 
;;         LXI H,BANNER
;;         CALL PUTS
;; 
;; MAIN:
;;         LXI H,PROMPT
;;         CALL PUTS
;; 
;;         CALL READ_LINE
;; 
;;         LXI H,LINEBUF
;;         MOV A,M
;;         ORA A
;;         JZ MAIN
;; 
;; ; ------------------------------------------------------------
;; ; CLS
;; ; ------------------------------------------------------------
;; 
;; CHECK_CLS:
;;         LXI H,LINEBUF
;; 
;;         MOV A,M
;;         CPI 'C'
;;         JNZ CHECK_HELP
;; 
;;         INX H
;;         MOV A,M
;;         CPI 'L'
;;         JNZ CHECK_HELP
;; 
;;         INX H
;;         MOV A,M
;;         CPI 'S'
;;         JNZ CHECK_HELP
;; 
;;         INX H
;;         MOV A,M
;;         ORA A
;;         JNZ CHECK_HELP
;; 
;;         ; ANSI: ESC [ 2 J   ESC [ H
;;         MVI A,1BH
;;         CALL PUTCHAR
;;         MVI A,'['
;;         CALL PUTCHAR
;;         MVI A,'2'
;;         CALL PUTCHAR
;;         MVI A,'J'
;;         CALL PUTCHAR
;; 
;;         MVI A,1BH
;;         CALL PUTCHAR
;;         MVI A,'['
;;         CALL PUTCHAR
;;         MVI A,'H'
;;         CALL PUTCHAR
;; 
;;         JMP MAIN
;; 
;; ; ------------------------------------------------------------
;; ; HELP
;; ; ------------------------------------------------------------
;; 
;; CHECK_HELP:
;;         LXI H,LINEBUF
;; 
;;         MOV A,M
;;         CPI 'H'
;;         JNZ CHECK_PRINT
;; 
;;         INX H
;;         MOV A,M
;;         CPI 'E'
;;         JNZ CHECK_PRINT
;; 
;;         INX H
;;         MOV A,M
;;         CPI 'L'
;;         JNZ CHECK_PRINT
;; 
;;         INX H
;;         MOV A,M
;;         CPI 'P'
;;         JNZ CHECK_PRINT
;; 
;;         INX H
;;         MOV A,M
;;         ORA A
;;         JNZ CHECK_PRINT
;; 
;;         LXI H,HELP_TEXT
;;         CALL PUTS
;; 
;;         JMP MAIN
;; 
;; ; ------------------------------------------------------------
;; ; PRINT
;; ; ------------------------------------------------------------
;; 
;; CHECK_PRINT:
;;         LXI H,LINEBUF
;; 
;;         MOV A,M
;;         CPI 'P'
;;         JNZ CHECK_SHORT_PRINT
;; 
;;         INX H
;;         MOV A,M
;;         CPI 'R'
;;         JNZ SYNTAX_ERROR
;; 
;;         INX H
;;         MOV A,M
;;         CPI 'I'
;;         JNZ SYNTAX_ERROR
;; 
;;         INX H
;;         MOV A,M
;;         CPI 'N'
;;         JNZ SYNTAX_ERROR
;; 
;;         INX H
;;         MOV A,M
;;         CPI 'T'
;;         JNZ SYNTAX_ERROR
;; 
;;         INX H
;;         MOV A,M
;;         CPI ' '
;;         JNZ SYNTAX_ERROR
;; 
;;         INX H
;;         JMP PRINT_VALUE
;; 
;; ; ------------------------------------------------------------
;; ; ? shortcut
;; ; ------------------------------------------------------------
;; 
;; CHECK_SHORT_PRINT:
;;         CPI '?'
;;         JNZ CHECK_LET
;; 
;;         INX H
;;         MOV A,M
;;         CPI ' '
;;         JNZ SYNTAX_ERROR
;; 
;;         INX H
;;         MOV A,M
;;         CPI '"'
;;         JNZ SYNTAX_ERROR
;; 
;;         JMP PRINT_STRING
;; 
;; ; ------------------------------------------------------------
;; ; PRINT value
;; ; ------------------------------------------------------------
;; 
;; PRINT_VALUE:
;;         MOV A,M
;;         CPI '"'
;;         JZ PRINT_STRING
;; 
;;         ; Variable A-Z
;; 
;;         SUI 'A'
;;         CPI 26
;;         JNC SYNTAX_ERROR
;; 
;;         MOV E,A
;;         MVI D,0
;; 
;;         ; End of command?
;; 
;;         INX H
;;         MOV A,M
;;         ORA A
;;         JNZ SYNTAX_ERROR
;; 
;;         ; Load variable
;; 
;;         LXI H,VARS
;;         DAD D
;; 
;;         MOV A,M
;;         CALL PRINT_DECIMAL
;; 
;;         CALL PRINT_CRLF
;; 
;;         JMP MAIN
;; 
;; ; ------------------------------------------------------------
;; ; PRINT "STRING"
;; ; ------------------------------------------------------------
;; 
;; PRINT_STRING:
;;         INX H                   ; skip opening quote
;; 
;; PRINT_STRING_LOOP:
;;         MOV A,M
;; 
;;         ORA A
;;         JZ SYNTAX_ERROR         ; unterminated string
;; 
;;         CPI '"'
;;         JZ PRINT_STRING_DONE
;; 
;;         CALL PUTCHAR
;; 
;;         INX H
;;         JMP PRINT_STRING_LOOP
;; 
;; PRINT_STRING_DONE:
;;         INX H                   ; skip closing quote
;; 
;;         MOV A,M
;;         ORA A
;;         JNZ SYNTAX_ERROR        ; junk after closing quote
;; 
;;         CALL PRINT_CRLF
;;         JMP MAIN
;; 
;; ; ------------------------------------------------------------
;; ; LET A=7
;; ; ------------------------------------------------------------
;; 
;; CHECK_LET:
;;         LXI H,LINEBUF
;; 
;;         MOV A,M
;;         CPI 'L'
;;         JNZ SYNTAX_ERROR
;; 
;;         INX H
;;         MOV A,M
;;         CPI 'E'
;;         JNZ SYNTAX_ERROR
;; 
;;         INX H
;;         MOV A,M
;;         CPI 'T'
;;         JNZ SYNTAX_ERROR
;; 
;;         INX H
;;         MOV A,M
;;         CPI ' '
;;         JNZ SYNTAX_ERROR
;; 
;;         INX H
;; 
;;         ; Variable name
;; 
;;         MOV A,M
;;         SUI 'A'
;;         CPI 26
;;         JNC SYNTAX_ERROR
;; 
;;         MOV E,A
;;         MVI D,0
;; 
;;         INX H
;; 
;;         ; '='
;; 
;;         MOV A,M
;;         CPI '='
;;         JNZ SYNTAX_ERROR
;; 
;;         INX H
;; 
;;         ; One decimal digit
;; 
;;         MOV A,M
;;         CPI '0'
;;         JC SYNTAX_ERROR
;; 
;;         CPI 3AH
;;         JNC SYNTAX_ERROR
;; 
;;         SUI '0'
;;         MOV B,A
;; 
;;         INX H
;; 
;;         ; End of command
;; 
;;         MOV A,M
;;         ORA A
;;         JNZ SYNTAX_ERROR
;; 
;;         ; Store variable
;; 
;;         LXI H,VARS
;;         DAD D
;;         MOV M,B
;; 
;;         LXI H,OK_TEXT
;;         CALL PUTS
;; 
;;         JMP MAIN
;; 
;; ; ------------------------------------------------------------
;; ; Syntax error
;; ; ------------------------------------------------------------
;; 
;; SYNTAX_ERROR:
;;         LXI H,ERROR_TEXT
;;         CALL PUTS
;; 
;;         LXI H,LINEBUF
;;         CALL PUTS
;; 
;;         CALL PRINT_CRLF
;; 
;;         JMP MAIN
;; 
;; ; ============================================================
;; ; UART
;; ; ============================================================
;; 
;; ; ------------------------------------------------------------
;; ; GETCHAR - Returns byte in A
;; ; ------------------------------------------------------------
;; 
;; GETCHAR:
;; WAIT_RX:
;;         IN 50H
;;         ANI 01H
;;         JZ WAIT_RX
;; 
;;         IN 51H
;;         RET
;; 
;; ; ------------------------------------------------------------
;; ; PUTCHAR - Sends A through UART
;; ; ------------------------------------------------------------
;; 
;; PUTCHAR:
;;         OUT 51H
;;         RET
;; 
;; ; ------------------------------------------------------------
;; ; PUTS - HL -> zero-terminated string
;; ; ------------------------------------------------------------
;; 
;; PUTS:
;; PUTS_LOOP:
;;         MOV A,M
;;         ORA A
;;         RZ
;; 
;;         CALL PUTCHAR
;; 
;;         INX H
;;         JMP PUTS_LOOP
;; 
;; ; ============================================================
;; ; INPUT
;; ; ============================================================
;; 
;; READ_LINE:
;;         LXI H,LINEBUF
;;         MVI B,BUFSZ
;; 
;; READ_LOOP:
;;         CALL GETCHAR
;; 
;;         CPI 0DH
;;         JZ READ_DONE
;; 
;;         CPI 08H
;;         JZ READ_BACKSPACE
;; 
;;         CPI 7FH
;;         JZ READ_BACKSPACE
;; 
;;         ; Ignore non-printable characters
;; 
;;         CPI 20H
;;         JC READ_LOOP
;; 
;;         ; Buffer full?
;; 
;;         MOV C,A
;;         MOV A,B
;;         ORA A
;;         JZ READ_LOOP
;; 
;;         MOV A,C
;;         MOV M,A
;; 
;;         INX H
;;         DCR B
;; 
;;         CALL PUTCHAR
;; 
;;         JMP READ_LOOP
;; 
;; READ_BACKSPACE:
;;         ; Are we at start of buffer?
;; 
;;         LXI D,LINEBUF
;; 
;;         MOV A,H
;;         CMP D
;;         JNZ BACKSPACE_VALID
;; 
;;         MOV A,L
;;         CMP E
;;         JZ READ_LOOP            ; already at LINEBUF
;; 
;; BACKSPACE_VALID:
;;         DCX H
;;         INR B
;; 
;;         MVI A,08H
;;         CALL PUTCHAR
;; 
;;         MVI A,' '
;;         CALL PUTCHAR
;; 
;;         MVI A,08H
;;         CALL PUTCHAR
;; 
;;         JMP READ_LOOP
;; 
;; READ_DONE:
;;         MVI M,0
;; 
;;         CALL PRINT_CRLF
;; 
;;         RET
;; 
;; ; ============================================================
;; ; OUTPUT HELPERS
;; ; ============================================================
;; 
;; PRINT_CRLF:
;;         MVI A,0DH
;;         CALL PUTCHAR
;; 
;;         MVI A,0AH
;;         CALL PUTCHAR
;; 
;;         RET
;; 
;; ; ------------------------------------------------------------
;; ; Print unsigned byte in A as decimal (0..255)
;; ; ------------------------------------------------------------
;; 
;; PRINT_DECIMAL:
;;         MVI B,0
;; 
;; DEC_HUNDREDS:
;;         CPI 100
;;         JC DEC_TENS
;; 
;;         SUI 100
;;         INR B
;;         JMP DEC_HUNDREDS
;; 
;; DEC_TENS:
;;         MVI C,0
;; 
;; DEC_TENS_LOOP:
;;         CPI 10
;;         JC DEC_UNITS
;; 
;;         SUI 10
;;         INR C
;;         JMP DEC_TENS_LOOP
;; 
;; DEC_UNITS:
;;         MOV D,A
;; 
;;         ; Hundreds
;; 
;;         MOV A,B
;;         ORA A
;;         JZ DEC_CHECK_TENS
;; 
;;         ADI '0'
;;         CALL PUTCHAR
;; 
;; DEC_CHECK_TENS:
;;         MOV A,B
;;         ORA A
;;         JNZ DEC_PRINT_TENS
;; 
;;         MOV A,C
;;         ORA A
;;         JZ DEC_PRINT_UNITS
;; 
;; DEC_PRINT_TENS:
;;         MOV A,C
;;         ADI '0'
;;         CALL PUTCHAR
;; 
;; DEC_PRINT_UNITS:
;;         MOV A,D
;;         ADI '0'
;;         CALL PUTCHAR
;; 
;;         RET
;; 
;; ; ============================================================
;; ; INITIALIZATION
;; ; ============================================================
;; 
;; INIT_VARS:
;;         LXI H,VARS
;;         MVI B,26
;;         XRA A
;; 
;; INIT_VARS_LOOP:
;;         MOV M,A
;;         INX H
;;         DCR B
;;         JNZ INIT_VARS_LOOP
;; 
;;         RET
;; 
;; ; ============================================================
;; ; ROM STRINGS
;; ; ============================================================
;; 
;; BANNER:
;;         DB 0DH,0AH
;;         DB '8080 HOME COMPUTER',0DH,0AH
;;         DB 'ROM BASIC 0.1',0DH,0AH
;;         DB 'COPYRIGHT 2026',0DH,0AH
;;         DB 'TYPE HELP FOR HELP',0DH,0AH
;;         DB 0
;; 
;; PROMPT:
;;         DB 'READY> ',0
;; 
;; HELP_TEXT:
;;         DB 0DH,0AH
;;         DB 'SUPPORTED COMMANDS:',0DH,0AH
;;         DB 'PRINT "TEXT"',0DH,0AH
;;         DB 'PRINT A',0DH,0AH
;;         DB 'LET A=7',0DH,0AH
;;         DB '? "TEXT"',0DH,0AH
;;         DB 'CLS',0DH,0AH
;;         DB 'HELP',0DH,0AH
;;         DB 0
;; 
;; OK_TEXT:
;;         DB 'OK',0DH,0AH,0
;; 
;; ERROR_TEXT:
;;         DB '?SYNTAX ERROR',0DH,0AH,0
;; 
;;         END







;; ; ============================================================
;; ; 8080 HOME COMPUTER
;; ; ROM BASIC 0.1
;; ;
;; ; CPU:      Intel 8080
;; ; Assembler: ZASM
;; ;
;; ; UART:
;; ;   IN  50H - status, bit 0 = RX ready
;; ;   IN  51H - receive byte
;; ;   OUT 51H - transmit byte
;; ;
;; ; Memory:
;; ;   0000H-2FFFH ROM
;; ;   3000H-FFFFH RAM
;; ;
;; ; RAM:
;; ;   3100H - input buffer
;; ;   3200H - variables A-Z
;; ; ============================================================
;; 
;; .8080
;; 
;;         ORG 0000H
;; 
;; LINEBUF EQU 3100H
;; VARS    EQU 3200H
;; 
;; ; ------------------------------------------------------------
;; ; Entry point
;; ; ------------------------------------------------------------
;; 
;; START:
;;         LXI SP,3FFFH
;; 
;;         CALL INIT_VARS
;; 
;;         LXI H,BANNER
;;         CALL PUTS
;; 
;; MAIN:
;;         LXI H,PROMPT
;;         CALL PUTS
;; 
;;         CALL READ_LINE
;; 
;;         LXI H,LINEBUF
;;         MOV A,M
;;         ORA A
;;         JZ MAIN
;; 
;; ; ------------------------------------------------------------
;; ; CLS
;; ; ------------------------------------------------------------
;; 
;; CHECK_CLS:
;;         LXI H,LINEBUF
;; 
;;         MOV A,M
;;         CPI 'C'
;;         JNZ CHECK_HELP
;; 
;;         INX H
;;         MOV A,M
;;         CPI 'L'
;;         JNZ CHECK_HELP
;; 
;;         INX H
;;         MOV A,M
;;         CPI 'S'
;;         JNZ CHECK_HELP
;; 
;;         INX H
;;         MOV A,M
;;         ORA A
;;         JNZ CHECK_HELP
;; 
;;         MVI A,1BH
;;         CALL PUTCHAR
;; 
;;         MVI A,'E'
;;         CALL PUTCHAR
;; 
;;         JMP MAIN
;; 
;; ; ------------------------------------------------------------
;; ; HELP
;; ; ------------------------------------------------------------
;; 
;; CHECK_HELP:
;;         LXI H,LINEBUF
;; 
;;         MOV A,M
;;         CPI 'H'
;;         JNZ CHECK_PRINT
;; 
;;         INX H
;;         MOV A,M
;;         CPI 'E'
;;         JNZ CHECK_PRINT
;; 
;;         INX H
;;         MOV A,M
;;         CPI 'L'
;;         JNZ CHECK_PRINT
;; 
;;         INX H
;;         MOV A,M
;;         CPI 'P'
;;         JNZ CHECK_PRINT
;; 
;;         INX H
;;         MOV A,M
;;         ORA A
;;         JNZ CHECK_PRINT
;; 
;;         LXI H,HELP_TEXT
;;         CALL PUTS
;; 
;;         JMP MAIN
;; 
;; ; ------------------------------------------------------------
;; ; PRINT
;; ; ------------------------------------------------------------
;; 
;; CHECK_PRINT:
;;         LXI H,LINEBUF
;; 
;;         MOV A,M
;;         CPI 'P'
;;         JNZ CHECK_SHORT_PRINT
;; 
;;         INX H
;;         MOV A,M
;;         CPI 'R'
;;         JNZ SYNTAX_ERROR
;; 
;;         INX H
;;         MOV A,M
;;         CPI 'I'
;;         JNZ SYNTAX_ERROR
;; 
;;         INX H
;;         MOV A,M
;;         CPI 'N'
;;         JNZ SYNTAX_ERROR
;; 
;;         INX H
;;         MOV A,M
;;         CPI 'T'
;;         JNZ SYNTAX_ERROR
;; 
;;         INX H
;;         MOV A,M
;;         CPI ' '
;;         JNZ SYNTAX_ERROR
;; 
;;         INX H
;;         JMP PRINT_VALUE
;; 
;; ; ------------------------------------------------------------
;; ; ? shortcut
;; ; ------------------------------------------------------------
;; 
;; ;; CHECK_SHORT_PRINT:
;; ;;         CPI '?'
;; ;;         JNZ CHECK_LET
;; ;; 
;; ;;         INX H
;; ;; 
;; ;;         MOV A,M
;; ;;         CPI ' '
;; ;;         JNZ SYNTAX_ERROR
;; ;; 
;; ;;         INX H
;; ;;         JMP PRINT_STRING
;; CHECK_SHORT_PRINT:
;;         CPI '?'
;;         JNZ CHECK_LET
;; 
;;         INX H
;;         MOV A,M
;;         CPI ' '
;;         JNZ SYNTAX_ERROR
;; 
;;         INX H
;;         MOV A,M
;;         CPI '"'
;;         JNZ SYNTAX_ERROR
;; 
;;         JMP PRINT_STRING
;; 
;; ; ------------------------------------------------------------
;; ; PRINT value
;; ; ------------------------------------------------------------
;; 
;; PRINT_VALUE:
;;         MOV A,M
;;         CPI '"'
;;         JZ PRINT_STRING
;; 
;;         ; Variable A-Z
;; 
;;         SUI 'A'
;;         CPI 26
;;         JNC SYNTAX_ERROR
;; 
;;         MOV E,A
;;         MVI D,0
;; 
;;         LXI H,VARS
;;         DAD D
;; 
;;         MOV A,M
;;         CALL PRINT_DECIMAL
;; 
;;         CALL PRINT_CRLF
;; 
;;         JMP MAIN
;; 
;; ; ------------------------------------------------------------
;; ; PRINT "STRING"
;; ; ------------------------------------------------------------
;; 
;; PRINT_STRING:
;;         INX H
;; 
;; PRINT_STRING_LOOP:
;;         MOV A,M
;; 
;;         ORA A
;;         JZ SYNTAX_ERROR
;; 
;;         CPI '"'
;;         JZ PRINT_STRING_DONE
;; 
;;         CALL PUTCHAR
;; 
;;         INX H
;;         JMP PRINT_STRING_LOOP
;; 
;; PRINT_STRING_DONE:
;;         CALL PRINT_CRLF
;;         JMP MAIN
;; 
;; ; ------------------------------------------------------------
;; ; LET A=7
;; ; ------------------------------------------------------------
;; 
;; CHECK_LET:
;;         LXI H,LINEBUF
;; 
;;         MOV A,M
;;         CPI 'L'
;;         JNZ SYNTAX_ERROR
;; 
;;         INX H
;;         MOV A,M
;;         CPI 'E'
;;         JNZ SYNTAX_ERROR
;; 
;;         INX H
;;         MOV A,M
;;         CPI 'T'
;;         JNZ SYNTAX_ERROR
;; 
;;         INX H
;;         MOV A,M
;;         CPI ' '
;;         JNZ SYNTAX_ERROR
;; 
;;         INX H
;; 
;;         ; Variable name
;; 
;;         MOV A,M
;;         SUI 'A'
;;         CPI 26
;;         JNC SYNTAX_ERROR
;; 
;;         MOV E,A
;;         MVI D,0
;; 
;;         INX H
;; 
;;         ; '='
;; 
;;         MOV A,M
;;         CPI '='
;;         JNZ SYNTAX_ERROR
;; 
;;         INX H
;; 
;;         ; One decimal digit
;; 
;;         MOV A,M
;;         CPI '0'
;;         JC SYNTAX_ERROR
;; 
;;         CPI '9'+1
;;         JNC SYNTAX_ERROR
;; 
;;         SUI '0'
;;         MOV B,A
;; 
;;         INX H
;; 
;;         ; End of command
;; 
;;         MOV A,M
;;         ORA A
;;         JNZ SYNTAX_ERROR
;; 
;;         ; Store variable
;; 
;;         LXI H,VARS
;;         DAD D
;;         MOV M,B
;; 
;;         LXI H,OK_TEXT
;;         CALL PUTS
;; 
;;         JMP MAIN
;; 
;; ; ------------------------------------------------------------
;; ; Unknown command
;; ; ------------------------------------------------------------
;; 
;; ;; SYNTAX_ERROR:
;; ;;         LXI H,ERROR_TEXT
;; ;;         CALL PUTS
;; ;; 
;; ;;         JMP MAIN
;; SYNTAX_ERROR:
;;         LXI H,ERROR_TEXT
;;         CALL PUTS
;; 
;;         LXI H,LINEBUF
;;         CALL PUTS
;; 
;;         JMP MAIN
;; 
;; ; ============================================================
;; ; UART
;; ; ============================================================
;; 
;; ; ------------------------------------------------------------
;; ; GETCHAR
;; ; Returns byte in A
;; ; ------------------------------------------------------------
;; 
;; GETCHAR:
;; WAIT_RX:
;;         IN 50H
;;         ANI 01H
;;         JZ WAIT_RX
;; 
;;         IN 51H
;;         RET
;; 
;; ; ------------------------------------------------------------
;; ; PUTCHAR
;; ; Sends A through UART
;; ; ------------------------------------------------------------
;; 
;; PUTCHAR:
;;         OUT 51H
;;         RET
;; 
;; ; ------------------------------------------------------------
;; ; PUTS
;; ; HL -> zero-terminated string
;; ; ------------------------------------------------------------
;; 
;; PUTS:
;; PUTS_LOOP:
;;         MOV A,M
;;         ORA A
;;         RZ
;; 
;;         CALL PUTCHAR
;; 
;;         INX H
;;         JMP PUTS_LOOP
;; 
;; ; ============================================================
;; ; INPUT
;; ; ============================================================
;; 
;; READ_LINE:
;;         LXI H,LINEBUF
;;         MVI B,120
;; 
;; READ_LOOP:
;;         CALL GETCHAR
;; 
;;         CPI 0DH
;;         JZ READ_DONE
;; 
;;         CPI 08H
;;         JZ READ_BACKSPACE
;; 
;;         CPI 7FH
;;         JZ READ_BACKSPACE
;; 
;;         ; Ignore non-printable characters
;; 
;;         CPI 20H
;;         JC READ_LOOP
;; 
;;         ; Buffer full?
;; 
;;         MOV C,A
;;         MOV A,B
;;         ORA A
;;         JZ READ_LOOP
;; 
;;         MOV A,C
;;         MOV M,A
;; 
;;         INX H
;;         DCR B
;; 
;;         CALL PUTCHAR
;; 
;;         JMP READ_LOOP
;; 
;; READ_BACKSPACE:
;;         MOV A,H
;;         CPI 31H
;;         JNZ BACKSPACE_VALID
;; 
;;         MOV A,L
;;         ORA A
;;         JZ READ_LOOP
;; 
;; BACKSPACE_VALID:
;;         DCX H
;;         INR B
;; 
;;         MVI A,08H
;;         CALL PUTCHAR
;; 
;;         MVI A,' '
;;         CALL PUTCHAR
;; 
;;         MVI A,08H
;;         CALL PUTCHAR
;; 
;;         JMP READ_LOOP
;; 
;; READ_DONE:
;;         MVI M,0
;; 
;;         CALL PRINT_CRLF
;; 
;;         RET
;; 
;; ; ============================================================
;; ; OUTPUT HELPERS
;; ; ============================================================
;; 
;; PRINT_CRLF:
;;         MVI A,0DH
;;         CALL PUTCHAR
;; 
;;         MVI A,0AH
;;         CALL PUTCHAR
;; 
;;         RET
;; 
;; ; ------------------------------------------------------------
;; ; Print unsigned byte in A as decimal
;; ; ------------------------------------------------------------
;; 
;; PRINT_DECIMAL:
;;         MVI B,0
;; 
;; DEC_HUNDREDS:
;;         CPI 100
;;         JC DEC_TENS
;; 
;;         SUI 100
;;         INR B
;;         JMP DEC_HUNDREDS
;; 
;; DEC_TENS:
;;         MVI C,0
;; 
;; DEC_TENS_LOOP:
;;         CPI 10
;;         JC DEC_UNITS
;; 
;;         SUI 10
;;         INR C
;;         JMP DEC_TENS_LOOP
;; 
;; DEC_UNITS:
;;         MOV D,A
;; 
;;         ; Hundreds
;; 
;;         MOV A,B
;;         ORA A
;;         JZ DEC_CHECK_TENS
;; 
;;         ADI '0'
;;         CALL PUTCHAR
;; 
;; DEC_CHECK_TENS:
;;         MOV A,B
;;         ORA A
;;         JNZ DEC_PRINT_TENS
;; 
;;         MOV A,C
;;         ORA A
;;         JZ DEC_PRINT_UNITS
;; 
;; DEC_PRINT_TENS:
;;         MOV A,C
;;         ADI '0'
;;         CALL PUTCHAR
;; 
;; DEC_PRINT_UNITS:
;;         MOV A,D
;;         ADI '0'
;;         CALL PUTCHAR
;; 
;;         RET
;; 
;; ; ============================================================
;; ; INITIALIZATION
;; ; ============================================================
;; 
;; INIT_VARS:
;;         LXI H,VARS
;;         MVI B,26
;;         XRA A
;; 
;; INIT_VARS_LOOP:
;;         MOV M,A
;;         INX H
;;         DCR B
;;         JNZ INIT_VARS_LOOP
;; 
;;         RET
;; 
;; ; ============================================================
;; ; ROM STRINGS
;; ; ============================================================
;; 
;; BANNER:
;;         DB 0DH,0AH
;;         DB '8080 HOME COMPUTER',0DH,0AH
;;         DB 'ROM BASIC 0.1',0DH,0AH
;;         DB 'COPYRIGHT 2026',0DH,0AH
;;         DB 'TYPE HELP FOR HELP',0DH,0AH
;;         DB 0
;; 
;; PROMPT:
;;         DB 'READY> ',0
;; 
;; HELP_TEXT:
;;         DB 0DH,0AH
;;         DB 'SUPPORTED COMMANDS:',0DH,0AH
;;         DB 'PRINT "TEXT"',0DH,0AH
;;         DB 'PRINT A',0DH,0AH
;;         DB 'LET A=7',0DH,0AH
;;         DB '? "TEXT"',0DH,0AH
;;         DB 'CLS',0DH,0AH
;;         DB 'HELP',0DH,0AH
;;         DB 0
;; 
;; OK_TEXT:
;;         DB 'OK',0DH,0AH,0
;; 
;; ERROR_TEXT:
;;         DB '?SYNTAX ERROR',0DH,0AH,0
;; 
;; END
