;=====================================================================
; BASIC.ASM -- page 2 of the FujiNet ROM: the % statements. BASCMD
; (bascore.inc, page 0) finds a statement's name in CMDTAB and jumps to
; it with this page in slot 2. A statement runs in the syntax pass and
; again at run time: it parses its arguments with the ROM's SCANNING,
; calls STEND, and only at run time goes on to do its work and leave
; through DONE.
;=====================================================================

        SECTION page2
        ORG     2000h

; GET_ADAPTERCONFIG's reply
AC_SSID EQU     0
AC_HOSTNAME EQU 33
AC_IP   EQU     97
AC_GATEWAY EQU  101
AC_NETMASK EQU  105
AC_DNS  EQU     109
AC_MAC  EQU     113
AC_VERSION EQU  125

; FNSLOTS: E = READ_HOST_SLOTS or READ_DEVICE_SLOTS into V_TABLE;
; BC = the length.
FNSLOTS:
        LD      A,MB_DEV_FUJI
        LD      L,0
        CALL    MBBEGIN
        CALL    FNGO
        LD      BC,(MB_RXLEN)
        PUSH    BC
        LD      HL,MB_REPLY
        LD      DE,V_TABLE
        LDIR
        POP     BC
        RET

; FNSEND: E = WRITE_HOST_SLOTS or WRITE_DEVICE_SLOTS, BC bytes of
; V_TABLE.
FNSEND: LD      A,MB_DEV_FUJI
        LD      L,0
        PUSH    BC
        CALL    MBBEGIN
        POP     BC
        LD      HL,V_TABLE
FD1:    LD      A,(HL)
        CALL    MBTX
        INC     HL
        DEC     BC
        LD      A,B
        OR      C
        JR      NZ,FD1
        JP      FNGO

F_MOUNT_HOST    EQU 0F9h
F_MOUNT_IMAGE   EQU 0F8h
F_OPEN_DIR      EQU 0F7h
F_READ_DIR      EQU 0F6h
F_CLOSE_DIR     EQU 0F5h
F_READ_HOSTS    EQU 0F4h
F_WRITE_HOSTS   EQU 0F3h
F_READ_DEVS     EQU 0F2h
F_WRITE_DEVS    EQU 0F1h
F_UNMOUNT_IMAGE EQU 0E9h
F_ADAPTER       EQU 0E8h
F_SET_PATH      EQU 0E2h
F_GET_SSID      EQU 0FEh
F_SCAN          EQU 0FDh
F_SCAN_RESULT   EQU 0FCh
F_SET_SSID      EQU 0FBh
F_WIFI_STATUS   EQU 0FAh
DEV_CLOCK       EQU 45h
CLK_ISO_LOCAL   EQU 'I'
SSIDLEN EQU     33                      ; SSIDConfig: 33 of name, 64 of password
PASSLEN EQU     64

HOSTLEN EQU     32                      ; a host slot
DEVLEN  EQU     38                      ; a device slot: host, mode, 36 of name

; FNHOST: MOUNT_HOST A.
FNHOST: PUSH    AF
        LD      A,MB_DEV_FUJI
        LD      E,F_MOUNT_HOST
        LD      L,1
        CALL    MBBEGIN
        POP     AF
        CALL    MBPARB
        JP      FNGO

;=====================================================================
; The statements.
;=====================================================================

; %info: the adapter's settings.
CMD_INFO:
        CALL    STEND
        CALL    SCREEN
        LD      A,MB_DEV_FUJI
        LD      E,F_ADAPTER
        LD      L,0
        CALL    MBBEGIN
        CALL    FNGO
        CALL    OUTMSG
        DEFB    "SSID     ",0
        LD      HL,MB_REPLY+AC_SSID
        LD      B,32
        CALL    OUTNSTR
        CALL    OUTMSG
        DEFB    13,"Hostname ",0
        LD      HL,MB_REPLY+AC_HOSTNAME
        LD      B,23
        CALL    OUTNSTR
        CALL    OUTMSG
        DEFB    13,"IP       ",0
        LD      HL,MB_REPLY+AC_IP
        CALL    OUTIP
        CALL    OUTMSG
        DEFB    13,"Gateway  ",0
        LD      HL,MB_REPLY+AC_GATEWAY
        CALL    OUTIP
        CALL    OUTMSG
        DEFB    13,"Netmask  ",0
        LD      HL,MB_REPLY+AC_NETMASK
        CALL    OUTIP
        CALL    OUTMSG
        DEFB    13,"DNS      ",0
        LD      HL,MB_REPLY+AC_DNS
        CALL    OUTIP
        CALL    OUTMSG
        DEFB    13,"MAC      ",0
        LD      HL,MB_REPLY+AC_MAC
        LD      B,6
IN1:    PUSH    BC
        LD      A,(HL)
        PUSH    HL
        CALL    OUTHEX
        POP     HL
        INC     HL
        POP     BC
        DEC     B
        JR      Z,IN2
        PUSH    BC
        PUSH    HL
        LD      A,':'
        CALL    OUTCH
        POP     HL
        POP     BC
        JR      IN1
IN2:    CALL    OUTMSG
        DEFB    13,"Version  ",0
        LD      HL,MB_REPLY+AC_VERSION
        LD      B,15
        CALL    OUTNSTR
        CALL    OUTCR
        JP      DONE

; %hosts: the host slots.
CMD_HOSTS:
        CALL    STEND
        CALL    SCREEN
        LD      E,F_READ_HOSTS
        CALL    FNSLOTS
        LD      HL,V_TABLE
        LD      B,1
HS1:    PUSH    BC
        PUSH    HL
        LD      A,B
        CALL    OUTDEC
        LD      A,' '
        CALL    OUTCH
        POP     HL
        PUSH    HL
        LD      A,(HL)
        OR      A
        JR      NZ,HS2
        LD      A,'-'
        CALL    OUTCH
        JR      HS3
HS2:    LD      B,30
        CALL    OUTNSTR
HS3:    CALL    OUTCR
        POP     HL
        LD      DE,HOSTLEN
        ADD     HL,DE
        POP     BC
        INC     B
        LD      A,B
        CP      9
        JR      NZ,HS1
        JP      DONE

; %host n,"name": set host slot n.
CMD_HOST:
        CALL    NUM1
        CALL    COMMA
        CALL    STR1
        CALL    STEND
        CALL    GETSTR
        CALL    SLOT
        LD      (V_ARG0),A
        LD      E,F_READ_HOSTS
        CALL    FNSLOTS
        LD      (V_LEN),BC
        LD      A,(V_ARG0)              ; HL = the slot
        RRCA
        RRCA
        RRCA
        LD      L,A
        LD      H,V_TABLE / 256
        LD      D,H
        LD      E,L
        PUSH    HL
        INC     DE
        LD      (HL),0
        LD      BC,HOSTLEN-1
        LDIR
        POP     DE
        LD      HL,V_WORK
        LD      B,HOSTLEN-1
HT1:    LD      A,(HL)
        OR      A
        JR      Z,HT2
        LD      (DE),A
        INC     HL
        INC     DE
        DJNZ    HT1
HT2:    LD      E,F_WRITE_HOSTS
        LD      BC,(V_LEN)
        CALL    FNSEND
        JP      DONE

; %devices: the device slots.
CMD_DEVICES:
        CALL    STEND
        CALL    SCREEN
        LD      E,F_READ_DEVS
        CALL    FNSLOTS
        LD      HL,V_TABLE
        LD      B,1
DV1:    PUSH    BC
        PUSH    HL
        LD      A,B
        CALL    OUTDEC
        LD      A,' '
        CALL    OUTCH
        POP     HL
        PUSH    HL
        LD      A,(HL)                  ; host slot
        INC     A
        JR      Z,DV2
        INC     HL
        INC     HL
        LD      A,(HL)
        OR      A
        JR      NZ,DV3
DV2:    LD      A,'-'
        CALL    OUTCH
        JR      DV5
DV3:    POP     HL
        PUSH    HL
        LD      A,(HL)
        INC     A
        CALL    OUTDEC
        LD      A,':'
        CALL    OUTCH
        POP     HL
        PUSH    HL
        INC     HL
        LD      A,(HL)                  ; mode: 2 is write
        LD      C,'R'
        AND     2
        JR      Z,DV4
        LD      C,'W'
DV4:    LD      A,C
        CALL    OUTCH
        LD      A,' '
        CALL    OUTCH
        POP     HL
        PUSH    HL
        INC     HL
        INC     HL
        LD      B,26
        CALL    OUTNSTR
DV5:    CALL    OUTCR
        POP     HL
        LD      DE,DEVLEN
        ADD     HL,DE
        POP     BC
        INC     B
        LD      A,B
        CP      9
        JR      NZ,DV1
        JP      DONE

; %mount d,h,"path": device slot d to the file at path on host slot h.
CMD_MOUNT:
        CALL    NUM1
        CALL    COMMA
        CALL    NUM1
        CALL    COMMA
        CALL    STR1
        CALL    STEND
        CALL    GETSTR
        CALL    SLOT
        LD      (V_ARG1),A
        CALL    SLOT
        LD      (V_ARG0),A
        LD      A,(V_ARG1)
        CALL    FNHOST
        LD      A,MB_DEV_FUJI
        LD      E,F_SET_PATH
        LD      L,3
        CALL    MBBEGIN
        LD      A,(V_ARG0)
        CALL    MBPARB
        LD      A,(V_ARG1)
        CALL    MBPARB
        LD      A,1                     ; read
        CALL    MBPARB
        LD      HL,V_WORK
        CALL    FNSTR
        CALL    FNGO
        JP      DONE

; %umount d: empty device slot d.
CMD_UMOUNT:
        CALL    NUM1
        CALL    STEND
        CALL    SLOT
        LD      (V_ARG0),A
        LD      A,MB_DEV_FUJI
        LD      E,F_UNMOUNT_IMAGE
        LD      L,1
        CALL    MBBEGIN
        LD      A,(V_ARG0)
        CALL    MBPARB
        CALL    MBCALL                  ; refused if nothing was mounted: fine
        LD      E,F_READ_DEVS
        CALL    FNSLOTS
        LD      (V_LEN),BC
        LD      A,(V_ARG0)
        LD      HL,V_TABLE
        LD      DE,DEVLEN
        OR      A
UM1:    JR      Z,UM2
        ADD     HL,DE
        DEC     A
        JR      UM1
UM2:    LD      (HL),0FFh               ; no host
        INC     HL
        LD      D,H
        LD      E,L
        INC     DE
        LD      (HL),0
        LD      BC,DEVLEN-2
        LDIR
        LD      E,F_WRITE_DEVS
        LD      BC,(V_LEN)
        CALL    FNSEND
        JP      DONE

; %cat [h[,"path"]]: the directory at path (else /) on host slot h
; (else 1). %cat "url": the directory at url, through N8.
CMD_CAT:
        LD      HL,V_NARGS
        LD      (HL),0
        CALL    ISEND
        JR      Z,CA1
        RST     10h                     ; a host slot or a URL
        DEFW    SCANNING
        BIT     6,(IY+1)                ; FLAGS: a number
        JP      Z,CATURL
        LD      HL,V_NARGS
        INC     (HL)
        CP      ','
        JR      NZ,CA1
        CALL    COMMA
        CALL    STR1
        LD      HL,V_NARGS
        INC     (HL)
CA1:    CALL    STEND
        LD      HL,'/'
        LD      (V_WORK),HL
        LD      A,(V_NARGS)
        CP      2
        CALL    NC,GETSTR
        XOR     A
        LD      (V_ARG0),A
        LD      A,(V_NARGS)
        OR      A
        JR      Z,CA2
        CALL    SLOT
        LD      (V_ARG0),A
CA2:    CALL    SCREEN
        LD      A,(V_ARG0)
        CALL    FNHOST
        LD      A,MB_DEV_FUJI
        LD      E,F_OPEN_DIR
        LD      L,1
        CALL    MBBEGIN
        LD      A,(V_ARG0)
        CALL    MBPARB
        LD      HL,V_WORK
        CALL    FNSTR
        XOR     A                       ; no filter
        CALL    MBTX
        CALL    FNGO
CA3:    LD      A,MB_DEV_FUJI
        LD      E,F_READ_DIR
        LD      L,2
        CALL    MBBEGIN
        LD      A,31
        CALL    MBPARB
        XOR     A
        CALL    MBPARB
        CALL    FNGO
        LD      HL,MB_REPLY
        LD      A,(HL)
        CP      7Fh                     ; the end
        JR      Z,CA4
        LD      B,31
        CALL    OUTNSTR
        CALL    OUTCR
        JR      CA3
CA4:    LD      A,MB_DEV_FUJI
        LD      E,F_CLOSE_DIR
        LD      L,0
        CALL    MBBEGIN
        CALL    FNGO
        JP      DONE
CATURL: CALL    STEND
        CALL    GETSTR
        CALL    SCREEN
        LD      A,NFILE
        LD      BC,8306h                ; a directory, names only (DIR_FORMAT RAW)
        CALL    NOPENX
        CALL    NPRINT
        JP      DONE

; %boot [d]: boot device slot d (else 1) now.
CMD_BOOT:
        CALL    OPTSLOT
        CALL    MOUNTIMG
        LD      A,(MB_BOOTSTATE)
        CP      MB_BOOT_READY
        JR      NZ,BT1
        LD      A,(MB_KIND)
        OR      A
        JR      Z,BT1
        LD      A,ZX_CMD_RESET
        LD      C,ZX_RESET_STAGED
        CALL    MBCARD
        CALL    FNERR
        DEFB    "The card cannot boot it",0
BT1:    CALL    FNERR
        DEFB    "No boot image",0

; OPTSLOT: an optional slot number, then the statement's end; V_ARG0 =
; the slot less 1, 0 if none.
OPTSLOT:
        LD      HL,V_NARGS
        LD      (HL),0
        CALL    ISEND
        JR      Z,OS1
        CALL    NUM1
        LD      HL,V_NARGS
        INC     (HL)
OS1:    CALL    STEND
        XOR     A
        LD      (V_ARG0),A
        LD      A,(V_NARGS)
        OR      A
        RET     Z
        CALL    SLOT
        LD      (V_ARG0),A
        RET

; MOUNTIMG: MOUNT_IMAGE slot V_ARG0, read: the FujiNet sends the card it.
MOUNTIMG:
        LD      A,MB_DEV_FUJI
        LD      E,F_MOUNT_IMAGE
        LD      L,2
        CALL    MBBEGIN
        LD      A,(V_ARG0)
        CALL    MBPARB
        LD      A,1
        CALL    MBPARB
        JP      FNGO

; %config: reset into CONFIG.
CMD_CONFIG:
        CALL    STEND
        LD      A,ZX_CMD_RESET
        LD      C,ZX_RESET_CONFIG
        CALL    MBCARD
        CALL    FNERR
        DEFB    "The card cannot reset",0

; %card [n]: show the card's settings, or set them to n: 1 % statements,
; 2 ZX Printer, 4 Kempston, 8 SpectraNet.
CMD_CARD:
        LD      HL,V_NARGS
        LD      (HL),0
        CALL    ISEND
        JR      Z,CD1
        CALL    NUM1
        LD      HL,V_NARGS
        INC     (HL)
CD1:    CALL    STEND
        LD      A,(V_NARGS)
        OR      A
        JR      Z,CD2
        RST     10h
        DEFW    FIND_INT1
        LD      C,A                     ; set these
        CPL
        AND     0Fh
        LD      B,A                     ; clear the rest
        LD      A,ZX_CMD_SETTINGS
        CALL    MBCARD2
        JP      DONE
CD2:    CALL    SCREEN
        CALL    OUTMSG
        DEFB    "Card settings ",0
        LD      A,(MB_SETTINGS)
        CALL    OUTDEC
        CALL    OUTMSG
        DEFB    13,"Forced off    ",0
        LD      A,(MB_FORCED)
        CALL    OUTDEC
        CALL    OUTCR
        JP      DONE

; %lprint: LPRINT and LLIST (stream 3, channel P) print on the FujiNet
; printer as text. NEW puts channel P back.
CMD_LPRINT:
        CALL    STEND
        CALL    INSTALL
        XOR     A
        LD      (V_CHSKIP),A
        LD      HL,(STRMS3)
        LD      A,H
        OR      L
        JR      Z,LP1
        DEC     HL
        LD      DE,(CHANS)
        ADD     HL,DE                   ; stream 3's channel record
        PUSH    HL
        LD      DE,4
        ADD     HL,DE
        LD      A,(HL)                  ; its name
        POP     HL
        CP      'P'
        JR      NZ,LP1
        LD      (HL),CHVEC & 0FFh       ; its output routine
        INC     HL
        LD      (HL),CHVEC / 256
        JP      DONE
LP1:    LD      A,ERR_IO
        JP      REPORT

; %open #s,"url"[,mode[,trans]]: stream s (4-9) to N: unit s-3, opened
; on url with N: mode (else 12, read and write) and translation (else 3:
; CR LF on the network, ENTER here). PRINT #, INPUT # and INKEY$ # use it.
CMD_OPEN:
        CALL    HASHNUM
        CALL    COMMA
        CALL    STR1
        LD      HL,V_NARGS
        LD      (HL),0
        CP      ','
        JR      NZ,OP1
        CALL    COMMA
        CALL    NUM1
        LD      HL,V_NARGS
        INC     (HL)
        CP      ','
        JR      NZ,OP1
        CALL    COMMA
        CALL    NUM1
        LD      HL,V_NARGS
        INC     (HL)
OP1:    CALL    STEND
        LD      HL,0C03h                ; V_ARG0 translation 3, V_ARG1 mode 12
        LD      (V_ARG0),HL
        LD      A,(V_NARGS)
        CP      2
        JR      C,OP2
        RST     10h
        DEFW    FIND_INT1
        LD      (V_ARG0),A
OP2:    LD      A,(V_NARGS)
        OR      A
        JR      Z,OP3
        RST     10h
        DEFW    FIND_INT1
        LD      (V_ARG1),A
OP3:    CALL    GETSTR
        CALL    STREAM
        CALL    DETACH                  ; whatever it had
        LD      A,(V_STREAM)
        SUB     3
        ADD     A,MB_DEV_FUJI
        LD      E,'O'
        LD      L,2
        CALL    MBBEGIN
        LD      A,(V_ARG1)
        CALL    MBPARB
        LD      A,(V_ARG0)
        CALL    MBPARB
        LD      HL,V_WORK
        CALL    FNSTR
        CALL    FNGO
        CALL    INSTALL
        LD      A,(V_STREAM)            ; nothing read or printed yet
        SUB     4
        LD      C,A
        LD      B,0
        LD      HL,V_IPOS
        ADD     HL,BC
        LD      (HL),B
        LD      HL,V_ILEN
        ADD     HL,BC
        LD      (HL),B
        INC     A
        LD      HL,V_OUNIT
        CP      (HL)
        JR      NZ,OP4
        INC     HL                      ; V_OLEN
        LD      (HL),B
OP4:    LD      HL,(PROG)               ; a record before the channels' end
        DEC     HL
        LD      BC,6
        RST     10h
        DEFW    MAKE_ROOM
        INC     HL
        PUSH    HL
        LD      (HL),NOUTVEC & 0FFh
        INC     HL
        LD      (HL),NOUTVEC / 256
        INC     HL
        LD      (HL),NINVEC & 0FFh
        INC     HL
        LD      (HL),NINVEC / 256
        INC     HL
        LD      (HL),'N'
        INC     HL
        LD      A,(V_STREAM)
        SUB     3
        LD      (HL),A
        POP     HL
        LD      DE,(CHANS)
        OR      A
        SBC     HL,DE
        INC     HL
        PUSH    HL                      ; its offset, as STRMS keeps it
        LD      A,(V_STREAM)
        CALL    STRENT
        POP     DE
        LD      (HL),E
        INC     HL
        LD      (HL),D
        JP      DONE

; %close #s: stream s's network channel closed and taken away.
CMD_CLOSE:
        CALL    HASHNUM
        CALL    STEND
        CALL    STREAM
        CALL    DETACH
        JP      DONE

; STRENT: HL = stream A's STRMS entry.
STRENT: ADD     A,A
        LD      L,A
        LD      H,0
        LD      DE,STRMS0
        ADD     HL,DE
        RET

; DETACH: stream V_STREAM's channel off. A network channel is closed and
; its record reclaimed, every offset past it moved down.
DETACH: LD      A,(V_STREAM)
        CALL    STRENT
        LD      E,(HL)
        INC     HL
        LD      D,(HL)
        LD      A,D
        OR      E
        RET     Z
        LD      (HL),0
        DEC     HL
        LD      (HL),0
        LD      (V_LEN),DE
        LD      HL,(CHANS)
        ADD     HL,DE
        DEC     HL                      ; the record
        PUSH    HL
        LD      DE,4
        ADD     HL,DE
        LD      A,(HL)
        INC     HL
        LD      C,(HL)
        POP     HL
        CP      'N'
        RET     NZ                      ; not ours: only detached
        PUSH    HL
        LD      A,C
        LD      (V_NUNIT),A
        LD      HL,V_OUNIT
        CP      (HL)
        CALL    Z,OFLUSH
        LD      A,(V_NUNIT)
        ADD     A,MB_DEV_FUJI
        LD      E,'C'
        LD      L,0
        CALL    MBBEGIN
        CALL    MBCALL                  ; closed, whatever it says
        POP     HL
        LD      BC,6
        RST     10h
        DEFW    RECLAIM_2
        LD      HL,STRMS0-6             ; streams -3 to 15
        LD      B,19
DT1:    LD      E,(HL)
        INC     HL
        LD      D,(HL)
        PUSH    HL
        LD      HL,(V_LEN)
        OR      A
        SBC     HL,DE                   ; carry: past the record
        JR      NC,DT2
        EX      DE,HL
        LD      DE,6
        OR      A
        SBC     HL,DE
        EX      DE,HL
        POP     HL
        LD      (HL),D
        DEC     HL
        LD      (HL),E
        INC     HL
        PUSH    HL
DT2:    POP     HL
        INC     HL
        DJNZ    DT1
        RET

; %aload "url" CODE a: the file at url into memory from a.
CMD_ALOAD:
        CALL    STR1
        CALL    CODEARG
        CALL    NUM1
        CALL    STEND
        CALL    ADDR
        CALL    GETSTR
        LD      A,NFILE
        LD      C,4                     ; read
        CALL    NOPEN
        LD      A,8
        LD      (V_NUNIT),A
AL1:    CALL    NWAIT
        JR      Z,AL4
        LD      DE,512+1                ; at most 512 at a time
        OR      A
        SBC     HL,DE
        ADD     HL,DE
        JR      C,AL3
        LD      HL,512
AL3:    PUSH    HL
        LD      A,NFILE
        LD      E,'R'
        LD      L,1
        CALL    MBBEGIN
        POP     HL
        CALL    MBPARW
        CALL    FNGO
        LD      BC,(MB_RXLEN)
        LD      HL,(V_ADDR)             ; room for it below 10000h?
        ADD     HL,BC
        JR      C,AL5
        LD      DE,(V_ADDR)
        LD      (V_ADDR),HL
        LD      HL,MB_REPLY
        LD      A,B
        OR      C
        JR      Z,AL1
        LDIR
        JR      AL1
AL4:    LD      A,NFILE
        CALL    NCLOSE
        JP      DONE
AL5:    LD      A,NFILE
        CALL    NCLOSE
        LD      A,ERR_ROOM
        JP      REPORT

; %asave "url" CODE a,n: n bytes from a to the file at url.
CMD_ASAVE:
        CALL    STR1
        CALL    CODEARG
        CALL    NUM1
        CALL    COMMA
        CALL    NUM1
        CALL    STEND
        RST     10h
        DEFW    FIND_INT2
        LD      (V_LEN),BC
        CALL    ADDR
        CALL    GETSTR
        LD      A,NFILE
        LD      C,8                     ; write
        CALL    NOPEN
AS1:    LD      HL,(V_LEN)
        LD      A,H
        OR      L
        JR      Z,AS4
        LD      BC,256
        OR      A
        SBC     HL,BC
        ADD     HL,BC
        JR      NC,AS2
        LD      B,H
        LD      C,L
AS2:    OR      A
        SBC     HL,BC
        LD      (V_LEN),HL
        PUSH    BC
        LD      A,NFILE
        LD      E,'W'
        LD      L,1
        CALL    MBBEGIN
        POP     HL
        PUSH    HL
        CALL    MBPARW
        POP     BC
        LD      HL,(V_ADDR)
AS3:    LD      A,(HL)
        CALL    MBTX
        INC     HL
        DEC     BC
        LD      A,B
        OR      C
        JR      NZ,AS3
        LD      (V_ADDR),HL
        CALL    FNGO
        JR      AS1
AS4:    LD      A,NFILE
        CALL    NCLOSE
        JP      DONE

; %snapdir "url": where the NMI menu saves snapshots (N:SD:///zx/ at
; power on), SNAPnnn.SNA added.
CMD_SNAPDIR:
        CALL    STR1
        CALL    STEND
        CALL    GETSTR
        LD      DE,V_SNAPDIR
        LD      B,63
        CALL    COPYZ
        XOR     A
        LD      (DE),A
        JP      DONE

; %time: the FujiNet's local date and time.
CMD_TIME:
        CALL    STEND
        CALL    SCREEN
        LD      A,DEV_CLOCK
        LD      E,CLK_ISO_LOCAL
        LD      L,0
        CALL    MBBEGIN
        CALL    FNGO
        LD      HL,MB_REPLY
        LD      A,(MB_RXLEN)
        OR      A
        JR      Z,TM1
        LD      B,A
        CALL    OUTNSTR
TM1:    CALL    OUTCR
        JP      DONE

; %wifi ["ssid","password"]: the network the FujiNet uses, or join one.
CMD_WIFI:
        LD      HL,V_NARGS
        LD      (HL),0
        CALL    ISEND
        JR      Z,WF1
        CALL    STR1
        CALL    COMMA
        CALL    STR1
        LD      HL,V_NARGS
        INC     (HL)
WF1:    CALL    STEND
        LD      A,(V_NARGS)
        OR      A
        JR      Z,WF3
        LD      HL,V_TABLE              ; SSIDConfig, padded with NULs
        LD      DE,V_TABLE+1
        LD      BC,SSIDLEN+PASSLEN-1
        LD      (HL),0
        LDIR
        CALL    GETSTR                  ; the password
        LD      DE,V_TABLE+SSIDLEN
        LD      B,PASSLEN-1
        CALL    COPYZ
        CALL    GETSTR                  ; the name
        LD      DE,V_TABLE
        LD      B,SSIDLEN-1
        CALL    COPYZ
        LD      E,F_SET_SSID
        LD      BC,SSIDLEN+PASSLEN
        CALL    FNSEND
        JP      DONE
WF3:    CALL    SCREEN
        LD      A,MB_DEV_FUJI
        LD      E,F_GET_SSID
        LD      L,0
        CALL    MBBEGIN
        CALL    FNGO
        CALL    OUTMSG
        DEFB    "SSID   ",0
        LD      HL,MB_REPLY
        LD      B,SSIDLEN-1
        CALL    OUTNSTR
        LD      A,MB_DEV_FUJI
        LD      E,F_WIFI_STATUS
        LD      L,0
        CALL    MBBEGIN
        CALL    FNGO
        CALL    OUTMSG
        DEFB    13,"Status ",0
        LD      A,(MB_REPLY)
        CP      3                       ; WL_CONNECTED
        JR      NZ,WF4
        CALL    OUTMSG
        DEFB    "connected",13,0
        JP      DONE
WF4:    CALL    OUTMSG
        DEFB    "not connected",13,0
        JP      DONE

; %scan: the networks the FujiNet can see, with their signal.
CMD_SCAN:
        CALL    STEND
        CALL    SCREEN
        LD      A,MB_DEV_FUJI
        LD      E,F_SCAN
        LD      L,0
        CALL    MBBEGIN
        CALL    FNGO
        LD      A,(MB_REPLY)
        LD      (V_ARG1),A
        XOR     A
        LD      (V_ARG0),A
SC9:    LD      A,(V_ARG0)
        LD      HL,V_ARG1
        CP      (HL)
        JP      Z,DONE
        LD      A,MB_DEV_FUJI
        LD      E,F_SCAN_RESULT
        LD      L,1
        CALL    MBBEGIN
        LD      A,(V_ARG0)
        CALL    MBPARB
        CALL    FNGO
        LD      HL,MB_REPLY
        LD      B,26
        CALL    OUTNSTR
        LD      A,' '
        CALL    OUTCH
        LD      A,(MB_REPLY+SSIDLEN)    ; signal, dBm
        OR      A
        JP      P,SC8
        PUSH    AF
        LD      A,'-'
        CALL    OUTCH
        POP     AF
        NEG
SC8:    CALL    OUTDEC
        CALL    OUTCR
        LD      HL,V_ARG0
        INC     (HL)
        JR      SC9

; %status #s,b[,c[,e]]: stream s's bytes waiting, with those read but
; not taken yet, 1 if it is connected, and its last error.
CMD_STATUS:
        CALL    HASHNUM
        BIT     7,(IY+1)
        JR      Z,STA2                   ; the syntax pass
        CALL    SUNIT
        CALL    OFLUSH                  ; what was printed goes first
        LD      E,'S'
        LD      L,0
        CALL    NBEGIN
        CALL    FNGO
        CALL    IBLEFT
        LD      E,A
        LD      D,0
        LD      HL,(MB_REPLY)
        ADD     HL,DE
        LD      (V_STAT),HL
        LD      HL,(MB_REPLY+2)         ; connected, error
        LD      A,H
        LD      H,0
        LD      (V_STAT+2),HL
        LD      L,A
        LD      (V_STAT+4),HL
STA2:    LD      HL,V_STAT
STA3:    PUSH    HL
        RST     10h
        DEFW    GET_CHAR
        CALL    COMMA
        CALL    NUMVAR
        POP     HL
        LD      C,(HL)
        INC     HL
        LD      B,(HL)
        INC     HL
        PUSH    HL
        BIT     7,(IY+1)
        CALL    NZ,SETNUM
        RST     10h
        DEFW    GET_CHAR
        POP     HL
        CP      ','
        JR      NZ,STA4
        LD      A,L
        CP      (V_STAT+6) & 0FFh
        JR      NZ,STA3
STA4:    CALL    STEND
        JP      DONE

; %read #s,a$[,n]: at most n (else 512) of the bytes stream s has
; waiting into a$, as they came; it never waits, so a$ may be empty.
CMD_READ:
        CALL    HASHNUM
        CALL    COMMA
        CALL    STRVAR
        CALL    KEEPVAR
        LD      HL,512
        LD      (V_WANT),HL
        RST     10h
        DEFW    GET_CHAR
        CP      ','
        JR      NZ,RD1
        CALL    COMMA
        CALL    NUM1
        BIT     7,(IY+1)
        JR      Z,RD1
        RST     10h
        DEFW    FIND_INT2
        LD      (V_WANT),BC
RD1:    CALL    STEND
        CALL    SUNIT
        CALL    OFLUSH
        CALL    WSREAD
        PUSH    DE
        PUSH    BC
        CALL    BACKVAR
        POP     BC
        POP     DE
        CALL    SETSTR
        JP      DONE

; %json #s, %html #s, %xml #s: what stream s reads, parsed as JSON,
; HTML or XML for %query, each value it gives ending in ENTER.
CMD_JSON:
        LD      A,1
        JR      PARSEAS
CMD_HTML:
        LD      A,2
        JR      PARSEAS
CMD_XML:
        LD      A,3
PARSEAS:
        LD      (V_ARG0),A
        CALL    HASHNUM
        CALL    STEND
        CALL    SUNIT
        CALL    OFLUSH
        CALL    IBCLEAR
        LD      E,0FCh                  ; SET_PARSER
        LD      L,1
        CALL    NBEGIN
        LD      A,(V_ARG0)
        CALL    MBPARB
        CALL    FNGO
        LD      E,0FBh                  ; SET_PARAMETER: values end in ENTER
        LD      L,2
        CALL    NBEGIN
        LD      A,1
        CALL    MBPARB
        LD      A,0Dh
        CALL    MBPARB
        CALL    FNGO
        LD      E,'P'
        LD      L,0
        CALL    NBEGIN
        CALL    FNGO
        JP      DONE

; %query #s,"path",a$: the value at path in what %json, %html or %xml
; parsed into a$, without its last ENTER; empty if there is none.
CMD_QUERY:
        CALL    HASHNUM
        CALL    COMMA
        CALL    STR1
        BIT     7,(IY+1)
        JR      Z,QY2
        CALL    GETSTR                  ; the path
        CALL    SUNIT
        CALL    IBCLEAR
        LD      E,'Q'
        LD      L,0
        CALL    NBEGIN
        LD      HL,V_WORK
        CALL    FNTEXT                  ; no NUL: it would be part of the path
        CALL    FNGO
        LD      HL,0FFFFh               ; all of it, or the next query gets the rest
        LD      (V_WANT),HL
        CALL    WSREAD
        LD      A,B
        OR      C
        JR      Z,QY1
        LD      H,D
        LD      L,E
        ADD     HL,BC
        DEC     HL
        LD      A,(HL)
        CP      0Dh
        JR      NZ,QY1
        DEC     BC
QY1:    LD      (V_GOT),BC
QY2:    RST     10h
        DEFW    GET_CHAR
        CALL    COMMA
        CALL    STRVAR
        CALL    STEND
        LD      DE,(V_WSTART)
        LD      BC,(V_GOT)
        CALL    SETSTR
        JP      DONE

; %accept #s: waits for a client on the server stream s opened
; (N:TCP://:port), BREAK stops it; stream s then reads from and prints
; to the client.
CMD_ACCEPT:
        CALL    HASHNUM
        CALL    STEND
        CALL    SUNIT
ACC1:   LD      E,'S'
        LD      L,0
        CALL    NBEGIN
        CALL    FNGO
        LD      A,(MB_REPLY+2)          ; a client waiting
        OR      A
        JR      NZ,ACC2
        CALL    KBREAK
        JR      NZ,ACC1
        LD      A,ERR_BREAK
        JP      REPORT
ACC2:   LD      E,'A'
        LD      L,0
        CALL    NBEGIN
        CALL    FNGO
        JP      DONE

; %login #s,"name","password": what stream s's next %open gives the
; server to log in.
CMD_LOGIN:
        CALL    HASHNUM
        CALL    COMMA
        CALL    STR1
        CALL    COMMA
        CALL    STR1
        CALL    STEND
        CALL    GETSTR                  ; the password
        LD      DE,V_TABLE
        LD      BC,256
        LDIR
        CALL    GETSTR                  ; the name
        CALL    SUNIT
        LD      E,0FDh                  ; USERNAME
        LD      L,0
        CALL    NBEGIN
        LD      HL,V_WORK
        CALL    FNSTR
        CALL    FNGO
        LD      E,0FEh                  ; PASSWORD
        LD      L,0
        CALL    NBEGIN
        LD      HL,V_TABLE
        CALL    FNSTR
        CALL    FNGO
        JP      DONE

; %http #s,m: what stream s's HTTP connection reads or prints next: 0
; the body, 1 collect headers, 2 get headers, 3 set headers, 4 POST
; data.
CMD_HTTP:
        CALL    HASHNUM
        CALL    COMMA
        CALL    NUM1
        CALL    STEND
        RST     10h
        DEFW    FIND_INT1
        LD      (V_ARG0),A
        CALL    SUNIT
        CALL    OFLUSH
        CALL    IBCLEAR
        LD      E,'M'
        LD      L,2
        CALL    NBEGIN
        XOR     A
        CALL    MBPARB
        LD      A,(V_ARG0)
        CALL    MBPARB
        CALL    FNGO
        JP      DONE

; %cd "url": the directory every N: unit starts a relative URL in.
CMD_CD: CALL    STR1
        CALL    STEND
        CALL    GETSTR
        LD      A,1
CHD1:   LD      (V_NUNIT),A
        LD      E,','                   ; CHDIR
        LD      L,0
        CALL    NBEGIN
        LD      HL,V_WORK
        CALL    FNSTR
        CALL    FNGO
        LD      A,(V_NUNIT)
        INC     A
        CP      9
        JR      NZ,CHD1
        JP      DONE

; %pwd: that directory.
CMD_PWD:
        CALL    STEND
        CALL    SCREEN
        LD      A,8
        LD      (V_NUNIT),A
        LD      E,'0'                   ; GETCWD
        LD      L,0
        CALL    NBEGIN
        CALL    FNGO
        LD      A,(MB_RXLEN)
        OR      A
        JR      Z,PWD1
        LD      B,A
        LD      HL,MB_REPLY
        CALL    OUTNSTR
PWD1:   CALL    OUTCR
        JP      DONE

; %type "url": the file at url printed as text; BREAK stops it.
CMD_TYPE:
        CALL    STR1
        CALL    STEND
        CALL    GETSTR
        CALL    SCREEN
        LD      A,NFILE
        LD      C,4                     ; read
        CALL    NOPEN
        CALL    NPRINT
        JP      DONE

; %mkdir "url", %rmdir "url", %rm "url": a directory made, a directory
; removed, a file removed.
CMD_MKDIR:
        LD      A,'*'
        JR      FSOP
CMD_RMDIR:
        LD      A,'+'
        JR      FSOP
CMD_RM: LD      A,'!'
FSOP:   LD      (V_ARG0),A
        CALL    STR1
        CALL    STEND
        CALL    GETSTR
FSGO:   LD      A,(V_ARG0)
        LD      E,A
        LD      A,NFILE
        LD      L,2
        CALL    MBBEGIN
        XOR     A
        CALL    MBPARB
        XOR     A
        CALL    MBPARB
        LD      HL,V_WORK
        CALL    FNSTR
        CALL    FNGO
        JP      DONE

; %mv "url","name": the file at url renamed name, in its directory.
CMD_MV: CALL    STR1
        CALL    COMMA
        CALL    STR1
        CALL    STEND
        CALL    GETSTR                  ; the name
        LD      DE,V_TABLE
        LD      BC,256
        LDIR
        CALL    GETSTR                  ; the URL, then ",name" after it
        XOR     A
        LD      BC,256
        CPIR
        DEC     HL
        LD      (HL),','
        INC     HL
        EX      DE,HL
        LD      A,0FFh                  ; room left in V_WORK, its NUL kept
        SUB     E
        JR      Z,MV1
        LD      B,A
        LD      HL,V_TABLE
        CALL    COPYZ
MV1:    XOR     A
        LD      (DE),A
        LD      A,20h                   ; RENAME
        LD      (V_ARG0),A
        JR      FSGO

; %cp "from","to": the file at from copied to to, 256 bytes at a time;
; BREAK stops it.
CMD_CP: CALL    STR1
        CALL    COMMA
        CALL    STR1
        CALL    STEND
        CALL    GETSTR                  ; to
        LD      DE,V_TABLE
        LD      BC,256
        LDIR
        CALL    GETSTR                  ; from, on N7
        LD      A,MB_DEV_FUJI+7
        LD      C,4                     ; read
        CALL    NOPEN
        LD      HL,V_TABLE
        LD      DE,V_WORK
        LD      BC,256
        LDIR
        LD      A,NFILE
        LD      C,8                     ; write
        CALL    NOPEN
        LD      A,7
        LD      (V_NUNIT),A
CPY1:   CALL    KBREAK
        JP      Z,NBREAK
        CALL    NWAIT
        JR      Z,CPY3
        LD      DE,256+1                ; at most 256 at a time
        OR      A
        SBC     HL,DE
        ADD     HL,DE
        JR      C,CPY2
        LD      HL,256
CPY2:   PUSH    HL
        LD      E,'R'
        LD      L,1
        CALL    NBEGIN
        POP     HL
        CALL    MBPARW
        CALL    FNGO
        LD      HL,(MB_RXLEN)
        LD      A,H
        OR      L
        JR      Z,CPY1
        PUSH    HL
        LD      A,NFILE
        LD      E,'W'
        LD      L,1
        CALL    MBBEGIN
        POP     HL
        PUSH    HL
        CALL    MBPARW
        POP     BC
        LD      HL,MB_REPLY             ; the reply stays while the request is made
CPY4:   LD      A,(HL)
        CALL    MBTX
        INC     HL
        DEC     BC
        LD      A,B
        OR      C
        JR      NZ,CPY4
        CALL    FNGO
        JR      CPY1
CPY3:   LD      A,MB_DEV_FUJI+7
        CALL    NCLOSE
        LD      A,NFILE
        CALL    NCLOSE
        JP      DONE

; %save "url" [LINE n], %save "url" CODE a,n, %save "url" SCREEN$: the
; program and its variables, n bytes from a, or the screen, in a TAP
; file at url as SAVE puts them on tape, named after url's last name.
CMD_SAVE:
        CALL    STR1
        CP      TK_LINE
        JR      Z,SV1
        CP      TK_CODE
        JR      Z,SV2
        CP      TK_SCREEN
        JR      Z,SV3
        CALL    STEND
        LD      HL,8000h                ; no LINE
        JR      SV4
SV1:    RST     10h
        DEFW    NEXT_CHAR
        CALL    NUM1
        CALL    STEND
        RST     10h
        DEFW    FIND_INT2
        LD      H,B
        LD      L,C
SV4:    LD      (V_TAPAUTO),HL
        CALL    GETSTR
        LD      HL,(E_LINE)             ; the program and its variables
        LD      DE,(PROG)
        SCF
        SBC     HL,DE
        LD      (V_LEN),HL
        LD      (V_ADDR),DE
        LD      HL,(VARS)
        OR      A
        SBC     HL,DE
        EX      DE,HL                   ; the program alone
        LD      HL,(V_TAPAUTO)
        XOR     A                       ; a program
        JR      SVGO
SV2:    RST     10h
        DEFW    NEXT_CHAR
        CALL    NUM1
        CALL    COMMA
        CALL    NUM1
        CALL    STEND
        RST     10h
        DEFW    FIND_INT2
        LD      (V_LEN),BC
        CALL    ADDR
        LD      HL,0                    ; below 10000h
        LD      DE,(V_ADDR)
        OR      A
        SBC     HL,DE
        LD      DE,(V_LEN)
        OR      A
        SBC     HL,DE
        JR      NC,SV5
        LD      A,ERR_INT
        JP      REPORT
SV3:    RST     10h
        DEFW    NEXT_CHAR
        CALL    STEND
        LD      HL,6912                 ; CODE 16384,6912
        LD      (V_LEN),HL
        LD      HL,4000h
        LD      (V_ADDR),HL
SV5:    CALL    GETSTR
        LD      HL,(V_ADDR)
        LD      DE,8000h
        LD      A,3                     ; bytes
SVGO:   CALL    TAPHDR
        LD      A,NFILE
        LD      C,8                     ; write
        CALL    NOPEN
        LD      HL,V_TAPHDR
        LD      BC,21
        CALL    NPUT
        LD      HL,(V_LEN)              ; the data block: its length, FFh
        INC     HL
        INC     HL
        LD      (V_TAPHDR),HL
        LD      A,0FFh
        LD      (V_TAPHDR+2),A
        LD      HL,V_TAPHDR
        LD      BC,3
        CALL    NPUT
        LD      A,0FFh
        LD      (V_SUM),A
        LD      HL,(V_ADDR)
        LD      BC,(V_LEN)
        CALL    NPUT
        LD      A,(V_SUM)               ; its checksum
        LD      (V_TAPHDR),A
        LD      HL,V_TAPHDR
        LD      BC,1
        CALL    NPUT
        LD      A,NFILE
        CALL    NCLOSE
        JP      DONE

; %load "url", %load "url" CODE [a]: the program, or the bytes (to a,
; else where they were saved from), in the TAP file at url, as LOAD
; takes them from tape; a program saved with LINE runs from it.
CMD_LOAD:
        CALL    STR1
        LD      HL,V_NARGS
        LD      (HL),0                  ; 0 a program, 1 bytes, 2 bytes to a
        CP      TK_CODE
        JR      NZ,LO1
        INC     (HL)
        RST     10h
        DEFW    NEXT_CHAR
        CALL    ISEND
        JR      Z,LO1
        CALL    NUM1
        LD      HL,V_NARGS
        INC     (HL)
LO1:    CALL    STEND
        LD      A,(V_NARGS)
        CP      2
        CALL    Z,ADDR
        CALL    GETSTR
        LD      A,NFILE
        LD      C,4                     ; read
        CALL    NOPEN
        LD      A,8
        LD      (V_NUNIT),A
        XOR     A
        LD      (V_SUM),A
        LD      DE,V_TAPHDR             ; the header block
        LD      BC,21
        CALL    NGET
        LD      HL,(V_TAPHDR)
        LD      DE,19
        OR      A
        SBC     HL,DE
        JR      NZ,NOTTAP
        LD      A,(V_TAPHDR+2)          ; flag 0, a header
        OR      A
        JR      NZ,NOTTAP
        LD      A,(V_SUM)               ; its checksum: bytes 2-20 XOR to 0, which
        CP      13h                     ; leaves the length's 13h
        JR      NZ,NOTTAP
        LD      DE,V_TAPHDR+21          ; the data block's length and flag
        LD      BC,3
        CALL    NGET
        LD      HL,(V_TAPHDR+14)
        INC     HL
        INC     HL
        LD      DE,(V_TAPHDR+21)
        OR      A
        SBC     HL,DE
        JR      NZ,NOTTAP
        LD      A,(V_TAPHDR+23)
        LD      (V_SUM),A
        INC     A
        JR      NZ,NOTTAP
        LD      A,(V_NARGS)
        OR      A
        LD      A,(V_TAPHDR+3)          ; the header's type
        JR      Z,LOPROG
        CP      3
        JR      NZ,NOTKIND
        LD      A,(V_NARGS)
        CP      2
        JR      Z,LO2
        LD      BC,(V_TAPHDR+16)        ; where they were saved from
        CALL    ADDRBC
LO2:    LD      HL,0                    ; room for them below 10000h
        LD      DE,(V_ADDR)
        OR      A
        SBC     HL,DE
        LD      DE,(V_TAPHDR+14)
        OR      A
        SBC     HL,DE
        JR      C,LOROOM
        LD      DE,(V_ADDR)
        LD      BC,(V_TAPHDR+14)
        CALL    NGET
        JP      LOSUM

NOTTAP: LD      A,NFILE
        CALL    NQUIET
        CALL    FNERR
        DEFB    "Not a TAP file",0
NOTKIND:
        LD      A,NFILE
        CALL    NQUIET
        CALL    FNERR
        DEFB    "Wrong file type",0
LOROOM: LD      A,NFILE
        CALL    NQUIET
        LD      A,ERR_ROOM
        JP      REPORT

LOPROG: OR      A
        JR      NZ,NOTKIND
        LD      HL,(E_LINE)             ; room for it, as LOAD makes it
        LD      DE,(PROG)
        SCF
        SBC     HL,DE
        EX      DE,HL                   ; the old program and variables
        LD      HL,(V_TAPHDR+14)
        OR      A
        SBC     HL,DE
        JR      C,LO3
        LD      DE,5
        ADD     HL,DE
        LD      B,H
        LD      C,L
        RST     10h
        DEFW    TEST_ROOM
LO3:    LD      HL,(E_LINE)
        DEC     HL
        LD      DE,(PROG)
        RST     10h
        DEFW    RECLAIM_1
        LD      BC,(V_TAPHDR+14)
        LD      A,B
        OR      C
        JR      Z,LO4                   ; MAKE_ROOM takes no 0
        LD      HL,(PROG)
        RST     10h
        DEFW    MAKE_ROOM
LO4:    LD      HL,(PROG)
        LD      BC,(V_TAPHDR+18)
        ADD     HL,BC
        LD      (VARS),HL
        LD      DE,(PROG)
        LD      BC,(V_TAPHDR+14)
        CALL    NGET
LOSUM:  LD      DE,V_TAPHDR             ; the data block's checksum
        LD      BC,1
        CALL    NGET
        LD      A,(V_SUM)
        OR      A
        JR      NZ,LOBAD
        LD      A,NFILE
        CALL    NCLOSE
        LD      A,(V_NARGS)
        OR      A
        JP      NZ,DONE
        LD      HL,(V_TAPHDR+16)        ; a program's LINE
        LD      A,H
        AND     0C0h
        JR      NZ,LO5
        LD      (NEWPPC),HL
        LD      (IY+0Ah),0              ; NSPPC
        JP      DONE
LO5:    BIT     7,(IY+0Ch)              ; PPC: a command goes on
        JP      NZ,DONE
        LD      DE,REPORT_0             ; a program stops, its lines replaced
        JP      REPSITE
LOBAD:  LD      A,NFILE
        CALL    NQUIET
        LD      A,ERR_TAPE
        JP      REPORT

; TAPHDR: V_TAPHDR = a TAP header block for type A, V_LEN bytes and the
; parameters HL and DE, named after V_WORK's last name, spaces after.
TAPHDR: LD      (V_TAPHDR+16),HL
        LD      (V_TAPHDR+18),DE
        LD      (V_TAPHDR+3),A
        LD      HL,(V_LEN)
        LD      (V_TAPHDR+14),HL
        LD      HL,19
        LD      (V_TAPHDR),HL
        XOR     A
        LD      (V_TAPHDR+2),A
        LD      HL,V_WORK
        LD      D,H
        LD      E,L                     ; DE = where the last name starts
TH1:    LD      A,(HL)
        INC     HL
        OR      A
        JR      Z,TH3
        CP      '/'
        JR      Z,TH2
        CP      ':'
        JR      NZ,TH1
TH2:    LD      D,H
        LD      E,L
        JR      TH1
TH3:    EX      DE,HL
        LD      DE,V_TAPHDR+4
        LD      B,10
TH4:    LD      A,(HL)
        OR      A
        JR      Z,TH5
        INC     HL
        JR      TH6
TH5:    LD      A,' '
TH6:    LD      (DE),A
        INC     DE
        DJNZ    TH4
        LD      HL,V_TAPHDR+2           ; its checksum
        LD      B,18
        XOR     A
TH7:    XOR     (HL)
        INC     HL
        DJNZ    TH7
        LD      (HL),A
        RET

; NPUT: BC bytes from HL to N8, 256 at a time, each XORed into V_SUM.
NPUT:   LD      A,B
        OR      C
        RET     Z
        PUSH    HL                      ; from
        LD      HL,256
        OR      A
        SBC     HL,BC
        LD      H,B
        LD      L,C
        JR      NC,NP1
        LD      HL,256
NP1:    PUSH    BC                      ; all still to go
        PUSH    HL                      ; this time's
        LD      A,NFILE
        LD      E,'W'
        LD      L,1
        CALL    MBBEGIN
        POP     HL
        PUSH    HL
        CALL    MBPARW
        POP     BC
        POP     DE
        POP     HL
        PUSH    DE
        PUSH    BC
NP2:    LD      A,(V_SUM)
        XOR     (HL)
        LD      (V_SUM),A
        LD      A,(HL)
        CALL    MBTX
        INC     HL
        DEC     BC
        LD      A,B
        OR      C
        JR      NZ,NP2
        PUSH    HL
        CALL    FNGO
        POP     HL
        POP     BC                      ; this time's
        EX      (SP),HL                 ; all still to go, from kept
        OR      A
        SBC     HL,BC
        LD      B,H
        LD      C,L
        POP     HL
        JR      NPUT

; NGET: BC bytes from N8 to DE, each XORed into V_SUM; "Not a TAP file"
; if the file ends first.
NGET:   LD      A,B
        OR      C
        RET     Z
        LD      (V_TAPLEN),BC
        PUSH    DE
        CALL    NWAIT                   ; HL = waiting
        JP      Z,NOTTAP
        LD      DE,512+1                ; at most 512 at a time
        OR      A
        SBC     HL,DE
        ADD     HL,DE
        JR      C,NG1
        LD      HL,512
NG1:    LD      DE,(V_TAPLEN)           ; and no more than wanted
        OR      A
        SBC     HL,DE
        ADD     HL,DE
        JR      C,NG2
        EX      DE,HL
NG2:    PUSH    HL
        LD      E,'R'
        LD      L,1
        CALL    NBEGIN
        POP     HL
        CALL    MBPARW
        CALL    FNGO
        LD      BC,(MB_RXLEN)
        LD      HL,(V_TAPLEN)
        OR      A
        SBC     HL,BC
        LD      (V_TAPLEN),HL
        POP     DE
        LD      HL,MB_REPLY
NG3:    LD      A,B
        OR      C
        JR      Z,NG4
        LD      A,(V_SUM)
        XOR     (HL)
        LD      (V_SUM),A
        LDI
        JR      NG3
NG4:    LD      BC,(V_TAPLEN)
        JR      NGET

        DEFS    1000h-$,0FFh
