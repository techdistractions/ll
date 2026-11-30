static u16 allowrun,jobmem,macmode,nictype,idport=0x110,macformat_seen;static char macoverride[18];
static u16 logfd=0xffff,timeout,retries,retryticks,port,nic;
static char root[64],request[13],host[16];
static u8 ip[4],mask[4],gate[4];
static u8 filebuf[BLOCK];static u16 transferblock=BLOCK;
static char inibuf[2048];

