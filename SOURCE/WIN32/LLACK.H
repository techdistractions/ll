#ifndef LLACK_H
#define LLACK_H
/* Windows clients use the same HELLO identity for serial and Ethernet.
 * The modem may ACK TCP writes well before the XT has drained its buffer.
 * Allow the whole file to drain at 128 payload bytes/sec, plus at least
 * 60 seconds for disk/CRC/RESULT. Bound the extra allowance to one hour.
 * Other clients retain the configured ordinary socket timeout. */
static int ll_ack_win16(const char *id){return id[0]=='L'&&id[1]=='L'&&id[2]=='W'&&id[3]=='I'&&id[4]=='N';}
static u32 ll_ack_budget(u32 normal,u32 bytes,int win16){u32 seconds,base;
 if(!win16)return normal;
 base=normal<60000UL?60000UL:normal;
 seconds=bytes/128UL+(bytes%128UL!=0);
 if(seconds>3600UL)seconds=3600UL;
 return base+seconds*1000UL;
}
#endif
