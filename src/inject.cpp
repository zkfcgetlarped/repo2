#include <windows.h>
#include <tlhelp32.h>
#include <iostream>
#include <fstream>
#include <vector>
#include <cstring>

static DWORD FindPid(const char* name) {
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    PROCESSENTRY32 pe; pe.dwSize = sizeof(pe);
    if (Process32First(snap, &pe)) {
        do {
            if (_stricmp(pe.szExeFile, name) == 0) { CloseHandle(snap); return pe.th32ProcessID; }
        } while (Process32Next(snap, &pe));
    }
    CloseHandle(snap);
    return 0;
}

static bool ManualMap(HANDLE hProc, const char* dllPath) {
    std::ifstream file(dllPath, std::ios::binary | std::ios::ate);
    if (!file) return false;
    size_t size = file.tellg();
    file.seekg(0);
    std::vector<BYTE> buf(size);
    file.read((char*)buf.data(), size);
    PIMAGE_DOS_HEADER dos = (PIMAGE_DOS_HEADER)buf.data();
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) return false;
    PIMAGE_NT_HEADERS nt = (PIMAGE_NT_HEADERS)(buf.data() + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE) return false;
    LPVOID remoteBase = VirtualAllocEx(hProc, nullptr, nt->OptionalHeader.SizeOfImage, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    if (!remoteBase) return false;
    WriteProcessMemory(hProc, remoteBase, buf.data(), nt->OptionalHeader.SizeOfHeaders, nullptr);
    PIMAGE_SECTION_HEADER sec = IMAGE_FIRST_SECTION(nt);
    for (WORD i = 0; i < nt->FileHeader.NumberOfSections; i++) {
        if (sec[i].SizeOfRawData > 0) {
            LPVOID dest = (LPVOID)((uintptr_t)remoteBase + sec[i].VirtualAddress);
            WriteProcessMemory(hProc, dest, buf.data() + sec[i].PointerToRawData, sec[i].SizeOfRawData, nullptr);
        }
    }
    uintptr_t delta = (uintptr_t)remoteBase - nt->OptionalHeader.ImageBase;
    if (delta != 0 && nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_BASERELOC].Size > 0) {
        PIMAGE_BASE_RELOCATION reloc = (PIMAGE_BASE_RELOCATION)((uintptr_t)remoteBase + nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_BASERELOC].VirtualAddress);
        while (reloc->VirtualAddress) {
            DWORD count = (reloc->SizeOfBlock - sizeof(IMAGE_BASE_RELOCATION)) / sizeof(WORD);
            WORD* entries = (WORD*)((BYTE*)reloc + sizeof(IMAGE_BASE_RELOCATION));
            for (DWORD j = 0; j < count; j++) {
                if ((entries[j] >> 12) == IMAGE_REL_BASED_DIR64) {
                    uintptr_t addr = (uintptr_t)remoteBase + reloc->VirtualAddress + (entries[j] & 0xFFF);
                    uintptr_t val = 0;
                    ReadProcessMemory(hProc, (LPCVOID)addr, &val, sizeof(val), nullptr);
                    val += delta;
                    WriteProcessMemory(hProc, (LPVOID)addr, &val, sizeof(val), nullptr);
                }
            }
            reloc = (PIMAGE_BASE_RELOCATION)((BYTE*)reloc + reloc->SizeOfBlock);
        }
    }
    if (nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].Size > 0) {
        PIMAGE_IMPORT_DESCRIPTOR imp = (PIMAGE_IMPORT_DESCRIPTOR)((uintptr_t)remoteBase + nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress);
        while (imp->Name) {
            char* modName = (char*)((uintptr_t)remoteBase + imp->Name);
            HMODULE hMod = LoadLibraryA(modName);
            PIMAGE_THUNK_DATA origThunk = (PIMAGE_THUNK_DATA)((uintptr_t)remoteBase + imp->OriginalFirstThunk);
            PIMAGE_THUNK_DATA thunk = (PIMAGE_THUNK_DATA)((uintptr_t)remoteBase + imp->FirstThunk);
            while (origThunk->u1.AddressOfData) {
                FARPROC func = nullptr;
                if (origThunk->u1.Ordinal & IMAGE_ORDINAL_FLAG64) {
                    func = GetProcAddress(hMod, (LPCSTR)(origThunk->u1.Ordinal & 0xFFFF));
                } else {
                    PIMAGE_IMPORT_BY_NAME ibn = (PIMAGE_IMPORT_BY_NAME)((uintptr_t)remoteBase + origThunk->u1.AddressOfData);
                    func = GetProcAddress(hMod, ibn->Name);
                }
                WriteProcessMemory(hProc, &thunk->u1.Function, &func, sizeof(func), nullptr);
                origThunk++;
                thunk++;
            }
            imp++;
        }
    }
    uintptr_t entryPoint = (uintptr_t)remoteBase + nt->OptionalHeader.AddressOfEntryPoint;
    HANDLE hThread = CreateRemoteThread(hProc, nullptr, 0, (LPTHREAD_START_ROUTINE)entryPoint, remoteBase, 0, nullptr);
    if (hThread) {
        WaitForSingleObject(hThread, INFINITE);
        CloseHandle(hThread);
    }
    std::cout << "manual mapped at 0x" << std::hex << (uintptr_t)remoteBase << "\n";
    return true;
}

int main() {
    std::cout << "waiting for RobRun.exe...\n";
    DWORD pid = 0;
    while (!pid) {
        pid = FindPid("RobRun.exe");
        if (!pid) Sleep(1000);
    }
    std::cout << "found RobRun.exe (pid " << pid << ")\n";
    std::cout << "waiting for GameAssembly.dll...\n";
    HANDLE hProc = OpenProcess(PROCESS_ALL_ACCESS, FALSE, pid);
    HMODULE ga = nullptr;
    while (!ga) {
        HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE, pid);
        MODULEENTRY32 me; me.dwSize = sizeof(me);
        if (Module32First(snap, &me)) {
            do {
                if (_stricmp(me.szModule, "GameAssembly.dll") == 0) { ga = me.hModule; break; }
            } while (Module32Next(snap, &me));
        }
        CloseHandle(snap);
        if (!ga) Sleep(500);
    }
    std::cout << "GameAssembly.dll loaded\n";
    if (ManualMap(hProc, "robrun_cheat.dll")) {
        std::cout << "injected successfully. press Insert in-game for menu.\n";
    } else {
        std::cout << "injection failed.\n";
    }
    CloseHandle(hProc);
    system("pause");
    return 0;
}
