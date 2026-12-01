// HTTPS on Windows (port/include/port/https.hpp): WinHTTP, with the system's proxy settings
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <winhttp.h>

#include "port/https.hpp"

#include <cstdio>
#include <cwchar>
#include <system_error>
#include <vector>

namespace port {

namespace fs = std::filesystem;

namespace {

std::wstring widen(std::string_view text) {
    if (text.empty())
        return {};
    int n = MultiByteToWideChar(CP_UTF8, 0, text.data(), (int)text.size(), nullptr, 0);
    std::wstring out((std::size_t)n, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text.data(), (int)text.size(), out.data(), n);
    return out;
}

constexpr std::size_t kMaxAnswer = 1 << 20;

struct InternetHandle {
    HINTERNET handle = nullptr;
    ~InternetHandle() {
        if (handle != nullptr)
            WinHttpCloseHandle(handle);
    }
};

// A GET's request, sent and answered 200
struct OpenGet {
    InternetHandle session, connection, request;
};
std::string open_get(OpenGet &get, std::string_view url, std::string_view user_agent, int timeout_ms,
                     const wchar_t *headers) {
    std::wstring wide_url = widen(url);
    URL_COMPONENTS parts{};
    parts.dwStructSize = sizeof(parts);
    wchar_t host[256] = {}, path[2048] = {};
    parts.lpszHostName = host;
    parts.dwHostNameLength = 256;
    parts.lpszUrlPath = path;
    parts.dwUrlPathLength = 2048;
    if (!WinHttpCrackUrl(wide_url.c_str(), 0, 0, &parts) || parts.nScheme != INTERNET_SCHEME_HTTPS)
        return "not an https:// address";
    get.session.handle = WinHttpOpen(widen(user_agent).c_str(), WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,
                                     WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (get.session.handle == nullptr)
        return "WinHTTP did not start (" + std::to_string(GetLastError()) + ")";
    WinHttpSetTimeouts(get.session.handle, timeout_ms, timeout_ms, timeout_ms, timeout_ms);
    get.connection.handle = WinHttpConnect(get.session.handle, host, parts.nPort, 0);
    if (get.connection.handle == nullptr)
        return "cannot reach the server (" + std::to_string(GetLastError()) + ")";
    // (redirects are followed: GitHub sends a release's files to its file host)
    get.request.handle = WinHttpOpenRequest(get.connection.handle, L"GET", path, nullptr, WINHTTP_NO_REFERER,
                                            WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE);
    if (get.request.handle == nullptr ||
        !WinHttpSendRequest(get.request.handle, headers, headers != nullptr ? (DWORD)-1L : 0, WINHTTP_NO_REQUEST_DATA,
                            0, 0, 0) ||
        !WinHttpReceiveResponse(get.request.handle, nullptr))
        return "no answer (" + std::to_string(GetLastError()) + ")";
    DWORD status = 0, size = sizeof(status);
    if (!WinHttpQueryHeaders(get.request.handle, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                             WINHTTP_HEADER_NAME_BY_INDEX, &status, &size, WINHTTP_NO_HEADER_INDEX))
        return "no answer";
    if (status != 200)
        return "the server answered " + std::to_string(status);
    return {};
}

} // namespace

std::optional<std::string> https_get(std::string_view url, std::string_view user_agent, int timeout_ms,
                                 std::string_view accept) {
    OpenGet get;
    std::wstring accept_line = accept.empty() ? std::wstring() : L"Accept: " + widen(accept);
    if (!open_get(get, url, user_agent, timeout_ms, accept.empty() ? nullptr : accept_line.c_str()).empty())
        return std::nullopt;
    std::string answer;
    for (;;) {
        char buffer[8192];
        DWORD got = 0;
        if (!WinHttpReadData(get.request.handle, buffer, sizeof(buffer), &got))
            return std::nullopt;
        if (got == 0)
            break;
        if (answer.size() + got > kMaxAnswer)
            return std::nullopt;
        answer.append(buffer, got);
    }
    return answer;
}

std::string https_download(std::string_view url, const fs::path &to, std::uint64_t max_bytes,
                       std::string_view user_agent, const HttpsProgress &progress) {
    OpenGet get;
    std::string why = open_get(get, url, user_agent, 30000, nullptr);
    if (!why.empty())
        return why;
    std::uint64_t total = 0;
    wchar_t length[32] = {};
    DWORD length_size = sizeof(length);
    if (WinHttpQueryHeaders(get.request.handle, WINHTTP_QUERY_CONTENT_LENGTH, WINHTTP_HEADER_NAME_BY_INDEX, length,
                            &length_size, WINHTTP_NO_HEADER_INDEX))
        total = std::wcstoull(length, nullptr, 10);
    if (total > max_bytes)
        return "the file is larger than expected";
    std::FILE *file = _wfopen(to.c_str(), L"wb");
    if (file == nullptr)
        return "cannot write " + to.u8string();
    std::uint64_t done = 0;
    std::vector<char> buffer(1 << 16);
    for (;;) {
        DWORD got = 0;
        if (!WinHttpReadData(get.request.handle, buffer.data(), (DWORD)buffer.size(), &got)) {
            why = "the connection broke (" + std::to_string(GetLastError()) + ")";
            break;
        }
        if (got == 0)
            break;
        if (done + got > max_bytes) {
            why = "the file is larger than expected";
            break;
        }
        if (std::fwrite(buffer.data(), 1, got, file) != got) {
            why = "cannot write " + to.u8string();
            break;
        }
        done += got;
        if (progress && !progress(done, total)) {
            why = "stopped";
            break;
        }
    }
    if (std::fclose(file) != 0 && why.empty())
        why = "cannot write " + to.u8string();
    if (why.empty() && total != 0 && done != total)
        why = "the download ended early";
    if (!why.empty()) {
        std::error_code error;
        fs::remove(to, error);
    }
    return why;
}

} // namespace port
