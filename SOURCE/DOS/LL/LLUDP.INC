; LiteLink SNTP over the existing validated IPv4/NE2000 pump.
public _ll_ntp
_ll_ntp proc near
 DPROLOG
 mov word ptr _ll_ntp_received,0
 mov word ptr _ll_ntp_active,1
 mov word ptr [bx+IP_ERROR],0
 call rs_start_clock
 call ip_zero_frame
 mov word ptr [bx+IP_FRAME+34],01C0h ; local UDP 49153
 mov ax,_ll_ntp_port
 xchg al,ah
 mov [bx+IP_FRAME+36],ax
 mov word ptr [bx+IP_FRAME+38],3800h ; 56 bytes, IPv4 UDP checksum optional
 lea si,_ll_ntp_request
 lea di,[bx+IP_FRAME+42]
 mov cx,48
 call ip_copy
 mov al,17
 mov cx,56
 call ip_header
 call ip_send_frame
 jc lt_bad
lt_wait:
 call ip_pump
 cmp word ptr _ll_ntp_received,1
 je lt_good
 cmp word ptr [bx+IP_ERROR],0
 jne lt_bad
 call rs_expired
 jnc lt_wait
 mov word ptr [bx+IP_ERROR],1460
lt_bad:
 mov ax,-1
 jmp lt_done
lt_good:
 xor ax,ax
lt_done:
 mov word ptr _ll_ntp_active,0
 DEPILOG
_ll_ntp endp
ll_udp_dispatch:
IFDEF LL_NETUTIL
 cmp word ptr _ll_udp_active,0
 je ll_udp_not_active
 jmp lu_read
ll_udp_not_active:
ENDIF
 cmp word ptr _ll_ntp_active,0
 je ip_dns_read
 ; DI points to UDP after variable IPv4 header. IP source/destination checked.
 mov ax,[bx+IP_END]
 add ax,bx
 add ax,IP_FRAME
 sub ax,di
 cmp ax,56
 jb ip_pump_timer
 mov cx,[di+4]
 xchg cl,ch
 cmp cx,56
 jb ip_pump_timer
 cmp cx,ax
 ja ip_pump_timer
 mov bp,cx
 mov ax,_ll_ntp_port
 xchg al,ah
 cmp ax,[di]
 jne ip_pump_timer
 cmp word ptr [di+2],01C0h
 jne ip_pump_timer
 cmp word ptr [di+6],0
 je lt_checksum_ok
 lea si,[bx+IP_FRAME+26]
 mov cx,8
 call ip_sum
 not ax
 add ax,bp
 adc ax,0
 add ax,17
 adc ax,0
 push ax
 mov si,di
 mov cx,bp
 call ip_sum
 not ax
 pop dx
 add ax,dx
 adc ax,0
 cmp ax,-1
 jne ip_pump_timer
lt_checksum_ok:
 lea si,[di+8]
 lea di,_ll_ntp_reply
 mov cx,48
 call ip_copy
 mov word ptr _ll_ntp_received,1
 jmp ip_pump_timer

; Generic single-peer UDP channel, linked only into LLDNET. Resolve/ARP
; using ll_prepare before activating. IPv4 pump checks peer IP, local IP,
; checksum, length and fragmentation. Preserve UDP source port for TIDs.
IFDEF LL_NETUTIL
.data
extrn _ll_udp_active:word,_ll_udp_local:word,_ll_udp_source:word
extrn _ll_udp_length:word,_ll_udp_rx:byte
.code
public _ll_udp_send,_ll_udp_poll
_ll_udp_send proc near
 push bp
 mov bp,sp
 DPROLOG
 cmp word ptr _ll_udp_active,1
 jne lu_send_bad
 mov cx,[bp+6]
 cmp cx,516
 ja lu_send_bad
 cmp word ptr [bp+8],0
 je lu_send_bad
 call ip_zero_frame
 mov ax,_ll_udp_local
 xchg al,ah
 mov [bx+IP_FRAME+34],ax
 mov ax,[bp+8]
 xchg al,ah
 mov [bx+IP_FRAME+36],ax
 mov ax,[bp+6]
 add ax,8
 xchg al,ah
 mov [bx+IP_FRAME+38],ax
 ; IPv4 permits zero transmit UDP checksum; received checksums validated.
 mov si,[bp+4]
 mov cx,[bp+6]
 lea di,[bx+IP_FRAME+42]
 call ip_copy
 mov cx,[bp+6]
 add cx,8
 mov al,17
 call ip_header
 call ip_send_frame
 jc lu_send_bad
 xor ax,ax
 jmp lu_send_done
lu_send_bad:
 mov ax,-1
lu_send_done:
 ; DEPILOG would return before removing the outer saved BP.
 pop es
 pop di
 pop si
 pop dx
 pop cx
 pop bx
 pop bp
 pop bp
 ret
_ll_udp_send endp
_ll_udp_poll proc near
 DPROLOG
 mov word ptr _ll_udp_length,0
 call ip_pump
 mov ax,-1
 cmp word ptr [bx+IP_ERROR],0
 jne lu_poll_done
 mov ax,_ll_udp_length
lu_poll_done:
 DEPILOG
_ll_udp_poll endp
lu_read:
 ; DI = UDP header; validate exact datagram boundaries and port.
 mov ax,[bx+IP_END]
 add ax,bx
 add ax,IP_FRAME
 sub ax,di
 cmp ax,8
 jb lu_drop
 mov cx,[di+4]
 xchg cl,ch
 cmp cx,8
 jb lu_drop
 cmp cx,524
 ja lu_drop
 cmp cx,ax
 jne lu_drop
 mov bp,cx
 mov ax,_ll_udp_local
 xchg al,ah
 cmp ax,[di+2]
 jne lu_drop
 cmp word ptr [di],0
 je lu_drop
 cmp word ptr [di+6],0
 je lu_checksum_ok
 lea si,[bx+IP_FRAME+26]
 mov cx,8
 call ip_sum
 not ax
 add ax,bp
 adc ax,0
 add ax,17
 adc ax,0
 push ax
 mov si,di
 mov cx,bp
 call ip_sum
 not ax
 pop dx
 add ax,dx
 adc ax,0
 cmp ax,-1
 jne lu_drop
lu_checksum_ok:
 mov ax,[di]
 xchg al,ah
 mov _ll_udp_source,ax
 mov cx,bp
 sub cx,8
 mov _ll_udp_length,cx
 lea si,[di+8]
 lea di,_ll_udp_rx
 call ip_copy
lu_drop:
 jmp ip_pump_timer
ENDIF
