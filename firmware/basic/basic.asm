

; ============================================================
; 8080 HOME COMPUTER
; ROM BASIC 0.2
; Intel 8080 / ZASM 4.5
; ============================================================

.8080
        ORG 0000H

LINEBUF  EQU 3100H
VARS     EQU 3200H
GOSUBST  EQU 3220H
MAXGOS   EQU 16

PROG     EQU 3300H
PROGEND  EQU 0E000H

PROGENDP EQU 3240H
CURPTR   EQU 3242H
NEXTREC  EQU 3244H
RETSP    EQU 3246H
LINENUM  EQU 3248H
TARGET   EQU 324AH
RUNFLAG  EQU 324CH
TEMP     EQU 324EH
LOADADDR EQU 3250H

; ------------------------------------------------------------
; START
; ------------------------------------------------------------

START:
        LXI SP,0EFFFH
        CALL INIT

        LXI H,BANNER
        CALL PUTS

READY:
        LXI H,OK_TEXT
        CALL PUTS

        CALL READ_LINE

        LXI H,LINEBUF
        MOV A,M
        ORA A
        JZ READY

        CALL PARSE_LINE
        JMP READY

; ------------------------------------------------------------
; INITIALIZATION
; ------------------------------------------------------------

INIT:
        LXI H,VARS
        MVI B,26
        XRA A

INIT_VARS:
        MOV M,A
        INX H
        DCR B
        JNZ INIT_VARS

        LXI H,PROG
        SHLD PROGENDP

        LXI H,GOSUBST
        SHLD RETSP

        RET

; ------------------------------------------------------------
; PARSE INPUT LINE
; ------------------------------------------------------------

PARSE_LINE:
        LXI H,LINEBUF

PARSE_SKIP:
        MOV A,M
        CPI ' '
        JNZ PARSE_FIRST
        INX H
        JMP PARSE_SKIP

PARSE_FIRST:
        MOV A,M
        ORA A
        RZ

        CPI '0'
        JC PARSE_COMMAND
        CPI '9'+1
        JNC PARSE_COMMAND

        CALL PARSE_NUMBER
        SHLD LINENUM
        XCHG

PARSE_SKIP_SPACE:
        MOV A,M
        CPI ' '
        JNZ STORE_LINE
        INX H
        JMP PARSE_SKIP_SPACE

STORE_LINE:
        MOV A,M
        ORA A
        JZ SYNTAX_ERROR

        SHLD TEMP

        LHLD PROGENDP
        XCHG

        LHLD LINENUM
        MOV A,L
        STAX D
        INX D
        MOV A,H
        STAX D
        INX D

        LHLD TEMP

STORE_COPY:
        MOV A,M
        STAX D
        INX H
        INX D
        ORA A
        JNZ STORE_COPY

        XCHG
        SHLD PROGENDP
        RET

; ------------------------------------------------------------
; PARSE DECIMAL NUMBER
;
; Input:  HL = first digit
; Output: HL = number
;         DE = pointer after digits
; ------------------------------------------------------------

PARSE_NUMBER:
        LXI D,0000H

PARSE_NUM_LOOP:
        MOV A,M
        CPI '0'
        JC PARSE_NUM_DONE
        CPI '9'+1
        JNC PARSE_NUM_DONE

        SUI '0'
        MOV C,A

        PUSH H
        XCHG

        DAD H
        PUSH H
        DAD H
        DAD H

        POP D
        DAD D

        MOV D,H
        MOV E,L

        POP H

        MOV A,E
        ADD C
        MOV E,A
        JNC PARSE_NUM_NEXT
        INR D

PARSE_NUM_NEXT:
        INX H
        JMP PARSE_NUM_LOOP

PARSE_NUM_DONE:
        XCHG
        RET

; ------------------------------------------------------------
; COMMAND DISPATCH
; ------------------------------------------------------------

PARSE_COMMAND:
        LXI H,LINEBUF
        MOV A,M

        CPI 'L'
        JZ DISPATCH_L

        CPI 'N'
        JZ CMD_NEW

        CPI 'R'
        JZ DISPATCH_R

        CPI 'G'
        JZ DISPATCH_G

        CPI 'P'
        JZ CMD_PRINT

        CPI 'E'
        JZ CMD_END

        CPI 'H'
        JZ CMD_HELP

        CPI 'C'
        JZ CMD_CLS

        JMP CMD_LET

DISPATCH_L:
        INX H
        MOV A,M
        CPI 'I'
        JZ CMD_LIST
        CPI 'E'
        JZ CMD_LET
        CPI 'O'
        JZ DISPATCH_LO
        JMP SYNTAX_ERROR

DISPATCH_LO:
        INX H
        MOV A,M
        CPI 'A'
        JNZ SYNTAX_ERROR
        INX H
        MOV A,M
        CPI 'D'
        JNZ SYNTAX_ERROR
        JMP CMD_LOAD

DISPATCH_R:
        INX H
        MOV A,M
        CPI 'U'
        JZ CMD_RUN
        CPI 'E'
        JZ CMD_RETURN
        JMP SYNTAX_ERROR

DISPATCH_G:
        INX H
        MOV A,M
        CPI 'O'
        JNZ SYNTAX_ERROR
        INX H
        MOV A,M
        CPI 'T'
        JZ CMD_GOTO
        CPI 'S'
        JZ CMD_GOSUB
        JMP SYNTAX_ERROR

; ------------------------------------------------------------
; LIST
; ------------------------------------------------------------

CMD_LIST:
        LXI H,PROG

LIST_LOOP:
        SHLD TEMP

        LHLD PROGENDP
        XCHG
        LHLD TEMP

        MOV A,H
        CMP D
        JNZ LIST_HAVE_RECORD
        MOV A,L
        CMP E
        RZ

LIST_HAVE_RECORD:
        MOV E,M
        INX H
        MOV D,M
        INX H

        PUSH H
        XCHG
        CALL PRINT_U16
        MVI A,' '
        CALL PUTCHAR
        POP H

LIST_TEXT:
        MOV A,M
        ORA A
        JZ LIST_NEXT
        CALL PUTCHAR
        INX H
        JMP LIST_TEXT

LIST_NEXT:
        CALL CRLF
        INX H
        JMP LIST_LOOP

; ------------------------------------------------------------
; NEW
; ------------------------------------------------------------

CMD_NEW:
        LXI H,PROG
        SHLD PROGENDP

        LXI H,NEW_TEXT
        CALL PUTS
        RET

; ------------------------------------------------------------
; RUN
; ------------------------------------------------------------

CMD_RUN:
        LXI H,PROG
        SHLD CURPTR

        LXI H,GOSUBST
        SHLD RETSP

        MVI A,1
        STA RUNFLAG

RUN_NEXT:
        LDA RUNFLAG
        ORA A
        RZ

        LHLD CURPTR
        XCHG
        LHLD PROGENDP

        MOV A,D
        CMP H
        JNZ RUN_HAVE_RECORD
        MOV A,E
        CMP L
        JZ RUN_DONE

RUN_HAVE_RECORD:
        XCHG
        INX H
        INX H

        SHLD TEMP

        MOV B,H
        MOV C,L

RUN_FIND_END:
        LDAX B
        INX B
        ORA A
        JNZ RUN_FIND_END

        MOV H,B
        MOV L,C
        SHLD NEXTREC

        LHLD TEMP
        LXI D,LINEBUF

RUN_COPY_TEXT:
        MOV A,M
        STAX D
        INX H
        INX D
        ORA A
        JNZ RUN_COPY_TEXT

        LHLD NEXTREC
        SHLD CURPTR

        CALL EXEC_STATEMENT
        JMP RUN_NEXT

RUN_DONE:
        XRA A
        STA RUNFLAG
        RET

; ------------------------------------------------------------
; GOTO
; ------------------------------------------------------------

CMD_GOTO:
        LXI H,LINEBUF
        LXI D,0005H
        DAD D
        CALL PARSE_NUMBER
        SHLD TARGET
        CALL FIND_LINE
        JNC LINE_NOT_FOUND
        SHLD CURPTR
        JMP RUN_NEXT

; ------------------------------------------------------------
; GOSUB
; ------------------------------------------------------------

CMD_GOSUB:
        LXI H,LINEBUF
        LXI D,0006H
        DAD D
        CALL PARSE_NUMBER
        SHLD TARGET

GOSUB_PUSH:
        LHLD CURPTR
        XCHG
        LHLD RETSP

        MOV M,E
        INX H
        MOV M,D
        INX H
        SHLD RETSP

        CALL FIND_LINE
        JNC LINE_NOT_FOUND
        SHLD CURPTR
        JMP RUN_NEXT

GOSUB_ERROR:
        LXI H,STACK_ERROR
        CALL PUTS
        RET

; ------------------------------------------------------------
; RETURN
; ------------------------------------------------------------

CMD_RETURN:
        LHLD RETSP
        LXI D,GOSUBST

        MOV A,H
        CMP D
        JNZ RETURN_POP
        MOV A,L
        ORA A
        JZ RETURN_ERROR

RETURN_POP:
        DCX H
        DCX H
        SHLD RETSP

        MOV E,M
        INX H
        MOV D,M
        XCHG
        SHLD CURPTR
        JMP RUN_NEXT

RETURN_ERROR:
        LXI H,RETURN_TEXT
        CALL PUTS
        RET

; ------------------------------------------------------------
; FIND LINE
; ------------------------------------------------------------

FIND_LINE:
        LXI H,PROG

FIND_LOOP:
        SHLD TEMP

        LHLD PROGENDP
        XCHG
        LHLD TEMP

        MOV A,H
        CMP D
        JNZ FIND_CHECK
        MOV A,L
        CMP E
        JZ FIND_FAIL

FIND_CHECK:
        LHLD TEMP

        MOV C,M
        INX H
        MOV B,M

        LHLD TARGET
        MOV A,C
        CMP L
        JNZ FIND_NEXT
        MOV A,B
        CMP H
        JZ FIND_FOUND

FIND_NEXT:
        LHLD TEMP
        INX H
        INX H

FIND_SKIP:
        MOV A,M
        INX H
        ORA A
        JNZ FIND_SKIP
        JMP FIND_LOOP

FIND_FOUND:
        LHLD TEMP
        STC
        RET

FIND_FAIL:
        ORA A
        RET

LINE_NOT_FOUND:
        LXI H,NOT_FOUND_TEXT
        CALL PUTS
        XRA A
        STA RUNFLAG
        RET

; ------------------------------------------------------------
; PRINT
; ------------------------------------------------------------

CMD_PRINT:
        LXI H,LINEBUF
        LXI D,0006H
        DAD D
        CALL PRINT_VALUE
        RET

PRINT_VALUE:
        MOV A,M
        CPI '"'
        JZ PRINT_STRING

        CPI 'A'
        JC SYNTAX_ERROR
        CPI 'Z'+1
        JNC SYNTAX_ERROR

        SUI 'A'
        MOV E,A
        MVI D,0
        LXI H,VARS
        DAD D
        MOV A,M
        CALL PRINT_DECIMAL
        CALL CRLF
        RET

PRINT_STRING:
        INX H

PRINT_STRING_LOOP:
        MOV A,M
        ORA A
        JZ SYNTAX_ERROR
        CPI '"'
        JZ PRINT_STRING_END
        CALL PUTCHAR
        INX H
        JMP PRINT_STRING_LOOP

PRINT_STRING_END:
        CALL CRLF
        RET

; ------------------------------------------------------------
; LET
; ------------------------------------------------------------

CMD_LET:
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
        INX H

        MOV A,M
        CPI 'A'
        JC SYNTAX_ERROR
        CPI 'Z'+1
        JNC SYNTAX_ERROR

        SUI 'A'
        MOV E,A
        MVI D,0

        INX H
        MOV A,M
        CPI '='
        JNZ SYNTAX_ERROR
        INX H

        MOV A,M
        SUI '0'
        CPI 10
        JNC SYNTAX_ERROR
        MOV B,A

        LXI H,VARS
        DAD D
        MOV M,B
        RET

; ------------------------------------------------------------
; EXECUTE STORED STATEMENT
; ------------------------------------------------------------

EXEC_STATEMENT:
        LXI H,LINEBUF
        MOV A,M

        CPI 'P'
        JZ EXEC_PRINT

        CPI 'L'
        JZ EXEC_LET

        CPI 'G'
        JZ EXEC_GOTO

        CPI 'E'
        JZ EXEC_END

        CPI 'R'
        JZ EXEC_RETURN

        RET

EXEC_PRINT:
        LXI H,LINEBUF
        LXI D,0006H
        DAD D
        CALL PRINT_VALUE
        RET

EXEC_LET:
        CALL CMD_LET
        RET

EXEC_GOTO:
        LXI H,LINEBUF
        LXI D,0005H
        DAD D
        CALL PARSE_NUMBER
        SHLD TARGET

        CALL FIND_LINE
        JNC LINE_NOT_FOUND
        SHLD CURPTR
        RET

EXEC_RETURN:
        CALL CMD_RETURN
        RET

EXEC_END:
        XRA A
        STA RUNFLAG
        RET

; ------------------------------------------------------------
; END
; ------------------------------------------------------------

CMD_END:
        XRA A
        STA RUNFLAG
        RET

; ------------------------------------------------------------
; HELP
; ------------------------------------------------------------

CMD_HELP:
        LXI H,HELP_TEXT
        CALL PUTS
        RET

; ------------------------------------------------------------
; CLS
; ------------------------------------------------------------

CMD_CLS:
        MVI A,1BH
        CALL PUTCHAR
        MVI A,'['
        CALL PUTCHAR
        MVI A,'2'
        CALL PUTCHAR
        MVI A,'J'
        CALL PUTCHAR
        RET

; ------------------------------------------------------------
; LOAD "FILE.BIN" [ADDRESS]
;
; Default address: 3000H
; Optional address: decimal
; ------------------------------------------------------------

CMD_LOAD:
        ; Default address = 3000H
        LXI H,3000H
        SHLD LOADADDR

        ; LINEBUF + 4 = character after LOAD
        LXI H,LINEBUF
        LXI D,0004H
        DAD D

LOAD_SKIP_SPACE:
        MOV A,M
        CPI ' '
        JNZ LOAD_CHECK_QUOTE
        INX H
        JMP LOAD_SKIP_SPACE

LOAD_CHECK_QUOTE:
        CPI '"'
        JNZ SYNTAX_ERROR
        INX H

        ; Send filename characters to port 61H
LOAD_FILENAME:
        MOV A,M
        CPI '"'
        JZ LOAD_FILENAME_END

        ORA A
        JZ SYNTAX_ERROR

        OUT 61H
        INX H
        JMP LOAD_FILENAME

LOAD_FILENAME_END:
        INX H

        ; Skip spaces after filename
LOAD_SKIP_ADDRESS:
        MOV A,M
        CPI ' '
        JNZ LOAD_CHECK_ADDRESS
        INX H
        JMP LOAD_SKIP_ADDRESS

LOAD_CHECK_ADDRESS:
        ORA A
        JZ LOAD_START

        ; Optional decimal address
        CPI '0'
        JC SYNTAX_ERROR
        CPI '9'+1
        JNC SYNTAX_ERROR

        CALL PARSE_NUMBER
        SHLD LOADADDR

        ; Reject trailing non-space characters
LOAD_CHECK_END:
        MOV A,M
        CPI ' '
        JZ LOAD_ADVANCE_END
        ORA A
        JNZ SYNTAX_ERROR
        JMP LOAD_START

LOAD_ADVANCE_END:
        INX H
        JMP LOAD_CHECK_END

LOAD_START:
        ; Address low byte
        LHLD LOADADDR
        MOV A,L
        OUT 62H

        ; Address high byte
        MOV A,H
        OUT 63H

        ; Execute loader command
        MVI A,1
        OUT 60H

        ; Check status
        IN 60H
        CPI 1
        JNZ LOAD_ERROR

        LXI H,LOAD_OK_TEXT
        CALL PUTS
        RET

LOAD_ERROR:
        LXI H,LOAD_ERROR_TEXT
        CALL PUTS
        RET

; ------------------------------------------------------------
; SYNTAX ERROR
; ------------------------------------------------------------

SYNTAX_ERROR:
        LXI H,ERROR_TEXT
        CALL PUTS
        RET

; ------------------------------------------------------------
; UART
; ------------------------------------------------------------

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

; ------------------------------------------------------------
; READ LINE
; ------------------------------------------------------------

READ_LINE:
        LXI H,LINEBUF
        MVI B,119

READ_LOOP:
        CALL GETCHAR

        CPI 0DH
        JZ READ_DONE

        CPI 08H
        JZ READ_BACKSPACE

        CPI 20H
        JC READ_LOOP

        CPI 'a'
        JC READ_STORE
        CPI 'z'+1
        JNC READ_STORE
        SUI 20H

READ_STORE:
        MOV M,A
        INX H
        DCR B
        CALL PUTCHAR
        MOV A,B
        ORA A
        JNZ READ_LOOP
        JMP READ_LOOP

READ_BACKSPACE:
        LXI D,LINEBUF
        MOV A,H
        CMP D
        JNZ BACKSPACE_OK
        MOV A,L
        CMP E
        JZ READ_LOOP

BACKSPACE_OK:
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
        CALL CRLF
        RET

; ------------------------------------------------------------
; PRINT UNSIGNED 16-BIT NUMBER
; ------------------------------------------------------------

PRINT_U16:
        XRA A
        STA TEMP

        LXI D,2710H
        MVI B,0
        CALL U16_DIV
        CALL U16_EMIT

        LXI D,03E8H
        MVI B,0
        CALL U16_DIV
        CALL U16_EMIT

        LXI D,0064H
        MVI B,0
        CALL U16_DIV
        CALL U16_EMIT

        LXI D,000AH
        MVI B,0
        CALL U16_DIV
        CALL U16_EMIT

        MOV A,L
        ADI '0'
        CALL PUTCHAR
        RET

U16_DIV:
        MOV A,L
        SUB E
        MOV C,A

        MOV A,H
        SBB D
        JC U16_DIV_DONE

        MOV H,A
        MOV L,C
        INR B
        JMP U16_DIV

U16_DIV_DONE:
        RET

U16_EMIT:
        MOV A,B
        ORA A
        JNZ U16_EMIT_NONZERO

        LDA TEMP
        ORA A
        RZ
        JMP U16_EMIT_DIGIT

U16_EMIT_NONZERO:
        MVI A,1
        STA TEMP

U16_EMIT_DIGIT:
        MOV A,B
        ADI '0'
        CALL PUTCHAR
        RET

; ------------------------------------------------------------
; PRINT BYTE AS DECIMAL
; ------------------------------------------------------------

PRINT_DECIMAL:
        MVI B,0

DEC100:
        CPI 100
        JC DEC10_START
        SUI 100
        INR B
        JMP DEC100

DEC10_START:
        MVI C,0

DEC10:
        CPI 10
        JC DECOUT
        SUI 10
        INR C
        JMP DEC10

DECOUT:
        MOV D,A

        MOV A,B
        ORA A
        JZ DECOUT_TENS
        ADI '0'
        CALL PUTCHAR

DECOUT_TENS:
        MOV A,C
        ADI '0'
        CALL PUTCHAR

        MOV A,D
        ADI '0'
        CALL PUTCHAR
        RET

; ------------------------------------------------------------
; CRLF
; ------------------------------------------------------------

CRLF:
        MVI A,0DH
        CALL PUTCHAR
        MVI A,0AH
        CALL PUTCHAR
        RET

; ------------------------------------------------------------
; STRINGS
; ------------------------------------------------------------

BANNER:
        DB 0DH,0AH
        DB '8080 BASIC 0.2',0DH,0AH
        DB 'ALTAIR STYLE',0DH,0AH,0

OK_TEXT:
        DB 'Ok',0DH,0AH,0

NEW_TEXT:
        DB 'NEW',0DH,0AH,0

ERROR_TEXT:
        DB '?SYNTAX ERROR',0DH,0AH,0

NOT_FOUND_TEXT:
        DB '?UNDEFINED LINE',0DH,0AH,0

RETURN_TEXT:
        DB '?RETURN WITHOUT GOSUB',0DH,0AH,0

STACK_ERROR:
        DB '?GOSUB STACK FULL',0DH,0AH,0

LOAD_OK_TEXT:
        DB 'LOAD OK',0DH,0AH,0

LOAD_ERROR_TEXT:
        DB '?LOAD ERROR',0DH,0AH,0

HELP_TEXT:
        DB 'LIST NEW RUN PRINT LET',0DH,0AH
        DB 'GOTO GOSUB RETURN END',0DH,0AH
        DB 'LOAD "FILE.BIN" [ADDRESS]',0DH,0AH,0

        END



;; ; ============================================================
;; ; 8080 HOME COMPUTER
;; ; ROM BASIC 0.2
;; ; Intel 8080 / ZASM 4.5
;; ; ============================================================
;; 
;; .8080
;;         ORG 0000H
;; 
;; LINEBUF EQU 3100H
;; VARS    EQU 3200H
;; GOSUBST EQU 3220H
;; MAXGOS  EQU 16
;; 
;; PROG    EQU 3300H
;; PROGEND EQU 0E000H
;; 
;; PROGENDP EQU 3240H
;; CURPTR   EQU 3242H
;; NEXTREC  EQU 3244H
;; RETSP    EQU 3246H
;; LINENUM  EQU 3248H
;; TARGET   EQU 324AH
;; RUNFLAG  EQU 324CH
;; TEMP     EQU 324EH
;; 
;; ; ------------------------------------------------------------
;; ; START
;; ; ------------------------------------------------------------
;; 
;; START:
;;         LXI SP,0EFFFH
;;         CALL INIT
;; 
;;         LXI H,BANNER
;;         CALL PUTS
;; 
;; READY:
;;         LXI H,OK_TEXT
;;         CALL PUTS
;; 
;;         CALL READ_LINE
;; 
;;         LXI H,LINEBUF
;;         MOV A,M
;;         ORA A
;;         JZ READY
;; 
;;         CALL PARSE_LINE
;;         JMP READY
;; 
;; ; ------------------------------------------------------------
;; ; INITIALIZATION
;; ; ------------------------------------------------------------
;; 
;; INIT:
;;         LXI H,VARS
;;         MVI B,26
;;         XRA A
;; 
;; INIT_VARS:
;;         MOV M,A
;;         INX H
;;         DCR B
;;         JNZ INIT_VARS
;; 
;;         LXI H,PROG
;;         SHLD PROGENDP
;; 
;;         LXI H,GOSUBST
;;         SHLD RETSP
;; 
;;         RET
;; 
;; ; ------------------------------------------------------------
;; ; PARSE INPUT LINE
;; ; ------------------------------------------------------------
;; 
;; 
;; ; ------------------------------------------------------------
;; ; PARSE INPUT LINE
;; ; ------------------------------------------------------------
;; 
;; PARSE_LINE:
;;         LXI H,LINEBUF
;; 
;; ; Skip leading spaces
;; PARSE_SKIP:
;;         MOV A,M
;;         CPI ' '
;;         JNZ PARSE_FIRST
;;         INX H
;;         JMP PARSE_SKIP
;; 
;; ; Check first character
;; PARSE_FIRST:
;;         MOV A,M
;;         ORA A
;;         RZ
;; 
;;         CPI '0'
;;         JC PARSE_COMMAND
;;         CPI '9'+1
;;         JNC PARSE_COMMAND
;; 
;; ; Parse line number
;;         CALL PARSE_NUMBER
;; 
;;         ; HL = line number
;;         ; DE = pointer after number
;;         SHLD LINENUM
;;         XCHG
;; 
;; ; Skip spaces after line number
;; PARSE_SKIP_SPACE:
;;         MOV A,M
;;         CPI ' '
;;         JNZ STORE_LINE
;;         INX H
;;         JMP PARSE_SKIP_SPACE
;; 
;; ; Store numbered line
;; STORE_LINE:
;;         MOV A,M
;;         ORA A
;;         JZ SYNTAX_ERROR
;; 
;;         ; Save source pointer
;;         SHLD TEMP
;; 
;;         ; DE = program end
;;         LHLD PROGENDP
;;         XCHG
;; 
;;         ; Write line number
;;         LHLD LINENUM
;;         MOV A,L
;;         STAX D
;;         INX D
;;         MOV A,H
;;         STAX D
;;         INX D
;; 
;;         ; Copy statement
;;         LHLD TEMP
;; 
;; STORE_COPY:
;;         MOV A,M
;;         STAX D
;;         INX H
;;         INX D
;;         ORA A
;;         JNZ STORE_COPY
;; 
;;         ; Update program end
;;         XCHG
;;         SHLD PROGENDP
;;         RET
;; 
;; ; ------------------------------------------------------------
;; ; PARSE DECIMAL NUMBER
;; ;
;; ; Input:  HL = first digit
;; ; Output: HL = number
;; ;         DE = pointer after digits
;; ;
;; ; Supports values 0..9999
;; ; ------------------------------------------------------------
;; 
;; PARSE_NUMBER:
;;         LXI D,0000H
;; 
;; PARSE_NUM_LOOP:
;;         MOV A,M
;;         CPI '0'
;;         JC PARSE_NUM_DONE
;;         CPI '9'+1
;;         JNC PARSE_NUM_DONE
;; 
;;         SUI '0'
;;         MOV C,A
;; 
;;         ; DE = DE * 10
;;         PUSH H
;;         XCHG
;; 
;;         ; HL = accumulator
;;         ; HL * 2
;;         DAD H
;;         PUSH H
;; 
;;         ; HL * 8
;;         DAD H
;;         DAD H
;; 
;;         ; HL = accumulator * 8 + accumulator * 2
;;         POP D
;;         DAD D
;; 
;;         ; DE = result
;;         MOV D,H
;;         MOV E,L
;; 
;;         ; Restore input pointer
;;         POP H
;; 
;;         ; Add digit
;;         MOV A,E
;;         ADD C
;;         MOV E,A
;;         JNC PARSE_NUM_NEXT
;;         INR D
;; 
;; PARSE_NUM_NEXT:
;;         INX H
;;         JMP PARSE_NUM_LOOP
;; 
;; PARSE_NUM_DONE:
;;         XCHG
;;         RET
;; 
;; ; ------------------------------------------------------------
;; ; COMMAND DISPATCH
;; ; ------------------------------------------------------------
;; 
;; PARSE_COMMAND:
;;         LXI H,LINEBUF
;;         MOV A,M
;; 
;;         CPI 'L'
;;         JZ DISPATCH_L
;; 
;;         CPI 'N'
;;         JZ CMD_NEW
;; 
;;         CPI 'R'
;;         JZ DISPATCH_R
;; 
;;         CPI 'G'
;;         JZ DISPATCH_G
;; 
;;         CPI 'P'
;;         JZ CMD_PRINT
;; 
;;         CPI 'E'
;;         JZ CMD_END
;; 
;;         CPI 'H'
;;         JZ CMD_HELP
;; 
;;         CPI 'C'
;;         JZ CMD_CLS
;; 
;;         JMP CMD_LET
;; 
;; ;; DISPATCH_L:
;; ;;         INX H
;; ;;         MOV A,M
;; ;;         CPI 'I'
;; ;;         JZ CMD_LIST
;; ;;         CPI 'E'
;; ;;         JZ CMD_LET
;; ;;         JMP SYNTAX_ERROR
;; 
;; DISPATCH_L:
;;         INX H
;;         MOV A,M
;;         CPI 'I'
;;         JZ CMD_LIST
;;         CPI 'E'
;;         JZ CMD_LET
;;         CPI 'O'
;;         JZ DISPATCH_LO
;;         JMP SYNTAX_ERROR
;; 
;; DISPATCH_LO:
;;         INX H
;;         MOV A,M
;;         CPI 'A'
;;         JNZ SYNTAX_ERROR
;;         INX H
;;         MOV A,M
;;         CPI 'D'
;;         JNZ SYNTAX_ERROR
;;         JMP CMD_LOAD
;; 
;; DISPATCH_R:
;;         INX H
;;         MOV A,M
;;         CPI 'U'
;;         JZ CMD_RUN
;;         CPI 'E'
;;         JZ CMD_RETURN
;;         JMP SYNTAX_ERROR
;; 
;; DISPATCH_G:
;;         INX H
;;         MOV A,M
;;         CPI 'O'
;;         JNZ SYNTAX_ERROR
;;         INX H
;;         MOV A,M
;;         CPI 'T'
;;         JZ CMD_GOTO
;;         CPI 'S'
;;         JZ CMD_GOSUB
;;         JMP SYNTAX_ERROR
;; 
;; ; ------------------------------------------------------------
;; ; LIST
;; ; ------------------------------------------------------------
;; 
;; CMD_LIST:
;;         LXI H,PROG
;; 
;; LIST_LOOP:
;;         SHLD TEMP
;; 
;;         LHLD PROGENDP
;;         XCHG
;;         LHLD TEMP
;; 
;;         ; End of program?
;;         MOV A,H
;;         CMP D
;;         JNZ LIST_HAVE_RECORD
;;         MOV A,L
;;         CMP E
;;         RZ
;; 
;; LIST_HAVE_RECORD:
;;         ; Read line number
;;         MOV E,M
;;         INX H
;;         MOV D,M
;;         INX H
;; 
;;         PUSH H
;;         XCHG
;;         CALL PRINT_U16
;;         MVI A,' '
;;         CALL PUTCHAR
;;         POP H
;; 
;; LIST_TEXT:
;;         MOV A,M
;;         ORA A
;;         JZ LIST_NEXT
;;         CALL PUTCHAR
;;         INX H
;;         JMP LIST_TEXT
;; 
;; ;; LIST_NEXT:
;; ;;         INX H
;; ;;         JMP LIST_LOOP
;; LIST_NEXT:
;;         CALL CRLF
;;         INX H
;;         JMP LIST_LOOP
;; 
;; ; ------------------------------------------------------------
;; ; NEW
;; ; ------------------------------------------------------------
;; 
;; CMD_NEW:
;;         LXI H,PROG
;;         SHLD PROGENDP
;;         LXI H,NEW_TEXT
;;         CALL PUTS
;;         RET
;; 
;; ; ------------------------------------------------------------
;; ; RUN
;; ; ------------------------------------------------------------
;; 
;; ;; CMD_RUN:
;; ;;         ;; LXI H,PROG
;; ;;         ;; SHLD CURPTR
;; ;;         LXI H,GOSUBST
;; ;;         SHLD RETSP
;; ;; 
;; ;;         LXI H,0000H
;; ;;         SHLD RETSP
;; ;; 
;; ;;         MVI A,1
;; ;;         STA RUNFLAG
;; 
;; 
;; CMD_RUN:
;;         ; Start from first program record
;;         LXI H,PROG
;;         SHLD CURPTR
;; 
;;         ; Initialize GOSUB stack
;;         LXI H,GOSUBST
;;         SHLD RETSP
;; 
;;         ; Enable execution
;;         MVI A,1
;;         STA RUNFLAG
;; 
;; RUN_NEXT:
;;         LDA RUNFLAG
;;         ORA A
;;         RZ
;; 
;;         LHLD CURPTR
;;         XCHG
;;         LHLD PROGENDP
;; 
;;         MOV A,D
;;         CMP H
;;         JNZ RUN_HAVE_RECORD
;;         MOV A,E
;;         CMP L
;;         JZ RUN_DONE
;; 
;; RUN_HAVE_RECORD:
;;         ; DE = current record
;;         ; Text begins at record + 2
;;         XCHG
;;         INX H
;;         INX H
;; 
;;         ; Save text pointer
;;         SHLD TEMP
;; 
;;         ; Find end of current record
;;         MOV B,H
;;         MOV C,L
;; 
;; RUN_FIND_END:
;;         LDAX B
;;         INX B
;;         ORA A
;;         JNZ RUN_FIND_END
;; 
;;         ; BC = next record
;;         MOV H,B
;;         MOV L,C
;;         SHLD NEXTREC
;; 
;;         ; Copy statement into LINEBUF
;;         LHLD TEMP
;;         LXI D,LINEBUF
;; 
;; RUN_COPY_TEXT:
;;         MOV A,M
;;         STAX D
;;         INX H
;;         INX D
;;         ORA A
;;         JNZ RUN_COPY_TEXT
;; 
;;         ; Default next instruction
;;         LHLD NEXTREC
;;         SHLD CURPTR
;; 
;;         CALL EXEC_STATEMENT
;;         JMP RUN_NEXT
;; 
;; RUN_DONE:
;;         XRA A
;;         STA RUNFLAG
;;         RET
;; 
;; ; ------------------------------------------------------------
;; ; GOTO
;; ; ------------------------------------------------------------
;; 
;; ;; CMD_GOTO:
;; ;;         LXI H,LINEBUF
;; ;;         INX H
;; ;;         INX H
;; ;;         CALL PARSE_NUMBER
;; ;;         SHLD TARGET
;; ;;         CALL FIND_LINE
;; ;;         JNC LINE_NOT_FOUND
;; ;;         SHLD CURPTR
;; ;;         JMP RUN_NEXT
;; 
;; CMD_GOTO:
;;         LXI H,LINEBUF
;;         LXI D,0005H
;;         DAD D
;;         CALL PARSE_NUMBER
;;         SHLD TARGET
;; 
;; ; ------------------------------------------------------------
;; ; GOSUB
;; ; ------------------------------------------------------------
;; 
;; ;; CMD_GOSUB:
;; ;;         LXI H,LINEBUF
;; ;;         INX H
;; ;;         INX H
;; ;;         CALL PARSE_NUMBER
;; ;;         SHLD TARGET
;; ;; 
;; ;;         ; Check stack limit
;; ;;         LHLD RETSP
;; ;;         LXI D,MAXGOS*2
;; ;;         DAD D
;; ;;         XCHG
;; ;;         LHLD RETSP
;; ;;         MOV A,H
;; ;;         CMP D
;; ;;         JNZ GOSUB_PUSH
;; ;;         MOV A,L
;; ;;         CMP E
;; ;;         JNC GOSUB_ERROR
;; CMD_GOSUB:
;;         LXI H,LINEBUF
;;         LXI D,0006H
;;         DAD D
;;         CALL PARSE_NUMBER
;;         SHLD TARGET
;; 
;; GOSUB_PUSH:
;;         ; Save current next-record pointer
;;         LHLD CURPTR
;;         XCHG
;;         LHLD RETSP
;;         MOV M,E
;;         INX H
;;         MOV M,D
;;         INX H
;;         SHLD RETSP
;; 
;;         CALL FIND_LINE
;;         JNC LINE_NOT_FOUND
;;         SHLD CURPTR
;;         JMP RUN_NEXT
;; 
;; GOSUB_ERROR:
;;         LXI H,STACK_ERROR
;;         CALL PUTS
;;         RET
;; 
;; ; ------------------------------------------------------------
;; ; RETURN
;; ; ------------------------------------------------------------
;; 
;; CMD_RETURN:
;;         LHLD RETSP
;;         LXI D,GOSUBST
;;         MOV A,H
;;         CMP D
;;         JNZ RETURN_POP
;;         MOV A,L
;;         ORA A
;;         JZ RETURN_ERROR
;; 
;; RETURN_POP:
;;         DCX H
;;         DCX H
;;         SHLD RETSP
;; 
;;         MOV E,M
;;         INX H
;;         MOV D,M
;;         XCHG
;;         SHLD CURPTR
;;         JMP RUN_NEXT
;; 
;; RETURN_ERROR:
;;         LXI H,RETURN_TEXT
;;         CALL PUTS
;;         RET
;; 
;; ; ------------------------------------------------------------
;; ; FIND LINE
;; ;
;; ; Input: TARGET
;; ; Output: HL = address of target record
;; ;         Carry set if found
;; ; ------------------------------------------------------------
;; 
;; FIND_LINE:
;;         LXI H,PROG
;; 
;; FIND_LOOP:
;;         SHLD TEMP
;; 
;;         ; Check end pointer
;;         LHLD PROGENDP
;;         XCHG
;;         LHLD TEMP
;; 
;;         MOV A,H
;;         CMP D
;;         JNZ FIND_CHECK
;;         MOV A,L
;;         CMP E
;;         JZ FIND_FAIL
;; 
;; FIND_CHECK:
;;         LHLD TEMP
;; 
;;         ; Read line number
;;         MOV C,M
;;         INX H
;;         MOV B,M
;; 
;;         LHLD TARGET
;;         MOV A,C
;;         CMP L
;;         JNZ FIND_NEXT
;;         MOV A,B
;;         CMP H
;;         JZ FIND_FOUND
;; 
;; FIND_NEXT:
;;         LHLD TEMP
;;         INX H
;;         INX H
;; 
;; FIND_SKIP:
;;         MOV A,M
;;         INX H
;;         ORA A
;;         JNZ FIND_SKIP
;;         JMP FIND_LOOP
;; 
;; ;; FIND_FOUND:
;; ;;         STC
;; ;;         RET
;; FIND_FOUND:
;;         LHLD TEMP
;;         STC
;;         RET
;; 
;; FIND_FAIL:
;;         ORA A
;;         RET
;; 
;; LINE_NOT_FOUND:
;;         LXI H,NOT_FOUND_TEXT
;;         CALL PUTS
;;         XRA A
;;         STA RUNFLAG
;;         RET
;; 
;; ; ------------------------------------------------------------
;; ; PRINT
;; ; ------------------------------------------------------------
;; 
;; ;; CMD_PRINT:
;; ;;         LXI H,LINEBUF
;; ;;         INX H
;; ;;         INX H
;; ;;         CALL PRINT_VALUE
;; ;;         RET
;; CMD_PRINT:
;;         LXI H,LINEBUF
;;         LXI D,0006H
;;         DAD D
;;         CALL PRINT_VALUE
;;         RET
;; 
;; PRINT_VALUE:
;;         MOV A,M
;;         CPI '"'
;;         JZ PRINT_STRING
;; 
;;         CPI 'A'
;;         JC SYNTAX_ERROR
;;         CPI 'Z'+1
;;         JNC SYNTAX_ERROR
;; 
;;         SUI 'A'
;;         MOV E,A
;;         MVI D,0
;;         LXI H,VARS
;;         DAD D
;;         MOV A,M
;;         CALL PRINT_DECIMAL
;;         CALL CRLF
;;         RET
;; 
;; PRINT_STRING:
;;         INX H
;; 
;; PRINT_STRING_LOOP:
;;         MOV A,M
;;         ORA A
;;         JZ SYNTAX_ERROR
;;         CPI '"'
;;         JZ PRINT_STRING_END
;;         CALL PUTCHAR
;;         INX H
;;         JMP PRINT_STRING_LOOP
;; 
;; PRINT_STRING_END:
;;         CALL CRLF
;;         RET
;; 
;; ; ------------------------------------------------------------
;; ; LET
;; ; Syntax: LET A=5
;; ; ------------------------------------------------------------
;; 
;; CMD_LET:
;;         LXI H,LINEBUF
;; 
;;         MOV A,M
;;         CPI 'L'
;;         JNZ SYNTAX_ERROR
;;         INX H
;;         MOV A,M
;;         CPI 'E'
;;         JNZ SYNTAX_ERROR
;;         INX H
;;         MOV A,M
;;         CPI 'T'
;;         JNZ SYNTAX_ERROR
;;         INX H
;;         INX H
;; 
;;         MOV A,M
;;         CPI 'A'
;;         JC SYNTAX_ERROR
;;         CPI 'Z'+1
;;         JNC SYNTAX_ERROR
;; 
;;         SUI 'A'
;;         MOV E,A
;;         MVI D,0
;; 
;;         INX H
;;         MOV A,M
;;         CPI '='
;;         JNZ SYNTAX_ERROR
;;         INX H
;; 
;;         MOV A,M
;;         SUI '0'
;;         CPI 10
;;         JNC SYNTAX_ERROR
;;         MOV B,A
;; 
;;         LXI H,VARS
;;         DAD D
;;         MOV M,B
;;         RET
;; 
;; ; ------------------------------------------------------------
;; ; EXECUTE STORED STATEMENT
;; ; ------------------------------------------------------------
;; 
;; EXEC_STATEMENT:
;;         LXI H,LINEBUF
;;         MOV A,M
;; 
;;         CPI 'P'
;;         JZ EXEC_PRINT
;; 
;;         CPI 'L'
;;         JZ EXEC_LET
;; 
;;         CPI 'G'
;;         JZ EXEC_GOTO
;; 
;;         CPI 'E'
;;         JZ EXEC_END
;; 
;;         CPI 'R'
;;         JZ EXEC_RETURN
;; 
;;         RET
;; 
;; ;; EXEC_PRINT:
;; ;;         INX H
;; ;;         INX H
;; ;;         CALL PRINT_VALUE
;; ;;         RET
;; EXEC_PRINT:
;;         LXI H,LINEBUF
;;         LXI D,0006H
;;         DAD D
;;         CALL PRINT_VALUE
;;         RET
;; 
;; EXEC_LET:
;;         CALL CMD_LET
;;         RET
;; 
;; ;; EXEC_GOTO:
;; ;;         INX H
;; ;;         INX H
;; ;;         CALL PARSE_NUMBER
;; ;;         SHLD TARGET
;; ;;         CALL FIND_LINE
;; ;;         JNC LINE_NOT_FOUND
;; ;;         SHLD CURPTR
;; ;;         RET
;; 
;; EXEC_GOTO:
;;         LXI H,LINEBUF
;;         LXI D,0005H
;;         DAD D
;;         CALL PARSE_NUMBER
;;         SHLD TARGET
;;         CALL FIND_LINE
;;         JNC LINE_NOT_FOUND
;;         SHLD CURPTR
;;         RET
;; 
;; 
;; EXEC_RETURN:
;;         CALL CMD_RETURN
;;         RET
;; 
;; EXEC_END:
;;         XRA A
;;         STA RUNFLAG
;;         RET
;; 
;; ; ------------------------------------------------------------
;; ; END
;; ; ------------------------------------------------------------
;; 
;; CMD_END:
;;         XRA A
;;         STA RUNFLAG
;;         RET
;; 
;; ; ------------------------------------------------------------
;; ; HELP
;; ; ------------------------------------------------------------
;; 
;; CMD_HELP:
;;         LXI H,HELP_TEXT
;;         CALL PUTS
;;         RET
;; 
;; ; ------------------------------------------------------------
;; ; CLS
;; ; ------------------------------------------------------------
;; 
;; CMD_CLS:
;;         MVI A,1BH
;;         CALL PUTCHAR
;;         MVI A,'['
;;         CALL PUTCHAR
;;         MVI A,'2'
;;         CALL PUTCHAR
;;         MVI A,'J'
;;         CALL PUTCHAR
;;         RET
;; 
;; ; ------------------------------------------------------------
;; ; SYNTAX ERROR
;; ; ------------------------------------------------------------
;; 
;; SYNTAX_ERROR:
;;         LXI H,ERROR_TEXT
;;         CALL PUTS
;;         RET
;; 
;; ; ------------------------------------------------------------
;; ; UART
;; ; ------------------------------------------------------------
;; 
;; GETCHAR:
;; WAIT_RX:
;;         IN 50H
;;         ANI 01H
;;         JZ WAIT_RX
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
;;         CALL PUTCHAR
;;         INX H
;;         JMP PUTS_LOOP
;; 
;; ; ------------------------------------------------------------
;; ; READ LINE
;; ; ------------------------------------------------------------
;; 
;; READ_LINE:
;;         LXI H,LINEBUF
;;         MVI B,119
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
;;         CPI 20H
;;         JC READ_LOOP
;; 
;;         CPI 'a'
;;         JC READ_STORE
;;         CPI 'z'+1
;;         JNC READ_STORE
;;         SUI 20H
;; 
;; READ_STORE:
;;         MOV M,A
;;         INX H
;;         DCR B
;;         CALL PUTCHAR
;;         MOV A,B
;;         ORA A
;;         JNZ READ_LOOP
;;         JMP READ_LOOP
;; 
;; READ_BACKSPACE:
;;         LXI D,LINEBUF
;;         MOV A,H
;;         CMP D
;;         JNZ BACKSPACE_OK
;;         MOV A,L
;;         CMP E
;;         JZ READ_LOOP
;; 
;; BACKSPACE_OK:
;;         DCX H
;;         INR B
;;         MVI A,08H
;;         CALL PUTCHAR
;;         MVI A,' '
;;         CALL PUTCHAR
;;         MVI A,08H
;;         CALL PUTCHAR
;;         JMP READ_LOOP
;; 
;; READ_DONE:
;;         MVI M,0
;;         CALL CRLF
;;         RET
;; 
;; ; ------------------------------------------------------------
;; ; PRINT DECIMAL
;; ; ------------------------------------------------------------
;; 
;; ;; PRINT_U16:
;; ;;         MOV A,H
;; ;;         CALL PRINT_DECIMAL
;; ;;         MOV A,L
;; ;;         CALL PRINT_DECIMAL
;; ;;         RET
;; PRINT_U16:
;;         XRA A
;;         STA TEMP
;; 
;;         ; 10000
;;         LXI D,2710H
;;         MVI B,0
;;         CALL U16_DIV
;;         CALL U16_EMIT
;; 
;;         ; 1000
;;         LXI D,03E8H
;;         MVI B,0
;;         CALL U16_DIV
;;         CALL U16_EMIT
;; 
;;         ; 100
;;         LXI D,0064H
;;         MVI B,0
;;         CALL U16_DIV
;;         CALL U16_EMIT
;; 
;;         ; 10
;;         LXI D,000AH
;;         MVI B,0
;;         CALL U16_DIV
;;         CALL U16_EMIT
;; 
;;         ; Units
;;         MOV A,L
;;         ADI '0'
;;         CALL PUTCHAR
;;         RET
;; 
;; U16_DIV:
;;         MOV A,L
;;         SUB E
;;         MOV C,A
;; 
;;         MOV A,H
;;         SBB D
;;         JC U16_DIV_DONE
;; 
;;         MOV H,A
;;         MOV L,C
;;         INR B
;;         JMP U16_DIV
;; 
;; U16_DIV_DONE:
;;         RET
;; 
;; U16_EMIT:
;;         MOV A,B
;;         ORA A
;;         JNZ U16_EMIT_NONZERO
;; 
;;         LDA TEMP
;;         ORA A
;;         RZ
;;         JMP U16_EMIT_DIGIT
;; 
;; U16_EMIT_NONZERO:
;;         MVI A,1
;;         STA TEMP
;; 
;; U16_EMIT_DIGIT:
;;         MOV A,B
;;         ADI '0'
;;         CALL PUTCHAR
;;         RET
;; 
;; PRINT_DECIMAL:
;;         MVI B,0
;; 
;; DEC100:
;;         CPI 100
;;         JC DEC10_START
;;         SUI 100
;;         INR B
;;         JMP DEC100
;; 
;; DEC10_START:
;;         MVI C,0
;; 
;; DEC10:
;;         CPI 10
;;         JC DECOUT
;;         SUI 10
;;         INR C
;;         JMP DEC10
;; 
;; DECOUT:
;;         MOV D,A
;;         MOV A,B
;;         ORA A
;;         JZ DECOUT_TENS
;;         ADI '0'
;;         CALL PUTCHAR
;; 
;; DECOUT_TENS:
;;         MOV A,C
;;         ADI '0'
;;         CALL PUTCHAR
;;         MOV A,D
;;         ADI '0'
;;         CALL PUTCHAR
;;         RET
;; 
;; CRLF:
;;         MVI A,0DH
;;         CALL PUTCHAR
;;         MVI A,0AH
;;         CALL PUTCHAR
;;         RET
;; 
;; ; ------------------------------------------------------------
;; ; STRINGS
;; ; ------------------------------------------------------------
;; 
;; BANNER:
;;         DB 0DH,0AH
;;         DB '8080 BASIC 0.2',0DH,0AH
;;         DB 'ALTAIR STYLE',0DH,0AH,0
;; 
;; OK_TEXT:
;;         DB 'Ok',0DH,0AH,0
;; 
;; NEW_TEXT:
;;         DB 'NEW',0DH,0AH,0
;; 
;; ERROR_TEXT:
;;         DB '?SYNTAX ERROR',0DH,0AH,0
;; 
;; NOT_FOUND_TEXT:
;;         DB '?UNDEFINED LINE',0DH,0AH,0
;; 
;; RETURN_TEXT:
;;         DB '?RETURN WITHOUT GOSUB',0DH,0AH,0
;; 
;; STACK_ERROR:
;;         DB '?GOSUB STACK FULL',0DH,0AH,0
;; 
;; HELP_TEXT:
;;         DB 'LIST NEW RUN PRINT LET',0DH,0AH
;;         DB 'GOTO GOSUB RETURN END',0DH,0AH,0

        ;; END





;; ; ============================================================
;; ; 8080 HOME COMPUTER
;; ; ROM BASIC 0.2
;; ; Intel 8080 / ZASM 4.5
;; ; ============================================================
;; 
;; .8080
;; 
;;         ORG 0000H
;; 
;; LINEBUF EQU 3100H
;; VARS    EQU 3200H
;; PROG    EQU 3300H
;; PROGEND EQU 0E000H
;; GOSUBST EQU 3220H
;; MAXGOS  EQU 16
;; 
;; ; System variables
;; PROGENDP EQU 3240H
;; CURPTR   EQU 3242H
;; RETSP    EQU 3244H
;; LINENUM  EQU 3246H
;; TARGET   EQU 3248H
;; TEMP     EQU 324AH
;; 
;; ; ------------------------------------------------------------
;; ; START
;; ; ------------------------------------------------------------
;; 
;; START:
;;         LXI SP,0EFFFH
;;         CALL INIT
;; 
;;         LXI H,BANNER
;;         CALL PUTS
;; 
;; READY:
;;         LXI H,OK_TEXT
;;         CALL PUTS
;; 
;;         CALL READ_LINE
;; 
;;         LXI H,LINEBUF
;;         MOV A,M
;;         ORA A
;;         JZ READY
;; 
;;         CALL PARSE_LINE
;;         JMP READY
;; 
;; ; ------------------------------------------------------------
;; ; INITIALIZATION
;; ; ------------------------------------------------------------
;; 
;; INIT:
;;         LXI H,VARS
;;         MVI B,26
;;         XRA A
;; 
;; INIT_VARS:
;;         MOV M,A
;;         INX H
;;         DCR B
;;         JNZ INIT_VARS
;; 
;;         LXI H,PROG
;;         SHLD PROGENDP
;; 
;;         LXI H,GOSUBST
;;         SHLD RETSP
;; 
;;         RET
;; 
;; ; ------------------------------------------------------------
;; ; PARSE INPUT
;; ; ------------------------------------------------------------
;; 
;; 
;; ; ------------------------------------------------------------
;; ; PARSE LINE
;; ; Numbered lines: 10 PRINT "HELLO"
;; ; Immediate commands: RUN, LIST, NEW ...
;; ; ------------------------------------------------------------
;; 
;; PARSE_LINE:
;;         LXI H,LINEBUF
;; 
;;         ; Skip leading spaces
;; PARSE_LEADING:
;;         MOV A,M
;;         CPI ' '
;;         JNZ PARSE_FIRST
;;         INX H
;;         JMP PARSE_LEADING
;; 
;; PARSE_FIRST:
;;         MOV A,M
;;         CPI '0'
;;         JC PARSE_COMMAND
;;         CPI '9'+1
;;         JNC PARSE_COMMAND
;; 
;;         ; Parse line number
;;         CALL PARSE_NUMBER
;;         SHLD LINENUM
;; 
;;         ; HL points after line number
;;         ; Skip spaces
;; PARSE_LINE_SPACE:
;;         MOV A,M
;;         CPI ' '
;;         JNZ PARSE_LINE_STORE
;;         INX H
;;         JMP PARSE_LINE_SPACE
;; 
;; PARSE_LINE_STORE:
;;         ; Empty numbered line is invalid
;;         MOV A,M
;;         ORA A
;;         JZ SYNTAX_ERROR
;; 
;;         ; DE = source text
;;         XCHG
;; 
;;         ; HL = program end
;;         LHLD PROGENDP
;; 
;;         ; Store line number low/high
;;         XCHG
;;         LHLD LINENUM
;; 
;;         MOV A,L
;;         STAX D
;;         INX D
;; 
;;         MOV A,H
;;         STAX D
;;         INX D
;; 
;;         ; DE = source text
;;         ; Copy text to program memory
;;         XCHG
;; 
;; PARSE_COPY:
;;         LDAX D
;;         MOV M,A
;;         INX H
;;         INX D
;;         ORA A
;;         JNZ PARSE_COPY
;; 
;;         ; Update program end
;;         XCHG
;;         SHLD PROGENDP
;;         RET
;; 
;; ; ------------------------------------------------------------
;; ; PARSE NUMBER
;; ; Input: HL points to decimal digits
;; ; Output: HL = parsed number
;; ;         DE = pointer after digits
;; ; ------------------------------------------------------------
;; 
;; ;; PARSE_NUMBER:
;; ;;         LXI D,0000H
;; 
;; PARSE_NUMBER_LOOP:
;;         MOV A,M
;;         CPI '0'
;;         RC
;;         CPI '9'+1
;;         RNC
;; 
;;         SUI '0'
;;         MOV B,A
;; 
;;         ; DE = DE * 10 + digit
;;         PUSH H
;;         XCHG
;;         MOV H,D
;;         MOV L,E
;; 
;;         DAD H
;;         MOV D,H
;;         MOV E,L
;; 
;;         DAD H
;;         DAD H
;;         DAD D
;;         DAD H
;; 
;;         MOV D,H
;;         MOV E,L
;; 
;;         MOV A,E
;;         ADD B
;;         MOV E,A
;;         JNC PARSE_NUMBER_NEXT
;;         INR D
;; 
;; PARSE_NUMBER_NEXT:
;;         POP H
;;         INX H
;;         JMP PARSE_NUMBER_LOOp
;; ; ------------------------------------------------------------
;; ; PARSE DECIMAL NUMBER
;; ; Input: HL points to first digit
;; ; Output: HL = number, DE = position after digits
;; ; ------------------------------------------------------------
;; 
;; PARSE_NUMBER:
;;         LXI D,0000H
;; 
;; PARSE_NUM_LOOP:
;;         MOV A,M
;;         CPI '0'
;;         RC
;;         CPI '9'+1
;;         RNC
;; 
;;         SUI '0'
;;         MOV B,A
;; 
;;         ; DE = DE * 10 + digit
;;         PUSH H
;;         XCHG
;;         MOV H,D
;;         MOV L,E
;; 
;;         DAD H
;;         DAD H
;;         DAD D
;;         DAD H
;; 
;;         MOV E,L
;;         MOV D,H
;; 
;;         MOV A,E
;;         ADD B
;;         MOV E,A
;;         JNC PARSE_NUM_NEXT
;;         INR D
;; 
;; PARSE_NUM_NEXT:
;;         POP H
;;         INX H
;;         JMP PARSE_NUM_LOOP
;; 
;; ; ------------------------------------------------------------
;; ; COMMAND DISPATCH
;; ; ------------------------------------------------------------
;; 
;; 
;; ; ------------------------------------------------------------
;; ; COMMAND DISPATCH
;; ; ------------------------------------------------------------
;; 
;; PARSE_COMMAND:
;;         LXI H,LINEBUF
;; 
;;         MOV A,M
;;         CPI 'L'
;;         JZ DISPATCH_L
;; 
;;         CPI 'N'
;;         JZ CMD_NEW
;; 
;;         CPI 'R'
;;         JZ DISPATCH_R
;; 
;;         CPI 'G'
;;         JZ DISPATCH_G
;; 
;;         CPI 'P'
;;         JZ CMD_PRINT
;; 
;;         CPI 'E'
;;         JZ CMD_END
;; 
;;         CPI 'H'
;;         JZ CMD_HELP
;; 
;;         CPI 'C'
;;         JZ CMD_CLS
;; 
;;         JMP CMD_LET
;; 
;; DISPATCH_L:
;;         INX H
;;         MOV A,M
;;         CPI 'I'
;;         JZ CMD_LIST
;; 
;;         CPI 'E'
;;         JZ CMD_LET
;; 
;;         JMP SYNTAX_ERROR
;; 
;; DISPATCH_R:
;;         INX H
;;         MOV A,M
;;         CPI 'U'
;;         JZ CMD_RUN
;; 
;;         CPI 'E'
;;         JZ CMD_RETURN
;; 
;;         JMP SYNTAX_ERROR
;; 
;; DISPATCH_G:
;;         INX H
;;         MOV A,M
;;         CPI 'O'
;;         JNZ SYNTAX_ERROR
;; 
;;         INX H
;;         MOV A,M
;;         CPI 'T'
;;         JZ CMD_GOTO
;; 
;;         CPI 'S'
;;         JZ CMD_GOSUB
;; 
;;         JMP SYNTAX_ERROR
;; ; ------------------------------------------------------------
;; ; LIST
;; ; ------------------------------------------------------------
;; 
;; CMD_LIST:
;;         LXI H,LINEBUF
;;         INX H
;;         MOV A,M
;;         CPI 'I'
;;         JNZ SYNTAX_ERROR
;; 
;;         LXI H,PROG
;; 
;; LIST_LOOP:
;;         XCHG
;;         LHLD PROGENDP
;;         XCHG
;; 
;;         ; DE = current record
;;         ; HL = program end
;;         MOV A,D
;;         CMP H
;;         JNZ LIST_RECORD
;;         MOV A,E
;;         CMP L
;;         RZ
;; 
;; LIST_RECORD:
;;         LDAX D
;;         MOV L,A
;;         INX D
;;         LDAX D
;;         MOV H,A
;;         INX D
;; 
;;         PUSH D
;;         CALL PRINT_NUMBER
;;         MVI A,' '
;;         CALL PUTCHAR
;;         POP D
;; 
;; LIST_TEXT:
;;         LDAX D
;;         ORA A
;;         JZ LIST_NEXT
;;         CALL PUTCHAR
;;         INX D
;;         JMP LIST_TEXT
;; 
;; LIST_NEXT:
;;         INX D
;;         XCHG
;;         JMP LIST_LOOP
;; 
;; ; ------------------------------------------------------------
;; ; NEW
;; ; ------------------------------------------------------------
;; 
;; CMD_NEW:
;;         LXI H,LINEBUF
;;         INX H
;;         MOV A,M
;;         CPI 'E'
;;         JNZ SYNTAX_ERROR
;; 
;;         LXI H,PROG
;;         SHLD PROGENDP
;; 
;;         LXI H,NEW_TEXT
;;         CALL PUTS
;;         RET
;; 
;; ; ------------------------------------------------------------
;; ; RUN
;; ; ------------------------------------------------------------
;; 
;; CMD_RUN:
;;         LXI H,LINEBUF
;;         INX H
;;         MOV A,M
;;         CPI 'U'
;;         JNZ SYNTAX_ERROR
;; 
;;         LXI H,PROG
;;         SHLD CURPTR
;; 
;; RUN_NEXT:
;;         LHLD CURPTR
;;         XCHG
;;         LHLD PROGENDP
;; 
;;         MOV A,D
;;         CMP H
;;         JNZ RUN_RECORD
;;         MOV A,E
;;         CMP L
;;         JZ RUN_DONE
;; 
;; RUN_RECORD:
;;         XCHG
;;         INX H
;;         INX H
;;         SHLD CURPTR
;; 
;;         XCHG
;;         CALL EXEC_LINE
;;         JMP RUN_NEXT
;; 
;; RUN_DONE:
;;         RET
;; 
;; ; ------------------------------------------------------------
;; ; EXECUTE PROGRAM LINE
;; ; ------------------------------------------------------------
;; 
;; EXEC_LINE:
;;         ; HL points to line text
;;         CALL EXEC_STATEMENT
;;         RET
;; 
;; ; ------------------------------------------------------------
;; ; GOTO
;; ; ------------------------------------------------------------
;; 
;; CMD_GOTO:
;;         LXI H,LINEBUF
;;         INX H
;;         INX H
;;         CALL PARSE_NUMBER
;;         SHLD TARGET
;;         CALL FIND_LINE
;;         JNC LINE_NOT_FOUND
;;         SHLD CURPTR
;;         JMP RUN_NEXT
;; 
;; ; ------------------------------------------------------------
;; ; GOSUB
;; ; ------------------------------------------------------------
;; 
;; CMD_GOSUB:
;;         LXI H,LINEBUF
;;         INX H
;;         INX H
;;         CALL PARSE_NUMBER
;;         SHLD TARGET
;; 
;;         LHLD RETSP
;;         LXI D,MAXGOS*2+GOSUBST
;;         DAD D
;;         XCHG
;;         LHLD RETSP
;;         MOV A,L
;;         STAX D
;;         INX D
;;         MOV A,H
;;         STAX D
;; 
;;         LHLD RETSP
;;         INX H
;;         INX H
;;         SHLD RETSP
;; 
;;         CALL FIND_LINE
;;         JNC LINE_NOT_FOUND
;;         SHLD CURPTR
;;         JMP RUN_NEXT
;; 
;; ; ------------------------------------------------------------
;; ; RETURN
;; ; ------------------------------------------------------------
;; 
;; CMD_RETURN:
;;         LHLD RETSP
;;         LXI D,GOSUBST
;;         MOV A,H
;;         CMP D
;;         JNZ RETURN_VALID
;;         MOV A,L
;;         ;; CPI LOW GOSUBST
;;         CPI 20H
;;         JZ RETURN_ERROR
;; 
;; RETURN_VALID:
;;         DCX H
;;         DCX H
;;         SHLD RETSP
;; 
;;         XCHG
;;         LDAX D
;;         MOV L,A
;;         INX D
;;         LDAX D
;;         MOV H,A
;;         SHLD CURPTR
;;         JMP RUN_NEXT
;; 
;; RETURN_ERROR:
;;         LXI H,RETURN_TEXT
;;         CALL PUTS
;;         RET
;; 
;; ; ------------------------------------------------------------
;; ; FIND LINE
;; ; Search target line in program
;; ; ------------------------------------------------------------
;; 
;; FIND_LINE:
;;         LXI H,PROG
;; 
;; FIND_LOOP:
;;         PUSH H
;;         XCHG
;;         LHLD PROGENDP
;;         XCHG
;; 
;;         MOV A,D
;;         CMP H
;;         JNZ FIND_CHECK
;;         MOV A,E
;;         CMP L
;;         JZ FIND_FAIL
;; 
;; FIND_CHECK:
;;         POP H
;; 
;;         MOV A,M
;;         MOV C,A
;;         INX H
;;         MOV A,M
;;         MOV B,A
;; 
;;         LHLD TARGET
;;         MOV A,C
;;         CMP L
;;         JNZ FIND_NEXT
;;         MOV A,B
;;         CMP H
;;         JZ FIND_FOUND
;; 
;; FIND_NEXT:
;;         INX H
;;         INX H
;; 
;; FIND_SKIP_TEXT:
;;         MOV A,M
;;         INX H
;;         ORA A
;;         JNZ FIND_SKIP_TEXT
;;         JMP FIND_LOOP
;; 
;; FIND_FOUND:
;;         INX H
;;         STC
;;         RET
;; 
;; FIND_FAIL:
;;         POP H
;;         ORA A
;;         RET
;; 
;; LINE_NOT_FOUND:
;;         LXI H,NOT_FOUND_TEXT
;;         CALL PUTS
;;         RET
;; 
;; ; ------------------------------------------------------------
;; ; PRINT
;; ; ------------------------------------------------------------
;; 
;; CMD_PRINT:
;;         LXI H,LINEBUF
;;         INX H
;;         INX H
;;         CALL PRINT_VALUE
;;         RET
;; 
;; PRINT_VALUE:
;;         MOV A,M
;;         CPI '"'
;;         JZ PRINT_STRING
;; 
;;         CPI 'A'
;;         JC SYNTAX_ERROR
;;         CPI 'Z'+1
;;         JNC SYNTAX_ERROR
;; 
;;         SUI 'A'
;;         MOV E,A
;;         MVI D,0
;;         LXI H,VARS
;;         DAD D
;;         MOV A,M
;;         CALL PRINT_DECIMAL
;;         CALL CRLF
;;         RET
;; 
;; PRINT_STRING:
;;         INX H
;; 
;; PRINT_STRING_LOOP:
;;         MOV A,M
;;         ORA A
;;         JZ SYNTAX_ERROR
;;         CPI '"'
;;         JZ PRINT_STRING_END
;;         CALL PUTCHAR
;;         INX H
;;         JMP PRINT_STRING_LOOP
;; 
;; PRINT_STRING_END:
;;         CALL CRLF
;;         RET
;; 
;; ; ------------------------------------------------------------
;; ; LET
;; ; ------------------------------------------------------------
;; 
;; CMD_LET:
;;         LXI H,LINEBUF
;; 
;;         MOV A,M
;;         CPI 'L'
;;         JNZ SYNTAX_ERROR
;;         INX H
;;         MOV A,M
;;         CPI 'E'
;;         JNZ SYNTAX_ERROR
;;         INX H
;;         MOV A,M
;;         CPI 'T'
;;         JNZ SYNTAX_ERROR
;;         INX H
;;         INX H
;; 
;;         MOV A,M
;;         CPI 'A'
;;         JC SYNTAX_ERROR
;;         CPI 'Z'+1
;;         JNC SYNTAX_ERROR
;; 
;;         SUI 'A'
;;         MOV E,A
;;         MVI D,0
;; 
;;         INX H
;;         MOV A,M
;;         CPI '='
;;         JNZ SYNTAX_ERROR
;;         INX H
;; 
;;         MOV A,M
;;         SUI '0'
;;         CPI 10
;;         JNC SYNTAX_ERROR
;;         MOV B,A
;; 
;;         LXI H,VARS
;;         DAD D
;;         MOV M,B
;;         RET
;; 
;; ; ------------------------------------------------------------
;; ; END
;; ; ------------------------------------------------------------
;; 
;; CMD_END:
;;         LXI H,LINEBUF
;;         INX H
;;         INX H
;;         MOV A,M
;;         CPI 'D'
;;         JNZ SYNTAX_ERROR
;;         RET
;; 
;; ; ------------------------------------------------------------
;; ; EXECUTE STORED STATEMENT
;; ; ------------------------------------------------------------
;; 
;; EXEC_STATEMENT:
;;         MOV A,M
;;         CPI 'P'
;;         JZ EXEC_PRINT
;;         CPI 'L'
;;         JZ EXEC_LET
;;         CPI 'G'
;;         JZ EXEC_GOTO
;;         CPI 'E'
;;         JZ EXEC_END
;;         RET
;; 
;; EXEC_PRINT:
;;         INX H
;;         INX H
;;         CALL PRINT_VALUE
;;         RET
;; 
;; EXEC_LET:
;;         ; Reuse LET parser on stored text
;;         SHLD TEMP
;;         LXI D,LINEBUF
;;         XCHG
;;         LHLD TEMP
;;         XCHG
;;         CALL CMD_LET
;;         RET
;; 
;; EXEC_GOTO:
;;         INX H
;;         INX H
;;         CALL PARSE_NUMBER
;;         SHLD TARGET
;;         CALL FIND_LINE
;;         JNC LINE_NOT_FOUND
;;         SHLD CURPTR
;;         RET
;; 
;; EXEC_END:
;;         RET
;; 
;; ; ------------------------------------------------------------
;; ; HELP
;; ; ------------------------------------------------------------
;; 
;; CMD_HELP:
;;         LXI H,HELP_TEXT
;;         CALL PUTS
;;         RET
;; 
;; ; ------------------------------------------------------------
;; ; CLS
;; ; ------------------------------------------------------------
;; 
;; CMD_CLS:
;;         MVI A,1BH
;;         CALL PUTCHAR
;;         MVI A,'['
;;         CALL PUTCHAR
;;         MVI A,'2'
;;         CALL PUTCHAR
;;         MVI A,'J'
;;         CALL PUTCHAR
;;         RET
;; 
;; ; ------------------------------------------------------------
;; ; SYNTAX ERROR
;; ; ------------------------------------------------------------
;; 
;; SYNTAX_ERROR:
;;         LXI H,ERROR_TEXT
;;         CALL PUTS
;;         RET
;; 
;; ; ------------------------------------------------------------
;; ; UART
;; ; ------------------------------------------------------------
;; 
;; GETCHAR:
;; WAIT_RX:
;;         IN 50H
;;         ANI 01H
;;         JZ WAIT_RX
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
;;         CALL PUTCHAR
;;         INX H
;;         JMP PUTS_LOOP
;; 
;; ; ------------------------------------------------------------
;; ; READ LINE
;; ; ------------------------------------------------------------
;; 
;; READ_LINE:
;;         LXI H,LINEBUF
;;         MVI B,119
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
;;         CPI 20H
;;         JC READ_LOOP
;; 
;;         CPI 'a'
;;         JC READ_STORE
;;         CPI 'z'+1
;;         JNC READ_STORE
;;         SUI 20H
;; 
;; READ_STORE:
;;         MOV M,A
;;         INX H
;;         DCR B
;;         CALL PUTCHAR
;;         MOV A,B
;;         ORA A
;;         JNZ READ_LOOP
;;         JMP READ_LOOP
;; 
;; READ_BACKSPACE:
;;         LXI D,LINEBUF
;;         MOV A,H
;;         CMP D
;;         JNZ BACKSPACE_OK
;;         MOV A,L
;;         CMP E
;;         JZ READ_LOOP
;; 
;; BACKSPACE_OK:
;;         DCX H
;;         INR B
;;         MVI A,08H
;;         CALL PUTCHAR
;;         MVI A,' '
;;         CALL PUTCHAR
;;         MVI A,08H
;;         CALL PUTCHAR
;;         JMP READ_LOOP
;; 
;; READ_DONE:
;;         MVI M,0
;;         CALL CRLF
;;         RET
;; 
;; ; ------------------------------------------------------------
;; ; DECIMAL OUTPUT
;; ; ------------------------------------------------------------
;; 
;; PRINT_NUMBER:
;;         MOV A,H
;;         CALL PRINT_DECIMAL
;;         MOV A,L
;;         CALL PRINT_DECIMAL
;;         RET
;; 
;; PRINT_DECIMAL:
;;         MVI B,0
;; DEC100:
;;         CPI 100
;;         JC DEC10_START
;;         SUI 100
;;         INR B
;;         JMP DEC100
;; 
;; DEC10_START:
;;         MVI C,0
;; DEC10:
;;         CPI 10
;;         JC DECOUT
;;         SUI 10
;;         INR C
;;         JMP DEC10
;; 
;; DECOUT:
;;         MOV D,A
;;         MOV A,B
;;         ORA A
;;         JZ DECOUT_TENS
;;         ADI '0'
;;         CALL PUTCHAR
;; 
;; DECOUT_TENS:
;;         MOV A,C
;;         ADI '0'
;;         CALL PUTCHAR
;;         MOV A,D
;;         ADI '0'
;;         CALL PUTCHAR
;;         RET
;; 
;; CRLF:
;;         MVI A,0DH
;;         CALL PUTCHAR
;;         MVI A,0AH
;;         CALL PUTCHAR
;;         RET
;; 
;; ; ------------------------------------------------------------
;; ; STRINGS
;; ; ------------------------------------------------------------
;; 
;; BANNER:
;;         DB 0DH,0AH
;;         DB '8080 BASIC 0.2',0DH,0AH
;;         DB 'ALTair STYLE',0DH,0AH
;;         DB 0
;; 
;; OK_TEXT:
;;         DB 'Ok',0DH,0AH,0
;; 
;; NEW_TEXT:
;;         DB 'NEW',0DH,0AH,0
;; 
;; ERROR_TEXT:
;;         DB '?SYNTAX ERROR',0DH,0AH,0
;; 
;; NOT_FOUND_TEXT:
;;         DB '?UNDEFINED LINE',0DH,0AH,0
;; 
;; RETURN_TEXT:
;;         DB '?RETURN WITHOUT GOSUB',0DH,0AH,0
;; 
;; HELP_TEXT:
;;         DB 'LIST NEW RUN PRINT LET',0DH,0AH
;;         DB 'GOTO GOSUB RETURN END',0DH,0AH,0
;; 
;;         END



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
;;         JNZ CHECK_LIST      ; ИСПРАВЛЕНО: теперь переход на LIST, а не на HELP
;; 
;;         INX H
;;         MOV A,M
;;         CPI 'L'
;;         JNZ CHECK_LIST
;; 
;;         INX H
;;         MOV A,M
;;         CPI 'S'
;;         JNZ CHECK_LIST
;; 
;;         INX H
;;         MOV A,M
;;         ORA A
;;         JNZ CHECK_LIST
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
