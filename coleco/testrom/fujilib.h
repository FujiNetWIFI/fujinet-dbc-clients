/* fujilib.h -- the console's half of the FujiNet mailbox, in C: the firmware's
 * fuji_mailbox.h names as CONSOLE addresses (image offset + $8000).
 *
 * Both directions are cartridge reads: reading $FD05 arms register 5 and $FE2A then sets it
 * to 0x2A; reading $FF41 appends 'A' to the TX stream. The reply is bytes the cart painted
 * at $F800, the whole 1K in one piece, so the client reads it in place: the console has
 * ~700 bytes of RAM to spare.
 */

#ifndef FUJILIB_H
#define FUJILIB_H

#include "fuji_mailbox.h"

#include <stdbool.h>

/* ---- cart -> console: repainted ROM ---- */
#define FN_REPLY    ((volatile unsigned char *)(FN_R_DATA + 0x8000))  /* 1024 bytes */
#define FN_REPLY_MAX (FN_R_SLICE_LEN * FN_R_NSLICES)

#define FN_ACKSEQ   (*(volatile unsigned char *)(FN_R_ACKSEQ + 0x8000))
#define FN_STATUS   (*(volatile unsigned char *)(FN_R_STATUS + 0x8000))
#define FN_ERRCODE  (*(volatile unsigned char *)(FN_R_ERR + 0x8000))
#define FN_REPLYCMD (*(volatile unsigned char *)(FN_R_REPLY_CMD + 0x8000))
#define FN_RXLEN_LO (*(volatile unsigned char *)(FN_R_RXLEN_LO + 0x8000))
#define FN_RXLEN_HI (*(volatile unsigned char *)(FN_R_RXLEN_HI + 0x8000))
#define FN_BOOTSTAT (*(volatile unsigned char *)(FN_R_BOOT_STATE + 0x8000))
#define FN_BOOTPCT  (*(volatile unsigned char *)(FN_R_BOOT_PCT + 0x8000))
#define FN_BOOTERR  (*(volatile unsigned char *)(FN_R_BOOT_ERR + 0x8000))
#define FN_MAGIC0   (*(volatile unsigned char *)(FN_R_MAGIC0 + 0x8000))
#define FN_MAGIC1   (*(volatile unsigned char *)(FN_R_MAGIC1 + 0x8000))
#define FN_PROTOVER (*(volatile unsigned char *)(FN_R_PROTO_VER + 0x8000))

/* ---- console -> cart: hotspot reads ---- */
#define FN_REGSEL   ((volatile unsigned char *)(FN_H_REGSEL + 0x8000))
#define FN_REGDAT   ((volatile unsigned char *)(FN_H_REGDATA + 0x8000))
#define FN_TXPAGE   ((volatile unsigned char *)(FN_H_DATA + 0x8000))
#define FN_SWAP     (*(volatile unsigned char *)(FN_H_REGSEL + FN_HOT_SWAP + 0x8000))
#define FN_BANKSEL  ((volatile unsigned char *)(FN_H_REGSEL + FN_HOT_BANK + 0x8000))  /* APPBANK: +n shows page n at $C000 */
#define FN_PAGE     ((volatile unsigned char *)0xC000)

/* Register file */
#define FNR_DEVICE   (FN_REG_DEVICE)
#define FNR_CMD      (FN_REG_CMD)
#define FNR_NPARAM   (FN_REG_NPARAM)
#define FNR_DATA_RST (FN_REG_DATA_RST)
#define FNR_RXSLICE  (FN_REG_RXSLICE)
#define FNR_SEQ      (FN_REG_SEQ)
#define FNR_BOOTLOCK (FN_REG_BOOTLOCK)


/* FujiBus */
#define FN_DEV_FUJINET 0x70
#define FN_ACK         0x06
#define FN_NAK         0x15

/* fn_commit() results: FN_ERR_* from fuji_mailbox.h, plus our own timeout. */
#define FN_OK        (FN_ERR_OK)
#define FN_ENOLINK   (FN_ERR_NOLINK)
#define FN_ETIMEOUT  (FN_ERR_TIMEOUT)
#define FN_EBADFRAME (FN_ERR_BADFRAME)
#define FN_ETOOBIG   (FN_ERR_TOOBIG)
#define FN_EWAIT     0xFF   /* the cart never answered at all */

/* Boot states */
#define FNB_IDLE   (FN_BOOT_IDLE)
#define FNB_XFER   (FN_BOOT_XFER)
#define FNB_READY  (FN_BOOT_READY)
#define FNB_FAILED (FN_BOOT_FAILED)

/* Is a FujiNet cartridge actually underneath us? On a plain ROM cart these
 * two addresses are whatever the game put there (or 0xFF). */
bool fn_present(void);

/* APPBANK: show page `page` at $C000. Out-of-range pages are ignored. */
void fn_bank(unsigned char page);

/* Begin a transaction: rewind the outgoing stream and address a device. */
void fn_start(unsigned char device, unsigned char command);

/* Parameters, in order, before any payload. */
void fn_param8(unsigned char value);
void fn_param16(unsigned int value);

/* Payload. fn_tx_padded streams a NUL-terminated string and then pads with
 * NULs to `total` bytes -- SET_DEVICE_FULLPATH and OPEN_DIRECTORY take a
 * fixed 256-byte buffer and a short one is rejected on the ESP32 side. */
void fn_tx(unsigned char byte);
void fn_tx_bytes(const unsigned char *src, unsigned int count);
void fn_tx_padded(const char *str, unsigned int total);

/* Launch, and wait for the reply. Returns FN_OK / FN_E*. The sequence number is the cart's
 * FN_ACKSEQ + 1, never a variable of ours: a console RESET doesn't reset the cart, and a
 * replayed number is never answered. */
unsigned char fn_commit(void);

/* Did the far side ACK? Only meaningful after fn_commit() == FN_OK. */
bool fn_acked(void);

/* Length of the reply currently in FN_REPLY. */
unsigned int fn_reply_len(void);

/* Arm and take the ROM swap. Does not return. */
void fn_boot_swap(void);

/* Streaming out of the reply window, which only a SEQ commit repaints: a name for
 * SET_DEVICE_FULLPATH or OPEN_DIRECTORY's 256-byte buffer goes from the reply straight into
 * the TX stream, padded to `total`, without passing through console RAM. */
void fn_tx_path(const char *prefix, volatile unsigned char *name,
                unsigned int total);

/* Stream `count` reply bytes from `off` into the payload; WRITE_HOST_SLOTS sends the eight
 * slots it read back this way, with only the edited one from RAM. */
void fn_tx_from_reply(unsigned int off, unsigned int count);

#endif /* FUJILIB_H */
