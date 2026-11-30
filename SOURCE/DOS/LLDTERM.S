.intel_syntax noprefix
.code16
.arch i8086
.section .text
.global _start
# LLDTERM 0.0.29: foreground polled UART, direct text video, DOS 3.x / 8088.
# COM2 9600 default. F2 sends ATE0, F3 toggles local echo, F4 cycles local baud, F10 exits.
_start:
    cld
    push cs
    pop ds
    xor bx,bx
    mov bl,[0x80]
    mov byte ptr [bx+0x81],0
    mov si,0x81
    call spaces
    cmp byte ptr [si],0
    je args_ok
    call number
    jc usage
    cmp ax,1
    jb usage
    cmp ax,4
    ja usage
    mov [com],ax
    call spaces
    cmp byte ptr [si],0
    je args_ok
    call number
    jc usage
    mov bx,offset rates
    mov cx,6
rate_loop:
    cmp ax,[bx]
    je rate_found
    add bx,6
    loop rate_loop
    jmp usage
rate_found:
    mov ax,[bx+2]
    mov [divisor],ax
    call spaces
    cmp byte ptr [si],0
    jne usage
args_ok:
    mov ax,0x40
    mov es,ax
    mov bx,[com]
    dec bx
    shl bx,1
    mov ax,es:[bx]
    or ax,ax
    jz noport
    mov [base],ax
    mov ah,0x0f
    int 0x10
    cmp ah,80
    jne badmode
    cmp al,7
    je mono
    cmp al,2
    je video_ok
    cmp al,3
    jne badmode
video_ok:
    mov word ptr [vseg],0xb800
    jmp screen
mono:
    mov word ptr [vseg],0xb000
screen:
    mov ax,0x0500
    int 0x10
    mov ax,0x0600
    mov bh,7
    xor cx,cx
    mov dx,0x184f
    int 0x10
    mov es,[vseg]
    mov di,3840
    mov si,offset helpbar
    mov ah,0x70
bar_loop:
    lodsb
    or al,al
    jz uart
    stosw
    jmp bar_loop
uart:
    mov dx,[base]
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
    mov ax,[divisor]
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
    mov al,3
    out dx,al
    # Discard stale status once; subsequent errors visible on status row.
    inc dx
    in al,dx
    call showbaud
main:
    mov dx,[base]
    add dx,5
    in al,dx
    mov bl,al
    test al,0x1e
    jz rx_check
    mov es,[vseg]
    mov word ptr es:[3998],0x7045 # E = UART error observed
rx_check:
    test bl,1
    jz tx_check
    sub dx,5
    in al,dx
    call putchar
    jmp main # drain pending RX before keyboard or TX
 tx_check:
    test bl,0x20
    jz main
    mov si,[pending]
    or si,si
    jz keyboard
    lodsb
    or al,al
    jz sent_string
    mov [pending],si
    call transmit
    jmp main
sent_string:
    mov word ptr [pending],0
keyboard:
    mov ah,1
    int 0x16
    jz main
    xor ah,ah
    int 0x16
    cmp ah,0x44
    je quit
    cmp ah,0x3c
    je echo_off
    cmp ah,0x3d
    je toggle_echo
    cmp ah,0x3e
    je nextbaud
    or al,al
    jz main
    call transmit
    jmp main
echo_off:
    mov word ptr [pending],offset ate0
    jmp main
toggle_echo:
    xor byte ptr [echo],1
    mov es,[vseg]
    mov ax,0x7030
    add al,[echo]
    mov word ptr es:[3996],ax
    jmp main
# F4 only changes the local UART; send ATB19200 to the modem first.
nextbaud:
    mov bx,offset rates
    mov cx,6
findrate:
    mov ax,[divisor]
    cmp ax,[bx+2]
    je foundrate
    add bx,6
    loop findrate
    jmp firstbaud
foundrate:
    add bx,6
    cmp bx,offset rates_end
    jb setbaud
firstbaud:
    mov bx,offset rates
setbaud:
    mov ax,[bx+2]
    mov [divisor],ax
    mov dx,[base]
    add dx,3
    mov al,0x83
    out dx,al
    sub dx,3
    mov ax,[divisor]
    out dx,al
    inc dx
    mov al,ah
    out dx,al
    add dx,2
    mov al,3
    out dx,al
    call showbaud
    jmp main
showbaud:
    mov bx,offset rates
    mov cx,6
showfind:
    mov ax,[divisor]
    cmp ax,[bx+2]
    je showfound
    add bx,6
    loop showfind
    ret
showfound:
    mov si,[bx+4]
    mov es,[vseg]
    mov di,3840+2*56
    mov cx,5
    mov ah,0x70
showdigits:
    lodsb
    stosw
    loop showdigits
    ret
transmit:
    mov dx,[base]
    out dx,al
    cmp byte ptr [echo],0
    je tx_done
    cmp al,13
    jne tx_print
    call putchar
    mov al,10
tx_print:
    call putchar
tx_done:
    ret
# Direct video, no slow BIOS scrolling: wrap to top after row 23.
# CR/LF separated; LF advances row, CR returns to column zero.
putchar:
    push ax
    push bx
    push cx
    push di
    push es
    mov es,[vseg]
    cmp al,13
    je carriage
    cmp al,10
    je newline
    cmp al,8
    je backspace
    cmp al,32
    jb printed
    mov bx,[rowoff]
    add bx,[coloff]
    mov ah,7
    mov es:[bx],ax
    add word ptr [coloff],2
    cmp word ptr [coloff],160
    jb printed
    mov word ptr [coloff],0
    jmp newline
carriage:
    mov word ptr [coloff],0
    jmp printed
backspace:
    cmp word ptr [coloff],0
    je printed
    sub word ptr [coloff],2
    jmp printed
newline:
    add word ptr [rowoff],160
    cmp word ptr [rowoff],3840
    jb clearline
    mov word ptr [rowoff],0
clearline:
    mov di,[rowoff]
    mov ax,0x0720
    mov cx,80
    rep stosw
printed:
    pop es
    pop di
    pop cx
    pop bx
    pop ax
    ret
quit:
    mov dx,[base]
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
    mov ah,2
    xor bh,bh
    mov dx,0x1800
    int 0x10
    mov ax,0x4c00
    int 0x21
spaces:
    cmp byte ptr [si],' '
    jne spaces_done
    inc si
    jmp spaces
spaces_done:
    ret
number:
    xor bx,bx
    mov cl,[si]
    cmp cl,'0'
    jb number_bad
    cmp cl,'9'
    ja number_bad
number_loop:
    mov cl,[si]
    cmp cl,'0'
    jb number_done
    cmp cl,'9'
    ja number_done
    sub cl,'0'
    xor ch,ch
    mov ax,bx
    mov dx,10
    mul dx
    or dx,dx
    jnz number_bad
    add ax,cx
    jc number_bad
    mov bx,ax
    inc si
    jmp number_loop
number_done:
    mov ax,bx
    clc
    ret
number_bad:
    stc
    ret
usage:
    mov dx,offset usage_msg
    jmp fail
noport:
    mov dx,offset port_msg
    jmp fail
badmode:
    mov dx,offset mode_msg
fail:
    mov ah,9
    int 0x21
    mov ax,0x4c01
    int 0x21
rates: .word 1200,96,r1200,2400,48,r2400,4800,24,r4800,9600,12,r9600,19200,6,r19200,38400,3,r38400
rates_end:
r1200: .ascii " 1200"
r2400: .ascii " 2400"
r4800: .ascii " 4800"
r9600: .ascii " 9600"
r19200: .ascii "19200"
r38400: .ascii "38400"
com: .word 2
divisor: .word 12
base: .word 0
olddiv: .word 0
oldlcr: .byte 0
oldier: .byte 0
oldmcr: .byte 0
vseg: .word 0
rowoff: .word 0
coloff: .word 0
pending: .word 0
echo: .byte 0
ate0: .asciz "ATE0\r"
helpbar: .asciz "LLDTERM 0.0.29 F2 ATE0 F3 Echo F4 Baud F10 Quit|Baud:         | UART: E=err   0 "
usage_msg: .ascii "LLDTERM [COM 1-4] [1200..38400]\r\nDefault COM2 9600\r\n$"
port_msg: .ascii "COM port absent in BIOS table.\r\n$"
mode_msg: .ascii "80-column DOS text mode required.\r\n$"
