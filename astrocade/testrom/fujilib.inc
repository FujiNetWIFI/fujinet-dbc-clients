; fujilib.inc -- Z80 client half of the FujiNet cartridge mailbox.
;
; The mailbox names come from fuji_mailbox.inc, generated from the firmware's
; fuji_mailbox.h; every address equate here is a console address (cart offset + 2000H).
;
; Both directions ride reads: a register write is a read of FNREGSEL+reg then
; of FNREGDAT+value, and replies are ROM bytes the cart repaints. The cart
; ignores a REGDATA read not immediately after a REGSEL read, so these
; helpers always issue the pair back to back.
;
; Clients run with DI and poll, so I stays 0 and refresh lands in OS ROM.

        INCLUDE "fuji_mailbox.inc"

; ---- reply bytes (repainted ROM) --------------------------------------
FNRDATA EQU     FN_R_DATA + 2000H       ; 256-byte reply slice
FNACKSQ EQU     FN_R_ACKSEQ + 2000H     ; echoes SEQ when the reply is ready
FNSTATS EQU     FN_R_STATUS + 2000H     ; bit0 link up
FNERR   EQU     FN_R_ERR + 2000H        ; fb_status_t of the last transaction
FNREPLY EQU     FN_R_REPLY_CMD + 2000H  ; 06H ACK / 15H NAK
FNRXLL  EQU     FN_R_RXLEN_LO + 2000H   ; reply length, low
FNRXLH  EQU     FN_R_RXLEN_HI + 2000H   ; reply length, high
FNBSTAT EQU     FN_R_BOOT_STATE + 2000H ; boot state
FNBPCT  EQU     FN_R_BOOT_PCT + 2000H   ; boot progress 0-100
FNBERR  EQU     FN_R_BOOT_ERR + 2000H   ; boot error
FNMAGF  EQU     FN_R_MAGIC0 + 2000H     ; 'F'
FNMAGN  EQU     FN_R_MAGIC1 + 2000H     ; 'N'
FNPVER  EQU     FN_R_PROTO_VER + 2000H  ; protocol version
FNSECHO EQU     FN_R_SLICE_ECHO + 2000H ; echoes RXSLICE after each repaint

; ---- hotspot pages ----------------------------------------------------
FNREGSEL EQU    FN_H_REGSEL + 2000H               ; read +reg: arm register
FNREGDAT EQU    FN_H_REGDATA + 2000H              ; read +val: armed register = val
FNDATA  EQU     FN_H_DATA + 2000H                 ; read +val: append val to TX stream
FNSWAP  EQU     FN_H_REGSEL + FN_HOT_SWAP + 2000H ; armed-only: serve the staged image
FNRSELP EQU     (FN_H_REGSEL + 2000H) >> 8        ; page bytes of the above (zmac 1.3 has no
FNRDATP EQU     (FN_H_REGDATA + 2000H) >> 8       ; HIGH operator)
FNDATAP EQU     (FN_H_DATA + 2000H) >> 8

; ---- bank switching (protocol v2) -------------------------------------
; A banked app image is the 8K window plus appended 4K pages; one read maps
; image page 0-111 into 2000H-2FFFH. The high half (page 1: client code and
; the mailbox) never moves. The select completes before the next read and
; returns an undefined byte. Do not switch away from the page the PC is in.
; On a plain 8K image these reads are no-ops, so probing is safe.
FNBKSEL EQU     FN_H_REGSEL + FN_HOT_BANK + 2000H ; read +page: map image page into 2000H-2FFFH
FNBKMAX EQU     FN_APP_MAX_PAGES                  ; pages 0..111; 3DF0H+ stays reserved
                                ; (3DFEH = FNSWAP)

; Selecting a page is one instruction. No macro: this file is included after
; its callers, and zmac resolves forward EQUs but not forward macros.
; Constant page n:
;       LD      A,(FNBKSEL+n)
; Runtime page number in A:
;       LD      D,FNRSELP
;       ADD     A,80H
;       LD      E,A
;       LD      A,(DE)

; ---- register numbers -------------------------------------------------
FRDEVIC EQU     FN_REG_DEVICE
FRCMD   EQU     FN_REG_CMD
FRNPARM EQU     FN_REG_NPARAM
FRDATRS EQU     FN_REG_DATA_RST
FRRXSLC EQU     FN_REG_RXSLICE
FRSEQ   EQU     FN_REG_SEQ
FRBOOTL EQU     FN_REG_BOOTLOCK  ; BOOTLOCK; magic 0B5H arms the swap
FRBSEL1 EQU     FN_REG_BOOTSEL_1 ; BOOTSEL pair: 0B5H then 4AH on FRBSEL2
FRBSEL2 EQU     FN_REG_BOOTSEL_2

; ---- values -----------------------------------------------------------
FNDFUJI EQU     70H             ; FujiBus device id of the FujiNet itself
FCACFGX EQU     0C4H            ; GET_ADAPTERCONFIG_EXTENDED
FCMHOST EQU     0F9H            ; MOUNT_HOST
FCMIMG  EQU     0F8H            ; MOUNT_IMAGE
FCSDFP  EQU     0E2H            ; SET_DEVICE_FULLPATH
FCRHSL  EQU     0F4H            ; READ_HOST_SLOTS
FCODIR  EQU     0F7H            ; OPEN_DIRECTORY
FCRDIR  EQU     0F6H            ; READ_DIR_ENTRY
FCCDIR  EQU     0F5H            ; CLOSE_DIRECTORY
FCSDPS  EQU     0E4H            ; SET_DIRECTORY_POSITION
FCACK   EQU     06H             ; reply command: ACK
FCNAK   EQU     15H             ; reply command: NAK
FMREAD  EQU     1               ; disk access mode: read
FEOK    EQU     FN_ERR_OK         ; FNERR values
FENOLNK EQU     FN_ERR_NOLINK
FETMOUT EQU     FN_ERR_TIMEOUT
FBIDLE  EQU     FN_BOOT_IDLE      ; FNBSTAT values
FBXFER  EQU     FN_BOOT_XFER
FBREADY EQU     FN_BOOT_READY
FBFAIL  EQU     FN_BOOT_FAILED
FNBLMAG EQU     FN_BOOTLOCK_MAGIC ; BOOTLOCK magic

; ---- routines ---------------------------------------------------------

; Write mailbox register: C = register number, A = value.
; Clobbers A,B,D,E.
FNREGWR:
        LD      B,A             ; hold the value
        LD      D,FNRSELP
        LD      E,C
        LD      A,(DE)          ; arm the register
        LD      D,FNRDATP
        LD      E,B
        LD      A,(DE)          ; deliver the value
        RET

; Append A to the TX stream. Clobbers A,D,E.
FNTXBYT:
        LD      D,FNDATAP
        LD      E,A
        LD      A,(DE)
        RET

; Append a 1-byte parameter with value A. Clobbers A,B,D,E.
FNPARB:
        LD      B,A
        LD      A,1             ; size byte
        CALL    FNTXBYT
        LD      A,B
        JP      FNTXBYT

; Append the 0-terminated string at HL to the TX stream.
; Clobbers A,D,E,HL.
FNTXSTR:
        LD      A,(HL)
        OR      A
        RET     Z
        CALL    FNTXBYT
        INC     HL
        JR      FNTXSTR

; Begin a transaction: A = device, E = command, L = nparam.
; Rewinds the TX pointer; the caller then streams params and payload.
; Clobbers A,B,C,D,E,H,L.
FNBEGIN:
        PUSH    HL
        PUSH    DE
        PUSH    AF
        LD      C,FRDATRS
        XOR     A
        CALL    FNREGWR
        POP     AF
        LD      C,FRDEVIC
        CALL    FNREGWR
        POP     DE
        LD      A,E
        LD      C,FRCMD
        CALL    FNREGWR
        POP     HL
        LD      A,L
        LD      C,FRNPARM
        JP      FNREGWR

; Commit the transaction and wait for the cart to acknowledge.
; B = timeout in ~2 second quanta. The next sequence number is the cart's
; ACKSEQ + 1 (RESET restarts this program but not the cart), wrapping
; 255 -> 1, 0 reserved.
; Returns: carry set on timeout; else A = FNERR value (0 = ok).
; Clobbers A,B,C,D,E,H,L.
FNCOMMIT:
        LD      A,(FNACKSQ)
        INC     A
        JR      NZ,FNCMS
        INC     A               ; 255 wraps past the reserved 0
FNCMS:  LD      H,A             ; expected ACKSEQ
        LD      C,FRSEQ
        CALL    FNREGWR
FNCMO:  LD      DE,0            ; inner: 65536 polls, ~2 s at 1.789 MHz
FNCMI:  LD      A,(FNACKSQ)
        CP      H
        JR      Z,FNCMOK
        DEC     DE
        LD      A,D
        OR      E
        JR      NZ,FNCMI
        DJNZ    FNCMO
        SCF                     ; timed out
        RET
FNCMOK: LD      A,(FNERR)
        OR      A               ; clears carry
        RET

; Select reply slice A (0-3) and wait for the repaint to complete: the cart
; publishes FNSECHO last, so the slice is whole once it echoes.
; Returns carry set on timeout. Clobbers A,B,C,D,E,H.
FNSLICE:
        LD      H,A
        LD      C,FRRXSLC
        CALL    FNREGWR
        LD      B,1             ; ~2 s; a live cart repaints in microseconds
FNSLO:  LD      DE,0
FNSLI:  LD      A,(FNSECHO)
        CP      H
        JR      Z,FNSLOK
        DEC     DE
        LD      A,D
        OR      E
        JR      NZ,FNSLI
        DJNZ    FNSLO
        SCF
        RET
FNSLOK: OR      A
        RET

; Is a FujiNet cartridge present? Z set if the magic is there.
; Clobbers A,B.
FNCHECK:
        LD      A,(FNMAGF)
        CP      'F'
        RET     NZ
        LD      A,(FNMAGN)
        CP      'N'
        RET
