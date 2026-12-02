// The launcher on Linux (platform.h). Processes with fork and exec, each build step in a process group of
// its own so that a cancel stops its compilers too; HTTPS through port/platform/https_linux.cpp; the disc chooser
// through kdialog or zenity.
#include <fcntl.h>
#include <sys/stat.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include <cerrno>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <system_error>

#include "../build_strategy.h"
#include "../launcher_files.h"
#include "../platform.h"
#include "../update_delta.h"
#include "../product.h"
#include "port/https.hpp"

extern char **environ;

namespace launcher {

namespace {

fs::path program_dir() {
    std::error_code error;
    fs::path self = fs::read_symlink("/proc/self/exe", error);
    return error ? fs::current_path() : self.parent_path();
}

// a program on PATH
std::optional<fs::path> on_path(std::string_view name) {
    std::string path = env_or_empty("PATH");
    std::size_t at = 0;
    while (at <= path.size()) {
        std::size_t end = path.find(':', at);
        if (end == std::string::npos)
            end = path.size();
        fs::path candidate = fs::path(path.substr(at, end - at)) / name;
        if (end > at && access(candidate.c_str(), X_OK) == 0)
            return candidate;
        at = end + 1;
    }
    return std::nullopt;
}

class LinuxProcess final : public ChildProcess {
public:
    LinuxProcess(pid_t pid, int output) : pid_(pid), output_(output) {}
    ~LinuxProcess() override {
        if (output_ >= 0)
            close(output_);
        if (!waited_)
            wait();
    }

    std::optional<std::string> read_line() override {
        for (;;) {
            std::size_t end = pending_.find('\n');
            if (end != std::string::npos) {
                std::string line = pending_.substr(0, end);
                pending_.erase(0, end + 1);
                if (!line.empty() && line.back() == '\r')
                    line.pop_back();
                return line;
            }
            if (output_ < 0) {
                if (pending_.empty())
                    return std::nullopt;
                std::string line;
                line.swap(pending_);
                return line;
            }
            char buffer[4096];
            ssize_t got = read(output_, buffer, sizeof(buffer));
            if (got < 0 && errno == EINTR)
                continue;
            if (got <= 0) {
                close(output_);
                output_ = -1;
                continue;
            }
            pending_.append(buffer, (std::size_t)got);
        }
    }

    void stop() override {
        // its group, the build's compilers with it; a process left in the launcher's group alone
        if (getpgid(pid_) == pid_) {
            kill(-pid_, SIGTERM);
            kill(-pid_, SIGKILL);
        } else {
            kill(pid_, SIGKILL);
        }
    }

    int wait() override {
        if (waited_)
            return code_;
        int status = 0;
        pid_t got;
        do {
            got = waitpid(pid_, &status, 0);
        } while (got < 0 && errno == EINTR);
        waited_ = true;
        if (got < 0)
            code_ = -1;
        else if (WIFEXITED(status))
            code_ = WEXITSTATUS(status);
        else
            code_ = 128 + (WIFSIGNALED(status) ? WTERMSIG(status) : 0);
        return code_;
    }

private:
    pid_t pid_;
    int output_;
    std::string pending_;
    bool waited_ = false;
    int code_ = -1;
};

// An AppImage (packaging/linux/build-appimage.sh): one file, $APPIMAGE, that the new release's AppImage replaces.
// A running AppImage can be renamed over: its mount keeps the old file's data until it exits.
class AppImageInstallation final : public Installation {
public:
    explicit AppImageInstallation(fs::path appimage) : appimage_(std::move(appimage)) {}

    std::string_view asset_suffix() const override { return "-x86_64.AppImage"; }

    fs::path download_path() const override {
        fs::path partial = appimage_;
        partial += ".partial";
        return partial;
    }

    std::string replace_and_start(const fs::path &downloaded, const std::vector<std::string> &args) const override {
        if (chmod(downloaded.c_str(), 0755) != 0)
            return std::string("cannot make the new AppImage runnable: ") + std::strerror(errno);
        if (std::rename(downloaded.c_str(), appimage_.c_str()) != 0)
            return "cannot put the new AppImage in place of " + appimage_.string() + ": " + std::strerror(errno);
        // the new one in a session of its own, so that this one's ending (and its mount's) does not end it
        std::vector<std::string> argv_text = {appimage_.string()};
        argv_text.insert(argv_text.end(), args.begin(), args.end());
        std::vector<char *> argv;
        for (std::string &arg : argv_text)
            argv.push_back(arg.data());
        argv.push_back(nullptr);
        pid_t pid = fork();
        if (pid < 0)
            return std::string("the new AppImage is in place, but could not be started (start it again): ") +
                   std::strerror(errno);
        if (pid == 0) {
            setsid();
            execv(argv[0], argv.data());
            _exit(127);
        }
        return {};
    }

    void remove_leftovers() const override {
        std::error_code error;
        fs::path partial = download_path();
        fs::remove(partial, error);
        partial += ".sums";
        fs::remove(partial, error);
        fs::remove(delta_download_path(), error);
    }

    // a file patch (update_delta.h) of the AppImage this is
    fs::path delta_download_path() const override {
        fs::path delta = appimage_;
        delta += ".delta";
        return delta;
    }

    Made made_from_delta(const fs::path &delta, std::string_view whole_sha256) const override {
        std::string why = apply_file_patch(appimage_, delta, download_path(), whole_sha256, kUpdateMaxBytes);
        std::error_code error;
        fs::remove(delta, error);
        if (!why.empty())
            return {{}, why};
        return {download_path(), {}};
    }

private:
    fs::path appimage_;
};

class LinuxPlatform final : public Platform {
public:
    std::string_view name() const override { return "linux"; }

    fs::path content_dir() const override {
        if (std::string given = env_or_empty("KF4_CONTENT_DIR"); !given.empty())
            return given;
        fs::path dir = program_dir();
        std::error_code error;
        // the AppImage's usr/bin/<id> and usr/share/<id>/content
        fs::path shared = dir / ".." / "share" / kProductId / "content";
        if (fs::is_directory(shared, error))
            return shared.lexically_normal();
        return dir / "content";
    }

    std::optional<Toolchain> toolchain(const fs::path &content, std::string &why) const override {
        if (env_or_empty("KF4_TOOLCHAIN") == "system")
            return system_tools(why);
        fs::path root = content / "toolchain";
        Toolchain tools;
        tools.cmake = root / "cmake/bin/cmake";
        tools.ninja = root / "bin/ninja";
        tools.c_compiler = root / "llvm/bin/clang";
        tools.cxx_compiler = root / "llvm/bin/clang++";
        for (const fs::path &tool : {tools.cmake, tools.ninja, tools.c_compiler, tools.cxx_compiler}) {
            if (access(tool.c_str(), X_OK) != 0) {
                why = tool.string() + " is missing";
                return std::nullopt;
            }
        }
        tools.cmake_options = {"-DCMAKE_TOOLCHAIN_FILE=" + (root / "linux.cmake").generic_string()};
        tools.runtime_files = {root / "lib/libSDL3.so.0"};
        tools.env = {{"PATH", (root / "llvm/bin").string() + ":" + env_or_empty("PATH")}};
        tools.id = "linux:" + read_id(root / "ID");
        return tools;
    }

    std::string_view game_program() const override { return "kf4"; }

    std::vector<fs::path> game_files(const fs::path &build_dir) const override {
        std::error_code error;
        if (fs::is_regular_file(build_dir / "kf4", error))
            return {build_dir / "kf4"};
        return {};
    }

    const BuildStrategy &build_strategy() const override { return local_cmake_build(); }

    // (wait's 128 + N: ended by signal N)
    std::string describe_exit(int code) const override {
        std::string text = "code " + std::to_string(code);
        if (code > 128 && code < 128 + NSIG)
            text += std::string(", ended by a signal: ") + strsignal(code - 128);
        else if (code == PORT_EXIT_GPU_LOST)
            text += std::string(", ") + kGpuLostMeaning;
        return text;
    }

    std::unique_ptr<ChildProcess> start(const ProcessSpec &spec, std::string &why) const override {
        int pipe_fds[2] = {-1, -1};
        if (spec.capture_output && pipe2(pipe_fds, O_CLOEXEC) != 0) {
            why = std::strerror(errno);
            return nullptr;
        }
        // everything the child needs, made before fork (only async-signal-safe calls after it)
        std::vector<std::string> args = spec.argv;
        std::vector<char *> argv;
        for (std::string &arg : args)
            argv.push_back(arg.data());
        argv.push_back(nullptr);
        std::vector<std::string> env_text;
        for (char **e = environ; *e != nullptr; e++) {
            std::string entry = *e;
            bool replaced = false;
            for (const auto &[name, value] : spec.env)
                replaced |= entry.compare(0, name.size() + 1, name + "=") == 0;
            if (!replaced)
                env_text.push_back(entry);
        }
        for (const auto &[name, value] : spec.env)
            env_text.push_back(name + "=" + value);
        std::vector<char *> envp;
        for (std::string &entry : env_text)
            envp.push_back(entry.data());
        envp.push_back(nullptr);
        std::string dir = spec.working_dir.string();

        pid_t pid = fork();
        if (pid < 0) {
            why = std::strerror(errno);
            if (spec.capture_output) {
                close(pipe_fds[0]);
                close(pipe_fds[1]);
            }
            return nullptr;
        }
        if (pid == 0) {
            if (spec.stop_with_children)
                setpgid(0, 0);
            if (spec.capture_output) {
                dup2(pipe_fds[1], 1);
                dup2(pipe_fds[1], 2);
            }
            if (!dir.empty() && chdir(dir.c_str()) != 0)
                _exit(127);
            execve(argv[0], argv.data(), envp.data());
            _exit(127);
        }
        if (spec.stop_with_children)
            setpgid(pid, pid); // (both sides, so that a stop right after this finds the group)
        if (spec.capture_output)
            close(pipe_fds[1]);
        return std::make_unique<LinuxProcess>(pid, spec.capture_output ? pipe_fds[0] : -1);
    }

    std::optional<fs::path> pick_disc() const override {
        std::string home = env_or_empty("HOME");
        std::vector<std::string> argv;
        bool kde = env_or_empty("XDG_CURRENT_DESKTOP").find("KDE") != std::string::npos;
        auto kdialog = on_path("kdialog");
        auto zenity = on_path("zenity");
        if (kdialog && (kde || !zenity))
            argv = {kdialog->string(), "--title", "Choose your King's Field IV disc", "--getopenfilename", home,
                    "*.iso *.ISO *.chd *.CHD SYSTEM.CNF|King's Field IV disc (.iso, .chd, or an extracted disc's SYSTEM.CNF)"};
        else if (zenity)
            argv = {zenity->string(), "--file-selection", "--title=Choose your King's Field IV disc",
                    "--file-filter=King's Field IV disc | *.iso *.ISO *.chd *.CHD SYSTEM.CNF", "--file-filter=All files | *"};
        else
            return std::nullopt;
        std::string why;
        auto process = start(ProcessSpec{argv, {}, {}, true}, why);
        if (!process)
            return std::nullopt;
        std::string chosen;
        while (auto line = process->read_line())
            if (!line->empty() && (*line)[0] == '/')
                chosen = *line;
        if (process->wait() != 0 || chosen.empty())
            return std::nullopt;
        return fs::path(chosen);
    }

    std::optional<std::string> http_get(std::string_view url, std::string_view user_agent,
                                        int timeout_ms) const override {
        return port::https_get(url, user_agent, timeout_ms, "application/vnd.github+json");
    }

    std::string http_download(std::string_view url, const fs::path &to, std::uint64_t max_bytes,
                              std::string_view user_agent, const DownloadProgress &progress) const override {
        return port::https_download(url, to, max_bytes, user_agent, progress);
    }

    // A desktop entry of its own (the main one's %f stays a disc's): holyland-link.desktop in the user's
    // applications folder, made the link's handler with xdg-mime
    void register_mod_links() const override {
        std::string program = env_or_empty("APPIMAGE"); // (the AppImage's own mount moves at each start)
        if (program.empty()) {
            std::error_code error;
            program = fs::read_symlink("/proc/self/exe", error).string();
            if (error)
                return;
        }
        // (a path the desktop entry would have to escape is left out rather than half escaped)
        if (program.find_first_of("\"`$%\\\n\r") != std::string::npos) {
            std::fprintf(stderr, "[%s] install links not registered: %s needs quoting\n", kProductId, program.c_str());
            return;
        }
        std::string data = env_or_empty("XDG_DATA_HOME");
        if (data.empty() || data[0] != '/') {
            std::string home = env_or_empty("HOME");
            if (home.empty())
                return;
            data = home + "/.local/share";
        }
        fs::path applications = fs::path(data) / "applications";
        fs::path entry = applications / kModLinkEntry;
        std::string text = std::string("[Desktop Entry]\n"
                                       "Type=Application\n"
                                       "Name=Holyland (mod install links)\n"
                                       "Comment=Installs a mod from its page on verdite.org\n"
                                       "Icon=holyland\n"
                                       "NoDisplay=true\n"
                                       "Terminal=false\n"
                                       "MimeType=x-scheme-handler/holyland;\n"
                                       "Exec=\"") + program + "\" %u\n";
        if (read_file(entry) == text)
            return;
        std::error_code error;
        fs::create_directories(applications, error);
        if (!write_file_atomically(entry, text)) {
            std::fprintf(stderr, "[%s] install links not registered: cannot write %s\n", kProductId, entry.c_str());
            return;
        }
        run_quietly({"xdg-mime", "default", kModLinkEntry, "x-scheme-handler/holyland"});
        run_quietly({"update-desktop-database", applications.string()});
        // (xdg-mime can fail and still end with 0: without the entry, the next start tries again)
        std::string handler = first_line_of({"xdg-mime", "query", "default", "x-scheme-handler/holyland"});
        if (handler != kModLinkEntry) {
            fs::remove(entry, error);
            std::fprintf(stderr, "[%s] install links not registered: xdg-mime names \"%s\" for them\n", kProductId,
                         handler.c_str());
            return;
        }
        std::fprintf(stderr, "[%s] install links registered: %s\n", kProductId, entry.c_str());
    }

    std::unique_ptr<Installation> installation(std::string &why) const override {
        // set by the AppImage's own start (its runtime): the file the player ran
        std::string appimage = env_or_empty("APPIMAGE");
        std::error_code error;
        if (appimage.empty() || !fs::is_regular_file(appimage, error)) {
            why = "this is not a release's AppImage";
            return nullptr;
        }
        fs::path folder = fs::path(appimage).parent_path();
        if (access(folder.c_str(), W_OK) != 0) {
            why = "the folder of " + appimage + " cannot be written";
            return nullptr;
        }
        return std::make_unique<AppImageInstallation>(appimage);
    }

private:
    static constexpr const char *kModLinkEntry = "holyland-link.desktop";

    // a desktop tool on PATH run to its end, if it is there (its output goes to the launcher's)
    void run_quietly(std::vector<std::string> argv) const {
        auto program = on_path(argv[0]);
        if (!program)
            return;
        argv[0] = program->string();
        ProcessSpec spec;
        spec.argv = std::move(argv);
        spec.working_dir = "/"; // (any: the tools are given absolute paths)
        std::string why;
        auto child = start(spec, why);
        if (!child) {
            std::fprintf(stderr, "[%s] cannot start %s: %s\n", kProductId, spec.argv[0].c_str(), why.c_str());
            return;
        }
        int code = child->wait();
        if (code != 0)
            std::fprintf(stderr, "[%s] %s ended with %d\n", kProductId, spec.argv[0].c_str(), code);
    }

    // the first line a desktop tool on PATH prints, or "" (not there, or nothing printed)
    std::string first_line_of(std::vector<std::string> argv) const {
        auto program = on_path(argv[0]);
        if (!program)
            return {};
        argv[0] = program->string();
        ProcessSpec spec;
        spec.argv = std::move(argv);
        spec.working_dir = "/";
        spec.capture_output = true;
        std::string why;
        auto child = start(spec, why);
        if (!child)
            return {};
        std::string first;
        bool got = false;
        while (auto line = child->read_line()) {
            if (!got)
                first = *line;
            got = true;
        }
        child->wait();
        return first;
    }

    static std::string read_id(const fs::path &file) {
        FILE *f = std::fopen(file.c_str(), "rb");
        if (f == nullptr)
            return "unknown";
        char buffer[256];
        std::size_t got = std::fread(buffer, 1, sizeof(buffer), f);
        std::fclose(f);
        std::string id(buffer, got);
        while (!id.empty() && (id.back() == '\n' || id.back() == '\r'))
            id.pop_back();
        return id;
    }

    // a developer's run: the tools on PATH (KF4_TOOLCHAIN=system)
    static std::optional<Toolchain> system_tools(std::string &why) {
        Toolchain tools;
        auto cmake = on_path("cmake"), ninja = on_path("ninja"), cc = on_path("clang"), cxx = on_path("clang++");
        if (!cmake || !ninja || !cc || !cxx) {
            why = "KF4_TOOLCHAIN=system needs cmake, ninja, clang and clang++ on PATH";
            return std::nullopt;
        }
        tools.cmake = *cmake;
        tools.ninja = *ninja;
        tools.c_compiler = *cc;
        tools.cxx_compiler = *cxx;
        tools.id = "system";
        return tools;
    }
};

} // namespace

const Platform &this_platform() {
    static const LinuxPlatform platform;
    return platform;
}

std::string env_or_empty(const char *name) {
    const char *value = std::getenv(name);
    return value != nullptr ? value : "";
}

} // namespace launcher
