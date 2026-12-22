#include <windows.h>

#include <cstdio>
#include <cwchar>
#include <filesystem>
#include <stdexcept>

namespace {
namespace fs = std::filesystem;

void require(BOOL ok, const wchar_t* action, const fs::path& file)
{
    if (ok) return;
    const DWORD error = GetLastError();
    std::fwprintf(stderr, L"%ls: %ls (Windows error %lu)\n", action, file.c_str(), error);
    throw std::runtime_error("file metadata operation failed");
}

WIN32_FIND_DATAW metadata(const fs::path& file)
{
    WIN32_FIND_DATAW data;
    HANDLE find = FindFirstFileW(file.c_str(), &data);
    require(find != INVALID_HANDLE_VALUE, L"FindFirstFile", file);
    FindClose(find);
    if (data.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) {
        std::fwprintf(stderr, L"Reparse point is outside the guest-copy contract: %ls\n", file.c_str());
        throw std::runtime_error("unsafe guest file");
    }
    return data;
}

void restoreMetadata(const fs::path& file, const WIN32_FIND_DATAW& source)
{
    const auto current = metadata(file);
    const bool rename = *source.cAlternateFileName && std::wcscmp(source.cAlternateFileName, current.cAlternateFileName);
    DWORD access = FILE_WRITE_ATTRIBUTES;
    if (rename) access |= DELETE;
    HANDLE handle = CreateFileW(file.c_str(), access, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                                nullptr, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, nullptr);
    require(handle != INVALID_HANDLE_VALUE, L"CreateFile", file);
    const BOOL named = !rename || SetFileShortNameW(handle, source.cAlternateFileName);
    const BOOL timed = named && SetFileTime(handle, &source.ftCreationTime, &source.ftLastAccessTime, &source.ftLastWriteTime);
    const DWORD error = GetLastError();
    CloseHandle(handle);
    SetLastError(error);
    require(named, L"SetFileShortName", file);
    require(timed, L"SetFileTime", file);

    const auto actual = metadata(file);
    if ((*source.cAlternateFileName && std::wcscmp(source.cAlternateFileName, actual.cAlternateFileName)) ||
        CompareFileTime(&source.ftCreationTime, &actual.ftCreationTime) ||
        CompareFileTime(&source.ftLastAccessTime, &actual.ftLastAccessTime) ||
        CompareFileTime(&source.ftLastWriteTime, &actual.ftLastWriteTime)) {
        std::fwprintf(stderr, L"Copied metadata mismatch: %ls\n", file.c_str());
        throw std::runtime_error("metadata verification failed");
    }
}

void jsonString(const std::wstring& text)
{
    std::putchar('"');
    for (const wchar_t c : text) {
        if (c == '"' || c == '\\') std::putchar('\\');
        if (c >= 32 && c <= 126) std::putchar(c);
        else std::printf("\\u%04x", static_cast<unsigned int>(c));
    }
    std::putchar('"');
}

void record(const fs::path& relative, const WIN32_FIND_DATAW& data, bool& first)
{
    if (!first) std::putchar(',');
    first = false;
    std::printf("\n  {\"path\": ");
    jsonString(relative.generic_wstring());
    std::printf(", \"short\": ");
    jsonString(data.cAlternateFileName);
    std::printf(", \"times\": [[%lu,%lu],[%lu,%lu],[%lu,%lu]]}",
                data.ftCreationTime.dwLowDateTime, data.ftCreationTime.dwHighDateTime,
                data.ftLastAccessTime.dwLowDateTime, data.ftLastAccessTime.dwHighDateTime,
                data.ftLastWriteTime.dwLowDateTime, data.ftLastWriteTime.dwHighDateTime);
}

void copyTree(const fs::path& source, const fs::path& destination, const fs::path& relative, bool& first)
{
    for (const auto& entry : fs::directory_iterator(source / relative)) {
        const fs::path name = relative / entry.path().filename();
        const fs::path output = destination / name;
        const auto original = metadata(entry.path());
        if (original.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            require(CreateDirectoryW(output.c_str(), nullptr), L"CreateDirectory", output);
            copyTree(source, destination, name, first);
        } else require(CopyFileW(entry.path().c_str(), output.c_str(), TRUE), L"CopyFile", output);
        restoreMetadata(output, original);
        record(name, original, first);
    }
}
}

int wmain(int argc, wchar_t** argv)
{
    const bool owned = argc == 4 && !std::wcscmp(argv[3], L"--owned");
    if (argc != 3 && !owned) {
        std::fputs("Usage: guest-tree-copy SOURCE DESTINATION [--owned]\n", stderr);
        return 2;
    }
    try {
        const fs::path source = fs::absolute(argv[1]).lexically_normal();
        const fs::path destination = fs::absolute(argv[2]).lexically_normal();
        if (!(metadata(source).dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
            throw std::runtime_error("guest source must be a directory");
        for (auto parent = destination.parent_path(); !parent.empty();) {
            if (fs::equivalent(source, parent)) throw std::runtime_error("destination cannot be inside source");
            const auto previous = parent.parent_path();
            if (previous == parent) break;
            parent = previous;
        }
        if (owned) {
            const auto marker = destination / L".ntvdm64-guest-owner";
            if (!(metadata(destination).dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) ||
                fs::equivalent(source, destination) || (metadata(marker).dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
                throw std::runtime_error("invalid owned guest directory");
            for (const auto& entry : fs::directory_iterator(destination))
                if (entry.path() != marker) throw std::runtime_error("guest directory already populated");
        } else require(CreateDirectoryW(destination.c_str(), nullptr), L"CreateDirectory", destination);
        bool first = true;
        std::putchar('[');
        copyTree(source, destination, {}, first);
        std::puts("\n]");
        if (std::fflush(stdout) || std::ferror(stdout)) throw std::runtime_error("metadata evidence write failed");
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\n", error.what());
        return 1;
    }
    return 0;
}
