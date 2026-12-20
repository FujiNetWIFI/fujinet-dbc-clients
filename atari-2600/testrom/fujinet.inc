; fujinet.inc -- equates for the FujiNet cartridge mailbox, from fuji_mailbox.inc,
; which build.sh generates from the firmware's fuji_mailbox.h.
;
; Include it before the ORG and fujilib.inc inside it: code included early
; assembles at $0000, and every JSR to it becomes `20 00 00`.

        INCLUDE "fuji_mailbox.inc"

; ---------------- cart -> console, painted ----------------
FNTEXT  EQU     FN_T_BASE       ; six 128-byte text planes
FNRPLY  EQU     FN_R_DATA       ; the reply window, 512 bytes
FNACKS  EQU     FN_R_ACKSEQ     ; echoes SEQ when the reply is ready
FNSTAT  EQU     FN_R_STATUS     ; bit0 link up, bit1 busy
FNERR   EQU     FN_R_ERR        ; FNE* below
FNRCMD  EQU     FN_R_REPLY_CMD  ; $06 ACK / $15 NAK
FNRXLO  EQU     FN_R_RXLEN_LO   ; reply length, little-endian
FNRXHI  EQU     FN_R_RXLEN_HI
FNBST   EQU     FN_R_BOOT_STATE ; boot state
FNBPC   EQU     FN_R_BOOT_PCT   ; boot percent
FNBER   EQU     FN_R_BOOT_ERR   ; boot error
FNMAG0  EQU     FN_R_MAGIC0     ; 'F'
FNMAG1  EQU     FN_R_MAGIC1     ; 'N'
FNPVER  EQU     FN_R_PROTO_VER
FNSECH  EQU     FN_R_SLICE_ECHO ; slice echo, published last after a repaint
FNBTXG  EQU     FN_B_TEXTGEN    ; last text row rendered, plus a toggle
FNBBNK  EQU     FN_B_BANK       ; the live bank
FNBFLG  EQU     FN_B_FLAGS      ; bit0 armed, bit1 claim honored
FNPLNL  EQU     FN_B_PATHLEN    ; path buffer length, little-endian
FNPLNH  EQU     FN_B_PATHLEN + 1

; ---------------- console -> cart, write-only ----------------
; NEVER READ THESE PAGES. The cart does not drive them -- not driving them is
; exactly what lets it sample the data bus -- so a read returns the floating
; bus, and worse, is decoded as an access.
FNRSEL  EQU     FN_H_REGSEL                 ; + n (n < $80): arm register n
FNCMT   EQU     FN_H_REGSEL + FN_HOT_COMMIT ; commit the armed register with this data
FNTX    EQU     FN_TX_BASE                  ; a write anywhere in the page appends

; Registers, unchanged from the sibling ports so fujimail.c compiles verbatim.
FR_DEV  EQU     FN_REG_DEVICE
FR_CMD  EQU     FN_REG_CMD
FR_NPAR EQU     FN_REG_NPARAM
FR_DRST EQU     FN_REG_DATA_RST ; any value: rewind the TX write pointer
FR_RXSL EQU     FN_REG_RXSLICE
FR_SEQ  EQU     FN_REG_SEQ      ; nonzero and != ACKSEQ: launch
FR_BLCK EQU     FN_REG_BOOTLOCK ; FNBLKM: arm the ROM swap

; One-shot operations, in the bit7-set half of the control page.
FH_BANK EQU     FN_HOT_BANK
FH_TROW EQU     FN_HOT_TROW
FH_TCHR EQU     FN_HOT_TCHR
FH_TEND EQU     FN_HOT_TEND
FH_PATHC EQU    FN_HOT_PATH_CH  ; append A to the cartridge path buffer
FH_PATHO EQU    FN_HOT_PATH_OP  ; act on it: FP_* below
FP_RST  EQU     FN_PATH_RST
FP_POP  EQU     FN_PATH_POP
FP_TX   EQU     FN_PATH_TX
FP_TXRAW EQU    FN_PATH_TXRAW
FH_ARM1 EQU     FN_HOT_ARM1
FH_ARM2 EQU     FN_HOT_ARM2
FH_SWAP EQU     FN_HOT_SWAP

FNAM1   EQU     FN_ARM_MAGIC1     ; the arming pair
FNAM2   EQU     FN_ARM_MAGIC2
FNBLKM  EQU     FN_BOOTLOCK_MAGIC ; bootlock

FNTCOL  EQU     FN_T_COLS       ; text columns

; $1F20-$1FFB is the client's fixed tail: the cold stub, the bank trampolines,
; and anything else that must be at the same address from every bank.
FNTAIL  EQU     FN_FIXED_TAIL

; Devices and commands, from include/fujiCommandID.h and fujiDeviceID.h.
FNDEVF  EQU     $70             ; the FUJI device
FNDEVN  EQU     $71             ; N1:
FNCADPX EQU     $C4             ; GET_ADAPTERCONFIG_EXTENDED
FNCMHST EQU     $F9             ; MOUNT_HOST
FNCMIMG EQU     $F8             ; MOUNT_IMAGE
FNCSDFP EQU     $E2             ; SET_DEVICE_FULLPATH
FNCRHST EQU     $F4             ; READ_HOST_SLOTS
FNCODIR EQU     $F7             ; OPEN_DIRECTORY
FNCRDIR EQU     $F6             ; READ_DIR_ENTRY
FNCCDIR EQU     $F5             ; CLOSE_DIRECTORY
FNCSDPS EQU     $E4             ; SET_DIRECTORY_POSITION

FMREAD  EQU     1               ; disk access mode: read

; FN_R_BOOT_STATE values.
FNBIDL  EQU     FN_BOOT_IDLE
FNBXFR  EQU     FN_BOOT_XFER
FNBRDY  EQU     FN_BOOT_READY
FNBFAIL EQU     FN_BOOT_FAILED

FNEOK   EQU     FN_ERR_OK
FNEWAIT EQU     $FF             ; the cart never answered at all
FNENAK  EQU     $EE             ; the server said NAK
FNENOC  EQU     $FD             ; no cartridge answered at all -- deliberately
                                ;   not 1, which is FN_ERR_NOLINK

; ---------------- zero page ----------------
FNSEQ   EQU     $80             ; the sequence we are waiting for
FNCNT   EQU     $83             ; timeout quanta remaining
FNDEV   EQU     $86             ; transaction setup, read by FNBEG
FNCMD   EQU     $87
FNNPR   EQU     $88
FNTMO   EQU     $89             ; timeout in ~0.6s quanta
FNPTRL  EQU     $8A
FNPTRH  EQU     $8B
FNPCNT  EQU     $8E             ; bytes written into the current path payload
INCUR   EQU     $A8             ; input, above the swap stub's landing ground
INPREV  EQU     $A9


; ---------------- input ----------------
; Joystick 0 in SWCHA bits 7-4 and the console switches in SWCHB, all active
; low, folded by INSCAN into one active-high byte.
IN_UP   EQU     $01
IN_DOWN EQU     $02
IN_LEFT EQU     $04
IN_RIGHT EQU    $08
IN_FIRE EQU     $10
IN_SEL  EQU     $20
IN_RST  EQU     $40
