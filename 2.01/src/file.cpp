// file.cpp - thin Win32 file wrappers (original 0x401810-0x401a6f).

#include "blast.h"
#include <stdio.h>
#include <stdarg.h>
#include <string.h>

// 0x401810  retries while another process has the file open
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

// 0x401850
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

// 0x401890  creating with FILE_FLAG_DELETE_ON_CLOSE and closing deletes the file
void FileDelete(LPCSTR name)
{
    HANDLE h = CreateFileA(name, GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS,
                           FILE_FLAG_DELETE_ON_CLOSE, NULL);
    if (h != INVALID_HANDLE_VALUE)
        CloseHandle(h);
}

// 0x4018c0
bool MakeDirectory(LPCSTR name)
{
    return CreateDirectoryA(name, NULL) != 0;
}

// 0x4018e0
void FileClose(HANDLE h)
{
    CloseHandle(h);
}

// 0x4018f0
DWORD FileSize(HANDLE h)
{
    return GetFileSize(h, NULL);
}

// 0x401900
void FileSeek(HANDLE h, LONG pos)
{
    SetFilePointer(h, pos, NULL, FILE_BEGIN);
}

// 0x401920
DWORD FileRead(HANDLE h, LPVOID buf, DWORD n)
{
    ReadFile(h, buf, n, &n, NULL);
    return n;
}

// 0x401950
DWORD FileWrite(HANDLE h, LPCVOID buf, DWORD n)
{
    WriteFile(h, buf, n, &n, NULL);
    return n;
}

// 0x401980
// The whole file in a malloc'd buffer with a 0 after it, or NULL. Note that FileOpenRead uses
// OPEN_ALWAYS, so a missing file is created empty and this returns "".
char* LoadTextFile(LPCSTR name)
{
    HANDLE h = FileOpenRead(name);
    if (h == INVALID_HANDLE_VALUE)
        return NULL;
    DWORD n = FileSize(h);
    char* p = (char*)malloc(n + 1);
    if (p == NULL)
        return NULL;                // QUIRK: the handle is not closed
    p[n] = 0;
    FileRead(h, p, n);
    FileClose(h);
    return p;
}

// 0x4019f0
void FileWriteString(HANDLE h, const char* s)
{
    FileWrite(h, s, (DWORD)strlen(s));
}

// 0x401a20
void FilePrintf(HANDLE h, const char* fmt, ...)
{
    char buf[1024];
    va_list ap;
    va_start(ap, fmt);
    vsprintf(buf, fmt, ap);
    va_end(ap);
    FileWrite(h, buf, (DWORD)strlen(buf));
}
