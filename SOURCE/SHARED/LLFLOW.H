#ifndef LLFLOW_H
#define LLFLOW_H
/* AUAT extension, negotiated by exact HELLO identity and WELCOME token.
 * No extra file buffers; DATA remains unchanged. Cumulative bytes written,
 * not a final CRC or a promise of durability. Legacy peers never see ACK. */
#define LLFLOW_HELLO "LLWIN   0.022"
#define LLFLOW_DOS_HELLO "LLSHELL 0.022"
#define LLFLOW_WIN21_HELLO "LLWIN   0.021"
#define LLFLOW_CAP 0x4000U
#define LLFLOW_ACK 225
#define LLFLOW_TREE 1U
/* WELCOME can also carry the existing DOS tree capability. */
#define LLFLOW_NEGOTIATED(caps) (((caps)&LLFLOW_CAP)!=0)
#define LLFLOW_WINDOW 2048UL
static int llflow_due(u32 done,u32 acked){return done>=acked&&done-acked>=LLFLOW_WINDOW;}
static int llflow_ack_out(u32 done){u8 b[4];set32(b,done);return frameout(LLFLOW_ACK,b,4);}
static int llflow_ack_in(u32 done){return framein()==LLFLOW_ACK&&plen==4&&get32(payload)==done;}
#endif
