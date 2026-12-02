#ifndef LLHTTP_H
#define LLHTTP_H
#include "LLWEB.H"
/* Platform socket adapter: open/send 1 on success; read >0 bytes,
 * -1 orderly EOF, -2 failure. Never return idle from read. */
typedef struct {
    void *ctx;
    int (*open)(void *, const char *, unsigned);
    int (*send)(void *, const char *, unsigned);
    int (*read)(void *, char *, unsigned);
    void (*close)(void *);
} LHIO;
typedef int (*LHWrite)(void *,const char *,unsigned);
typedef struct {int known,attachment; unsigned long length; char type[96];} LHMeta;
/* Header gate: 1 accept, 0 reject with error. Called only for final 2xx. */
typedef int (*LHGate)(void *,const char *,const LHMeta *,char *);
int lh_fetch_checked(LHIO *,const char *,char *,LHWrite,void *,unsigned long,char *,LHGate);
int lh_is_download(const char *,const LHMeta *);
int lh_fetch_to(LHIO *, const char *, char *, LHWrite, void *, unsigned long, char *);
/* On success effective URL is updated, body rewound. Caller owns FILE. */
int lh_fetch(LHIO *, const char *, char *, FILE *, unsigned long, char *);
#endif
