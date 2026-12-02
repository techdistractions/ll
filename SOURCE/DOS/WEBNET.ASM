; LL3 b30 START.ASM TCP entry points, CRT-compatible entry only.
.8086
.model small
LLD_FULL EQU 1
.data
extrn _netstate:byte,_lld_diag_active:word
.code
extrn _ll_ui_idle:near
public _net_open,_net_send,_net_recv,_net_close,_net_ticks
public _ll_getpsp
; DOS 2.0+ Get PSP (AH=51h), not DOS 3+ AH=62h.
; Preserve BX for the C caller. No Watcom CRT private variable needed.
_ll_getpsp proc near
    push bx
    mov ah,51h
    int 21h
    mov ax,bx
    pop bx
    ret
_ll_getpsp endp
_net_ticks proc near
    push es
    mov ax,40h
    mov es,ax
    mov ax,es:[6ch]
    pop es
    ret
_net_ticks endp
_net_open proc near
    push bp
    mov bp,sp
    push bx
    push cx
    push dx
    push si
    push di
    push es
    mov bx,offset _netstate
    call ip_connect
    mov ax,0
    jnc open_done
    dec ax
open_done:
    pop es
    pop di
    pop si
    pop dx
    pop cx
    pop bx
    pop bp
    ret
_net_open endp
_net_send proc near
    push bp
    mov bp,sp
    push bx
    push cx
    push dx
    push si
    push di
    push es
    mov bx,offset _netstate
    mov si,[bp+4]
    mov cx,[bp+6]
    call ip_write
    mov ax,0
    jnc send_done
    dec ax
send_done:
    pop es
    pop di
    pop si
    pop dx
    pop cx
    pop bx
    pop bp
    ret
_net_send endp
_net_recv proc near
    push bp
    mov bp,sp
    push bx
    push cx
    push dx
    push si
    push di
    push es
    mov bx,offset _netstate
    call ip_pump
    mov ax,-1
    cmp word ptr [bx+IP_ERROR],0
    jne recv_done
    mov cx,[bx+IP_RXLEN]
    or cx,cx
    jnz recv_data
    mov ax,0
    cmp word ptr [bx+IP_STATE],4
    jne recv_done
    mov ax,-1
    jmp recv_done
recv_data:
    cmp cx,[bp+6]
    jbe recv_count
    mov cx,[bp+6]
recv_count:
    mov dx,cx
    mov si,[bx+IP_RXPOS]
    add si,bx
    add si,IP_RX
    mov di,[bp+4]
    call ip_copy
    add [bx+IP_RXPOS],dx
    sub [bx+IP_RXLEN],dx
    push dx
    call ip_ack_send
    pop ax
recv_done:
    pop es
    pop di
    pop si
    pop dx
    pop cx
    pop bx
    pop bp
    ret
_net_recv endp
_net_close proc near
    push bp
    push bx
    push cx
    push dx
    push si
    push di
    push es
    mov bx,offset _netstate
    ; Bounded graceful close uses rs_done stack convention.
    call close_adapter
    pop es
    pop di
    pop si
    pop dx
    pop cx
    pop bx
    pop bp
    ret
_net_close endp
close_adapter:
    push bp
    push es
    jmp ip_disconnect_entry
include NNETNE.INC
end
