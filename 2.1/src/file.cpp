// file.cpp - thin Win32 file wrappers (original 0x405e50-0x4060af).

#include "blast.h"
#include <stdio.h>
#include <stdarg.h>
#include <string.h>

// 0x405e50  retries while another process has the file open
HANDLE FileOpenRead(LPCSTR name)
{
    for (;;) {
        HANDLE h = CreateFileA(name, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_ALWAYS,
                               FILE_ATTRIBUTE_NORMAL, NULL);
        if (h != INVALID_HANDLE_VALUE)
            return h;
        DWORD e = GetLastError();
        if (e != ERROR_SHARING_VIOLATION && e != ERROR_LOCK_VIOLATION)
            return INVALID_HANDLE_VALUE;
    }
}

// 0x405e90
HANDLE FileCreate(LPCSTR name)
{
    for (;;) {
        HANDLE h = CreateFileA(name, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS,
                               FILE_ATTRIBUTE_NORMAL, NULL);
        if (h != INVALID_HANDLE_VALUE)
            return h;
        DWORD e = GetLastError();
        if (e != ERROR_SHARING_VIOLATION && e != ERROR_LOCK_VIOLATION)
            return INVALID_HANDLE_VALUE;
    }
}

// 0x405ed0  creating with FILE_FLAG_DELETE_ON_CLOSE and closing deletes the file
void FileDelete(LPCSTR name)
{
    HANDLE h = CreateFileA(name, GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS,
                           FILE_FLAG_DELETE_ON_CLOSE, NULL);
    if (h != INVALID_HANDLE_VALUE)
        CloseHandle(h);
}

// 0x405f00
bool MakeDirectory(LPCSTR name)
{
    return CreateDirectoryA(name, NULL) != 0;
}

// 0x405f20
void FileClose(HANDLE h)
{
    CloseHandle(h);
}

// 0x405f30
DWORD FileSize(HANDLE h)
{
    return GetFileSize(h, NULL);
}

// 0x405f40
void FileSeek(HANDLE h, LONG pos)
{
    SetFilePointer(h, pos, NULL, FILE_BEGIN);
}

// 0x405f60
DWORD FileRead(HANDLE h, LPVOID buf, DWORD n)
{
    ReadFile(h, buf, n, &n, NULL);
    return n;
}

// 0x405f90
DWORD FileWrite(HANDLE h, LPCVOID buf, DWORD n)
{
    WriteFile(h, buf, n, &n, NULL);
    return n;
}

// 0x405fc0
// The whole file in a malloc'd buffer with a 0 after it, or NULL. Note that FileOpenRead uses
// OPEN_ALWAYS, so a missing file is created empty and this returns "".
// 2.03 dropped 2.01's check of the allocation; 2.04 puts it back, still without closing the file.
char* LoadTextFile(LPCSTR name)
{
    HANDLE h = FileOpenRead(name);
    if (h == INVALID_HANDLE_VALUE)
        return NULL;
    DWORD n = FileSize(h);
    char* p = (char*)malloc(n + 1);
    if (p == NULL) {
#ifndef BD_ORIGINAL
        FileClose(h);   // WIN11: do not leak the handle
#endif
        return NULL;  // QUIRK: the original leaves the file open
    }
    p[n] = 0;
    FileRead(h, p, n);
    FileClose(h);
    return p;
}

// 0x406030
void FileWriteString(HANDLE h, const char* s)
{
    FileWrite(h, s, (DWORD)strlen(s));
}

// 0x406060
void FilePrintf(HANDLE h, const char* fmt, ...)
{
    char buf[1024];
    va_list ap;
    va_start(ap, fmt);
    vsprintf(buf, fmt, ap);
    va_end(ap);
    FileWrite(h, buf, (DWORD)strlen(buf));
}
