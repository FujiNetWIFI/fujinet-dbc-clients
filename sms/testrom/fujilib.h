/* fujilib.h -- the console's half of the FujiNet mailbox, in C.
 *
 * The mailbox names come from the firmware's fuji_mailbox.h.
 * Console -> cart is a store to a hotspot page; cart -> console is memory the
 * cart paints, read in place.
 */

#ifndef FUJILIB_H
#define FUJILIB_H

#include "fuji_mailbox.h"

#include <stdbool.h>

/* ---- cart -> console ---- */
#define FN_REPLY     ((volatile unsigned char *)(FN_ARENA_BASE + FN_R_DATA))     /* 1024 bytes */
#define FN_REPLY_MAX (FN_R_SLICE_LEN * FN_R_NSLICES)

#define FN_ACKSEQ    (*(volatile unsigned char *)(FN_ARENA_BASE + FN_R_ACKSEQ))
#define FN_STATUS    (*(volatile unsigned char *)(FN_ARENA_BASE + FN_R_STATUS))
#define FN_ERRCODE   (*(volatile unsigned char *)(FN_ARENA_BASE + FN_R_ERR))
#define FN_REPLYCMD  (*(volatile unsigned char *)(FN_ARENA_BASE + FN_R_REPLY_CMD))
#define FN_RXLEN_LO  (*(volatile unsigned char *)(FN_ARENA_BASE + FN_R_RXLEN_LO))
#define FN_RXLEN_HI  (*(volatile unsigned char *)(FN_ARENA_BASE + FN_R_RXLEN_HI))
#define FN_BOOTSTAT  (*(volatile unsigned char *)(FN_ARENA_BASE + FN_R_BOOT_STATE))
#define FN_BOOTPCT   (*(volatile unsigned char *)(FN_ARENA_BASE + FN_R_BOOT_PCT))
#define FN_BOOTERR   (*(volatile unsigned char *)(FN_ARENA_BASE + FN_R_BOOT_ERR))
#define FN_MAGIC0    (*(volatile unsigned char *)(FN_ARENA_BASE + FN_R_MAGIC0))
#define FN_MAGIC1    (*(volatile unsigned char *)(FN_ARENA_BASE + FN_R_MAGIC1))
#define FN_PROTOVER  (*(volatile unsigned char *)(FN_ARENA_BASE + FN_R_PROTO_VER))
#define FN_MODE      (*(volatile unsigned char *)(FN_ARENA_BASE + FN_R_MODE))
#define FN_LINK      (*(volatile unsigned char *)(FN_ARENA_BASE + FN_R_LINK))

/* ---- console -> cart: one store per register ---- */
#define FN_REGSEL    (FN_ARENA_BASE + FN_H_REGSEL)
#define FN_TXPAGE    (*(volatile unsigned char *)(FN_ARENA_BASE + FN_H_DATA))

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
#define FN_EWAIT     0xFF

/* Boot states */
#define FNB_IDLE   (FN_BOOT_IDLE)
#define FNB_XFER   (FN_BOOT_XFER)
#define FNB_READY  (FN_BOOT_READY)
#define FNB_FAILED (FN_BOOT_FAILED)

/* Is a FujiNet cartridge underneath us? */
bool fn_present(void);

/* Begin a transaction: rewind the TX stream and address a device. */
void fn_start(unsigned char device, unsigned char command);

/* Parameters, in order, before any payload. */
void fn_param8(unsigned char v);
void fn_param16(unsigned int v);

/* Payload. fn_tx_padded pads with NULs to `total` (SET_DEVICE_FULLPATH and
 * OPEN_DIRECTORY take a fixed 256-byte buffer). */
void fn_tx(unsigned char b);
void fn_tx_bytes(const unsigned char *p, unsigned int n);
void fn_tx_padded(const char *s, unsigned int total);

/* Stream a reply-window string into the TX page behind `prefix`, padded. */
void fn_tx_path(const char *prefix, volatile unsigned char *name, unsigned int total);

/* Launch and wait. The sequence number is always the cart's FN_ACKSEQ + 1,
 * never a variable of ours: a console Reset restarts this program but not
 * the cart. Returns FN_OK / FN_E*. */
unsigned char fn_commit(void);

bool fn_acked(void);
unsigned int fn_reply_len(void);

/* Arm the staged image and jump into the cart's loader. Does not return. */
void fn_boot(void);

/* Hand the console back to CONFIG. Does not return. */
void fn_exit_to_config(void);

#endif /* FUJILIB_H */
