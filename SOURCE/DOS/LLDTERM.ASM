; Lite Link b30 - direct MASM/JWasm syntax port of b29 GNU source.
; All original instruction flow and protocol constants retained.
.8086
.model tiny
option casemap:none
option ljmp
.code
assume ds:_TEXT
org 100h
; LLDTERM 0.0.29: foreground polled UART, direct text video, DOS 3.x / 8088.
; COM2 9600 default. F2 sends ATE0, F3 toggles local echo, F4 cycles local baud, F10 exits.
ll__start:
    cld
    push cs
    pop ds
    xor bx,bx
    mov bl,byte ptr ds:[080h]
    mov byte ptr [bx+081h],0
    mov si,081h
    call ll_spaces
    cmp byte ptr [si],0
    je ll_args_ok
    call ll_number
    jc ll_usage
    cmp ax,1
    jb ll_usage
    cmp ax,4
    ja ll_usage
    mov word ptr [ll_com],ax
    call ll_spaces
    cmp byte ptr [si],0
    je ll_args_ok
    call ll_number
    jc ll_usage
    mov bx,offset ll_rates
    mov cx,6
ll_rate_loop:
    cmp ax,word ptr [bx]
    je ll_rate_found
    add bx,6
    loop ll_rate_loop
    jmp ll_usage
ll_rate_found:
    mov ax,word ptr [bx+2]
    mov word ptr [ll_divisor],ax
    call ll_spaces
    cmp byte ptr [si],0
    jne ll_usage
ll_args_ok:
    mov ax,040h
    mov es,ax
    mov bx,word ptr [ll_com]
    dec bx
    shl bx,1
    mov ax,word ptr es:[bx]
    or ax,ax
    jz ll_noport
    mov word ptr [ll_base],ax
    mov ah,00Fh
    int 010h
    cmp ah,80
    jne ll_badmode
    cmp al,7
    je ll_mono
    cmp al,2
    je ll_video_ok
    cmp al,3
    jne ll_badmode
ll_video_ok:
    mov word ptr [ll_vseg],0B800h
    jmp ll_screen
ll_mono:
    mov word ptr [ll_vseg],0B000h
ll_screen:
    mov ax,00500h
    int 010h
    mov ax,00600h
    mov bh,7
    xor cx,cx
    mov dx,0184Fh
    int 010h
    mov es,word ptr [ll_vseg]
    mov di,3840
    mov si,offset ll_helpbar
    mov ah,070h
ll_bar_loop:
    lodsb
    or al,al
    jz ll_uart
    stosw
    jmp ll_bar_loop
ll_uart:
    mov dx,word ptr [ll_base]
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
    mov ax,word ptr [ll_divisor]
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
    mov al,3
    out dx,al
; Discard stale status once; subsequent errors visible on status row.
    inc dx
    in al,dx
    call ll_showbaud
ll_main:
    mov dx,word ptr [ll_base]
    add dx,5
    in al,dx
    mov bl,al
    test al,01Eh
    jz ll_rx_check
    mov es,word ptr [ll_vseg]
    mov word ptr es:[3998],07045h ; E = UART error observed
ll_rx_check:
    test bl,1
    jz ll_tx_check
    sub dx,5
    in al,dx
    call ll_putchar
    jmp ll_main ; drain pending RX before keyboard or TX
ll_tx_check:
    test bl,020h
    jz ll_main
    mov si,word ptr [ll_pending]
    or si,si
    jz ll_keyboard
    lodsb
    or al,al
    jz ll_sent_string
    mov word ptr [ll_pending],si
    call ll_transmit
    jmp ll_main
ll_sent_string:
    mov word ptr [ll_pending],0
ll_keyboard:
    mov ah,1
    int 016h
    jz ll_main
    xor ah,ah
    int 016h
    cmp ah,044h
    je ll_quit
    cmp ah,03Ch
    je ll_echo_off
    cmp ah,03Dh
    je ll_toggle_echo
    cmp ah,03Eh
    je ll_nextbaud
    or al,al
    jz ll_main
    call ll_transmit
    jmp ll_main
ll_echo_off:
    mov word ptr [ll_pending],offset ll_ate0
    jmp ll_main
ll_toggle_echo:
    xor byte ptr [ll_echo],1
    mov es,word ptr [ll_vseg]
    mov ax,07030h
    add al,byte ptr [ll_echo]
    mov word ptr es:[3996],ax
    jmp ll_main
; F4 only changes the local UART; send ATB19200 to the modem first.
ll_nextbaud:
    mov bx,offset ll_rates
    mov cx,6
ll_findrate:
    mov ax,word ptr [ll_divisor]
    cmp ax,word ptr [bx+2]
    je ll_foundrate
    add bx,6
    loop ll_findrate
    jmp ll_firstbaud
ll_foundrate:
    add bx,6
    cmp bx,offset ll_rates_end
    jb ll_setbaud
ll_firstbaud:
    mov bx,offset ll_rates
ll_setbaud:
    mov ax,word ptr [bx+2]
    mov word ptr [ll_divisor],ax
    mov dx,word ptr [ll_base]
    add dx,3
    mov al,083h
    out dx,al
    sub dx,3
    mov ax,word ptr [ll_divisor]
    out dx,al
    inc dx
    mov al,ah
    out dx,al
    add dx,2
    mov al,3
    out dx,al
    call ll_showbaud
    jmp ll_main
ll_showbaud:
    mov bx,offset ll_rates
    mov cx,6
ll_showfind:
    mov ax,word ptr [ll_divisor]
    cmp ax,word ptr [bx+2]
    je ll_showfound
    add bx,6
    loop ll_showfind
    ret
ll_showfound:
    mov si,word ptr [bx+4]
    mov es,word ptr [ll_vseg]
    mov di,3840+2*56
    mov cx,5
    mov ah,070h
ll_showdigits:
    lodsb
    stosw
    loop ll_showdigits
    ret
ll_transmit:
    mov dx,word ptr [ll_base]
    out dx,al
    cmp byte ptr [ll_echo],0
    je ll_tx_done
    cmp al,13
    jne ll_tx_print
    call ll_putchar
    mov al,10
ll_tx_print:
    call ll_putchar
ll_tx_done:
    ret
; Direct video, no slow BIOS scrolling: wrap to top after row 23.
; CR/LF separated; LF advances row, CR returns to column zero.
ll_putchar:
    push ax
    push bx
    push cx
    push di
    push es
    mov es,word ptr [ll_vseg]
    cmp al,13
    je ll_carriage
    cmp al,10
    je ll_newline
    cmp al,8
    je ll_backspace
    cmp al,32
    jb ll_printed
    mov bx,word ptr [ll_rowoff]
    add bx,word ptr [ll_coloff]
    mov ah,7
    mov word ptr es:[bx],ax
    add word ptr [ll_coloff],2
    cmp word ptr [ll_coloff],160
    jb ll_printed
    mov word ptr [ll_coloff],0
    jmp ll_newline
ll_carriage:
    mov word ptr [ll_coloff],0
    jmp ll_printed
ll_backspace:
    cmp word ptr [ll_coloff],0
    je ll_printed
    sub word ptr [ll_coloff],2
    jmp ll_printed
ll_newline:
    add word ptr [ll_rowoff],160
    cmp word ptr [ll_rowoff],3840
    jb ll_clearline
    mov word ptr [ll_rowoff],0
ll_clearline:
    mov di,word ptr [ll_rowoff]
    mov ax,00720h
    mov cx,80
    rep stosw
ll_printed:
    pop es
    pop di
    pop cx
    pop bx
    pop ax
    ret
ll_quit:
    mov dx,word ptr [ll_base]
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
    mov ah,2
    xor bh,bh
    mov dx,01800h
    int 010h
    mov ax,04C00h
    int 021h
ll_spaces:
    cmp byte ptr [si],' '
    jne ll_spaces_done
    inc si
    jmp ll_spaces
ll_spaces_done:
    ret
ll_number:
    xor bx,bx
    mov cl,byte ptr [si]
    cmp cl,'0'
    jb ll_number_bad
    cmp cl,'9'
    ja ll_number_bad
ll_number_loop:
    mov cl,byte ptr [si]
    cmp cl,'0'
    jb ll_number_done
    cmp cl,'9'
    ja ll_number_done
    sub cl,'0'
    xor ch,ch
    mov ax,bx
    mov dx,10
    mul dx
    or dx,dx
    jnz ll_number_bad
    add ax,cx
    jc ll_number_bad
    mov bx,ax
    inc si
    jmp ll_number_loop
ll_number_done:
    mov ax,bx
    clc
    ret
ll_number_bad:
    stc
    ret
ll_usage:
    mov dx,offset ll_usage_msg
    jmp ll_fail
ll_noport:
    mov dx,offset ll_port_msg
    jmp ll_fail
ll_badmode:
    mov dx,offset ll_mode_msg
ll_fail:
    mov ah,9
    int 021h
    mov ax,04C01h
    int 021h
ll_rates dw 1200,96,offset ll_r1200,2400,48,offset ll_r2400,4800,24,offset ll_r4800,9600,12,offset ll_r9600,19200,6,offset ll_r19200,38400,3,offset ll_r38400
ll_rates_end:
ll_r1200 db " 1200"
ll_r2400 db " 2400"
ll_r4800 db " 4800"
ll_r9600 db " 9600"
ll_r19200 db "19200"
ll_r38400 db "38400"
ll_com dw 1
ll_divisor dw 12
ll_base dw 0
ll_olddiv dw 0
ll_oldlcr db 0
ll_oldier db 0
ll_oldmcr db 0
ll_vseg dw 0
ll_rowoff dw 0
ll_coloff dw 0
ll_pending dw 0
ll_echo db 0
ll_ate0 db "ATE0",13,0
ll_helpbar db "LLDTERM 0.0.32 F2 ATE0 F3 Echo F4 Baud F10 Quit|Baud:         | UART: E=err   0 ",0
ll_usage_msg db "LLDTERM [COM 1-4] [1200..38400]",13,10,"Default COM1 9600",13,10,"$"
ll_port_msg db "COM port absent in BIOS table.",13,10,"$"
ll_mode_msg db "80-column DOS text mode required.",13,10,"$"

end ll__start
