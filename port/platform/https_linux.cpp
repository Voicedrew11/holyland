// HTTPS on Linux (port/include/port/https.hpp): the system's libcurl, loaded when first asked for (every desktop
// distribution has it), so nothing is linked against it
#include "port/https.hpp"

#include <dlfcn.h>

#include <cerrno>
#include <cstdio>
#include <cstring>

namespace port {

namespace fs = std::filesystem;

namespace {

// libcurl's numbers for what is used here (curl/curl.h; part of its ABI, never changed)
constexpr int kOptWriteData = 10001, kOptUrl = 10002, kOptUserAgent = 10018, kOptHttpHeader = 10023;
constexpr int kOptFailOnError = 45, kOptFollowLocation = 52, kOptNoSignal = 99, kOptTimeoutMs = 155;
constexpr int kOptWriteFunction = 20011, kOptConnectTimeoutMs = 156, kOptLowSpeedLimit = 19, kOptLowSpeedTime = 20;
constexpr int kOptNoProgress = 43, kOptXferInfoFunction = 20219, kOptXferInfoData = 10057;
constexpr std::size_t kMaxAnswer = 1 << 20;

struct Curl {
    void *(*easy_init)();
    int (*easy_setopt)(void *, int, ...);
    int (*easy_perform)(void *);
    void (*easy_cleanup)(void *);
    int (*easy_getinfo)(void *, int, ...);
    const char *(*easy_strerror)(int);
    void *(*slist_append)(void *, const char *);
    void (*slist_free_all)(void *);
};

const Curl *load_curl() {
    static Curl curl;
    static bool loaded = [] {
#ifdef __APPLE__
        // (macOS: the system's own, as the launcher's platform/macos.cpp loads it)
        void *lib = dlopen("/usr/lib/libcurl.4.dylib", RTLD_NOW | RTLD_LOCAL);
#else
        void *lib = dlopen("libcurl.so.4", RTLD_NOW | RTLD_LOCAL);
        if (lib == nullptr)
            lib = dlopen("libcurl-gnutls.so.4", RTLD_NOW | RTLD_LOCAL);
#endif
        if (lib == nullptr)
            return false;
        curl.easy_init = reinterpret_cast<void *(*)()>(dlsym(lib, "curl_easy_init"));
        curl.easy_setopt = reinterpret_cast<int (*)(void *, int, ...)>(dlsym(lib, "curl_easy_setopt"));
        curl.easy_perform = reinterpret_cast<int (*)(void *)>(dlsym(lib, "curl_easy_perform"));
        curl.easy_cleanup = reinterpret_cast<void (*)(void *)>(dlsym(lib, "curl_easy_cleanup"));
        curl.easy_getinfo = reinterpret_cast<int (*)(void *, int, ...)>(dlsym(lib, "curl_easy_getinfo"));
        curl.easy_strerror = reinterpret_cast<const char *(*)(int)>(dlsym(lib, "curl_easy_strerror"));
        curl.slist_append = reinterpret_cast<void *(*)(void *, const char *)>(dlsym(lib, "curl_slist_append"));
        curl.slist_free_all = reinterpret_cast<void (*)(void *)>(dlsym(lib, "curl_slist_free_all"));
        return curl.easy_init && curl.easy_setopt && curl.easy_perform && curl.easy_cleanup && curl.easy_getinfo &&
               curl.easy_strerror && curl.slist_append && curl.slist_free_all;
    }();
    return loaded ? &curl : nullptr;
}

std::size_t keep_answer(char *data, std::size_t size, std::size_t count, void *context) {
    auto *answer = static_cast<std::string *>(context);
    std::size_t bytes = size * count;
    if (answer->size() + bytes > kMaxAnswer)
        return 0; // stops the transfer
    answer->append(data, bytes);
    return bytes;
}

// A download's file, written as curl hands the bytes over
struct DownloadTo {
    const Curl *curl;
    void *handle;
    std::FILE *file;
    std::uint64_t done = 0, max_bytes;
    const HttpsProgress *progress;
    bool too_big = false, stopped = false;
};

std::size_t keep_download(char *data, std::size_t size, std::size_t count, void *context) {
    auto *to = static_cast<DownloadTo *>(context);
    std::size_t bytes = size * count;
    if (to->done + bytes > to->max_bytes) {
        to->too_big = true;
        return 0;
    }
    if (std::fwrite(data, 1, bytes, to->file) != bytes)
        return 0;
    to->done += bytes;
    return bytes;
}

// curl's progress, at least once a second whether or not bytes come: a stop is taken within a second, even while it
// waits to connect or on a stalled server (non-zero ends the transfer)
int download_progress(void *context, std::int64_t total, std::int64_t, std::int64_t, std::int64_t) {
    auto *to = static_cast<DownloadTo *>(context);
    if (*to->progress && !(*to->progress)(to->done, total > 0 ? (std::uint64_t)total : 0)) {
        to->stopped = true;
        return 1;
    }
    return 0;
}

} // namespace

std::optional<std::string> https_get(std::string_view url, std::string_view user_agent, int timeout_ms,
                                 std::string_view accept) {
    const Curl *curl = load_curl();
    if (curl == nullptr)
        return std::nullopt;
    void *handle = curl->easy_init();
    if (handle == nullptr)
        return std::nullopt;
    std::string url_text(url), agent(user_agent), answer;
    std::string accept_line = "Accept: " + std::string(accept);
    void *headers = accept.empty() ? nullptr : curl->slist_append(nullptr, accept_line.c_str());
    curl->easy_setopt(handle, kOptUrl, url_text.c_str());
    curl->easy_setopt(handle, kOptUserAgent, agent.c_str());
    curl->easy_setopt(handle, kOptHttpHeader, headers);
    curl->easy_setopt(handle, kOptFailOnError, 1L);
    curl->easy_setopt(handle, kOptFollowLocation, 1L);
    curl->easy_setopt(handle, kOptNoSignal, 1L);
    curl->easy_setopt(handle, kOptTimeoutMs, (long)timeout_ms);
    curl->easy_setopt(handle, kOptWriteFunction, &keep_answer);
    curl->easy_setopt(handle, kOptWriteData, &answer);
    int result = curl->easy_perform(handle);
    curl->easy_cleanup(handle);
    if (headers != nullptr)
        curl->slist_free_all(headers);
    if (result != 0)
        return std::nullopt;
    return answer;
}

std::string https_download(std::string_view url, const fs::path &to, std::uint64_t max_bytes,
                       std::string_view user_agent, const HttpsProgress &progress) {
    const Curl *curl = load_curl();
    if (curl == nullptr)
        return "libcurl is not installed";
    std::FILE *file = std::fopen(to.c_str(), "wb");
    if (file == nullptr)
        return "cannot write " + to.string() + ": " + std::strerror(errno);
    void *handle = curl->easy_init();
    if (handle == nullptr) {
        std::fclose(file);
        std::remove(to.c_str());
        return "libcurl did not start";
    }
    std::string url_text(url), agent(user_agent);
    DownloadTo download{curl, handle, file, 0, max_bytes, &progress};
    curl->easy_setopt(handle, kOptUrl, url_text.c_str());
    curl->easy_setopt(handle, kOptUserAgent, agent.c_str());
    curl->easy_setopt(handle, kOptFailOnError, 1L);
    curl->easy_setopt(handle, kOptFollowLocation, 1L);
    curl->easy_setopt(handle, kOptNoSignal, 1L);
    curl->easy_setopt(handle, kOptConnectTimeoutMs, 20000L);
    // a stalled download ends: under 1 KB/s for 30 s
    curl->easy_setopt(handle, kOptLowSpeedLimit, 1024L);
    curl->easy_setopt(handle, kOptLowSpeedTime, 30L);
    curl->easy_setopt(handle, kOptWriteFunction, &keep_download);
    curl->easy_setopt(handle, kOptWriteData, &download);
    curl->easy_setopt(handle, kOptXferInfoFunction, &download_progress);
    curl->easy_setopt(handle, kOptXferInfoData, &download);
    curl->easy_setopt(handle, kOptNoProgress, 0L);
    int result = curl->easy_perform(handle);
    std::string why;
    if (download.stopped)
        why = "stopped";
    else if (download.too_big)
        why = "the file is larger than expected";
    else if (result != 0)
        why = curl->easy_strerror(result);
    curl->easy_cleanup(handle);
    if (std::fclose(file) != 0 && why.empty())
        why = "cannot write " + to.string() + ": " + std::strerror(errno);
    if (!why.empty())
        std::remove(to.c_str());
    return why;
}

} // namespace port
