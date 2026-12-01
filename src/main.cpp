#define WIN32_LEAN_AND_MEAN
#define NOMINMAX

#include <windows.h>

#include <cstdio>
#include <map>
#include <memory>
#include <string>
#include <type_traits>

typedef std::map<std::string, std::string> DepMapType;

// Owning module handle.
typedef std::unique_ptr<std::remove_pointer<HMODULE>::type,
                        decltype(&::FreeLibrary)>
    ModuleHandle;

//------------------------------------------------------------------------------

inline ModuleHandle loadModule(char const* path)
{
    return ModuleHandle(::LoadLibraryExA(path, NULL, DONT_RESOLVE_DLL_REFERENCES),
                        &::FreeLibrary);
}

//------------------------------------------------------------------------------

inline DepMapType getDependencies(const HMODULE hMod)
{
    DepMapType depsMap;

    BYTE* base = reinterpret_cast<BYTE*>(hMod);
    IMAGE_DOS_HEADER* dosHeader = reinterpret_cast<IMAGE_DOS_HEADER*>(base);
    if(dosHeader->e_magic != IMAGE_DOS_SIGNATURE)
    {
        return depsMap;
    }

    IMAGE_NT_HEADERS* ntHeaders =
        reinterpret_cast<IMAGE_NT_HEADERS*>(base + dosHeader->e_lfanew);
    if(ntHeaders->Signature != IMAGE_NT_SIGNATURE)
    {
        return depsMap;
    }

    IMAGE_DATA_DIRECTORY const& importDir =
        ntHeaders->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if(importDir.VirtualAddress == 0 || importDir.Size == 0 ||
       importDir.VirtualAddress >= ntHeaders->OptionalHeader.SizeOfImage)
    {
        // No import table (resource DLL, ...).
        return depsMap;
    }

    IMAGE_IMPORT_DESCRIPTOR* pImportDesc =
        reinterpret_cast<IMAGE_IMPORT_DESCRIPTOR*>(base + importDir.VirtualAddress);
    size_t maxEntries = importDir.Size / sizeof(IMAGE_IMPORT_DESCRIPTOR);

    for(size_t i = 0; i < maxEntries && pImportDesc[i].FirstThunk != 0; ++i)
    {
        char const* dllName = reinterpret_cast<char const*>(base + pImportDesc[i].Name);

        std::string dllPath;
        ModuleHandle hModDep = loadModule(dllName);
        if(hModDep)
        {
            char  strDLLPath[MAX_PATH];
            DWORD length = ::GetModuleFileNameA(hModDep.get(), strDLLPath, MAX_PATH);
            if(length < MAX_PATH)
            {
                dllPath.assign(strDLLPath, length);
            }
            else
            {
                // Truncated path.
                dllPath.assign(strDLLPath, MAX_PATH);
            }
        }
        depsMap[dllName] = dllPath;
    }

    return depsMap;
}

//------------------------------------------------------------------------------

// Split success output from error message, so order is kept on a terminal.
inline void appendDependencies(std::string& report, std::string& errors,
                               char const* libPath, bool& ok)
{
    ModuleHandle hMod = loadModule(libPath);
    if(!hMod)
    {
        DWORD lastError = ::GetLastError();
        char  buffer[1024];
        buffer[0] = '\0';
        DWORD length = ::FormatMessageA(
            FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
            NULL, lastError, 0, buffer, sizeof(buffer), NULL);

        // Drop the trailing CR/LF.
        while(length > 0 && (buffer[length - 1] == '\r' || buffer[length - 1] == '\n'))
        {
            buffer[--length] = '\0';
        }

        errors += '\t';
        errors += (length > 0) ? buffer : "unknown error";
        errors += " (error ";
        errors += std::to_string(static_cast<unsigned long>(lastError));
        errors += ")\n";
        ok = false;
        return;
    }

    DepMapType dependencies = getDependencies(hMod.get());
    for(auto const& dependency : dependencies)
    {
        report += '\t';
        report += dependency.first;
        report += " => ";
        report += dependency.second;
        report += '\n';
    }
}

//------------------------------------------------------------------------------

// WriteFile() may write less than asked.
inline bool writeAll(HANDLE handle, char const* data, size_t size)
{
    while(size > 0)
    {
        DWORD chunk   = static_cast<DWORD>(size > 0x7FFFFFFF ? 0x7FFFFFFF : size);
        DWORD written = 0;
        if(!::WriteFile(handle, data, chunk, &written, NULL) || written == 0)
        {
            return false;
        }
        data += written;
        size -= written;
    }
    return true;
}

//------------------------------------------------------------------------------

inline void writeStdout(std::string const& text)
{
    if(text.empty())
    {
        return;
    }

    HANDLE handle = ::GetStdHandle(STD_OUTPUT_HANDLE);
    if(handle == NULL || handle == INVALID_HANDLE_VALUE ||
       !writeAll(handle, text.data(), text.size()))
    {
        // Not a plain handle (or write failed): use the CRT.
        std::fwrite(text.data(), 1, text.size(), stdout);
        std::fflush(stdout);
    }
}

//------------------------------------------------------------------------------

inline void writeStderr(std::string const& text)
{
    if(text.empty())
    {
        return;
    }
    std::fwrite(text.data(), 1, text.size(), stderr);
    std::fflush(stderr);
}

//------------------------------------------------------------------------------

inline int printUsage(char const* program)
{
    std::fprintf(stderr,
        "ldd for Windows, Version 1.0\n"
        "usage:\n %s FILE...\n", program);
    return 1;
}

//------------------------------------------------------------------------------

int main(int argc, char* argv[])
{
    if(argc <= 1)
    {
        return printUsage(argv[0]);
    }

    bool ok = true;
    for(int i = 1; i < argc; ++i)
    {
        // One write per file: no per-line flush, error stays in order.
        std::string report;
        std::string errors;
        report.reserve(1024);

        report += argv[i];
        report += '\n';
        appendDependencies(report, errors, argv[i], ok);

        writeStdout(report);
        writeStderr(errors);
    }

    return ok ? 0 : 1;
}
