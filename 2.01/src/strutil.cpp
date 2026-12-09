// strutil.cpp - string helpers (original module 0x405bd0-0x405e3f).

#include <stdlib.h>
#include <string.h>
#include "blast.h"

// 0x405bd0  a malloc'd copy; NULL stays NULL
char* StrDup(const char* s)
{
    if (s == NULL)
        return NULL;
    char* p = (char*)malloc(strlen(s) + 1);
    if (p == NULL)
        return NULL;
    strcpy(p, s);
    return p;
}

// 0x405c20  the same text; two NULLs are the same, one NULL is not
bool StrSame(const char* a, const char* b)
{
    if (a == NULL && b == NULL)
        return true;
    if (a == NULL || b == NULL)
        return false;
    int i = 0;
    while (a[i] != 0) {
        if (b[i] == 0)
            break;
        if (a[i] != b[i])
            return false;
        i++;
    }
    return a[i] == b[i];
}

static char Upper(char c) { return (c > '`' && c < '{') ? (char)(c - 0x20) : c; }

// 0x405c80  StrSame ignoring the case of a-z
bool StrSameNoCase(const char* a, const char* b)
{
    if (a == NULL && b == NULL)
        return true;
    if (a == NULL || b == NULL)
        return false;
    int i = 0;
    while (a[i] != 0) {
        if (b[i] == 0)
            break;
        if (Upper(a[i]) != Upper(b[i]))
            return false;
        i++;
    }
    return a[i] == b[i];
}

// 0x405d00  s starts with prefix, ignoring case (not NULL-safe)
bool StrStartsNoCase(const char* s, const char* prefix)
{
    int i = 0;
    if (s[0] != 0) {
        while (prefix[i] != 0) {
            if (Upper(s[i]) != Upper(prefix[i]))
                return false;
            i++;
            if (s[i] == 0)
                return prefix[i] == 0;
        }
    }
    return prefix[i] == 0;
}

// 0x405d70  the index just past the first match of find in s, -1 if none (or if s is empty),
// 0 if find is empty. Carriage returns in s are skipped.
// QUIRK: a skipped '\r' still counts when a part match backs up, so a match that starts
// right after a '\r' can be missed.
int StrFind(const char* s, const char* find)
{
    if (s == NULL || *s == 0)
        return -1;
    if (find == NULL || *find == 0)
        return 0;
    int i = 0, n = 0;
    do {
        if (s[i] != '\r') {
            if (s[i] == find[n]) {
                n++;
                if (find[n] == 0)
                    break;
            } else {
                if (n > 0)
                    i += 1 - n;
                n = 0;
            }
        }
        i++;
    } while (s[i] != 0);
    if (s[i] != 0)
        return i + 1;
    if (find[n] != 0)
        return -1;
    return i;
}

// 0x405df0  copies s into out up to the character stop (skipping '\r') and returns the
// index past it. The end of the line or text counts as the stop only when stop is '\n';
// otherwise it returns -1 and leaves out unterminated.
int StrCopyUntil(const char* s, char* out, char stop)
{
    int i = 0, n = 0;
    for (;;) {
        char c = s[i];
        if (c == stop)
            break;
        if (c == 0 || c == '\n') {
            if (stop != '\n')
                return -1;
            break;
        }
        if (c != '\r')
            out[n++] = c;
        i++;
    }
    out[n] = 0;
    return i + 1;
}
