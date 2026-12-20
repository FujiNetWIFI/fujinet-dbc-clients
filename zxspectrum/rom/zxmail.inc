;=====================================================================
; ZXMAIL.INC -- the card's mailbox from the Z80, with names from fuji_mailbox.inc,
; which build.sh generates from the firmware's zx_card.h and fuji_mailbox.h. The
; card is paged in (MBINIT) with the mailbox at 2000h, slot 2, unless the
; includer sets MBBASE and MBPORT for slot 1, as the FujiNet ROM does.
;
;   MBINIT page the card in, NZ if there is none. MBBEGIN: A device, E
;   command, L params; MBPARB/MBPARW a param in A/HL; MBTX a payload byte.
;   MBCALL: carry if no reply, else Z on an ACK, the reply at MB_REPLY.
;   MBCARD/MBCARD2: card command A with C (and B); Z, or A = its error.
;   An includer that sets MB_LASTDEV gets each request's device there.
;=====================================================================

        INCLUDE "fuji_mailbox.inc"

        IFNDEF  MBBASE
MBBASE          EQU     2 * ZX_SLOT_SIZE
MBPORT          EQU     ZX_PORT_PAGE_B
        ENDIF

MB_REPLY        EQU     MBBASE + FN_R_DATA
MB_ACKSEQ       EQU     MBBASE + FN_R_ACKSEQ
MB_STATUS       EQU     MBBASE + FN_R_STATUS
MB_ERR          EQU     MBBASE + FN_R_ERR
MB_REPLYCMD     EQU     MBBASE + FN_R_REPLY_CMD
MB_RXLEN        EQU     MBBASE + FN_R_RXLEN_LO
MB_BOOTSTATE    EQU     MBBASE + FN_R_BOOT_STATE
MB_BOOTPCT      EQU     MBBASE + FN_R_BOOT_PCT
MB_BOOTERR      EQU     MBBASE + FN_R_BOOT_ERR
MB_MAGICF       EQU     MBBASE + FN_R_MAGIC0
MB_MAGICN       EQU     MBBASE + FN_R_MAGIC1
MB_LINK         EQU     MBBASE + FN_R_LINK
MB_MODEL        EQU     MBBASE + FN_R_MODEL
MB_KIND         EQU     MBBASE + FN_R_KIND
MB_CMDSEQ       EQU     MBBASE + FN_R_CMD_SEQ
MB_CMDERR       EQU     MBBASE + FN_R_CMD_ERR
MB_SETTINGS     EQU     MBBASE + FN_R_SETTINGS
MB_FORCED       EQU     MBBASE + FN_R_FORCED
MB_PORT7FFD     EQU     MBBASE + FN_R_PORT7FFD
MB_PORT1FFD     EQU     MBBASE + FN_R_PORT1FFD
MB_BORDER       EQU     MBBASE + FN_R_BORDER
MB_REGS         EQU     MBBASE + FN_H_REGSEL ; write V to +n: register n = V
MB_TXDATA       EQU     MBBASE + FN_H_DATA   ; a write appends to the TX stream

MR_DEVICE       EQU     FN_REG_DEVICE
MR_CMD          EQU     FN_REG_CMD
MR_NPARAM       EQU     FN_REG_NPARAM
MR_DATA_RST     EQU     FN_REG_DATA_RST
MR_SEQ          EQU     FN_REG_SEQ
MR_CARD_ARG     EQU     FN_REG_CARD_ARG
MR_CARD_CMD     EQU     FN_REG_CARD_CMD
MR_CARD_SEQ     EQU     FN_REG_CARD_SEQ

MB_ACK          EQU     06h
MB_DEV_FUJI     EQU     70h
MB_BOOT_READY   EQU     FN_BOOT_READY
MB_BOOT_FAILED  EQU     FN_BOOT_FAILED


MBINIT: LD      BC,MBPORT
        LD      A,ZX_PAGE_MAILBOX
        OUT     (C),A
        LD      BC,ZX_PORT_CONTROL
        LD      A,1
        OUT     (C),A
        LD      A,(MB_MAGICF)
        CP      'F'
        RET     NZ
        LD      A,(MB_MAGICN)
        CP      'N'
        RET

; MBREG: register C = A. Clobbers B, H, L.
MBREG:  LD      H,MB_REGS / 256
        LD      L,C
        LD      (HL),A
        RET

MBTX:   LD      (MB_TXDATA),A
        RET

MBPARB: PUSH    AF
        LD      A,1
        CALL    MBTX
        POP     AF
        JR      MBTX

MBPARW: LD      A,2
        CALL    MBTX
        LD      A,L
        CALL    MBTX
        LD      A,H
        JR      MBTX

MBBEGIN:
        IFDEF   MB_LASTDEV
        LD      (MB_LASTDEV),A
        ENDIF
        PUSH    HL
        PUSH    AF
        LD      C,MR_DATA_RST
        XOR     A
        CALL    MBREG
        POP     AF
        LD      C,MR_DEVICE
        CALL    MBREG
        LD      A,E
        LD      C,MR_CMD
        CALL    MBREG
        POP     HL
        LD      A,L
        LD      C,MR_NPARAM
        JR      MBREG

; MBNEXT: A = the SEQ the next request must carry, the card's ACKSEQ + 1,
; 255 wrapping to 1: never a counter of our own, since a reset restarts us
; but not the card.
MBNEXT: LD      A,(MB_ACKSEQ)
        INC     A
        RET     NZ
        INC     A
        RET

MBCALL: CALL    MBNEXT
        LD      D,A
        LD      C,MR_SEQ
        CALL    MBREG
        LD      B,8                     ; quanta of about 0.3 s
MBC1:   LD      HL,0
MBC2:   LD      A,(MB_ACKSEQ)
        CP      D
        JR      Z,MBC3
        DEC     HL
        LD      A,H
        OR      L
        JR      NZ,MBC2
        DJNZ    MBC1
        SCF
        RET
MBC3:   LD      A,(MB_ERR)
        OR      A
        RET     NZ
        LD      A,(MB_REPLYCMD)
        CP      MB_ACK
        RET

; MBCARD2: as MBCARD, with a second argument in B.
MBCARD2:
        PUSH    AF
        PUSH    BC
        LD      A,B
        LD      C,MR_CARD_ARG+1
        CALL    MBREG
        POP     BC
        POP     AF
MBCARD: PUSH    AF
        LD      A,C
        LD      C,MR_CARD_ARG
        CALL    MBREG
        POP     AF
        LD      C,MR_CARD_CMD
        CALL    MBREG
        LD      A,(MB_CMDSEQ)
        INC     A
        LD      D,A
        LD      C,MR_CARD_SEQ
        CALL    MBREG
        LD      HL,0
MBCD1:  LD      A,(MB_CMDSEQ)
        CP      D
        JR      Z,MBCD2
        DEC     HL
        LD      A,H
        OR      L
        JR      NZ,MBCD1
        SCF
        RET
MBCD2:  LD      A,(MB_CMDERR)
        OR      A
        RET
