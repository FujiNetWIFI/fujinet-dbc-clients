; o2fuji.inc -- what the 8048 clients share. The mailbox names come from
; fuji_mailbox.inc, which build.sh generates from the firmware's fuji_mailbox.h.
;
; Console -> cart is MOVX writes to the external-data window (P13 high, P14 low,
; P16 low); cart -> console is MOVP reads out of program page $F00.

    include "fuji_mailbox.inc"

FUJI_DEVICEID   equ 070h
FUJICMD_GET_ADAPTERCONFIG_EXTENDED equ 0C4h
FUJICMD_MOUNT_HOST                 equ 0F9h
FUJICMD_MOUNT_IMAGE                equ 0F8h
FUJICMD_SET_DEVICE_FULLPATH        equ 0E2h
FUJICMD_ACK     equ 006h
FUJICMD_NAK     equ 015h

FUJICMD_READ_HOST_SLOTS            equ 0F4h
FUJICMD_OPEN_DIRECTORY             equ 0F7h
FUJICMD_READ_DIR_ENTRY             equ 0F6h
FUJICMD_CLOSE_DIRECTORY            equ 0F5h
FUJICMD_SET_DIRECTORY_POSITION     equ 0E4h

MODE_READ       equ 1

; Internal RAM: $00-$07 register bank 0, $08-$17 the stack; client scratch at $20.
V_SLICE  equ 020h           ; which reply slice is currently published
V_HOST   equ 021h           ; highlighted host slot
V_POS    equ 022h           ; directory entry index
V_STATE  equ 023h
V_STAT   equ 028h           ; 4 bytes: the quad-row status cell
V_NAME   equ 030h           ; NAMELEN bytes: the entry name being displayed
NAMELEN  equ 12             ; display width, and all the RAM a name gets
PATHLEN  equ 64             ; full length asked for when building a boot path;
                            ; must stay inside one 208-byte reply slice

; Quad characters are drawn 16 pixels apart, so only about ten fit on the
; 160-pixel screen: the 12 single characters carry the name, one quad group a
; 4-character status cell.
QY       equ 24             ; quad row: the status cell
QX       equ 16
NX       equ 32             ; single-character row: the name
QDELTA   equ (CMAP_YP-QY)/2 ; character-map bias correction for the quad row

; External-data window: P13 high, P14 low; P16 must stay low or the cartridge
; write strobe is gated off.
P1_SEL_XRAM equ P1_BANK0|P1_BANK1|P1_KBD|P1_VDC|P1_NC|P1_LUM
