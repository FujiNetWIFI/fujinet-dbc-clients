; fujinet.inc -- the cart's mailbox and the 7800's registers, for ca65.
; The mailbox names come from fuji_mailbox.inc, which build.sh generates from
; the firmware's fuji_mailbox.h.
;
; Write pages take plain STA/STX/STY only: a read-modify-write instruction
; writes the old value first, which the cart sees as a stray event.

.include "fuji_mailbox.inc"

FN_LOADER       = FN_LOADER_BASE              ; the loader (cart-served, 512 bytes)
FN_REPLY        = FN_ARENA_BASE + FN_R_DATA   ; 1K reply window
FN_STATUS       = FN_ARENA_BASE + FN_R_BASE   ; status page
FN_REGSEL       = FN_ARENA_BASE + FN_H_REGSEL ; write V to +n: register n = V
FN_TXDATA       = FN_ARENA_BASE + FN_H_DATA   ; write anywhere: append one TX byte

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
FN_LOADSTATE    = FN_ARENA_BASE + FN_R_LOAD_STATE
FN_LOADDST      = FN_ARENA_BASE + FN_R_LOAD_DST
FN_LOADN        = FN_ARENA_BASE + FN_R_LOAD_N
FN_LOADSEQ      = FN_ARENA_BASE + FN_R_LOAD_SEQ
FN_LOADPCT      = FN_ARENA_BASE + FN_R_LOAD_PCT
FN_MODE         = FN_ARENA_BASE + FN_R_MODE
FN_MAPPER       = FN_ARENA_BASE + FN_R_MAPPER
FN_LINK         = FN_ARENA_BASE + FN_R_LINK
FN_BOOTGOT      = FN_ARENA_BASE + FN_R_BOOT_GOT0
FN_BOOTTOT      = FN_ARENA_BASE + FN_R_BOOT_TOT0
FN_INPTCTRL     = FN_ARENA_BASE + FN_R_INPTCTRL
FN_INPTLOCK     = FN_ARENA_BASE + FN_R_INPT_LOCK
FN_TV           = FN_ARENA_BASE + FN_R_TV
FN_STAGED       = FN_ARENA_BASE + FN_R_STAGED
FN_STAGEDKIND   = FN_ARENA_BASE + FN_R_STAGED_KIND
FN_STAGEDCRC    = FN_ARENA_BASE + FN_R_STAGED_CRC
FN_HANDOVER     = FN_ARENA_BASE + FN_R_HANDOVER
FN_HSC          = FN_ARENA_BASE + FN_R_HSC
FN_DIAGRMW      = FN_ARENA_BASE + FN_R_DIAG_RMW

; registers (write to FN_REGSEL + n)



; the claim, at $FF70 in every FujiNet app
FN_CLAIM        = FN_CLAIM_ADDR

; 7800 hardware
INPTCTRL        = $01           ; write-only; any TIA write reaches it until locked
INPT4           = $0C           ; left fire (one-button mode)
INPT5           = $0D
INPT0           = $08           ; left buttons (two-button mode)
INPT1           = $09
BACKGRND        = $20
P0C1            = $21
P0C2            = $22
P0C3            = $23
MWSYNC          = $24
P1C1            = $25
P1C2            = $26
P1C3            = $27
MSTAT           = $28           ; bit 7: VBLANK
P2C1            = $29
P2C2            = $2A
P2C3            = $2B
DPPH            = $2C
P3C1            = $2D
P3C2            = $2E
P3C3            = $2F
DPPL            = $30
P4C1            = $31
P4C2            = $32
P4C3            = $33
CHARBASE        = $34
P5C1            = $35
P5C2            = $36
P5C3            = $37
OFFSET          = $38
P6C1            = $39
P6C2            = $3A
P6C3            = $3B
CTRL            = $3C
P7C1            = $3D
P7C2            = $3E
P7C3            = $3F
SWCHA           = $280
CTLSWA          = $281
SWCHB           = $282
CTLSWB          = $283

; client error codes (fujilib.s)
FNEOK     = FN_ERR_OK
FNEWAIT   = $FF                 ; the cart never answered at all
FNENAK    = $EE                 ; the server said NAK
FNENOC    = $FD                 ; no cartridge answered ('F','N' missing)

; FujiNet devices and commands
FNDEVF    = $70                 ; the FUJI device
FNCADPX   = $C4                 ; GET_ADAPTERCONFIG_EXTENDED
FNCMHST   = $F9                 ; MOUNT_HOST
FNCMIMG   = $F8                 ; MOUNT_IMAGE
FNCSDFP   = $E2                 ; SET_DEVICE_FULLPATH
FMREAD    = 1                   ; disk access mode: read

; the clients' zero page, clear of what the loader uses ($80-$89)
FN_SEQ    = $E0                 ; the sequence we are waiting for
FN_CNT    = $E1                 ; timeout quanta remaining
FN_DEV    = $E2                 ; transaction setup, read by fn_beg
FN_CMD    = $E3
FN_NPR    = $E4
FN_TMO    = $E5                 ; timeout, in ~0.7 s quanta
FN_PTR    = $E6                 ; a string pointer (2 bytes)
DISP_PTR  = $E8                 ; the text cursor (2 bytes)
DISP_TMP  = $EA
