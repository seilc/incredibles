#ifndef _CTYPE_H
#define _CTYPE_H

#define _U 01
#define _L 02
#define _N 04
#define _S 010
#define _P 020
#define _C 040
#define _X 0100
#define _B 0200

#ifdef __cplusplus
extern "C" {
#endif

extern const char _ctype_[];

int toupper(int);

#define isalpha(c) ((_ctype_ + 1)[(unsigned)(c)] & (_U | _L))
#define isdigit(c) ((_ctype_ + 1)[(unsigned)(c)] & _N)
#define isprint(c) ((_ctype_ + 1)[(unsigned)(c)] & (_P | _U | _L | _N | _B))
#define isspace(c) ((_ctype_ + 1)[(unsigned)(c)] & _S)

#ifdef __cplusplus
}
#endif

#endif
