#ifndef LLWEB_H
#define LLWEB_H
#include <stdio.h>
#define LW_COLS 78
#define LW_URL 256
#define LW_BOLD 1
#define LW_LINK 2
#define LW_HEADING 16
#define LW_FORM 8 /* link record is action + LF + field name */
#define LW_ITALIC 32
/* One run per style transition, bounded by the number of columns. */
typedef struct { unsigned char start,style; unsigned long link; } LWSpan;
typedef struct { char text[LW_COLS+1]; unsigned char style; unsigned long link; unsigned long spanoff; unsigned char count; LWSpan spans[LW_COLS]; } LWRow;
/* Return the active formatting at a column. */
LWSpan lw_at(const LWRow *, unsigned);
typedef int (*LWEmit)(void *, const LWRow *);
typedef unsigned long (*LWLink)(void *, const char *);
/* HTML -> display rows, with no DOS, Win16, or graphics calls. Link id zero = none. */
typedef int (*LWReadByte)(void *); /* EOF or -2 on I/O error */
int lw_parse_from(LWReadByte, void *, LWEmit, LWLink, void *);
int lw_parse(FILE *, LWEmit, LWLink, void *);
int lw_form_url(const char *, const char *, const char *, const char *, char *, unsigned);
int lw_resolve(const char *, const char *, char *, unsigned);
#endif
