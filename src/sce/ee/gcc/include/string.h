#ifndef _STRING_H
#define _STRING_H

#include <stddef.h>

#define strcmpi strcasecmp
#define stricmp strcasecmp

#ifdef __cplusplus
extern "C" {
#endif

int memcmp(const void*, const void*, size_t);
void* memcpy(void*, const void*, size_t);
void* memmove(void*, const void*, size_t);
void* memset(void*, int, size_t);
int strcasecmp(const char*, const char*);
char* strcat(char*, const char*);
int strcmp(const char*, const char*);
char* strcpy(char*, const char*);
size_t strlen(const char*);
char* strncat(char*, const char*, size_t);
int strncmp(const char*, const char*, size_t);
char* strncpy(char*, const char*, size_t);
char* strstr(const char*, const char*);
char* strtok(char*, const char*);
char* strupr(char*);

#ifdef __cplusplus
}
#endif

#endif
