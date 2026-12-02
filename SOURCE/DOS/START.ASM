.8086
.model small
.stack 4096
.data?
bss_begin label byte
.data
extrn _netstate:byte
; Save the loader's PSP after BSS clearing; never depend on DOS AH=62h.
ll_psp dw 0
.code
IFDEF LLD_FULL
extrn _lld_main:near,_ll_ui_idle:near
.data
extrn _lld_diag_active:word
.code
ELSE
IFDEF LL_UTILITY
extrn _ll_main:near
ELSE
IFDEF LL_DIAGNOSTIC
extrn _diag_main:near
ELSE
extrn _agent_main:near
ENDIF
ENDIF
ENDIF
public start
start:
    mov dx,es
    mov ax,@data
    mov ds,ax
    cld
    ; Small-model C requires SS=DS. Rebase the DOS loader's stack.
    mov bx,ss
    sub bx,ax
    mov cl,4
    shl bx,cl
    add bx,sp
    cli
    mov ss,ax
    mov sp,bx
    sti
    ; DOS does not promise zeroed allocation. Clear BSS and unused stack.
    mov es,ax
    mov di,offset bss_begin
    mov cx,sp
    sub cx,di
    xor ax,ax
    rep stosb
    mov ll_psp,dx
    mov ax,ds
    mov bx,sp
    ; STACK is ordered after BSS by DOS.LNK. Retain everything through SP.
    add bx,15
    mov cl,4
    shr bx,cl
    add bx,ax
    sub bx,dx
    mov es,dx
    mov ah,4ah
    int 21h
    mov ax,ds
    mov es,ax
IFDEF LLD_FULL
    call _lld_main
ELSE
IFDEF LL_UTILITY
    call _ll_main
ELSE
IFDEF LL_DIAGNOSTIC
    call _diag_main
ELSE
    call _agent_main
ENDIF
ENDIF
ENDIF
    mov ah,4ch
    int 21h
public _ll_getpsp
_ll_getpsp proc near
    mov ax,ll_psp
    ret
_ll_getpsp endp
public _net_open,_net_send,_net_recv,_net_close,_net_ticks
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
IFDEF LL_UTILITY
include LLWRAP.INC
ENDIF
IFDEF LL_DIAGNOSTIC
include WRAPPERS.INC
ENDIF
include NNETNE.INC
IFDEF LL_UTILITY
include LLUDP.INC
ENDIF
IFDEF LL_DIAGNOSTIC
include ICMP.INC
include DIAGTX.INC
ENDIF
end start
