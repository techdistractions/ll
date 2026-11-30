.8086
; Native Win16 startup. Reserve the instance header before any application data.
_NULL segment para public 'BEGDATA'
public win_instance_header
win_instance_header dw 0,0,5,0,0,0,0,0
_NULL ends
_DATA segment word public 'DATA'
public _ll_command
_ll_command db 128 dup(0)
_DATA ends
DGROUP group _NULL,_DATA
_TEXT segment word public 'CODE'
assume cs:_TEXT,ds:DGROUP
extrn INITTASK:far, WAITEVENT:far, INITAPP:far
extrn _llwin_main:near
extrn _edata:byte, _end:byte
public start
start:
    call INITTASK
    or ax,ax
    jz startup_fail
    or si,si
    jnz startup_fail
    ; Capture InitTask ES:BX before other calls clobber it.
    push di
    mov si,bx
    mov di,offset DGROUP:_ll_command
    mov cx,127
cmdcopy:
    mov al,es:[si]
    cmp al,13
    je cmdend
    or al,al
    jz cmdend
    mov [di],al
    inc si
    inc di
    loop cmdcopy
cmdend:
    mov byte ptr [di],0
    pop di
    push di
    xor ax,ax
    push ax
    call WAITEVENT
    pop di
    push di
    push di
    call INITAPP
    pop di
    or ax,ax
    jz startup_fail
    ; Windows loader is not relied upon to clear C uninitialized globals.
    ; DOSSEG supplies the BSS bounds; do not clear instance header, heap or stack.
    push di
    cld
    push ds
    pop es
    mov di,offset DGROUP:_edata
    mov cx,offset DGROUP:_end
    sub cx,di
    xor ax,ax
    rep stosb
    ; hInstance is still on the stack as the cdecl argument.
    call _llwin_main
    add sp,2
    mov ah,4ch
    int 21h
startup_fail:
    mov ax,4c01h
    int 21h
_TEXT ends
end start
