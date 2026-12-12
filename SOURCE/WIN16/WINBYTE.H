/* Included in generated DOSRSWIN.H after rs_error/rs_boundary_abort.
 * Replace byte I/O only, preserving all AT commands, packet parsing, timeouts,
 * file/protocol integrity, and safe teardown from the qualified DOS engine. */
static u8 comm_cache[128];static unsigned comm_pos,comm_len;
static int comm_fault(void){u16 e=win_comm_error;rs_lsr=0;
 /* Win16 CE_RXOVER=1, CE_OVERRUN=2, CE_RXPARITY=4, CE_FRAME=8, CE_BREAK=16. */
 if(e<0xff00){rs_lsr=e&0x1e;if(e&1)rs_lsr|=2;}
 return rs_error((e<0xff00&&(e&31))?801:811);}
static int rs_tx(u8 c){u16 t=net_ticks();int r;do{r=win_comm_write(c);if(r<0)return comm_fault();if(r==1)return 0;}while((u16)(net_ticks()-t)<36);return rs_error(803);}
#ifndef HOST_TEST
static int rs_tx_block(const u8*p,unsigned n){u16 t=net_ticks();int r;while(n){r=win_comm_write_block(p,n);if(r<0)return comm_fault();if(r){p+=r;n-=(unsigned)r;t=net_ticks();}else if((u16)(net_ticks()-t)>=36)return rs_error(803);}return 0;}
#endif
static int rs_rx(void){u16 t=net_ticks();int r;for(;;){if(comm_pos<comm_len)return comm_cache[comm_pos++];comm_pos=comm_len=0;r=win_comm_read(comm_cache,sizeof(comm_cache));if(r<0)return comm_fault();if(r){comm_len=(unsigned)r;continue;}if((u16)(net_ticks()-t)>=rs_deadline)return rs_error(804);}}
static int rs_drain(void){u16 t=net_ticks();int r;comm_pos=comm_len=0;do{r=win_comm_read(comm_cache,sizeof(comm_cache));if(r<0)return comm_fault();}while((u16)(net_ticks()-t)<18);return 0;}
