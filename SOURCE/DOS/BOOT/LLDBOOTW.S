.intel_syntax noprefix
.code16
.arch i8086
.section .text
.global _start
# LLDBOOTW 0.0.29: DOS 2+, 8086/8088. GNU as, PSP:0100h.
# LL32 HTTP/1.0 GET over RS2NET.H ATC/ATT/ATF3 pull protocol.
_start:
    cld
    push cs
    pop ds
    mov ax,0x40
    mov es,ax
    mov si,0x81
    xor cx,cx
    mov cl,[0x80]
    add si,cx
    mov byte ptr [si],0
    mov si,0x81
    call token
    cmp byte ptr [di],'1'
    jb usage
    cmp byte ptr [di],'2'
    ja usage
    cmp byte ptr [di+1],0
    jne usage
    xor bx,bx
    mov bl,[di]
    sub bl,'1'
    shl bx,1
    mov ax,es:[bx]
    or ax,ax
    jz noport
    mov [port],ax
    # Fixed 9600, validated host token and one flat DOS filename.
    call token
    mov [url],di
    mov bx,di
    xor cx,cx
hostcheck:
    mov al,[bx]
    or al,al
    jz hostdone
    cmp al,'.'
    je hostchar
    cmp al,'0'
    jb usage
    cmp al,'9'
    ja usage
hostchar:
    inc bx
    inc cx
    cmp cx,15
    ja usage
    jmp hostcheck
hostdone:
    jcxz usage_near
    call token
    mov [filename],di
    mov bx,di
    xor cx,cx
    xor dx,dx
namecheck:
    mov al,[bx]
    or al,al
    jz namedone
    cmp al,'.'
    je namedot
    cmp al,'_'
    je namechar
    cmp al,'-'
    je namechar
    cmp al,'0'
    jb usage
    cmp al,'9'
    jbe namechar
    and al,0xdf
    cmp al,'A'
    jb usage
    cmp al,'Z'
    ja usage
namechar:
    inc cl
    cmp cl,8
    ja usage
    or dl,dl
    jz nameadvance
    cmp cl,3
    ja usage
nameadvance:
    inc bx
    jmp namecheck
namedot:
    or dl,dl
    jnz usage
    or cl,cl
    jz usage
    inc dl
    xor cl,cl
    jmp nameadvance
namedone:
    or cl,cl
    jnz nameok
usage_near:
    jmp usage
nameok:
    # Independent length and CRC from LL32 are mandatory.
    call token
    push si
    mov si,di
    call dec32
    cmp byte ptr [si],0
    jne usage
    cmp dx,0x100
    ja usage
    jb sizeok
    or ax,ax
    jne usage
sizeok:
    mov [wantlen],ax
    mov [wantlen+2],dx
    pop si
    call token
    push si
    mov si,di
    xor ax,ax
    xor dx,dx
    mov cx,8
hexarg:
    mov bl,[si]
    inc si
    cmp bl,'0'
    jb usage
    cmp bl,'9'
    jbe hexnum
    and bl,0xdf
    cmp bl,'A'
    jb usage
    cmp bl,'F'
    ja usage
    sub bl,'A'-10
    jmp hexshift
hexnum:
    sub bl,'0'
hexshift:
    .rept 4
    shl ax,1
    rcl dx,1
    .endr
    or al,bl
    loop hexarg
    cmp byte ptr [si],0
    jne usage
    mov [wantcrc],ax
    mov [wantcrc+2],dx
    pop si
    call token
    cmp byte ptr [di],0
    je argsdone
    push si
    mov si,di
    call dec32
    cmp byte ptr [si],0
    jne usage
    or dx,dx
    jne usage
    cmp ax,9600
    je baudok
    cmp ax,19200
    jne usage
    mov byte ptr [divisor],6
baudok:
    pop si
    call token
    cmp byte ptr [di],0
    jne usage
argsdone:
    mov dx,offset banner
    call puts
    # DOS 2 lacks AH=5Bh. Check absence (error 2 only), then create
    # staging file; no concurrent DOS tasks on the emergency machine.
    mov dx,[filename]
    call absent
    mov dx,offset stage
    call absent
    mov dx,offset stage
    xor cx,cx
    mov ah,0x3c
    int 0x21
    jc fileerr
    mov [handle],ax
    mov ax,0x40
    mov es,ax
    # Save UART configuration; initialize 8N1, disable UART interrupts.
    mov dx,[port]
    add dx,3
    in al,dx
    mov [oldlcr],al
    and al,0x7f
    out dx,al
    sub dx,2
    in al,dx
    mov [oldier],al
    xor al,al
    out dx,al
    add dx,2
    mov al,0x80
    out dx,al
    sub dx,3
    in al,dx
    mov [olddiv],al
    inc dx
    in al,dx
    mov [olddiv+1],al
    dec dx
    xor ax,ax
    mov al,[divisor]
    out dx,al
    inc dx
    mov al,ah
    out dx,al
    add dx,2
    mov al,3
    out dx,al
    inc dx
    in al,dx
    mov [oldmcr],al
    mov al,3 # DTR and RTS high; OUT2 off
    out dx,al
    mov byte ptr [uarton],1
    # Drain old input until quiet; discard errors from stale input.
    call drain
    # Exact command sequence used by RS2NET.H. No persistent settings.
    mov si,offset init1
    call cmdok
    mov si,offset retire
    call sendstr
    call modem_reply
    cmp word ptr [si],0x4b4f # OK
    je retired
    cmp word ptr [si],0x5245 # ERROR (no channels)
    jne badresponse
    cmp word ptr [si+2],0x4f52
    jne badresponse
    cmp word ptr [si+4],0x0052
    jne badresponse
retired:
    mov si,offset initlist
initloop:
    push si
    call cmdok
    pop si
initskip:
    lodsb
    or al,al
    jnz initskip
    cmp byte ptr [si],0
    jne initloop
    mov dx,offset requesting
    call puts
    mov ax,0x40
    mov es,ax
    mov byte ptr [phase],'C'
    # ATC"ip:8000" opens a command-mode TCP socket.
    mov si,offset getprefix
    call sendstr
    mov si,[url]
    call sendstr
    mov si,offset getpath
    call sendstr
    mov word ptr [waitticks],2184
    call modem_reply
    cmp word ptr [si],0x4f43 # CO
    jne badresponse
    cmp word ptr [si+2],0x4e4e # NN
    jne badresponse
    cmp word ptr [si+4],0x4345 # EC
    jne badresponse
    cmp word ptr [si+6],0x2054 # T space
    jne badresponse
    add si,8
    call dec32
    or dx,dx
    jne badresponse
    or ax,ax
    jz badresponse
    cmp byte ptr [si],0
    jne badresponse
    mov [channel],ax
    mov word ptr [waitticks],90
    mov byte ptr [phase],'T'
    # Build a single bounded HTTP request (max 100 bytes).
    mov di,offset buf
    mov si,offset req1
    call append
    mov si,[filename]
    call append
    mov si,offset req2
    call append
    mov si,[url]
    call append
    mov si,offset req3
    call append
    sub di,offset buf
    mov [requestlen],di
    cmp di,128
    ja badresponse
    mov si,offset att
    call sendstr
    mov ax,[requestlen]
    call txdecimal
    mov al,13
    call tx
    mov si,offset buf
    mov cx,[requestlen]
request_tx:
    lodsb
    call tx
    loop request_tx
    call modem_reply
    cmp word ptr [si],0x4b4f
    jne badresponse
    cmp byte ptr [si+2],0
    jne badresponse
    mov ax,es:[0x6c]
    mov [lastdata],ax
    mov byte ptr [phase],'H'
    # HTTP/1.0 or 1.1 200, explicit length. No redirects or chunked coding.
    call httpline
    cmp word ptr [si],0x5448 # HT
    jne badresponse
    cmp word ptr [si+2],0x5054 # TP
    jne badresponse
    cmp word ptr [si+4],0x312f # /1
    jne badresponse
    cmp byte ptr [si+6],'.'
    jne badresponse
    mov al,[si+7]
    cmp al,'0'
    je httpversion
    cmp al,'1'
    jne badresponse
httpversion:
    cmp word ptr [si+8],0x3220 # space 2
    jne badresponse
    cmp word ptr [si+10],0x3030 # 00
    jne badresponse
    cmp byte ptr [si+12],' '
    jne badresponse
httpheaders:
    call httpline
    cmp byte ptr [si],0
    je httpbody
    mov di,offset contentlength
    call matchprefix
    jc notlength
    cmp byte ptr [haslength],0
    jne badresponse
    call spaces
    call dec32
    call spaces
    cmp byte ptr [si],0
    jne badresponse
    mov [reported],ax
    mov [reported+2],dx
    cmp ax,[wantlen]
    jne sizefail
    cmp dx,[wantlen+2]
    jne sizefail
    mov [remaining],ax
    mov [remaining+2],dx
    mov byte ptr [haslength],1
    jmp httpheaders
notlength:
    mov di,offset transferencoding
    call matchprefix
    jnc badresponse
    mov di,offset contentencoding
    call matchprefix
    jnc badresponse
    jmp httpheaders
httpbody:
    mov byte ptr [phase],'B'
    cmp byte ptr [haslength],1
    jne badresponse
recvloop:
    mov ax,[remaining]
    or ax,[remaining+2]
    jz completed
    call socketbyte
    call storebyte
    cmp word ptr [used],4096
    jb recvloop
    call flushbuf
    jmp recvloop
completed:
    # Extra bytes already delivered in the final pull are a protocol error.
    mov ax,[packetpos]
    cmp ax,[packetlen]
    jne badresponse
    call flushbuf
    not word ptr [crc]
    not word ptr [crc+2]
    mov ax,[crc]
    cmp ax,[wantcrc]
    jne integrity
    mov ax,[crc+2]
    cmp ax,[wantcrc+2]
    jne integrity
    # Known packet boundary: try retiring socket and restoring pacing.
    # Like RS2NET.H, do not discard a complete CRC-verified body if the
    # modem already closed. Any cleanup failure restores the saved SP.
    mov [cleanupsp],sp
    mov byte ptr [closing],1
    mov si,offset retire
    call sendstr
    call modem_reply
    # Server may already have closed the channel, so OK or ERROR is valid.
    cmp word ptr [si],0x4b4f
    je closegood
    cmp word ptr [si],0x5245
    jne badresponse
closegood:
    mov si,offset cleanup1
    call cmdok
    mov si,offset cleanup2
    call cmdok
goodcrc:
    mov byte ptr [closing],0
    mov byte ptr [phase],'V'
    mov bx,[handle]
    mov ah,0x3e
    int 0x21
    jc diskfail
    mov word ptr [handle],-1
    # Reopen and read back the staging file, independent of receive CRC.
    call restore
    mov byte ptr [uarton],0
    mov dx,offset checking
    call puts
    mov dx,offset stage
    mov ax,0x3d00
    int 0x21
    jc diskfail
    mov [handle],ax
    mov word ptr [crc],-1
    mov word ptr [crc+2],-1
readback:
    mov bx,[handle]
    mov dx,offset buf
    mov cx,8192
    mov ah,0x3f
    int 0x21
    jc diskfail
    or ax,ax
    jz readback_done
    add [verified],ax
    adc word ptr [verified+2],0
    mov dx,[verified+2]
    cmp dx,[wantlen+2]
    ja integrity
    jb readback_crc
    mov dx,[verified]
    cmp dx,[wantlen]
    ja integrity
readback_crc:
    mov cx,ax
    call crcblock
    jmp readback
readback_done:
    mov ax,[verified]
    cmp ax,[wantlen]
    jne integrity
    mov ax,[verified+2]
    cmp ax,[wantlen+2]
    jne integrity
    mov ax,[crc]
    not ax
    cmp ax,[wantcrc]
    jne integrity
    mov ax,[crc+2]
    not ax
    cmp ax,[wantcrc+2]
    jne integrity
    mov bx,[handle]
    mov ah,0x3e
    int 0x21
    jc diskfail
    mov word ptr [handle],-1
    # Commit only complete verified data. DOS rename refuses existing target.
    push ds
    pop es
    mov dx,offset stage
    mov di,[filename]
    mov ah,0x56
    int 0x21
    # Restore BDA segment for error recovery.
    pushf
    mov ax,0x40
    mov es,ax
    popf
    jc diskfail
    call restore
    mov dx,offset okmsg
    call puts
    mov ax,[verified]
    mov dx,[verified+2]
    call print32
    mov dx,offset okend
    call puts
    mov ax,0x4c00
    int 0x21
# Check a file/device cannot be opened, only accept file-not-found.
absent:
    mov ax,0x3d00
    int 0x21
    jc absent_error
    mov bx,ax
    mov ah,0x3e
    int 0x21
    jmp fileerr
absent_error:
    cmp ax,2
    jne fileerr
    ret
# --- Serial / framing helpers ---
# RX timeout is inactivity, BIOS ticks (18.2/sec), wraps within unsigned word.
rx:
    call rx_try
    jc timeout
    ret
rx_try:
    push bx
    push dx
    xor bx,bx
    mov bl,[rx_tail]
    cmp bl,[rx_head]
    je rx_empty
    mov al,[rx_ring+bx]
    inc bl
    and bl,63
    mov [rx_tail],bl
    pop dx
    pop bx
    clc
    ret
rx_empty:
    mov bx,es:[0x6c]
rxloop:
    mov dx,[port]
    add dx,5
    in al,dx
    test al,0x1e
    jnz uartfail
    test al,1
    jnz rxgot
    mov ax,es:[0x6c]
    sub ax,bx
    cmp ax,[waitticks]
    jb rxloop
    pop dx
    pop bx
    stc
    ret
rxgot:
    sub dx,5
    in al,dx
    pop dx
    pop bx
    clc
    ret
# TX has independent 2-second timeout.
tx:
    push si
    push ax
    push bx
    push dx
    mov bx,es:[0x6c]
    mov dx,[port]
    add dx,5
txloop:
    in al,dx
    test al,0x1e
    jnz uartfail
    # Preserve any received bytes while waiting for transmitter readiness.
    # Echo can arrive before the full command has been transmitted.
    test al,1
    jz tx_check_ready
    push dx
    sub dx,5
    in al,dx
    push bx
    xor bx,bx
    mov bl,[rx_head]
    mov [rx_ring+bx],al
    inc bl
    and bl,63
    cmp bl,[rx_tail]
    je flowfail
    mov [rx_head],bl
    pop bx
    pop dx
    jmp txloop
tx_check_ready:
    test al,0x20
    jnz txready
    mov ax,es:[0x6c]
    sub ax,bx
    cmp ax,36
    jb txloop
    jmp timeout
txready:
    sub dx,5
    # Original data is on stack; use BP to address it.
    push bp
    mov bp,sp
    mov al,[bp+6]
    out dx,al
    pop bp
    pop dx
    pop bx
    pop ax
    pop si
    ret
sendstr:
    lodsb
    or al,al
    jz sendend
    call tx
    jmp sendstr
sendend:
    ret
# Read CRLF-delimited ASCII line; no binary payload is consumed past LF.
readline:
    mov di,offset linebuf
    mov byte ptr [di],0
    mov cx,190
readchar:
    call rx
    cmp al,10
    je lineend
    cmp al,13
    je readchar
    cmp al,0x11
    je readchar
    cmp al,0x13
    je readchar
    cmp al,32
    jb badresponse
    mov [di],al
    inc di
    mov byte ptr [di],0
    loop readchar
    jmp badresponse
lineend:
    mov byte ptr [di],0
    ret
cmdok:
    call sendstr
    call modem_reply
    cmp word ptr [si],0x4b4f
    jne badresponse
    cmp byte ptr [si+2],0
    jne badresponse
    ret
modem_reply:
    mov byte ptr [replycount],8
cmdline:
    call readline
    mov si,offset linebuf
    call spaces
    cmp byte ptr [si],0
    je skipreply
    cmp word ptr [si],0x5441 # AT echo
    jne replydone
skipreply:
    dec byte ptr [replycount]
    jnz cmdline
    jmp badresponse
replydone:
    ret
# Append a zero-terminated string to DS:DI without the terminator.
append:
    lodsb
    or al,al
    jz appenddone
    mov [di],al
    inc di
    jmp append
appenddone:
    ret
# Send unsigned AX decimal to modem, preserving no scratch registers.
txdecimal:
    mov bx,10
    xor cx,cx
txd1:
    xor dx,dx
    div bx
    push dx
    inc cx
    or ax,ax
    jnz txd1
txd2:
    pop ax
    add al,'0'
    call tx
    loop txd2
    ret
# One ATF3 pull, then buffer the whole binary packet before DOS or HTTP work.
# The 4ms S44 pacing is the same as the qualified LLRS009 path.
socketbyte:
    push bx
    push cx
    push dx
    push si
    push di
socketagain:
    mov bx,[packetpos]
    cmp bx,[packetlen]
    jb socketready
    mov al,17
    call tx
    call modem_reply
    cmp byte ptr [si],'['
    jne badresponse
    inc si
    call spaces
    call dec32
    or dx,dx
    jne badresponse
    mov [packetid],ax
    call sep
    call dec32
    or dx,dx
    jne badresponse
    cmp ax,128
    ja badresponse
    mov [packetlen],ax
    mov word ptr [packetpos],0
    call sep
    call dec32
    or dx,dx
    jne badresponse
    cmp ax,255
    ja badresponse
    mov [packetcheck],al
    call spaces
    cmp word ptr [si],0x005d
    jne badresponse
    mov cx,[packetlen]
    jcxz socketempty
    mov ax,[packetid]
    cmp ax,[channel]
    jne badresponse
    mov di,offset packet
packetrecv:
    call rx
    mov [di],al
    inc di
    loop packetrecv
    mov ax,es:[0x6c]
    mov [lastdata],ax
    xor bx,bx
    jmp socketready
socketempty:
    cmp word ptr [packetid],0
    jne badresponse
    cmp byte ptr [packetcheck],0
    jne badresponse
    mov ax,es:[0x6c]
    sub ax,[lastdata]
    cmp ax,540 # 30s no TCP payload
    jae timeout
    jmp socketagain
socketready:
    mov al,[packet+bx]
    inc word ptr [packetpos]
    pop di
    pop si
    pop dx
    pop cx
    pop bx
    ret
# Read strict HTTP CRLF lines, including across packet boundaries.
# Limit total header bytes and line length. Do not strip binary control bytes.
httpline:
    mov di,offset httpbuf
    mov cx,190
httpchar:
    call socketbyte
    inc word ptr [headerbytes]
    cmp word ptr [headerbytes],8192
    ja badresponse
    cmp al,13
    je httpcr
    cmp al,9
    je httpstore
    cmp al,32
    jb badresponse
    cmp al,126
    ja badresponse
httpstore:
    mov [di],al
    inc di
    loop httpchar
    jmp badresponse
httpcr:
    call socketbyte
    cmp al,10
    jne badresponse
    mov byte ptr [di],0
    mov si,offset httpbuf
    ret
# Case-insensitive ASCII prefix; SI unchanged on mismatch.
matchprefix:
    push si
prefixloop:
    mov al,[di]
    or al,al
    jz prefixyes
    mov ah,[si]
    or ah,0x20
    cmp al,ah
    jne prefixno
    inc si
    inc di
    jmp prefixloop
prefixyes:
    pop ax
    clc
    ret
prefixno:
    pop si
    stc
    ret
# Drain stale UART input, maximum ~1 sec, without interpreting LSR errors.
drain:
    mov byte ptr [rx_head],0
    mov byte ptr [rx_tail],0
    push bx
    push dx
    mov bx,es:[0x6c]
drainloop:
    mov dx,[port]
    add dx,5
    in al,dx
    test al,1
    jz drainwait
    sub dx,5
    in al,dx
drainwait:
    mov ax,es:[0x6c]
    sub ax,bx
    cmp ax,18
    jb drainloop
    pop dx
    pop bx
    ret
storebyte:
    mov bx,[used]
    cmp bx,8192
    jae flowfail
    mov [buf+bx],al
    inc word ptr [used]
    sub word ptr [remaining],1
    sbb word ptr [remaining+2],0
    ret
flushbuf:
    mov cx,[used]
    jcxz flushdone
    # CRC32 IEEE, little endian. Compute only while output is paused/done.
    call crcblock
    mov bx,[handle]
    mov cx,[used]
    mov dx,offset buf
    mov ah,0x40
    int 0x21
    jc diskfail
    cmp ax,[used]
    jne diskfail
    add [written],ax
    adc word ptr [written+2],0
    mov word ptr [used],0
    # Progress after a successful write; modem paused or payload finished.
    mov dx,offset progressmsg
    call puts
    mov ax,[written]
    mov dx,[written+2]
    call print32
    mov dl,'/'
    mov ah,2
    int 0x21
    mov ax,[wantlen]
    mov dx,[wantlen+2]
    call print32
    mov ax,0x40
    mov es,ax
flushdone:
    ret
crcblock:
    mov si,offset buf
    mov ax,[crc]
    mov dx,[crc+2]
crcbyte:
    xor al,[si]
    inc si
    mov bl,8
crcbit:
    shr dx,1
    rcr ax,1
    jnc crcnext
    xor ax,0x8320
    xor dx,0xedb8
crcnext:
    dec bl
    jnz crcbit
    loop crcbyte
    mov [crc],ax
    mov [crc+2],dx
    ret
restore:
    cmp byte ptr [uarton],0
    je restored
    mov dx,[port]
    add dx,3
    mov al,0x80
    out dx,al
    sub dx,3
    mov ax,[olddiv]
    out dx,al
    inc dx
    mov al,ah
    out dx,al
    add dx,2
    mov al,[oldlcr]
    and al,0x7f
    out dx,al
    sub dx,2
    mov al,[oldier]
    out dx,al
    add dx,3
    mov al,[oldmcr]
    out dx,al
    dec dx
    mov al,[oldlcr]
    out dx,al
restored:
    ret
# --- Parsing / output ---
token:
    call spaces
    mov di,si
    cmp byte ptr [si],0
    je tokend
tokloop:
    mov al,[si]
    or al,al
    jz tokend
    cmp al,32
    jbe tokbreak
    inc si
    jmp tokloop
tokbreak:
    mov byte ptr [si],0
    inc si
tokend:
    ret
spaces:
    cmp byte ptr [si],' '
    je skipsp
    cmp byte ptr [si],9
    jne spaceend
skipsp:
    inc si
    jmp spaces
spaceend:
    ret
sep:
    cmp byte ptr [si],' '
    je spaces
    cmp byte ptr [si],9
    je spaces
    jmp badresponse
# decimal parser DX:AX; max 0xFFFFFFFF, no empty input.
dec32:
    xor ax,ax
    xor dx,dx
    mov bl,[si]
    cmp bl,'0'
    jb parsefail
    cmp bl,'9'
    ja parsefail
decnext:
    mov bl,[si]
    cmp bl,'0'
    jb decdone
    cmp bl,'9'
    ja decdone
    sub bl,'0'
    xor bh,bh
    cmp dx,0x1999
    ja parsefail
    jb decsafe
    cmp ax,0x9999
    ja parsefail
decsafe:
    push bx
    mov cx,ax
    mov di,dx
    shl ax,1
    rcl dx,1
    .rept 3
    shl cx,1
    rcl di,1
    .endr
    add ax,cx
    adc dx,di
    pop bx
    add ax,bx
    adc dx,0
    jc parsefail
    inc si
    jmp decnext
decdone:
    ret
parsefail:
    cmp byte ptr [uarton],0
    je usage
    jmp badresponse
# Decimal print DX:AX (32-bit) using 8086 word division.
print32:
    mov bx,10
    xor cx,cx
p32loop:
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
    jne p32loop
p32out:
    pop dx
    add dl,'0'
    push cx
    mov ah,2
    int 0x21
    pop cx
    loop p32out
    ret
puts:
    mov ah,9
    int 0x21
    ret
usage:
    mov dx,offset usage_msg
    mov al,2
    jmp earlyfail
noport:
    mov dx,offset noport_msg
    mov al,4
    jmp earlyfail
fileerr:
    mov dx,offset file_msg
    mov al,6
    jmp earlyfail
badresponse:
    mov al,7
    jmp fail
uartfail:
flowfail:
    mov al,4
    jmp fail
timeout:
    mov al,5
    jmp fail
diskfail:
    mov al,6
    jmp fail
sizefail:
    mov al,8
    jmp fail
integrity:
    mov al,8
fail:
    cmp byte ptr [closing],0
    je hardfail
    mov sp,[cleanupsp]
    mov dx,offset closewarning
    call puts
    mov ax,0x40
    mov es,ax
    jmp goodcrc
hardfail:
    mov [exitcode],al
    mov ax,0x40
    mov es,ax
    # Do not send bytes into uncertain modem framing after a fault.
    # Next invocation retires old channels after command mode is confirmed.
closefail:
    call restore
    mov bx,[handle]
    cmp bx,-1
    je deletefail
    mov ah,0x3e
    int 0x21
deletefail:
    mov dx,offset stage
    mov ah,0x41
    int 0x21
    mov dx,offset failedmsg
    call puts
    xor ax,ax
    mov al,[exitcode]
    xor dx,dx
    call print32
    mov dx,offset expectmsg
    call puts
    mov ax,[wantlen]
    mov dx,[wantlen+2]
    call print32
    mov dx,offset reportmsg
    call puts
    mov ax,[reported]
    mov dx,[reported+2]
    call print32
    mov dx,offset writtenmsg
    call puts
    mov ax,[written]
    mov dx,[written+2]
    call print32
    mov dx,offset phasemsg
    call puts
    mov dl,[phase]
    mov ah,2
    int 0x21
    mov dx,offset endline
    mov al,[exitcode]
earlyfail:
    push ax
    call puts
    pop ax
    mov ah,0x4c
    int 0x21
# --- Initialized data ---
init1: .asciz "ATE0\r"
retire: .asciz "ATH0\r"
initlist:
    .asciz "ATQ0\r", "ATV1\r", "ATR1\r", "ATX1\r", "AT&P0\r"
    .asciz "ATS45=0\r", "ATS40=128\r", "AT&M\r", "AT&D\r", "AT&Y\r", "ATS44=4\r", "ATF3\r"
    .byte 0
cleanup1: .asciz "AT&K4\r"
cleanup2: .asciz "ATS44=0\r"
getprefix: .asciz "ATC\""
getpath: .asciz ":8000\"\r"
att: .asciz "ATT"
req1: .asciz "GET /"
req2: .asciz " HTTP/1.0\r\nHost: "
req3: .asciz ":8000\r\nConnection: close\r\n\r\n"
contentlength: .asciz "content-length:"
transferencoding: .asciz "transfer-encoding:"
contentencoding: .asciz "content-encoding:"
stage: .asciz "LLBOOT.$$$"
banner: .ascii "LLDBOOTW 0.0.29\r\n$"
requesting: .ascii "GET... $"
progressmsg: .ascii "\rGET... $"
checking: .ascii "\r\nCHECK... $"
okmsg: .ascii "OK $"
okend: .ascii " bytes CRC32 verified\r\n$"
usage_msg: .ascii "LLDBOOTW 1|2 HOST-IP FILE.EXT BYTES CRC32 [9600|19200]\r\n$"
noport_msg: .ascii "No COM\r\n$"
file_msg: .ascii "File exists/error\r\n$"
failedmsg: .ascii "\r\nFAIL code=$"
expectmsg: .ascii " expected=$"
reportmsg: .ascii " http=$"
writtenmsg: .ascii " written=$"
closewarning: .ascii "\r\nModem close warning$"
phasemsg: .ascii " phase=$"
endline: .ascii "\r\n$"
exitcode: .byte 0
port: .word 0
url: .word 0
filename: .word 0
handle: .word -1
olddiv: .word 0
oldlcr: .byte 0
oldier: .byte 0
oldmcr: .byte 0
uarton: .byte 0
phase: .byte 'I'
closing: .byte 0
cleanupsp: .word 0
divisor: .byte 12
channel: .word 0
packetid: .word 0
packetlen: .word 0
packetpos: .word 0
packetcheck: .byte 0
lastdata: .word 0
requestlen: .word 0
replycount: .byte 0
haslength: .byte 0
headerbytes: .word 0
wantlen: .long 0
reported: .long 0
written: .long 0
verified: .long 0
wantcrc: .long 0
crc: .long 0xffffffff
remaining: .long 0
used: .word 0
waitticks: .word 182
rx_head: .byte 0
rx_tail: .byte 0
.section .bss
rx_ring: .skip 64
linebuf: .skip 192
httpbuf: .skip 192
packet: .skip 128
buf: .skip 8192
