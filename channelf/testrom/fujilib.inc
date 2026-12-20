; ---------------------------------------------------------------------------
; fujilib.inc -- the console half of the FujiNet mailbox, in F8 assembly.
;
; The mailbox names come from fuji_mailbox.inc, which build.sh generates from
; the firmware's fuji_mailbox.h.
;
; Console -> cart is an ordinary store. A register write is one store (address
; picks the register, data is the value); DEVICE, CMD and NPARAM are
; consecutive, so three STs off one DCI. The TX stream appends on a write
; anywhere in its page.
;
; Never run more than 256 STs from one DCI FNTX: DC0 wraps into BIOS ROM and
; the tail is silently dropped. Re-issue FNTXP between the parameter bytes and
; a 256-byte payload.
;
; Register use: FNGO owns r9. FNBEG takes r0/r1/r2. Nothing here calls
; anything else: the F8 keeps one return address.
; ---------------------------------------------------------------------------

	INCLUDE "fuji_mailbox.inc"

; --- painted status page ($FC00) ---
FNACKSQ	EQU FN_ARENA_BASE + FN_R_ACKSEQ     ; echoes SEQ when the reply is ready
FNSTATE	EQU FN_ARENA_BASE + FN_R_STATUS     ; bit0 link up, bit1 busy
FNERR	EQU FN_ARENA_BASE + FN_R_ERR          ; FN_ERR_* of the last transaction
FNRCMD	EQU FN_ARENA_BASE + FN_R_REPLY_CMD   ; $06 ACK / $15 NAK
FNRXLO	EQU FN_ARENA_BASE + FN_R_RXLEN_LO    ; reply length, little-endian
FNRXHI	EQU FN_ARENA_BASE + FN_R_RXLEN_HI
FNBSTAT	EQU FN_ARENA_BASE + FN_R_BOOT_STATE ; boot state
FNBPCT	EQU FN_ARENA_BASE + FN_R_BOOT_PCT    ; boot progress, 0-100
FNBERR	EQU FN_ARENA_BASE + FN_R_BOOT_ERR
FNMAG0	EQU FN_ARENA_BASE + FN_R_MAGIC0      ; 'F'
FNMAG1	EQU FN_ARENA_BASE + FN_R_MAGIC1      ; 'N'
FNPVER	EQU FN_ARENA_BASE + FN_R_PROTO_VER   ; 2 = APPBANK pages and the tick
FNSECHO	EQU FN_ARENA_BASE + FN_R_SLICE_ECHO
FNTICK	EQU FN_ARENA_BASE + FN_R_TICK_LO     ; 60 Hz free-running count, LE: read HI, LO, HI

FNREPLY	EQU FN_ARENA_BASE + FN_R_DATA ; the whole 1K reply, read in place
FNRSIZE	EQU FN_R_SLICE_LEN * FN_R_NSLICES

; --- the ROM window, and the claim that keeps the mailbox alive across a boot ---

; --- console -> cart ---
FNREG	EQU FN_ARENA_BASE + FN_H_REGSEL                ; store V at +n: register n = V
FNSWAP	EQU FN_ARENA_BASE + FN_H_REGSEL + FN_HOT_SWAP ; store anything: serve the staged image
FNBANK	EQU FN_ARENA_BASE + FN_H_REGSEL + FN_HOT_BANK ; store anything at +n: APPBANK page n at $4800

; --- APPBANK: 16K fixed + 8K pages, one at a time in the page window ---
FN_WIN	EQU FN_APP_WIN              ; console address of the selected page
FN_PGSZ	EQU FN_APP_PAGE            ; 8K
FNTX	EQU FN_ARENA_BASE + FN_H_DATA ; store anywhere in the page: append

; --- register numbers ---
FR_DEV	EQU FN_REG_DEVICE
FR_CMD	EQU FN_REG_CMD
FR_NPAR	EQU FN_REG_NPARAM
FR_DRST	EQU FN_REG_DATA_RST
FR_SLIC	EQU FN_REG_RXSLICE
FR_SEQ	EQU FN_REG_SEQ
FR_BLOK	EQU FN_REG_BOOTLOCK
FR_BSL1	EQU FN_REG_BOOTSEL_1
FR_BSL2	EQU FN_REG_BOOTSEL_2

FN_BLKM	EQU FN_BOOTLOCK_MAGIC ; BOOTLOCK magic

; --- boot states ---
FNB_IDL	EQU FN_BOOT_IDLE
FNB_XFR	EQU FN_BOOT_XFER
FNB_RDY	EQU FN_BOOT_READY
FNB_FAIL EQU FN_BOOT_FAILED

; --- error codes ---
FNE_OK	EQU FN_ERR_OK
FNE_NOL	EQU FN_ERR_NOLINK
FNE_TMO	EQU FN_ERR_TIMEOUT
FNE_BAD	EQU FN_ERR_BADFRAME
FNE_BIG	EQU FN_ERR_TOOBIG

; --- FujiBus devices and the commands this port uses ---
FD_FUJI	EQU 070H
FD_NET	EQU 071H

FC_ADPTX EQU 0C4H		; GET_ADAPTERCONFIG_EXTENDED
FC_MHOST EQU 0F9H		; MOUNT_HOST
FC_MIMG	EQU 0F8H		; MOUNT_IMAGE
FC_SDFP	EQU 0E2H		; SET_DEVICE_FULLPATH
FC_RHOST EQU 0F4H		; READ_HOST_SLOTS
FC_WHOST EQU 0F3H		; WRITE_HOST_SLOTS
FC_ODIR	EQU 0F7H		; OPEN_DIRECTORY
FC_RDIR	EQU 0F6H		; READ_DIR_ENTRY
FC_CDIR	EQU 0F5H		; CLOSE_DIRECTORY
FC_SDPOS EQU 0E4H		; SET_DIRECTORY_POSITION
FC_SSSID EQU 0FBH		; SET_SSID
FC_SCAN	EQU 0FDH		; SCAN_NETWORKS
FC_SCANR EQU 0FCH		; GET_SCAN_RESULT
FC_WIFIS EQU 0FAH		; GET_WIFISTATUS
FC_WIFIE EQU 0EAH		; GET_WIFI_ENABLED
FC_GSSID EQU 0FEH		; GET_SSID
FC_COPY	EQU 0D8H		; COPY_FILE

; ---------------------------------------------------------------------------
; FNCHK -- is a FujiNet cart answering? Returns with Z set if so.
;   Clobbers A, DC0.
; ---------------------------------------------------------------------------
FNCHK:	DCI FNMAG0
	LM
	CI 'F'
	BNZ FNCHKX
	LM			; DC0 already advanced to FNMAG1
	CI 'N'
FNCHKX:	POP

; ---------------------------------------------------------------------------
; FNTXP -- point DC0 at the TX stream. Call before every run of at most 256
;   stores; see the rule at the top of this file.
;   Clobbers DC0.
; ---------------------------------------------------------------------------
FNTXP:	DCI FNTX
	POP

; ---------------------------------------------------------------------------
; FNBEG -- start building a transaction.
;   r0 = device, r1 = command, r2 = nparam.
;   Rewinds the TX write pointer and leaves DC0 on the TX page.
;   Clobbers A, DC0.
; ---------------------------------------------------------------------------
FNBEG:	DCI FNREG+FR_DEV
	LR A,0
	ST			; register 0 = device
	LR A,1
	ST			; register 1 = command
	LR A,2
	ST			; register 2 = nparam
	DCI FNREG+FR_DRST
	CLR
	ST			; register 5, any value: rewind TX
	DCI FNTX
	POP

; ---------------------------------------------------------------------------
; FNGO -- commit the transaction and wait for the reply.
;   Returns A = FN_ERR_* of the transaction. Clobbers A, r9, DC0.
;
;   SEQ is the cart's persisted ACKSEQ + 1, never a RAM counter: a console
;   reset restarts this program but not the cart, and a replayed SEQ would
;   read a stale reply as fresh.
; ---------------------------------------------------------------------------
FNGO:	DCI FNACKSQ
	LM			; A = the cart's last acknowledged sequence
	INC
	BNZ FNGO1
	LIS 1			; 0 is reserved as "never used": wrap 255 -> 1
FNGO1:	LR 9,A
	DCI FNREG+FR_SEQ
	ST			; launching the transaction is this single store
FNGO2:	DCI FNACKSQ
	LM
	XS 9
	BNZ FNGO2		; ACKSEQ is published LAST, after the whole reply
	DCI FNERR
	LM
	POP

; ---------------------------------------------------------------------------
; FNRXL -- reply length into r0 (low) and r1 (high).
;   Clobbers A, DC0.
; ---------------------------------------------------------------------------
FNRXL:	DCI FNRXLO
	LM
	LR 0,A
	LM
	LR 1,A
	POP

; ---------------------------------------------------------------------------
; FNPB -- append a one-byte parameter: the size byte 1, then the value in r0.
;   Takes its value in r0, not A: A does not survive a PI (see DHEXS).
;
;   Re-points DC0 at the TX page, since any DCI since FNBEG would send the
;   bytes into RAM; the write cursor lives in the cart, so this cannot rewind.
;   Clobbers A, DC0.
; ---------------------------------------------------------------------------
FNPB:	DCI FNTX
	LIS 1
	ST			; parameter size
	LR A,0
	ST			; parameter value, little-endian
	POP

; ---------------------------------------------------------------------------
; FNPATH -- append the NUL-terminated string at DC1 to the TX stream, padded
;   with NULs to exactly 256 bytes. OPEN_DIRECTORY and SET_DEVICE_FULLPATH both
;   require the full 256; a short one fails the server's read.
;
;   Caller: DCI <path>, XDC, PI FNPATH. Re-points DC0 at the TX page, which
;   keeps the 256-store run legal after the parameter bytes.
;
;   Clobbers A, r0, DC0, DC1.
; ---------------------------------------------------------------------------
FNPATH:	DCI FNTX
	CLR
	LR 0,A			; 256 iterations, counted by DS wrapping 0 -> 0
FNPA1:	XDC			; DC0 = path, DC1 = TX
	LM
	XDC			; DC0 = TX, DC1 = path+1
	CI 0
	BZ FNPA2		; terminator: stop copying, start padding
	ST
	DS 0
	BNZ FNPA1
	POP			; exactly 256 path bytes; no padding needed
FNPA2:	CLR
FNPA3:	ST
	DS 0
	BNZ FNPA3
	POP

; ---------------------------------------------------------------------------
; FNACK -- did the last transaction both succeed and get an ACK?
;   Returns A = 0 on success, or the FN_ERR_* code, or $EE for a NAK.
;   Clobbers A, DC0.
; ---------------------------------------------------------------------------
FNACK:	DCI FNERR
	LM
	CI 0
	BNZ FNACKX		; a transport error: report it as-is
	DCI FNRCMD
	LM
	CI 006H			; ACK
	BZ FNACKO
	LI 0EEH			; the server said NAK
	POP
FNACKO:	CLR
FNACKX:	POP

; ---------------------------------------------------------------------------
; FNPW -- append a two-byte parameter: the size byte 2, then r0 (low) and
;   r1 (high), little-endian. Points DC0 at the TX page itself; see FNPB.
;   Clobbers A, DC0.
; ---------------------------------------------------------------------------
FNPW:	DCI FNTX
	LIS 2
	ST
	LR A,0
	ST
	LR A,1
	ST
	POP

; ---------------------------------------------------------------------------
; FNEOF -- is the reply the two-byte $7F,$7F end-of-directory marker?
;   Returns with Z set at end of directory.
;
;   Never read past it: a fujinet-pc SD host then returns ".." repeatedly, and
;   every later SET_DIRECTORY_POSITION NAKs for the rest of the session.
;   Clobbers A, DC0.
; ---------------------------------------------------------------------------
FNEOF:	DCI FNREPLY
	LM
	CI 07FH
	BNZ FNEOFX
	LM
	CI 07FH
FNEOFX:	POP
