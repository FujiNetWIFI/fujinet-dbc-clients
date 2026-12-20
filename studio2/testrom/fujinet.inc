; fujinet.inc -- the 1802 side of the FujiNet Studio II cartridge: names.
;
; The mailbox and text names come from fuji_mailbox.inc, which build.sh
; generates from the firmware's fuji_mailbox.h and s2_text.h. Equates only:
; include before any ORG.

        INCLUDE "fuji_mailbox.inc"

; ---- registers, and the conventions every client keeps ----
R0      EQU     0       ; DMA pointer: only the ISR sets it
R1      EQU     1       ; interrupt PC (isr)
R2      EQU     2       ; stack, top at STACK, X = 2 outside s2call.inc
R3      EQU     3       ; PC
R4      EQU     4       ; SCRT call  (FCALL)
R5      EQU     5       ; SCRT return (FRET)
R6      EQU     6       ; SCRT link
R7      EQU     7       ; SCRT jump  (FJMP)
R8      EQU     8       ; scratch: any routine may clobber R8, R9
R9      EQU     9
RA      EQU     10      ; RA-RC: kept across calls
RB      EQU     11
RC      EQU     12
RD      EQU     13      ; .0 beep frames (ISR), .1 SCRT's D while it runs
RE      EQU     14      ; frames since power-on (ISR)
RF      EQU     15      ; hotspot pointer: macros only, parked on FN_PARK

HI      FUNCTION x,((x)>>8)&0FFH
LO      FUNCTION x,(x)&0FFH

STACK   EQU     09FFH   ; console RAM is $0800-$09FF, all the app's
RAMVARS EQU     0800H   ; s2call.inc's and fujilib.inc's variables

; ---- the arena (fuji_mailbox.h) ----
FN_REPLY        EQU     FN_ARENA_BASE + FN_R_DATA                 ; 1K reply window
FN_STATUS       EQU     FN_ARENA_BASE + FN_R_BASE                 ; status page
FN_REGSEL       EQU     FN_ARENA_BASE + FN_H_REGSEL               ; read +n: select register n
FN_REGDATA      EQU     FN_ARENA_BASE + FN_H_REGDATA              ; read +v: the selected register = v
FN_TXDATA       EQU     FN_ARENA_BASE + FN_H_DATA                 ; read +b: append one TX byte
FN_PARK         EQU     0BH             ; RF.1 between hotspot reads: inert
FN_RASTER       EQU     FN_RASTER_BASE  ; 64x128, 8 bytes a line

FN_ACKSEQ       EQU     FN_ARENA_BASE + FN_R_ACKSEQ
FN_STAT         EQU     FN_ARENA_BASE + FN_R_STATUS
FN_ERR          EQU     FN_ARENA_BASE + FN_R_ERR
FN_REPLYCMD     EQU     FN_ARENA_BASE + FN_R_REPLY_CMD
FN_RXLEN        EQU     FN_STATUS+04H   ; LE
FN_BOOTSTATE    EQU     FN_ARENA_BASE + FN_R_BOOT_STATE
FN_BOOTPCT      EQU     FN_ARENA_BASE + FN_R_BOOT_PCT
FN_BOOTERR      EQU     FN_ARENA_BASE + FN_R_BOOT_ERR
FN_MAGIC        EQU     FN_ARENA_BASE + FN_R_MAGIC0   ; 'F','N'
FN_PROTOVER     EQU     FN_ARENA_BASE + FN_R_PROTO_VER
FN_MODE         EQU     FN_ARENA_BASE + FN_R_MODE
FN_LINK         EQU     FN_ARENA_BASE + FN_R_LINK
FN_ARMED        EQU     FN_ARENA_BASE + FN_R_ARMED
FN_STAGED       EQU     FN_ARENA_BASE + FN_R_STAGED
FN_SWAPS        EQU     FN_ARENA_BASE + FN_R_SWAPS
FN_FRAMES       EQU     FN_ARENA_BASE + FN_R_FRAMES
FN_COPYDONE     EQU     FN_ARENA_BASE + FN_R_COPYDONE ; protocol 2: COPYs finished, mod 256

FN_BANKSEL      EQU     FN_ARENA_BASE + FN_H_REGSEL + FN_HOT_BANK ; read +n: bank n in $C400-$CFFF

FN_CLAIM        EQU     FN_CLAIM_ADDR   ; "FUJI"

; ---- the text engine (s2_text.h) ----
TX_CURSOR       EQU     S2T_H_CURSOR    ; page: read +rc
TX_PUTC         EQU     S2T_H_PUTC      ; page: read +char
TX_OP           EQU     S2T_H_OP        ; page: read +op
TX_PARAM        EQU     S2T_H_PARAM     ; page: read +byte
TOP_CLS         EQU     S2T_OP_CLS
TOP_INV_ON      EQU     S2T_OP_INV_ON
TOP_INV_OFF     EQU     S2T_OP_INV_OFF
TOP_CLREOL      EQU     S2T_OP_CLREOL
TOP_SCROLL      EQU     S2T_OP_SCROLL
TOP_PRINT       EQU     S2T_OP_PRINT
TOP_PRINT_PAD   EQU     S2T_OP_PRINT_PAD
TOP_MARQUEE     EQU     S2T_OP_MARQUEE
TOP_MQ_OFF      EQU     S2T_OP_MQ_OFF
TOP_REPEAT      EQU     S2T_OP_REPEAT
TOP_GLYPH       EQU     S2T_OP_GLYPH
TOP_TILE        EQU     S2T_OP_TILE
TOP_MOSAIC      EQU     S2T_OP_MOSAIC
TOP_IMAGE       EQU     S2T_OP_IMAGE    ; protocol 2: graphics (s2_text.h)
TOP_STAMP       EQU     S2T_OP_STAMP
TOP_RECT        EQU     S2T_OP_RECT
TOP_SPRITE      EQU     S2T_OP_SPRITE
TOP_SPRMOVE     EQU     S2T_OP_SPRMOVE
TOP_SPRHIDE     EQU     S2T_OP_SPRHIDE
TOP_VIEW        EQU     S2T_OP_VIEW
TOP_PTEXT       EQU     S2T_OP_PTEXT
TOP_HOLD        EQU     S2T_OP_HOLD     ; 1: the picture held, 0: let go
TM_SET          EQU     S2T_SET         ; modes
TM_OR           EQU     S2T_OR
TM_XOR          EQU     S2T_XOR
TM_CLEAR        EQU     S2T_CLEAR
TM_MASK         EQU     S2T_MASK
TM_SHORT        EQU     S2T_SHORT       ; PTEXT: the 3x5 font unstretched
TP_SOLID        EQU     S2T_PAT_SOLID   ; RECT patterns, ORed into the mode
TP_CHECK        EQU     S2T_PAT_CHECK
TP_DASH         EQU     S2T_PAT_DASH
TP_DOT          EQU     S2T_PAT_DOT
TP_HATCH        EQU     S2T_PAT_HATCH
TP_VDASH        EQU     S2T_PAT_VDASH
TP_SPARSE       EQU     S2T_PAT_SPARSE
TV_INVERT       EQU     S2T_VIEW_INVERT ; VIEW flags
SYM_SPADE       EQU     S2T_SYM_SPADE
SYM_HEART       EQU     S2T_SYM_HEART
SYM_DIAMOND     EQU     S2T_SYM_DIAMOND
SYM_CLUB        EQU     S2T_SYM_CLUB
SYM_BLOCK       EQU     S2T_SYM_BLOCK
SYM_RIGHT       EQU     S2T_SYM_RIGHT
SYM_LEFT        EQU     S2T_SYM_LEFT
SYM_UP          EQU     S2T_SYM_UP
SYM_DOWN        EQU     S2T_SYM_DOWN
SYM_TEN         EQU     S2T_SYM_TEN
SYM_BACK        EQU     S2T_SYM_BACK

; ---- FujiBus (include/fujiDeviceID.h, include/fujiCommandID.h) ----
FNDEVF          EQU     70H             ; the FUJI device
FNCADPX         EQU     0C4H            ; GET_ADAPTERCONFIG_EXTENDED
FNCMHST         EQU     0F9H            ; MOUNT_HOST
FNCMIMG         EQU     0F8H            ; MOUNT_IMAGE
FNCSDFP         EQU     0E2H            ; SET_DEVICE_FULLPATH
FMREAD          EQU     1               ; disk access mode: read

; ---- what fujilib.inc returns in D ----
FNEOK           EQU     FN_ERR_OK
FNEWAIT         EQU     0FFH            ; the cart never answered at all
FNENAK          EQU     0EEH            ; the server said NAK
FNENOC          EQU     0FDH            ; no cartridge answered ('F','N' missing)
FNENARM         EQU     0FCH            ; the swap was never armed

; ---- the keypads (input.inc) ----
KEY_A           EQU     0A0H            ; pad A key k: KEY_A + k
KEY_B           EQU     0B0H            ; pad B key k: KEY_B + k
