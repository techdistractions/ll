/* LLD only: one invocation selects one mode; no concurrent shell/CLI. */
#ifndef LLD_SHARE_H
#define LLD_SHARE_H
extern int lld_shell_mode;
extern u16 rs_rxpack,rs_irq_rx,rs_irq_tx;
extern u16 rs_com,rs_baud,rs_pace,rs_ui_waits,rs_last_frame,rs_frames,rs_waitlimit;
extern const char *rs_phase;
extern u8 rs_abort_safe;
#define RS_IDLE_TICKS 180U
#define RS_TRANSFER_TICKS 540U
void rs_report(void);
int rs_error(u16);
int rs_boundary_abort(void);
int rs_open_socket(const char*,u16,u16);
int rs_send(const void*,unsigned);
int rs_recv(void*,unsigned);
void rs_close(void);
int lld_shell_wait(void);
int lld_shell_boundary(void);
void lld_shell_log(const char*);
void lld_shell_logn(const char*,u16);
u32 crcstep(u32,const u8*,unsigned);
void lld_decimal(char*,u32);
/* These buffers are never live simultaneously across modes. Keep exact array sizes. */
extern char lld_ini[4096];
extern u8 lld_filebuf[512];
typedef union {
 struct {u8 cache[2000],attrs[2000],view[2048];} shell;
 char diag[4352];
} LldModeScratch;
extern LldModeScratch lld_scratch;
#endif
