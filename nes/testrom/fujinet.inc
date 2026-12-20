; fujinet.inc -- equates for the FujiNet cartridge mailbox on the NES.
;
; The mailbox names come from fuji_mailbox.inc, which build.sh generates from
; the firmware's fuji_mailbox.h; console address = FN_ARENA_BASE + offset.
;
; Only STA/STX/STY to $5500-$57FF, plain or indexed. An RMW instruction writes
; the old value back first, a spurious event; tools/checkrom.py rejects it.

.include "fuji_mailbox.inc"

; ---------------- cart -> console, painted ----------------
FN_RPLY   = FN_ARENA_BASE + FN_R_DATA       ; the 1K reply window (also the loader's slices)
FN_ACKS   = FN_ARENA_BASE + FN_R_ACKSEQ     ; echoes SEQ when the reply is ready
FN_STAT   = FN_ARENA_BASE + FN_R_STATUS     ; bit0 link up, bit1 busy
FN_ERR    = FN_ARENA_BASE + FN_R_ERR        ; FNE* below
FN_RCMD   = FN_ARENA_BASE + FN_R_REPLY_CMD  ; $06 ACK / $15 NAK
FN_RXLO   = FN_ARENA_BASE + FN_R_RXLEN_LO   ; reply length, little-endian
FN_RXHI   = FN_ARENA_BASE + FN_R_RXLEN_HI
FN_BST    = FN_ARENA_BASE + FN_R_BOOT_STATE ; boot state
FN_BPC    = FN_ARENA_BASE + FN_R_BOOT_PCT   ; boot percent
FN_BER    = FN_ARENA_BASE + FN_R_BOOT_ERR   ; boot error
FN_MAG0   = FN_ARENA_BASE + FN_R_MAGIC0     ; 'F'
FN_MAG1   = FN_ARENA_BASE + FN_R_MAGIC1     ; 'N'
FN_PVER   = FN_ARENA_BASE + FN_R_PROTO_VER
FN_SECH   = FN_ARENA_BASE + FN_R_SLICE_ECHO ; slice echo
FN_LSTATE = FN_ARENA_BASE + FN_R_LOAD_STATE ; loader: FN_L* below
FN_LDST   = FN_ARENA_BASE + FN_R_LOAD_DST   ; loader: 0 PRG, 1 CHR
FN_LOFF   = FN_ARENA_BASE + FN_R_LOAD_OFF   ; loader: 1K index in the 8K window, 0-7
FN_LSEQ   = FN_ARENA_BASE + FN_R_LOAD_SEQ   ; loader: bumps per slice, published last
FN_LPCT   = FN_ARENA_BASE + FN_R_LOAD_PCT
FN_SRAMST = FN_ARENA_BASE + FN_R_SRAM_STATE ; 1 once the '595 has SRAM_EN on
FN_DRMW   = FN_ARENA_BASE + FN_R_DIAG_RMW   ; RMW dummy writes the cart dropped
FN_MAPPER = FN_ARENA_BASE + FN_R_MAPPER
FN_LINK   = FN_ARENA_BASE + FN_R_LINK

; ---------------- console -> cart, write-only ----------------
FN_RSEL   = FN_ARENA_BASE + FN_H_REGSEL  ; write V to +n (n < $80): register n = V
FN_RDAT   = FN_ARENA_BASE + FN_H_REGDATA ; raw REGDATA half; unused by clients
FN_TX     = FN_ARENA_BASE + FN_H_DATA    ; a write anywhere in the page appends
FN_LDROM  = FN_ARENA_BASE + FN_LOADER    ; the loader ROM: JMP here to boot a staged image

; Registers.
FR_DEV    = FN_REG_DEVICE
FR_CMD    = FN_REG_CMD
FR_NPAR   = FN_REG_NPARAM
FR_DRST   = FN_REG_DATA_RST     ; any value: rewind the TX write pointer
FR_RXSL   = FN_REG_RXSLICE
FR_SEQ    = FN_REG_SEQ          ; nonzero and != ACKSEQ: launch
FR_BLCK   = FN_REG_BOOTLOCK     ; FN_BLKM: arm the image load
FR_BSEL1  = FN_REG_BOOTSEL_1
FR_BSEL2  = FN_REG_BOOTSEL_2
FR_SACK   = FN_REG_SLICE_ACK    ; loader: slice copied

FH_SWAP   = FN_HOT_SWAP         ; one-shot: begin loading the staged image
FN_BLKM   = FN_BOOTLOCK_MAGIC   ; bootlock magic

; Boot state.
FN_BIDL   = FN_BOOT_IDLE
FN_BXFR   = FN_BOOT_XFER
FN_BRDY   = FN_BOOT_READY
FN_BFAIL  = FN_BOOT_FAILED

; Loader state.
FN_LIDLE  = FN_LOAD_IDLE
FN_LSLICE = FN_LOAD_SLICE
FN_LDONE  = FN_LOAD_DONE
FN_LFAIL  = FN_LOAD_FAILED

; Errors, as fn_go / fn_ack return them in A.
FNEOK     = FN_ERR_OK
FNEWAIT   = $FF                 ; the cart never answered at all
FNENAK    = $EE                 ; the server said NAK
FNENOC    = $FD                 ; no cartridge answered ('F','N' missing)

; Devices and commands, from include/fujiDeviceID.h and fujiCommandID.h.
FNDEVF    = $70                 ; the FUJI device
FNDEVN    = $71                 ; N1:
FNCADPX   = $C4                 ; GET_ADAPTERCONFIG_EXTENDED
FNCMHST   = $F9                 ; MOUNT_HOST
FNCMIMG   = $F8                 ; MOUNT_IMAGE
FNCSDFP   = $E2                 ; SET_DEVICE_FULLPATH
FNCRHST   = $F4                 ; READ_HOST_SLOTS
FNCODIR   = $F7                 ; OPEN_DIRECTORY
FNCRDIR   = $F6                 ; READ_DIR_ENTRY
FNCCDIR   = $F5                 ; CLOSE_DIRECTORY
FNCSDPS   = $E4                 ; SET_DIRECTORY_POSITION
FMREAD    = 1                   ; disk access mode: read

; ---------------- zero page the library owns ($E0-$EF) ----------------
FN_SEQ    = $E0                 ; the sequence we are waiting for
FN_CNT    = $E1                 ; timeout quanta remaining
FN_DEV    = $E2                 ; transaction setup, read by fn_beg
FN_CMD    = $E3
FN_NPR    = $E4
FN_TMO    = $E5                 ; timeout, in ~0.7 s quanta
FN_PTR    = $E6                 ; a string pointer (2 bytes)
FN_PCNT   = $E8                 ; bytes in the current path payload

; PPU and APU, for the clients.
PPU_CTRL   = $2000
PPU_MASK   = $2001
PPU_STATUS = $2002
PPU_OAMADDR = $2003
PPU_SCROLL = $2005
PPU_ADDR   = $2006
PPU_DATA   = $2007
APU_DMC    = $4010
APU_STATUS = $4015
APU_FRAME  = $4017
JOY1       = $4016
