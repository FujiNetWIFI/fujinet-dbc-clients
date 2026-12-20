; fujinet.inc -- the cart's mailbox and the 5200's registers, for ca65.
; The mailbox names come from fuji_mailbox.inc, which build.sh generates from
; the firmware's fuji_mailbox.h.
;
; Console -> cart is reads only: `lda FN_REGSEL+n` then `lda FN_REGDATA,y`
; with the value in Y. Hotspot pages take LDA/LDX/LDY/BIT abs or abs,X/Y
; from a page-aligned base, never a store, an RMW or (zp),Y.

.include "fuji_mailbox.inc"

FN_REPLY        = FN_ARENA_BASE + FN_R_DATA                 ; 1K reply window
FN_STATUS       = FN_ARENA_BASE + FN_R_BASE                 ; status page
FN_REGSEL       = FN_ARENA_BASE + FN_H_REGSEL               ; read +n: select register n
FN_REGDATA      = FN_ARENA_BASE + FN_H_REGDATA              ; read +v: the selected register = v
FN_TXDATA       = FN_ARENA_BASE + FN_H_DATA                 ; read +b: append one TX byte

; status page (FN_R_* - $400)
FN_ACKSEQ       = FN_ARENA_BASE + FN_R_ACKSEQ
FN_STAT         = FN_ARENA_BASE + FN_R_STATUS
FN_ERR          = FN_ARENA_BASE + FN_R_ERR
FN_REPLYCMD     = FN_ARENA_BASE + FN_R_REPLY_CMD
FN_RXLEN        = FN_ARENA_BASE + FN_R_RXLEN_LO
FN_BOOTSTATE    = FN_ARENA_BASE + FN_R_BOOT_STATE
FN_BOOTPCT      = FN_ARENA_BASE + FN_R_BOOT_PCT
FN_BOOTERR      = FN_ARENA_BASE + FN_R_BOOT_ERR
FN_MAGIC        = FN_ARENA_BASE + FN_R_MAGIC0 ; 'F','N'
FN_PROTOVER     = FN_ARENA_BASE + FN_R_PROTO_VER
FN_MODE         = FN_ARENA_BASE + FN_R_MODE
FN_MAPPER       = FN_ARENA_BASE + FN_R_MAPPER
FN_LINK         = FN_ARENA_BASE + FN_R_LINK
FN_BOOTGOT      = FN_ARENA_BASE + FN_R_BOOT_GOT0
FN_BOOTTOT      = FN_ARENA_BASE + FN_R_BOOT_TOT0
FN_ARMED        = FN_ARENA_BASE + FN_R_ARMED
FN_STAGED       = FN_ARENA_BASE + FN_R_STAGED
FN_STAGEDKIND   = FN_ARENA_BASE + FN_R_STAGED_KIND
FN_STAGEDCRC    = FN_ARENA_BASE + FN_R_STAGED_CRC
FN_SWAPS        = FN_ARENA_BASE + FN_R_SWAPS

; registers (read FN_REGSEL + n, then FN_REGDATA + value)



; the claim, at $BFE0 in every FujiNet app
FN_CLAIM        = FN_CLAIM_ADDR

; 5200 hardware
GTIA            = $C000
COLPM0          = $C012
COLPF0          = $C016
COLPF1          = $C017
COLPF2          = $C018
COLPF3          = $C019
COLBK           = $C01A
PRIOR           = $C01B
GRACTL          = $C01D
CONSOL          = $C01F
TRIG0           = $C010
PAL             = $C014
ANTIC           = $D400
DMACTL          = $D400
CHACTL          = $D401
DLISTL          = $D402
DLISTH          = $D403
PMBASE          = $D407
CHBASE          = $D409
WSYNC           = $D40A
VCOUNT          = $D40B
NMIEN           = $D40E
NMIST           = $D40F
NMIRES          = $D40F
POKEY           = $E800
AUDF1           = $E800
AUDC1           = $E801
AUDCTL          = $E808
POT0            = $E800
KBCODE          = $E809
RANDOM          = $E80A
POTGO           = $E80B
IRQEN           = $E80E
IRQST           = $E80E
SKCTL           = $E80F
SKSTAT          = $E80F

; the BIOS's zero page, which a52init.s keeps the same
POKMSK          = $00
RTCLOKH         = $01
RTCLOKL         = $02
CRITIC          = $03
ATRACT          = $04
SDLSTL          = $05
SDLSTH          = $06
SDMCTL          = $07
PCOLR0          = $08
COLOR0          = $0C
COLOR1          = $0D
COLOR2          = $0E
COLOR3          = $0F
COLOR4          = $10
PADDL0          = $11

; ...and its vectors
VIMIRQ          = $0200
VVBLKI          = $0202
VVBLKD          = $0204
VDSLST          = $0206
VKYBDI          = $0208
VKYBDF          = $020A
VTRIGR          = $020C
VBRKOP          = $020E
VSERIN          = $0210
VTIMR4          = $021A

; client error codes (fujilib.s)
FNEOK     = FN_ERR_OK
FNEWAIT   = $FF                 ; the cart never answered at all
FNENAK    = $EE                 ; the server said NAK
FNENOC    = $FD                 ; no cartridge answered ('F','N' missing)
FNENARM   = $FC                 ; the swap was never armed

; FujiNet devices and commands
FNDEVF    = $70                 ; the FUJI device
FNCADPX   = $C4                 ; GET_ADAPTERCONFIG_EXTENDED
FNCMHST   = $F9                 ; MOUNT_HOST
FNCMIMG   = $F8                 ; MOUNT_IMAGE
FNCSDFP   = $E2                 ; SET_DEVICE_FULLPATH
FMREAD    = 1                   ; disk access mode: read

; the clients' zero page, clear of the BIOS's $00-$18
KEY       = $19                 ; last keypad code + 1, 0 = none (a52init.s)
FN_SEQ    = $E0                 ; the sequence we are waiting for
FN_CNT    = $E1                 ; frames left before giving up (2 bytes)
FN_DEV    = $E3                 ; transaction setup, read by fn_beg
FN_CMD    = $E4
FN_NPR    = $E5
FN_TMO    = $E6                 ; timeout, in seconds
FN_LAST   = $E7                 ; RTCLOKL as fn_wait last saw it
FN_PTR    = $E8                 ; a string pointer (2 bytes)
DISP_PTR  = $EA                 ; the text cursor (2 bytes)
DISP_TMP  = $EC

SCREEN    = $1000               ; 40 x 24, mode 2
