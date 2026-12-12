; Lite Link b30 - direct MASM/JWasm syntax port of b29 GNU source.
; All original instruction flow and protocol constants retained.
.8086
.model tiny
option casemap:none
option ljmp
.code
assume ds:_TEXT
org 100h
; LLDBOOTW 0.0.29: DOS 2+, 8086/8088. JWasm, PSP:0100h.
; LL32 HTTP/1.0 GET over RS2NET.H ATC/ATT/ATF3 pull protocol.
ll__start:
    cld
    push cs
    pop ds
    mov ax,040h
    mov es,ax
    mov si,081h
    xor cx,cx
    mov cl,byte ptr ds:[080h]
    add si,cx
    mov byte ptr [si],0
    mov si,081h
    call ll_token
    cmp byte ptr [di],'1'
    jb ll_usage
    cmp byte ptr [di],'2'
    ja ll_usage
    cmp byte ptr [di+1],0
    jne ll_usage
    xor bx,bx
    mov bl,byte ptr [di]
    sub bl,'1'
    shl bx,1
    mov ax,word ptr es:[bx]
    or ax,ax
    jz ll_noport
    mov word ptr [ll_port],ax
; Fixed 9600, validated host token and one flat DOS filename.
    call ll_token
    mov word ptr [ll_url],di
    mov bx,di
    xor cx,cx
ll_hostcheck:
    mov al,byte ptr [bx]
    or al,al
    jz ll_hostdone
    cmp al,'.'
    je ll_hostchar
    cmp al,'0'
    jb ll_usage
    cmp al,'9'
    ja ll_usage
ll_hostchar:
    inc bx
    inc cx
    cmp cx,15
    ja ll_usage
    jmp ll_hostcheck
ll_hostdone:
    jcxz ll_usage_near
    call ll_token
    mov word ptr [ll_filename],di
    mov bx,di
    xor cx,cx
    xor dx,dx
ll_namecheck:
    mov al,byte ptr [bx]
    or al,al
    jz ll_namedone
    cmp al,'.'
    je ll_namedot
    cmp al,'_'
    je ll_namechar
    cmp al,'-'
    je ll_namechar
    cmp al,'0'
    jb ll_usage
    cmp al,'9'
    jbe ll_namechar
    and al,0DFh
    cmp al,'A'
    jb ll_usage
    cmp al,'Z'
    ja ll_usage
ll_namechar:
    inc cl
    cmp cl,8
    ja ll_usage
    or dl,dl
    jz ll_nameadvance
    cmp cl,3
    ja ll_usage
ll_nameadvance:
    inc bx
    jmp ll_namecheck
ll_namedot:
    or dl,dl
    jnz ll_usage
    or cl,cl
    jz ll_usage
    inc dl
    xor cl,cl
    jmp ll_nameadvance
ll_namedone:
    or cl,cl
    jnz ll_nameok
ll_usage_near:
    jmp ll_usage
ll_nameok:
; Independent length and CRC from LL32 are mandatory.
    call ll_token
    push si
    mov si,di
    call ll_dec32
    cmp byte ptr [si],0
    jne ll_usage
    cmp dx,0100h
    ja ll_usage
    jb ll_sizeok
    or ax,ax
    jne ll_usage
ll_sizeok:
    mov word ptr [ll_wantlen],ax
    mov word ptr [ll_wantlen+2],dx
    pop si
    call ll_token
    push si
    mov si,di
    xor ax,ax
    xor dx,dx
    mov cx,8
ll_hexarg:
    mov bl,byte ptr [si]
    inc si
    cmp bl,'0'
    jb ll_usage
    cmp bl,'9'
    jbe ll_hexnum
    and bl,0DFh
    cmp bl,'A'
    jb ll_usage
    cmp bl,'F'
    ja ll_usage
    sub bl,'A'-10
    jmp ll_hexshift
ll_hexnum:
    sub bl,'0'
ll_hexshift:
    rept 4
    shl ax,1
    rcl dx,1
    endm
    or al,bl
    loop ll_hexarg
    cmp byte ptr [si],0
    jne ll_usage
    mov word ptr [ll_wantcrc],ax
    mov word ptr [ll_wantcrc+2],dx
    pop si
    call ll_token
    cmp byte ptr [di],0
    je ll_argsdone
    push si
    mov si,di
    call ll_dec32
    cmp byte ptr [si],0
    jne ll_usage
    or dx,dx
    jne ll_usage
    cmp ax,9600
    je ll_baudok
    cmp ax,19200
    jne ll_usage
    mov byte ptr [ll_divisor],6
ll_baudok:
    pop si
    call ll_token
    cmp byte ptr [di],0
    jne ll_usage
ll_argsdone:
    mov dx,offset ll_banner
    call ll_puts
; DOS 2 lacks AH=5Bh. Check absence (error 2 only), then create
; staging file; no concurrent DOS tasks on the emergency machine.
    mov dx,word ptr [ll_filename]
    call ll_absent
    mov dx,offset ll_stage
    call ll_absent
    mov dx,offset ll_stage
    xor cx,cx
    mov ah,03Ch
    int 021h
    jc ll_fileerr
    mov word ptr [ll_handle],ax
    mov ax,040h
    mov es,ax
; Save UART configuration; initialize 8N1, disable UART interrupts.
    mov dx,word ptr [ll_port]
    add dx,3
    in al,dx
    mov byte ptr [ll_oldlcr],al
    and al,07Fh
    out dx,al
    sub dx,2
    in al,dx
    mov byte ptr [ll_oldier],al
    xor al,al
    out dx,al
    add dx,2
    mov al,080h
    out dx,al
    sub dx,3
    in al,dx
    mov byte ptr [ll_olddiv],al
    inc dx
    in al,dx
    mov byte ptr [ll_olddiv+1],al
    dec dx
    xor ax,ax
    mov al,byte ptr [ll_divisor]
    out dx,al
    inc dx
    mov al,ah
    out dx,al
    add dx,2
    mov al,3
    out dx,al
    inc dx
    in al,dx
    mov byte ptr [ll_oldmcr],al
    mov al,3 ; DTR and RTS high; OUT2 off
    out dx,al
    mov byte ptr [ll_uarton],1
; Drain old input until quiet; discard errors from stale input.
    call ll_drain
; Exact command sequence used by RS2NET.H. No persistent settings.
    mov si,offset ll_init1
    call ll_cmdok
    mov si,offset ll_initpace
    call ll_cmdok
    mov si,offset ll_retire
    call ll_sendstr
    call ll_modem_reply
    cmp word ptr [si],04B4Fh ; OK
    je ll_retired
    cmp word ptr [si],05245h ; ERROR (no channels)
    jne ll_badresponse
    cmp word ptr [si+2],04F52h
    jne ll_badresponse
    cmp word ptr [si+4],00052h
    jne ll_badresponse
ll_retired:
    mov si,offset ll_initlist
ll_initloop:
    push si
    call ll_cmdok
    pop si
ll_initskip:
    lodsb
    or al,al
    jnz ll_initskip
    cmp byte ptr [si],0
    jne ll_initloop
    mov dx,offset ll_requesting
    call ll_puts
    mov ax,040h
    mov es,ax
    mov byte ptr [ll_phase],'C'
; ATC"ip:8000" opens a command-mode TCP socket.
    mov si,offset ll_getprefix
    call ll_sendstr
    mov si,word ptr [ll_url]
    call ll_sendstr
    mov si,offset ll_getpath
    call ll_sendstr
    mov word ptr [ll_waitticks],2184
    call ll_modem_reply
    cmp word ptr [si],04F43h ; CO
    jne ll_badresponse
    cmp word ptr [si+2],04E4Eh ; NN
    jne ll_badresponse
    cmp word ptr [si+4],04345h ; EC
    jne ll_badresponse
    cmp word ptr [si+6],02054h ; T space
    jne ll_badresponse
    add si,8
    call ll_dec32
    or dx,dx
    jne ll_badresponse
    or ax,ax
    jz ll_badresponse
    cmp byte ptr [si],0
    jne ll_badresponse
    mov word ptr [ll_channel],ax
    mov word ptr [ll_waitticks],90
    mov byte ptr [ll_phase],'T'
; Build a single bounded HTTP request (max 100 bytes).
    mov di,offset ll_rx_ring+576
    mov si,offset ll_req1
    call ll_append
    mov si,word ptr [ll_filename]
    call ll_append
    mov si,offset ll_req2
    call ll_append
    mov si,word ptr [ll_url]
    call ll_append
    mov si,offset ll_req3
    call ll_append
    sub di,offset ll_rx_ring+576
    mov word ptr [ll_requestlen],di
    cmp di,128
    ja ll_badresponse
    mov si,offset ll_att
    call ll_sendstr
    mov ax,word ptr [ll_requestlen]
    call ll_txdecimal
    mov al,13
    call ll_tx
    mov si,offset ll_rx_ring+576
    mov cx,word ptr [ll_requestlen]
ll_request_tx:
    lodsb
    call ll_tx
    loop ll_request_tx
    call ll_modem_reply
    cmp word ptr [si],04B4Fh
    jne ll_badresponse
    cmp byte ptr [si+2],0
    jne ll_badresponse
    mov ax,word ptr es:[06Ch]
    mov word ptr [ll_lastdata],ax
    mov byte ptr [ll_phase],'H'
; HTTP/1.0 or 1.1 200, explicit length. No redirects or chunked coding.
    call ll_httpline
    cmp word ptr [si],05448h ; HT
    jne ll_badresponse
    cmp word ptr [si+2],05054h ; TP
    jne ll_badresponse
    cmp word ptr [si+4],0312Fh ; /1
    jne ll_badresponse
    cmp byte ptr [si+6],'.'
    jne ll_badresponse
    mov al,byte ptr [si+7]
    cmp al,'0'
    je ll_httpversion
    cmp al,'1'
    jne ll_badresponse
ll_httpversion:
    cmp word ptr [si+8],03220h ; space 2
    jne ll_badresponse
    cmp word ptr [si+10],03030h ; 00
    jne ll_badresponse
    cmp byte ptr [si+12],' '
    jne ll_badresponse
ll_httpheaders:
    call ll_httpline
    cmp byte ptr [si],0
    je ll_httpbody
    mov di,offset ll_contentlength
    call ll_matchprefix
    jc ll_notlength
    cmp byte ptr [ll_haslength],0
    jne ll_badresponse
    call ll_spaces
    call ll_dec32
    call ll_spaces
    cmp byte ptr [si],0
    jne ll_badresponse
    mov word ptr [ll_reported],ax
    mov word ptr [ll_reported+2],dx
    cmp ax,word ptr [ll_wantlen]
    jne ll_sizefail
    cmp dx,word ptr [ll_wantlen+2]
    jne ll_sizefail
    mov word ptr [ll_remaining],ax
    mov word ptr [ll_remaining+2],dx
    mov byte ptr [ll_haslength],1
    jmp ll_httpheaders
ll_notlength:
    mov di,offset ll_transferencoding
    call ll_matchprefix
    jnc ll_badresponse
    mov di,offset ll_contentencoding
    call ll_matchprefix
    jnc ll_badresponse
    jmp ll_httpheaders
ll_httpbody:
    mov byte ptr [ll_phase],'B'
    cmp byte ptr [ll_haslength],1
    jne ll_badresponse
ll_recvloop:
    mov ax,word ptr [ll_remaining]
    or ax,word ptr [ll_remaining+2]
    jz ll_completed
    call ll_socketbyte
    call ll_storebyte
    cmp word ptr [ll_used],4096
    jb ll_recvloop
    call ll_flushbuf
    jmp ll_recvloop
ll_completed:
; Extra bytes already delivered in the final pull are a protocol error.
    mov ax,word ptr [ll_packetpos]
    cmp ax,word ptr [ll_packetlen]
    jne ll_badresponse
    call ll_flushbuf
    not word ptr [ll_crc]
    not word ptr [ll_crc+2]
    mov ax,word ptr [ll_crc]
    cmp ax,word ptr [ll_wantcrc]
    jne ll_integrity
    mov ax,word ptr [ll_crc+2]
    cmp ax,word ptr [ll_wantcrc+2]
    jne ll_integrity
; Known packet boundary: try retiring socket and restoring pacing.
; Like RS2NET.H, do not discard a complete CRC-verified body if the
; modem already closed. Any cleanup failure restores the saved SP.
    mov word ptr [ll_cleanupsp],sp
    mov byte ptr [ll_closing],1
    mov si,offset ll_retire
    call ll_sendstr
    call ll_modem_reply
; Server may already have closed the channel, so OK or ERROR is valid.
    cmp word ptr [si],04B4Fh
    je ll_closegood
    cmp word ptr [si],05245h
    jne ll_badresponse
ll_closegood:
    mov si,offset ll_cleanup1
    call ll_cmdok
    mov si,offset ll_cleanup2
    call ll_cmdok
ll_goodcrc:
    mov byte ptr [ll_closing],0
    mov byte ptr [ll_phase],'V'
    mov bx,word ptr [ll_handle]
    mov ah,03Eh
    int 021h
    jc ll_diskfail
    mov word ptr [ll_handle],-1
; Reopen and read back the staging file, independent of receive CRC.
    call ll_restore
    mov byte ptr [ll_uarton],0
    mov dx,offset ll_checking
    call ll_puts
    mov dx,offset ll_stage
    mov ax,03D00h
    int 021h
    jc ll_diskfail
    mov word ptr [ll_handle],ax
    mov word ptr [ll_crc],-1
    mov word ptr [ll_crc+2],-1
ll_readback:
    mov bx,word ptr [ll_handle]
    mov dx,offset ll_rx_ring+576
    mov cx,8192
    mov ah,03Fh
    int 021h
    jc ll_diskfail
    or ax,ax
    jz ll_readback_done
    add word ptr [ll_verified],ax
    adc word ptr [ll_verified+2],0
    mov dx,word ptr [ll_verified+2]
    cmp dx,word ptr [ll_wantlen+2]
    ja ll_integrity
    jb ll_readback_crc
    mov dx,word ptr [ll_verified]
    cmp dx,word ptr [ll_wantlen]
    ja ll_integrity
ll_readback_crc:
    mov cx,ax
    call ll_crcblock
    jmp ll_readback
ll_readback_done:
    mov ax,word ptr [ll_verified]
    cmp ax,word ptr [ll_wantlen]
    jne ll_integrity
    mov ax,word ptr [ll_verified+2]
    cmp ax,word ptr [ll_wantlen+2]
    jne ll_integrity
    mov ax,word ptr [ll_crc]
    not ax
    cmp ax,word ptr [ll_wantcrc]
    jne ll_integrity
    mov ax,word ptr [ll_crc+2]
    not ax
    cmp ax,word ptr [ll_wantcrc+2]
    jne ll_integrity
    mov bx,word ptr [ll_handle]
    mov ah,03Eh
    int 021h
    jc ll_diskfail
    mov word ptr [ll_handle],-1
; Commit only complete verified data. DOS rename refuses existing target.
    push ds
    pop es
    mov dx,offset ll_stage
    mov di,word ptr [ll_filename]
    mov ah,056h
    int 021h
; Restore BDA segment for error recovery.
    pushf
    mov ax,040h
    mov es,ax
    popf
    jc ll_diskfail
    call ll_restore
    mov dx,offset ll_okmsg
    call ll_puts
    mov ax,word ptr [ll_verified]
    mov dx,word ptr [ll_verified+2]
    call ll_print32
    mov dx,offset ll_okend
    call ll_puts
    mov ax,04C00h
    int 021h
; Check a file/device cannot be opened, only accept file-not-found.
ll_absent:
    mov ax,03D00h
    int 021h
    jc ll_absent_error
    mov bx,ax
    mov ah,03Eh
    int 021h
    jmp ll_fileerr
ll_absent_error:
    cmp ax,2
    jne ll_fileerr
    ret
; --- Serial / framing helpers ---
; RX timeout is inactivity, BIOS ticks (18.2/sec), wraps within unsigned word.
ll_rx:
    call ll_rx_try
    jc ll_timeout
    ret
ll_rx_try:
    push bx
    push dx
    xor bx,bx
    mov bl,byte ptr [ll_rx_tail]
    cmp bl,byte ptr [ll_rx_head]
    je ll_rx_empty
    mov al,byte ptr [ll_rx_ring+bx]
    inc bl
    and bl,63
    mov byte ptr [ll_rx_tail],bl
    pop dx
    pop bx
    clc
    ret
ll_rx_empty:
    mov bx,word ptr es:[06Ch]
ll_rxloop:
    mov dx,word ptr [ll_port]
    add dx,5
    in al,dx
    test al,01Eh
    jnz ll_uartfail
    test al,1
    jnz ll_rxgot
    mov ax,word ptr es:[06Ch]
    sub ax,bx
    cmp ax,word ptr [ll_waitticks]
    jb ll_rxloop
    pop dx
    pop bx
    stc
    ret
ll_rxgot:
    sub dx,5
    in al,dx
    pop dx
    pop bx
    clc
    ret
; TX has independent 2-second timeout.
ll_tx:
    push si
    push ax
    push bx
    push dx
    mov bx,word ptr es:[06Ch]
    mov dx,word ptr [ll_port]
    add dx,5
ll_txloop:
    in al,dx
    test al,01Eh
    jnz ll_uartfail
; Preserve any received bytes while waiting for transmitter readiness.
; Echo can arrive before the full command has been transmitted.
    test al,1
    jz ll_tx_check_ready
    push dx
    sub dx,5
    in al,dx
    push bx
    xor bx,bx
    mov bl,byte ptr [ll_rx_head]
    mov byte ptr [ll_rx_ring+bx],al
    inc bl
    and bl,63
    cmp bl,byte ptr [ll_rx_tail]
    je ll_flowfail
    mov byte ptr [ll_rx_head],bl
    pop bx
    pop dx
    jmp ll_txloop
ll_tx_check_ready:
    test al,020h
    jnz ll_txready
    mov ax,word ptr es:[06Ch]
    sub ax,bx
    cmp ax,36
    jb ll_txloop
    jmp ll_timeout
ll_txready:
    sub dx,5
; Original data is on stack; use BP to address it.
    push bp
    mov bp,sp
    mov al,byte ptr [bp+6]
    out dx,al
    pop bp
    pop dx
    pop bx
    pop ax
    pop si
    ret
ll_sendstr:
    lodsb
    or al,al
    jz ll_sendend
    call ll_tx
    jmp ll_sendstr
ll_sendend:
    ret
; Read CRLF-delimited ASCII line; no binary payload is consumed past LF.
ll_readline:
    mov di,offset ll_rx_ring+64
    mov byte ptr [di],0
    mov cx,190
ll_readchar:
    call ll_rx
    cmp al,10
    je ll_lineend
    cmp al,13
    je ll_readchar
    cmp al,011h
    je ll_readchar
    cmp al,013h
    je ll_readchar
    cmp al,32
    jb ll_badresponse
    mov byte ptr [di],al
    inc di
    mov byte ptr [di],0
    loop ll_readchar
    jmp ll_badresponse
ll_lineend:
    mov byte ptr [di],0
    ret
ll_cmdok:
    call ll_sendstr
    call ll_modem_reply
    cmp word ptr [si],04B4Fh
    jne ll_badresponse
    cmp byte ptr [si+2],0
    jne ll_badresponse
    ret
ll_modem_reply:
    mov byte ptr [ll_replycount],8
ll_cmdline:
    call ll_readline
    mov si,offset ll_rx_ring+64
    call ll_spaces
    cmp byte ptr [si],0
    je ll_skipreply
    cmp word ptr [si],05441h ; AT echo
    jne ll_replydone
ll_skipreply:
    dec byte ptr [ll_replycount]
    jnz ll_cmdline
    jmp ll_badresponse
ll_replydone:
    ret
; Append a zero-terminated string to DS:DI without the terminator.
ll_append:
    lodsb
    or al,al
    jz ll_appenddone
    mov byte ptr [di],al
    inc di
    jmp ll_append
ll_appenddone:
    ret
; Send unsigned AX decimal to modem, preserving no scratch registers.
ll_txdecimal:
    mov bx,10
    xor cx,cx
ll_txd1:
    xor dx,dx
    div bx
    push dx
    inc cx
    or ax,ax
    jnz ll_txd1
ll_txd2:
    pop ax
    add al,'0'
    call ll_tx
    loop ll_txd2
    ret
; One ATF3 pull, then buffer the whole binary packet before DOS or HTTP work.
; The 4ms S44 pacing is the same as the qualified LLRS009 path.
ll_socketbyte:
    push bx
    push cx
    push dx
    push si
    push di
ll_socketagain:
    mov bx,word ptr [ll_packetpos]
    cmp bx,word ptr [ll_packetlen]
    jb ll_socketready
    mov al,17
    call ll_tx
    call ll_modem_reply
    cmp byte ptr [si],'['
    jne ll_badresponse
    inc si
    call ll_spaces
    call ll_dec32
    or dx,dx
    jne ll_badresponse
    mov word ptr [ll_packetid],ax
    call ll_sep
    call ll_dec32
    or dx,dx
    jne ll_badresponse
    cmp ax,128
    ja ll_badresponse
    mov word ptr [ll_packetlen],ax
    mov word ptr [ll_packetpos],0
    call ll_sep
    call ll_dec32
    or dx,dx
    jne ll_badresponse
    cmp ax,255
    ja ll_badresponse
    mov byte ptr [ll_packetcheck],al
    call ll_spaces
    cmp word ptr [si],0005Dh
    jne ll_badresponse
    mov cx,word ptr [ll_packetlen]
    jcxz ll_socketempty
    mov ax,word ptr [ll_packetid]
    cmp ax,word ptr [ll_channel]
    jne ll_badresponse
    mov di,offset ll_rx_ring+448
ll_packetrecv:
    call ll_rx
    mov byte ptr [di],al
    inc di
    loop ll_packetrecv
    mov ax,word ptr es:[06Ch]
    mov word ptr [ll_lastdata],ax
    xor bx,bx
    jmp ll_socketready
ll_socketempty:
    cmp word ptr [ll_packetid],0
    jne ll_badresponse
    cmp byte ptr [ll_packetcheck],0
    jne ll_badresponse
    mov ax,word ptr es:[06Ch]
    sub ax,word ptr [ll_lastdata]
    cmp ax,540 ; 30s no TCP payload
    jae ll_timeout
    jmp ll_socketagain
ll_socketready:
    mov al,byte ptr [ll_rx_ring+448+bx]
    inc word ptr [ll_packetpos]
    pop di
    pop si
    pop dx
    pop cx
    pop bx
    ret
; Read strict HTTP CRLF lines, including across packet boundaries.
; Limit total header bytes and line length. Do not strip binary control bytes.
ll_httpline:
    mov di,offset ll_rx_ring+256
    mov cx,190
ll_httpchar:
    call ll_socketbyte
    inc word ptr [ll_headerbytes]
    cmp word ptr [ll_headerbytes],8192
    ja ll_badresponse
    cmp al,13
    je ll_httpcr
    cmp al,9
    je ll_httpstore
    cmp al,32
    jb ll_badresponse
    cmp al,126
    ja ll_badresponse
ll_httpstore:
    mov byte ptr [di],al
    inc di
    loop ll_httpchar
    jmp ll_badresponse
ll_httpcr:
    call ll_socketbyte
    cmp al,10
    jne ll_badresponse
    mov byte ptr [di],0
    mov si,offset ll_rx_ring+256
    ret
; Case-insensitive ASCII prefix; SI unchanged on mismatch.
ll_matchprefix:
    push si
ll_prefixloop:
    mov al,byte ptr [di]
    or al,al
    jz ll_prefixyes
    mov ah,byte ptr [si]
    or ah,020h
    cmp al,ah
    jne ll_prefixno
    inc si
    inc di
    jmp ll_prefixloop
ll_prefixyes:
    pop ax
    clc
    ret
ll_prefixno:
    pop si
    stc
    ret
; Drain stale UART input, maximum ~1 sec, without interpreting LSR errors.
ll_drain:
    mov byte ptr [ll_rx_head],0
    mov byte ptr [ll_rx_tail],0
    push bx
    push dx
    mov bx,word ptr es:[06Ch]
ll_drainloop:
    mov dx,word ptr [ll_port]
    add dx,5
    in al,dx
    test al,1
    jz ll_drainwait
    sub dx,5
    in al,dx
ll_drainwait:
    mov ax,word ptr es:[06Ch]
    sub ax,bx
    cmp ax,18
    jb ll_drainloop
    pop dx
    pop bx
    ret
ll_storebyte:
    mov bx,word ptr [ll_used]
    cmp bx,8192
    jae ll_flowfail
    mov byte ptr [ll_rx_ring+576+bx],al
    inc word ptr [ll_used]
    sub word ptr [ll_remaining],1
    sbb word ptr [ll_remaining+2],0
    ret
ll_flushbuf:
    mov cx,word ptr [ll_used]
    jcxz ll_flushdone
; CRC32 IEEE, little endian. Compute only while output is paused/done.
    call ll_crcblock
    mov bx,word ptr [ll_handle]
    mov cx,word ptr [ll_used]
    mov dx,offset ll_rx_ring+576
    mov ah,040h
    int 021h
    jc ll_diskfail
    cmp ax,word ptr [ll_used]
    jne ll_diskfail
    add word ptr [ll_written],ax
    adc word ptr [ll_written+2],0
    mov word ptr [ll_used],0
; Progress after a successful write; modem paused or payload finished.
    mov dx,offset ll_progressmsg
    call ll_puts
    mov ax,word ptr [ll_written]
    mov dx,word ptr [ll_written+2]
    call ll_print32
    mov dl,'/'
    mov ah,2
    int 021h
    mov ax,word ptr [ll_wantlen]
    mov dx,word ptr [ll_wantlen+2]
    call ll_print32
    mov ax,040h
    mov es,ax
ll_flushdone:
    ret
ll_crcblock:
    mov si,offset ll_rx_ring+576
    mov ax,word ptr [ll_crc]
    mov dx,word ptr [ll_crc+2]
ll_crcbyte:
    xor al,byte ptr [si]
    inc si
    mov bl,8
ll_crcbit:
    shr dx,1
    rcr ax,1
    jnc ll_crcnext
    xor ax,08320h
    xor dx,0EDB8h
ll_crcnext:
    dec bl
    jnz ll_crcbit
    loop ll_crcbyte
    mov word ptr [ll_crc],ax
    mov word ptr [ll_crc+2],dx
    ret
ll_restore:
    cmp byte ptr [ll_uarton],0
    je ll_restored
    mov dx,word ptr [ll_port]
    add dx,3
    mov al,080h
    out dx,al
    sub dx,3
    mov ax,word ptr [ll_olddiv]
    out dx,al
    inc dx
    mov al,ah
    out dx,al
    add dx,2
    mov al,byte ptr [ll_oldlcr]
    and al,07Fh
    out dx,al
    sub dx,2
    mov al,byte ptr [ll_oldier]
    out dx,al
    add dx,3
    mov al,byte ptr [ll_oldmcr]
    out dx,al
    dec dx
    mov al,byte ptr [ll_oldlcr]
    out dx,al
ll_restored:
    ret
; --- Parsing / output ---
ll_token:
    call ll_spaces
    mov di,si
    cmp byte ptr [si],0
    je ll_tokend
ll_tokloop:
    mov al,byte ptr [si]
    or al,al
    jz ll_tokend
    cmp al,32
    jbe ll_tokbreak
    inc si
    jmp ll_tokloop
ll_tokbreak:
    mov byte ptr [si],0
    inc si
ll_tokend:
    ret
ll_spaces:
    cmp byte ptr [si],' '
    je ll_skipsp
    cmp byte ptr [si],9
    jne ll_spaceend
ll_skipsp:
    inc si
    jmp ll_spaces
ll_spaceend:
    ret
ll_sep:
    cmp byte ptr [si],' '
    je ll_spaces
    cmp byte ptr [si],9
    je ll_spaces
    jmp ll_badresponse
; decimal parser DX:AX; max 0xFFFFFFFF, no empty input.
ll_dec32:
    xor ax,ax
    xor dx,dx
    mov bl,byte ptr [si]
    cmp bl,'0'
    jb ll_parsefail
    cmp bl,'9'
    ja ll_parsefail
ll_decnext:
    mov bl,byte ptr [si]
    cmp bl,'0'
    jb ll_decdone
    cmp bl,'9'
    ja ll_decdone
    sub bl,'0'
    xor bh,bh
    cmp dx,01999h
    ja ll_parsefail
    jb ll_decsafe
    cmp ax,09999h
    ja ll_parsefail
ll_decsafe:
    push bx
    mov cx,ax
    mov di,dx
    shl ax,1
    rcl dx,1
    rept 3
    shl cx,1
    rcl di,1
    endm
    add ax,cx
    adc dx,di
    pop bx
    add ax,bx
    adc dx,0
    jc ll_parsefail
    inc si
    jmp ll_decnext
ll_decdone:
    ret
ll_parsefail:
    cmp byte ptr [ll_uarton],0
    je ll_usage
    jmp ll_badresponse
; Decimal print DX:AX (32-bit) using 8086 word division.
ll_print32:
    mov bx,10
    xor cx,cx
ll_p32loop:
    push ax
    mov ax,dx
    xor dx,dx
    div bx
    mov si,ax
    pop ax
    div bx
    push dx
    inc cx
    mov dx,si
    mov di,ax
    or di,dx
    jne ll_p32loop
ll_p32out:
    pop dx
    add dl,'0'
    push cx
    mov ah,2
    int 021h
    pop cx
    loop ll_p32out
    ret
ll_puts:
    mov ah,9
    int 021h
    ret
ll_usage:
    mov dx,offset ll_usage_msg
    mov al,2
    jmp ll_earlyfail
ll_noport:
    mov dx,offset ll_noport_msg
    mov al,4
    jmp ll_earlyfail
ll_fileerr:
    mov dx,offset ll_file_msg
    mov al,6
    jmp ll_earlyfail
ll_badresponse:
    mov al,7
    jmp ll_fail
ll_uartfail:
ll_flowfail:
    mov al,4
    jmp ll_fail
ll_timeout:
    mov al,5
    jmp ll_fail
ll_diskfail:
    mov al,6
    jmp ll_fail
ll_sizefail:
    mov al,8
    jmp ll_fail
ll_integrity:
    mov al,8
ll_fail:
    cmp byte ptr [ll_closing],0
    je ll_hardfail
    mov sp,word ptr [ll_cleanupsp]
    mov dx,offset ll_closewarning
    call ll_puts
    mov ax,040h
    mov es,ax
    jmp ll_goodcrc
ll_hardfail:
    mov byte ptr [ll_exitcode],al
    mov ax,040h
    mov es,ax
; Do not send bytes into uncertain modem framing after a fault.
; Next invocation retires old channels after command mode is confirmed.
ll_closefail:
    call ll_restore
    mov bx,word ptr [ll_handle]
    cmp bx,-1
    je ll_deletefail
    mov ah,03Eh
    int 021h
ll_deletefail:
    mov dx,offset ll_stage
    mov ah,041h
    int 021h
    mov dx,offset ll_failedmsg
    call ll_puts
    xor ax,ax
    mov al,byte ptr [ll_exitcode]
    xor dx,dx
    call ll_print32
    mov dx,offset ll_expectmsg
    call ll_puts
    mov ax,word ptr [ll_wantlen]
    mov dx,word ptr [ll_wantlen+2]
    call ll_print32
    mov dx,offset ll_reportmsg
    call ll_puts
    mov ax,word ptr [ll_reported]
    mov dx,word ptr [ll_reported+2]
    call ll_print32
    mov dx,offset ll_writtenmsg
    call ll_puts
    mov ax,word ptr [ll_written]
    mov dx,word ptr [ll_written+2]
    call ll_print32
    mov dx,offset ll_phasemsg
    call ll_puts
    mov dl,byte ptr [ll_phase]
    mov ah,2
    int 021h
    mov dx,offset ll_endline
    mov al,byte ptr [ll_exitcode]
ll_earlyfail:
    push ax
    call ll_puts
    pop ax
    mov ah,04Ch
    int 021h
; --- Initialized data ---
ll_init1 db "ATE0",13,0
ll_initpace db "ATS44=20",13,0
ll_retire db "ATH0",13,0
ll_initlist:
    db "ATQ0",13,0,"ATV1",13,0,"ATR1",13,0,"ATX1",13,0,"AT&P0",13,0
    db "ATS45=0",13,0,"ATS40=128",13,0,"AT&M",13,0,"AT&D",13,0,"AT&Y",13,0,"ATS44=10",13,0,"ATF3",13,0
    db 0
ll_cleanup1 db "AT&K4",13,0
ll_cleanup2 db "ATS44=10",13,0
ll_getprefix db "ATC",34,0
ll_getpath db ":8000",34,13,0
ll_att db "ATT",0
ll_req1 db "GET /",0
ll_req2 db " HTTP/1.0",13,10,"Host: ",0
ll_req3 db ":8000",13,10,"Connection: close",13,10,13,10,0
ll_contentlength db "content-length:",0
ll_transferencoding db "transfer-encoding:",0
ll_contentencoding db "content-encoding:",0
ll_stage db "LLBOOT.$$$",0
ll_banner db "LLDBOOTW 0.0.32",13,10,"$"
ll_requesting db "GET... $"
ll_progressmsg db 13,"GET... $"
ll_checking db 13,10,"CHECK... $"
ll_okmsg db "OK $"
ll_okend db " bytes CRC32 verified",13,10,"$"
ll_usage_msg db "LLDBOOTW 1|2 HOST-IP FILE.EXT BYTES CRC32 [9600|19200]",13,10,"$"
ll_noport_msg db "No COM",13,10,"$"
ll_file_msg db "File exists/error",13,10,"$"
ll_failedmsg db 13,10,"FAIL code=$"
ll_expectmsg db " expected=$"
ll_reportmsg db " http=$"
ll_writtenmsg db " written=$"
ll_closewarning db 13,10,"Modem close warning$"
ll_phasemsg db " phase=$"
ll_endline db 13,10,"$"
ll_exitcode db 0
ll_port dw 0
ll_url dw 0
ll_filename dw 0
ll_handle dw -1
ll_olddiv dw 0
ll_oldlcr db 0
ll_oldier db 0
ll_oldmcr db 0
ll_uarton db 0
ll_phase db 'I'
ll_closing db 0
ll_cleanupsp dw 0
ll_divisor db 12
ll_channel dw 0
ll_packetid dw 0
ll_packetlen dw 0
ll_packetpos dw 0
ll_packetcheck db 0
ll_lastdata dw 0
ll_requestlen dw 0
ll_replycount db 0
ll_haslength db 0
ll_headerbytes dw 0
ll_wantlen dd 0
ll_reported dd 0
ll_written dd 0
ll_verified dd 0
ll_wantcrc dd 0
ll_crc dd 0FFFFFFFFh
ll_remaining dd 0
ll_used dw 0
ll_waitticks dw 182
ll_rx_head db 0
ll_rx_tail db 0

; Scratch begins immediately after initialized bytes, in DOS COM memory.
; No DUP (?) in CODE: JWasm 2.11 emitted those bytes on disk.
; Offsets from ll_rx_ring: line=64, HTTP=256, packet=448, file=576.
; Total scratch extent: 8768 bytes. All scratch is written before use.
ll_rx_ring label byte

end ll__start
