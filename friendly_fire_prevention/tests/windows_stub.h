#ifndef WINDOWS_STUB_H
#define WINDOWS_STUB_H
#include <stdint.h>
#include <stddef.h>
#ifndef PORT_CROSS_BUILD
#include <wchar.h>
#endif
#include <stdbool.h>
#ifndef PORT_CROSS_BUILD
#ifdef __declspec
#undef __declspec
#endif
#define __declspec(x)
#endif
#define WINAPI
#define TRUE 1
#define INVALID_FILE_ATTRIBUTES ((DWORD)-1)
#define FILE_ATTRIBUTE_DIRECTORY 0x10u
#define ERROR_FILE_NOT_FOUND 2u
#define ERROR_PATH_NOT_FOUND 3u
#define MOVEFILE_COPY_ALLOWED 2u
#define DLL_PROCESS_DETACH 0u
#define IMAGE_DOS_SIGNATURE 0x5A4D
#define IMAGE_NT_SIGNATURE 0x00004550
#define IMAGE_FILE_MACHINE_AMD64 0x8664
#define PAGE_READWRITE 4u
#define PAGE_EXECUTE_READ 0x20u
#define PAGE_EXECUTE_READWRITE 0x40u
#define MEM_COMMIT 0x1000u
#define MEM_RESERVE 0x2000u
#define MEM_RELEASE 0x8000u
#define MEM_FREE 0x10000u
typedef uint32_t DWORD;
typedef int32_t LONG;
typedef int BOOL;
typedef size_t SIZE_T;
typedef void *HANDLE,*HMODULE,*HINSTANCE,*LPVOID;
typedef struct {
    void *BaseAddress;
    void *AllocationBase;
    uint32_t AllocationProtect;
    uint16_t PartitionId;
    uint16_t Reserved;
    size_t RegionSize;
    uint32_t State;
    uint32_t Protect;
    uint32_t Type;
    uint32_t Reserved2;
} MEMORY_BASIC_INFORMATION;
_Static_assert(sizeof(MEMORY_BASIC_INFORMATION)==48,"x64 Windows MEMORY_BASIC_INFORMATION layout");
typedef struct { uint16_t e_magic; unsigned char unused[58]; int32_t e_lfanew; } IMAGE_DOS_HEADER;
typedef struct { uint16_t Machine; uint16_t NumberOfSections; uint32_t TimeDateStamp; unsigned char trailing[12]; } IMAGE_FILE_HEADER;
typedef struct { unsigned char header[56]; uint32_t SizeOfImage; } IMAGE_OPTIONAL_HEADER64;
typedef struct { uint32_t Signature; IMAGE_FILE_HEADER FileHeader; IMAGE_OPTIONAL_HEADER64 OptionalHeader; } IMAGE_NT_HEADERS64;
DWORD GetFileAttributesW(const wchar_t*);
DWORD GetLastError(void);
BOOL MoveFileExW(const wchar_t*,const wchar_t*,DWORD);
HANDLE GetCurrentProcess(void);
HMODULE GetModuleHandleW(const wchar_t *);
BOOL ReadProcessMemory(HANDLE,const void*,void*,SIZE_T,SIZE_T*);
SIZE_T VirtualQuery(const void*,MEMORY_BASIC_INFORMATION*,SIZE_T);
void *VirtualAlloc(void*,SIZE_T,DWORD,DWORD);
BOOL VirtualFree(void*,SIZE_T,DWORD);
BOOL VirtualProtect(void*,SIZE_T,DWORD,DWORD*);
BOOL FlushInstructionCache(HANDLE,const void*,SIZE_T);
DWORD GetPrivateProfileStringW(const wchar_t*,const wchar_t*,const wchar_t*,wchar_t*,DWORD,const wchar_t*);
uint32_t GetPrivateProfileIntW(const wchar_t*,const wchar_t*,int32_t,const wchar_t*);
BOOL WritePrivateProfileStringW(const wchar_t*,const wchar_t*,const wchar_t*,const wchar_t*);
LONG InterlockedCompareExchange(LONG volatile*,LONG,LONG);
#endif
