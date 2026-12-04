// One run of the launcher (session.h)
#include "session.h"

#include "port/own_text.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <deque>
#include <fstream>
#include <memory>
#include <mutex>
#include <optional>
#include <system_error>
#include <thread>
#include <utility>
#include <vector>

#include "build_key.h"
#include "build_strategy.h"
#include "crash_report.h"
#include "disc_check.h"
#include "port/disc_list.hpp"
#include "launcher_files.h"
#include "platform.h"
#include "product.h"
#include "rml_text.h"
#include "self_update.h"
#include "setup_flow.h"
#include "setup_pages.h"
#include "update_check.h"
#include "port/mod_link_request.hpp"
#include "window.h"

#include "report_bundle.hpp" // keep_link_instead (port/report/)

#ifndef HOLYLAND_VERSION
#define HOLYLAND_VERSION ""
#endif

namespace launcher {

const char *launcher_version() {
    return HOLYLAND_VERSION;
}

namespace {

constexpr std::size_t kLogLinesShown = 14;
constexpr int kUpdateWaitMs = 3000;


// The build's progress, written by the build's thread and read by the window
class BuildRun final : public BuildProgress {
public:
    explicit BuildRun(const fs::path &log_path) : log_(log_path, std::ios::trunc) {}

    void stage(std::string_view what) override {
        std::lock_guard<std::mutex> lock(mutex_);
        stage_ = what;
        done_steps_ = total_steps_ = 0;
    }
    void steps(int done, int total) override {
        std::lock_guard<std::mutex> lock(mutex_);
        done_steps_ = done;
        total_steps_ = total;
    }
    void log_line(std::string_view line) override {
        std::lock_guard<std::mutex> lock(mutex_);
        log_ << line << '\n';
        tail_.emplace_back(line);
        if (tail_.size() > kLogLinesShown)
            tail_.pop_front();
    }
    bool cancelled() const override { return cancelled_; }
    void running(ChildProcess *process) override {
        std::lock_guard<std::mutex> lock(mutex_);
        process_ = process;
        if (process_ != nullptr && cancelled_)
            process_->stop();
    }

    // main thread
    void cancel() {
        std::lock_guard<std::mutex> lock(mutex_);
        cancelled_ = true;
        if (process_ != nullptr)
            process_->stop();
    }
    void finish(BuildResult result) {
        std::lock_guard<std::mutex> lock(mutex_);
        log_ << (result.ok ? "[launcher] the build is done" : "[launcher] " + result.message) << '\n';
        log_.flush();
        result_ = std::move(result);
    }
    struct View {
        std::string stage;
        int done, total;
        std::deque<std::string> tail;
        std::optional<BuildResult> result;
    };
    View view() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return View{stage_, done_steps_, total_steps_, tail_, result_};
    }

private:
    mutable std::mutex mutex_;
    std::ofstream log_;
    std::string stage_ = OWN_WORD("Starting");
    int done_steps_ = 0, total_steps_ = 0;
    std::deque<std::string> tail_;
    std::atomic<bool> cancelled_{false};
    ChildProcess *process_ = nullptr;
    std::optional<BuildResult> result_;
};

// The build's progress on the console (--build-only), from the build's own thread
class ConsoleBuild final : public BuildProgress {
public:
    explicit ConsoleBuild(const fs::path &log_path) : log_(log_path, std::ios::trunc) {}
    void stage(std::string_view what) override { std::fprintf(stderr, "[%s] %.*s\n", kProductId, (int)what.size(), what.data()); }
    void steps(int done, int total) override {
        int tenth = done * 10 / total;
        if (tenth != last_tenth_) {
            last_tenth_ = tenth;
            std::fprintf(stderr, "[%s] %d / %d\n", kProductId, done, total);
        }
    }
    void log_line(std::string_view line) override { log_ << line << '\n'; }
    bool cancelled() const override { return false; }
    void running(ChildProcess *) override {}

private:
    std::ofstream log_;
    int last_tenth_ = -1;
};

// The build's progress as RecompLauncher's setup step reads it (--prepare): "progress 0.40 Building the game" on
// stdout, a line each time the stage or the whole percent changes; everything else goes on to `console`. From the
// build's own thread.
class ProgressLines final : public BuildProgress {
public:
    explicit ProgressLines(BuildProgress &console) : console_(console) {}
    void stage(std::string_view what) override {
        console_.stage(what);
        stage_ = what;
        print(fraction_);
    }
    void steps(int done, int total) override {
        console_.steps(done, total);
        if (total <= 0)
            return;
        // (the compiler's steps are most of the time; preparing before them and finishing after are a little each)
        double fraction = 0.05 + 0.9 * done / total;
        if ((int)(fraction * 100) != (int)(fraction_ * 100))
            print(fraction);
    }
    void log_line(std::string_view line) override { console_.log_line(line); }
    bool cancelled() const override { return console_.cancelled(); }
    void running(ChildProcess *process) override { console_.running(process); }

    // the last line: the game is ready to play
    static void print_done(const char *what) {
        std::printf("progress 1 %s\n", what);
        std::fflush(stdout);
    }

private:
    void print(double fraction) {
        fraction_ = fraction;
        std::printf("progress %.2f %s\n", fraction, stage_.c_str());
        std::fflush(stdout);
    }

    BuildProgress &console_;
    std::string stage_ = OWN_WORD("Starting");
    double fraction_ = 0;
};

// play, quit and restarted end the window: the game, nothing, or the new release started (this launcher exits)
enum class Screen { setup, building, build_failed, home, updating, update_failed, play, quit, restarted };

class Session final : private DiscKeeper {
public:
    Session(const Platform &platform, DataPaths paths, const LaunchOptions &options)
        : platform_(platform), paths_(std::move(paths)), options_(options) {}

    int run();
    int build_only();

private:
    // what is needed before play; the screen to show, or play when nothing is
    Screen first_screen();
    // the setup's pages this start needs: the disc when there is none to use, the options before the first game
    std::vector<std::unique_ptr<SetupPage>> setup_pages();
    // after the setup: on to the build, the game, or the launcher's home
    Screen after_setup();
    bool build_ready() const;
    fs::path build_dir() const { return paths_.builds / key_; }
    fs::path game_path() const { return build_dir() / platform_.game_program(); }

    // DiscKeeper, for the setup's disc page
    bool keep_disc(const fs::path &disc) override;
    // the disc the game chose for its next start (launcher.json's "disc", port/disc_list.hpp), kept when it can be played
    void take_disc_from_game();
    const std::string &why_not() const override { return disc_error_; }
    std::optional<fs::path> pick_disc_the_old_way() override { return platform_.pick_disc(); }

    void start_build();
    void remove_old_builds();
    // the window from `screen` until it closes; play, quit or restarted
    Screen show_window(Screen screen);
    int play();
    // an update to `tag` begun (self_update.h); a build going is stopped
    void start_update(std::string tag);
    // "The game stopped"; the tag of the release the player chose to update to there, or ""
    std::string show_game_stopped(int code, const std::vector<std::string> &argv); // (the game's, for a crash report)
    // A page's Update button, for a player whose game cannot get to its own offer: shown while a newer release is
    // known. Its tag when the player pressed it, else "".
    std::string update_button(Window &window);

    // a frame of each screen; returns the next screen
    Screen draw(Screen screen, Window &window);
    Screen draw_setup(Window &window);
    Screen draw_building(Window &window);
    Screen draw_build_failed(Window &window);
    Screen draw_home(Window &window);
    Screen draw_updating(Window &window);
    Screen draw_update_failed(Window &window);

    const Platform &platform_;
    DataPaths paths_;
    LaunchOptions options_;
    LauncherChoices choices_;
    UpdateCheck updates_;
    fs::path content_;
    std::string key_;
    std::string disc_error_;
    std::unique_ptr<SetupFlow> setup_;
    std::unique_ptr<Installation> installation_; // nullptr when this copy cannot update itself (why: no_update_why_)
    std::string no_update_why_;
    std::string update_tag_;
    std::unique_ptr<UpdateRun> update_;
    std::string update_why_; // update_failed: why
    std::string stopped_update_; // the release chosen on "The game stopped", for run()
    std::unique_ptr<BuildRun> build_;
    std::thread build_thread_;
};

// the text of every line of the release's manifest, or "" in a developer's content
std::string manifest_of(const fs::path &content) {
    return read_file(content / "manifest.txt").value_or("");
}

int Session::run() {
    // A mods site's link: the game's Mods tab installs it (port/include/port/mod_link_request.hpp). A game running
    // takes it within a second; else this start goes on as any other, and the game takes it when it starts.
    if (!options_.mod_link.empty()) {
        if (!port::mod_link_request_put(paths_.data, options_.mod_link)) {
            std::fprintf(stderr, "[%s] cannot hand %s to the game: %s cannot be written\n", kProductId,
                         options_.mod_link.c_str(), paths_.data.u8string().c_str());
        } else if (port::game_running(paths_.data)) {
            std::fprintf(stderr, "[%s] %s handed to the game running\n", kProductId, options_.mod_link.c_str());
            return 0;
        }
    }
    choices_ = read_choices(paths_.choices());
    std::error_code error;
    fs::create_directories(paths_.data, error);
    installation_ = platform_.installation(no_update_why_);
    if (installation_)
        installation_->remove_leftovers();
    if (launcher_version()[0]) // (a developer's build leaves the links to the release the player installed)
        platform_.register_mod_links();
    updates_.start(platform_, paths_, choices_, launcher_version());
    content_ = platform_.content_dir();
    std::string why;
    auto tools = platform_.toolchain(content_, why);
    key_ = build_key(launcher_version(), manifest_of(content_), tools ? tools->id : "none");
    if (!options_.disc.empty()) {
        keep_disc(fs::u8path(options_.disc));
    } else if (!choices_.disc.empty()) {
        if (!keep_disc(fs::u8path(choices_.disc)))
            disc_error_ = std::string(OWN_WORD("The disc you chose last time is gone or changed.")) + "\n" + disc_error_;
    }

    Screen screen = first_screen();
    // (an ask the last launcher did not see: it was ended while the game ran)
    if (auto tag = take_update_request(paths_)) {
        start_update(*tag);
        screen = Screen::updating;
    }
    int code = 0;
    for (;;) {
        if (screen != Screen::play)
            screen = show_window(screen);
        if (screen != Screen::play)
            break;
        code = play();
        take_disc_from_game(); // (its Language row may have chosen another release's disc for the next start)
        if (code == PORT_EXIT_RESTART) { // the player chose Restart Holyland (mod changes): the same game again
            std::fprintf(stderr, "[%s] the game asked to be started again\n", kProductId);
            code = 0;
            continue;
        }
        // the player chose Update in the game, which then quit, or on "The game stopped"
        auto tag = take_update_request(paths_);
        if (!tag && !stopped_update_.empty())
            tag = std::exchange(stopped_update_, std::string());
        if (!tag)
            break;
        start_update(*tag);
        screen = Screen::updating;
    }
    updates_.finish_within(kUpdateWaitMs);
    return screen == Screen::restarted ? 0 : code;
}

// "Holyland 0.2.0", or "Holyland (developer's build)"
std::string version_line(DiscLanguage language) {
    return launcher_version()[0] ? std::string(kProductName) + " " + launcher_version()
                                 : own_format(language, "%s (developer's build)", kProductName);
}

Screen Session::show_window(Screen screen) {
    std::string why;
    DiscLanguage language = player_language(paths_.data / "settings.json");
    std::string title = version_line(language);
    auto window = Window::open(title, language, why);
    if (!window) {
        std::fprintf(stderr, "[%s] cannot open the launcher's window: %s\n", kProductId, why.c_str());
        return Screen::quit;
    }
    // (the build needs no disc: it runs while the player goes through the setup)
    if (screen == Screen::building || (screen == Screen::setup && !build_ready()))
        start_build();
    while (screen != Screen::play && screen != Screen::quit && screen != Screen::restarted) {
        if (!window->begin_frame()) {
            if (build_)
                build_->cancel();
            screen = Screen::quit;
        } else {
            screen = draw(screen, *window);
            window->end_frame();
        }
    }
    if (build_thread_.joinable())
        build_thread_.join();
    return screen;
}

int Session::build_only() {
    std::error_code error;
    fs::create_directories(paths_.data, error);
    content_ = platform_.content_dir();
    std::string why;
    auto tools = platform_.toolchain(content_, why);
    key_ = build_key(launcher_version(), manifest_of(content_), tools ? tools->id : "none");
    if (build_ready()) {
        std::fprintf(stderr, "[%s] already built: %s\n", kProductId, game_path().u8string().c_str());
        if (options_.progress_lines)
            ProgressLines::print_done("Already built");
        return 0;
    }
    if (std::string left = remove_tree(build_dir()); !left.empty())
        std::fprintf(stderr, "[%s] %s\n", kProductId, left.c_str());
    ConsoleBuild console(paths_.build_log());
    ProgressLines lines(console);
    BuildProgress &progress = options_.progress_lines ? static_cast<BuildProgress &>(lines) : console;
    BuildResult result =
        platform_.build_strategy().build(platform_, BuildRequest{content_, build_dir(), launcher_version()}, progress);
    if (!result.ok) {
        std::fprintf(stderr, "[%s] %s (the whole output: %s)\n", kProductId, result.message.c_str(),
                     paths_.build_log().u8string().c_str());
        return 1;
    }
    remove_old_builds();
    std::fprintf(stderr, "[%s] built: %s\n", kProductId, game_path().u8string().c_str());
    if (options_.progress_lines)
        ProgressLines::print_done("Built");
    return 0;
}

// a log's lines as paragraphs
template <typename Lines> std::string log_rml(const Lines &lines) {
    std::string rml;
    for (const std::string &line : lines)
        rml += "<p>" + rml_escaped(line) + "</p>";
    return rml;
}

void open_folder(const fs::path &folder) {
    if (!SDL_OpenURL(("file:///" + folder.generic_u8string()).c_str()))
        std::fprintf(stderr, "[%s] cannot open %s: %s\n", kProductId, folder.u8string().c_str(), SDL_GetError());
}

Screen Session::first_screen() {
    if (build_ready()) // what an earlier start could not remove (Windows players found every old build left behind, #247)
        remove_old_builds();
    setup_ = std::make_unique<SetupFlow>(setup_pages());
    if (!setup_->finished())
        return Screen::setup;
    if (options_.show_launcher)
        return Screen::home;
    return build_ready() ? Screen::play : Screen::building;
}

// The pages, in order: a new page is a line here (setup_pages.h)
std::vector<std::unique_ptr<SetupPage>> Session::setup_pages() {
    std::vector<std::unique_ptr<SetupPage>> pages;
    if (!disc_error_.empty() || choices_.disc.empty())
        pages.push_back(make_disc_page(*this));
    if (!choices_.setup_done) {
        // the options to pick before the first game: a line each, such as pages.push_back(make_..._page(...));
    }
    return pages;
}

Screen Session::after_setup() {
    setup_.reset();
    if (!choices_.setup_done) {
        choices_.setup_done = true;
        write_choices(paths_.choices(), choices_);
    }
    if (options_.show_launcher)
        return Screen::home;
    if (build_) // started with the setup: done, failed or still going, its screen says which
        return Screen::building;
    if (build_ready())
        return Screen::play;
    start_build();
    return Screen::building;
}

bool Session::build_ready() const {
    std::error_code error;
    return fs::is_regular_file(game_path(), error);
}

bool Session::keep_disc(const fs::path &path) {
    DiscCheck check = check_disc(path);
    if (check.verdict != DiscVerdict::ok) {
        disc_error_ = check.message;
        return false;
    }
    disc_error_.clear();
    std::string meant = disc_meant(path).u8string();
    if (choices_.disc != meant) {
        choices_.disc = meant;
        write_choices(paths_.choices(), choices_);
    }
    // (the discs the player added, for the game's Language row: port/disc_list.hpp)
    port::DiscList list = port::disc_list_load(paths_.data);
    const port::KnownDisc *known = port::disc_list_release(list, check.serial);
    if (known == nullptr || known->path != meant || list.playing != meant) {
        list = port::disc_list_with(std::move(list), {meant, check.serial, check.languages});
        list.playing = meant;
        port::disc_list_save(paths_.data, list);
    }
    return true;
}

void Session::take_disc_from_game() {
    std::string chosen = read_choices(paths_.choices()).disc;
    if (chosen.empty() || chosen == choices_.disc)
        return;
    std::string kept_error = disc_error_;
    if (keep_disc(fs::u8path(chosen))) {
        std::fprintf(stderr, "[%s] the game chose the disc %s\n", kProductId, chosen.c_str());
        return;
    }
    std::fprintf(stderr, "[%s] the disc the game chose cannot be played (%s): %s again\n", kProductId,
                 disc_error_.c_str(), choices_.disc.c_str());
    disc_error_ = kept_error;
    write_choices(paths_.choices(), choices_);
}

void Session::start_build() {
    if (build_thread_.joinable()) { // a build already going (Rebuild from home while the setup's runs): it starts over
        build_->cancel();
        build_thread_.join();
    }
    remove_tree(build_dir());
    build_ = std::make_unique<BuildRun>(paths_.build_log());
    BuildRequest request{content_, build_dir(), launcher_version()};
    BuildRun *run = build_.get();
    const Platform &platform = platform_;
    // the build's thread
    build_thread_ = std::thread([run, request, &platform] {
        BuildResult result = platform.build_strategy().build(platform, request, *run);
        run->finish(std::move(result));
    });
}

// the builds of other releases, and the objects of this one if their removal failed (build_local.cpp)
void Session::remove_old_builds() {
    std::error_code error;
    std::vector<fs::path> old = {build_dir() / "obj"};
    for (fs::directory_iterator it(paths_.builds, error), end; !error && it != end; it.increment(error)) {
        if (it->path().filename() != key_ && it->is_directory(error))
            old.push_back(it->path());
    }
    for (const fs::path &dir : old) {
        if (std::string left = remove_tree(dir); !left.empty()) // (one still in use stays until a later start)
            std::fprintf(stderr, "[%s] %s\n", kProductId, left.c_str());
    }
}

int Session::play() {
    ProcessSpec spec;
    spec.argv = {game_path().u8string(), "--disc", choices_.disc};
    spec.argv.insert(spec.argv.end(), options_.game_args.begin(), options_.game_args.end());
    // the player's working folder, so that paths given after "--" mean what they meant there
    spec.capture_output = true;
    spec.stop_with_children = false;
    // the game's log: where the game's Report an Issue reads it (port/report/problem_report.cpp); the run before
    // kept as game.prev.log, for a report made after a crash
    std::error_code moved;
    fs::rename(paths_.game_log(), paths_.game_prev_log(), moved);
    spec.env.emplace_back("KF4_GAME_LOG", paths_.game_log().u8string());
    spec.env.emplace_back("KF4_LAUNCHER", "1"); // (Restart Holyland: PORT_EXIT_RESTART, and run() starts it again)
    std::string why;
    auto game = platform_.start(spec, why);
    if (!game) {
        std::fprintf(stderr, "[%s] cannot start the game: %s\n", kProductId, why.c_str());
        return 1;
    }
    // the game's messages: on the launcher's console, and in game.log for a bug report
    std::ofstream log(paths_.game_log(), std::ios::trunc);
    while (auto line = game->read_line()) {
        std::fprintf(stdout, "%s\n", line->c_str());
        log << *line << '\n' << std::flush; // (whole lines in the file as they come: the game's report reads it)
    }
    int code = game->wait();
    if (code != 0) {
        // (in the log too: a crash the game cannot report itself, a stack overflow or a fast fail, leaves only this)
        std::string stopped = std::string("[") + kProductId + "] the game stopped: " + platform_.describe_exit(code);
        std::fprintf(stdout, "%s\n", stopped.c_str());
        log << stopped << '\n';
    }
    std::fflush(stdout);
    log.close();
    if (code != 0 && code != PORT_EXIT_RESTART)
        stopped_update_ = show_game_stopped(code, spec.argv);
    return code;
}

// The game's command line as one line, for a report
std::string command_line_of(const std::vector<std::string> &argv) {
    std::string line;
    for (const std::string &arg : argv) {
        if (!line.empty())
            line += ' ';
        line += arg.find(' ') != std::string::npos ? "\"" + arg + "\"" : arg;
    }
    return line;
}

// Report the problem: the crash report made, the issue form and the report's folder opened; what the page says
std::string report_crash(const DataPaths &paths, const CrashFacts &facts) {
    const std::optional<CrashReport> made = make_crash_report(paths, facts);
    if (!made)
        return std::string(OWN_WORD("The report could not be saved.")) + "\n" + (paths.data / "reports").u8string();
    std::fprintf(stderr, "[%s] crash report saved: %s\n", kProductId, made->zip.u8string().c_str());
    if (!report::keep_link_instead(made->zip, made->url)) {
        if (!SDL_OpenURL(made->url.c_str()))
            std::fprintf(stderr, "[%s] the browser did not open: %s\n", kProductId, SDL_GetError());
        open_folder(made->zip.parent_path());
    }
    return std::string(OWN_WORD("Saved. Drag it into the issue form your browser opened.")) + "\n" + made->zip.u8string();
}

std::string Session::update_button(Window &window) {
    std::string tag = updates_.newer_tag();
    window.set_text("update", own_format(window.language(), "Update to %s", tag.c_str()));
    window.set_classes("update", tag.empty() ? "button hidden" : "button main");
    return window.take_action("update") && !tag.empty() ? tag : std::string();
}

std::string Session::show_game_stopped(int code, const std::vector<std::string> &argv) {
    std::string why;
    auto window = Window::open(kProductName, player_language(paths_.data / "settings.json"), why);
    if (!window)
        return {};
    std::deque<std::string> tail;
    if (auto text = read_file(paths_.game_log())) {
        std::size_t at = 0;
        while (at < text->size()) {
            std::size_t end = text->find('\n', at);
            if (end == std::string::npos)
                end = text->size();
            tail.emplace_back(text->substr(at, end - at));
            if (tail.size() > kLogLinesShown)
                tail.pop_front();
            at = end + 1;
        }
    }
    while (window->begin_frame()) {
        window->show_page("stopped.rml");
        window->set_text("why", "(" + platform_.describe_exit(code) + ")");
        window->set_rml("log", log_rml(tail));
        window->scroll_to_end("log");
        if (window->take_action("open-folder"))
            open_folder(paths_.data);
        if (window->take_action("report"))
            window->set_text("report-note", report_crash(paths_, {platform_.describe_exit(code), command_line_of(argv),
                                                                   launcher_version()}));
        if (std::string tag = update_button(*window); !tag.empty())
            return tag;
        if (window->take_action("close"))
            break;
        window->end_frame();
    }
    return {};
}

Screen Session::draw(Screen screen, Window &window) {
    Screen next = screen;
    switch (screen) {
    case Screen::setup:
        next = draw_setup(window);
        break;
    case Screen::building:
        next = draw_building(window);
        break;
    case Screen::build_failed:
        next = draw_build_failed(window);
        break;
    case Screen::home:
        next = draw_home(window);
        break;
    case Screen::updating:
        next = draw_updating(window);
        break;
    case Screen::update_failed:
        next = draw_update_failed(window);
        break;
    case Screen::play:
    case Screen::quit:
    case Screen::restarted:
        break;
    }
    return next;
}

// The logo, the page, and at the foot the version, the page's place in the row and the way back
Screen Session::draw_setup(Window &window) {
    window.show_page("setup.rml");
    if (window.take_action("back"))
        setup_->back();
    setup_->answer(setup_->page().draw(window));
    if (setup_->finished())
        return after_setup();
    window.set_text("version", version_line(window.language()));
    std::string dots;
    for (std::size_t i = 0; setup_->page_count() > 1 && i < setup_->page_count(); i++)
        dots += i == setup_->page_number() ? "<span class=\"dot here\"></span>" : "<span class=\"dot\"></span>";
    window.set_rml("dots", dots);
    window.set_classes("back", setup_->can_go_back() ? "button" : "button hidden");
    return Screen::setup;
}

Screen Session::draw_building(Window &window) {
    BuildRun::View view = build_->view();
    if (view.result) {
        if (build_thread_.joinable())
            build_thread_.join();
        if (!view.result->ok)
            return Screen::build_failed;
        remove_old_builds();
        return options_.show_launcher ? Screen::home : Screen::play;
    }
    if (window.take_action("cancel")) {
        build_->cancel();
        if (build_thread_.joinable())
            build_thread_.join();
        return Screen::quit;
    }
    window.show_page("building.rml");
    if (view.total > 0) {
        window.set_text("stage", own_format(window.language(), "%s: %d of %d",
                                            own_text_in(view.stage.c_str(), window.language()), int(view.done),
                                            int(view.total)));
        window.set_rml("bar", "<div style=\"width: " + std::to_string(view.done * 100 / view.total) + "%\"></div>");
    } else {
        window.set_text("stage", view.stage);
        window.set_rml("bar", "");
    }
    window.set_rml("log", log_rml(view.tail));
    window.scroll_to_end("log");
    return Screen::building;
}

Screen Session::draw_build_failed(Window &window) {
    BuildRun::View view = build_->view();
    if (window.take_action("try-again")) {
        start_build();
        return Screen::building;
    }
    if (window.take_action("copy-log")) {
        if (auto text = read_file(paths_.build_log()))
            SDL_SetClipboardText(text->c_str());
    }
    if (window.take_action("open-folder"))
        open_folder(paths_.data);
    if (window.take_action("close"))
        return Screen::quit;
    window.show_page("failed.rml");
    if (std::string tag = update_button(window); !tag.empty()) {
        start_update(tag);
        return Screen::updating;
    }
    window.set_text("message", view.result ? view.result->message : "");
    window.set_rml("log", log_rml(view.tail));
    window.scroll_to_end("log");
    return Screen::build_failed;
}

Screen Session::draw_home(Window &window) {
    if (window.take_action("play")) {
        if (build_ready())
            return Screen::play;
        options_.show_launcher = false; // after the build, play
        if (!build_thread_.joinable()) // (else the setup's build is going, or done and not yet seen)
            start_build();
        return Screen::building;
    }
    if (window.take_action("change-disc")) {
        std::vector<std::unique_ptr<SetupPage>> disc_only;
        disc_only.push_back(make_disc_page(*this));
        setup_ = std::make_unique<SetupFlow>(std::move(disc_only));
        return Screen::setup;
    }
    if (window.take_action("rebuild")) {
        start_build();
        return Screen::building;
    }
    if (window.take_action("open-folder"))
        open_folder(paths_.data);
    if (window.take_action("toggle-updates")) {
        choices_.update_check = !choices_.update_check;
        write_choices(paths_.choices(), choices_);
    }
    window.show_page("home.rml");
    if (std::string tag = update_button(window); !tag.empty()) {
        start_update(tag);
        return Screen::updating;
    }
    window.set_text("disc", own_format(window.language(), "Disc: %s", choices_.disc.c_str()));
    window.set_text("updates-check", choices_.update_check ? "Check for updates: on" : "Check for updates: off");
    window.set_text("version", version_line(window.language()));
    return Screen::home;
}

void Session::start_update(std::string tag) {
    if (build_thread_.joinable()) { // (its result is not needed: the new release builds its own)
        build_->cancel();
        build_thread_.join();
    }
    build_.reset();
    update_.reset();
    update_tag_ = std::move(tag);
    update_why_.clear();
    if (!installation_) {
        update_why_ = std::string(OWN_WORD("This copy of Holyland cannot update itself.")) + "\n" + no_update_why_;
        return;
    }
    std::fprintf(stderr, "[%s] updating to %s\n", kProductId, update_tag_.c_str());
    std::string agent = std::string(kProductId) + "-launcher/" + (launcher_version()[0] ? launcher_version() : "dev");
    update_ = std::make_unique<UpdateRun>(platform_, *installation_, update_tag_, launcher_version(), agent);
}

// "12.3 MB"
std::string megabytes(std::uint64_t bytes, DiscLanguage language) {
    return own_format(language, "%.1f MB", (double)bytes / (1024.0 * 1024.0));
}

Screen Session::draw_updating(Window &window) {
    if (!update_)
        return Screen::update_failed;
    UpdateRun::View view = update_->view();
    if (view.state == UpdateRun::State::failed) {
        update_why_ = view.why;
        std::fprintf(stderr, "[%s] the update stopped: %s\n", kProductId, update_why_.c_str());
        return Screen::update_failed;
    }
    if (view.state == UpdateRun::State::ready) {
        std::string why = update_->install(options_.args);
        if (why.empty()) {
            std::fprintf(stderr, "[%s] %s is in place; starting it\n", kProductId, update_tag_.c_str());
            return Screen::restarted;
        }
        update_why_ = why;
        std::fprintf(stderr, "[%s] the update could not be put in place: %s\n", kProductId, why.c_str());
        return Screen::update_failed;
    }
    if (window.take_action("cancel")) {
        update_.reset();
        return Screen::home;
    }
    window.show_page("updating.rml");
    DiscLanguage language = window.language();
    window.set_text("heading", own_format(language, "Updating to %s %s", kProductName, update_tag_.c_str()));
    const char *stage = own_text_in(view.stage.c_str(), language);
    if (view.total_bytes > 0) {
        window.set_text("stage", own_format(language, "%s: %s of %s", stage, megabytes(view.done_bytes, language).c_str(),
                                            megabytes(view.total_bytes, language).c_str()));
        window.set_rml("bar", "<div style=\"width: " + std::to_string(view.done_bytes * 100 / view.total_bytes) + "%\"></div>");
    } else {
        window.set_text("stage", view.done_bytes > 0 ? std::string(stage) + ": " + megabytes(view.done_bytes, language)
                                                     : std::string(stage));
        window.set_rml("bar", "");
    }
    return Screen::updating;
}

Screen Session::draw_update_failed(Window &window) {
    if (window.take_action("try-again")) {
        start_update(update_tag_);
        return Screen::updating;
    }
    if (window.take_action("download-page")) {
        std::string page = "https://github.com/" UPDATE_REPOSITORY "/releases/tag/" + update_tag_;
        if (!SDL_OpenURL(page.c_str()))
            std::fprintf(stderr, "[%s] cannot open %s: %s\n", kProductId, page.c_str(), SDL_GetError());
    }
    if (window.take_action("play")) {
        update_.reset();
        if (build_ready())
            return Screen::play;
        options_.show_launcher = false;
        start_build();
        return Screen::building;
    }
    if (window.take_action("close"))
        return Screen::quit;
    window.show_page("update_failed.rml");
    window.set_text("message", update_why_);
    return Screen::update_failed;
}

} // namespace

int run_session(const LaunchOptions &options) {
    const Platform &platform = this_platform();
    platform.attach_console();
    std::fprintf(stderr, "[%s] %s\n", kProductId, launcher_version()[0] ? launcher_version() : "developer's build");
    auto paths = data_paths();
    if (!paths) {
        std::fprintf(stderr, "[%s] the data folder's path is too long (KF4_DATA_DIR, APPDATA or HOME)\n", kProductId);
        return 1;
    }
    Session session(platform, *paths, options);
    return options.build_only ? session.build_only() : session.run();
}

} // namespace launcher
