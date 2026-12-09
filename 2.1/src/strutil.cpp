// strutil.cpp - string helpers (original module 0x406200-0x4065bf).

#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include "blast.h"

// 0x406200  a malloc'd copy; NULL stays NULL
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

// 0x406250  copies src into dst (size bytes, the 0 included) and returns the length copied.
// New in 2.03.
int StrCopyN(char* dst, const char* src, int size)
{
    int n = 0;
    while (src[n] != 0 && n < size - 1) {
        dst[n] = src[n];
        n++;
    }
    dst[n] = 0;
    return n;
}

// 0x406290  appends printf-style text to buf (size bytes in all) and returns the new length.
// New in 2.03 (no caller in the 2.03 decompile). QUIRK: the text is formatted into 1024 bytes unchecked.
int StrCatf(char* buf, int size, const char* fmt, ...)
{
    char tmp[1024];
    int len = (int)strlen(buf);
    va_list ap;
    va_start(ap, fmt);
    vsprintf(tmp, fmt, ap);
    va_end(ap);
    return StrCopyN(buf + len, tmp, size - len) + len;
}

// 0x406300  puts printf-style text in front of buf (size bytes in all; what no longer fits
// falls off the end) and returns the new length. New in 2.03: the chat log adds its lines
// at the top with it. QUIRK: the text is formatted into 1024 bytes unchecked, and text
// longer than size - 1 is copied in whole, past the end of buf.
int StrInsertf(char* buf, int size, const char* fmt, ...)
{
    char tmp[1024];
    va_list ap;
    va_start(ap, fmt);
    vsprintf(tmp, fmt, ap);
    va_end(ap);
    int n = (int)strlen(tmp);
    int last = size - 1;
    if (n < last) {
        for (int i = last; i >= n; i--)
            buf[i] = buf[i - n];
    }
    memcpy(buf, tmp, n);
    buf[size - 1] = 0;
    return (int)strlen(buf);
}

// 0x4063a0  the same text; two NULLs are the same, one NULL is not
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

// 0x406400  StrSame ignoring the case of a-z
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

// 0x406480  s starts with prefix, ignoring case (not NULL-safe)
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

// 0x4064f0  the index just past the first match of find in s, -1 if none (or if s is empty),
// 0 if find is empty. Carriage returns in s are skipped.
// 2.04 counts the characters stepped over since the part match began, the skipped ''s
// included (skip), and backs up by that. 2.03 backed up by the matched characters only, so
// after a part match with a '' inside it the search went on too far along and could miss
// a match.
// QUIRK (since 2.01): after a part match the search goes on 2 characters past its start, so
// the second character is never tried as a start ("aab" does not find "ab"). In 2.04 a ''
// just before the part match is counted too, which happens to cancel this out.
int StrFind(const char* s, const char* find)
{
    if (s == NULL || *s == 0)
        return -1;
    if (find == NULL || *find == 0)
        return 0;
    int i = 0, n = 0, skip = 0;
    do {
        if (s[i] == '') {
            skip++;
        } else if (s[i] == find[n]) {
            n++;
            if (find[n] == 0)
                break;
            skip++;
        } else {
            if (n > 0)
                i += 1 - skip;
            n = 0;
            skip = 0;
        }
        i++;
    } while (s[i] != 0);
    if (s[i] != 0)
        return i + 1;
    if (find[n] != 0)
        return -1;
    return i;
}

// 0x406570  copies s into out up to the character stop (skipping '\r') and returns the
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
