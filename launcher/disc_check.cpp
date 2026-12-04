// The disc check (disc_check.h)
#include "disc_check.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <memory>
#include <optional>
#include <system_error>
#include <vector>

#include "launcher_files.h"

#include "port/own_text.h" // OWN_WORD

extern "C" {
#include "port/disc_image.h"
#include "port/disc_release.h"
#include "port/iso9660.h"
}

namespace launcher {

namespace fs = std::filesystem;

namespace {

constexpr std::uint32_t kMaxSystemCnf = 4096;

std::string upper(std::string_view text) {
    std::string out(text);
    for (char &c : out)
        c = (char)std::toupper((unsigned char)c);
    return out;
}

// what "BOOT2 = cdrom0:\SLUS_203.18;1" boots: "SLUS_203.18" (port/disc_release.h)
std::string boot_of(std::string_view system_cnf) {
    char boot[64];
    disc_boot_of(system_cnf.data(), system_cnf.size(), boot, sizeof(boot));
    return boot;
}

struct FileCloser {
    void operator()(FILE *f) const { std::fclose(f); }
};

struct ImageCloser {
    void operator()(DiscImage *image) const { disc_image_close(image); }
};

struct IsoListing {
    std::uint32_t system_cnf_lsn = 0;
    std::uint32_t system_cnf_size = 0;
    bool has_system_cnf = false;
    std::vector<std::string> paths; // every file's, upper case: "\DATA\KF4_FRA.DAT"
};

void note_file(void *context, const char *path, std::uint32_t lsn, std::uint32_t size) {
    auto *listing = static_cast<IsoListing *>(context);
    std::string name = upper(path);
    if (name == "\\SYSTEM.CNF") {
        listing->has_system_cnf = true;
        listing->system_cnf_lsn = lsn;
        listing->system_cnf_size = size;
    }
    listing->paths.push_back(name);
}

// whether a list of upper-case paths holds one (port/disc_release.h's DiscHasFile)
int listed(const char *path, void *context) {
    const auto *paths = static_cast<const std::vector<std::string> *>(context);
    return std::find(paths->begin(), paths->end(), upper(path)) != paths->end();
}

// whether the disc has a data archive: DATA\KF4.DAT, or the European release's DATA\KF4_ENG.DAT and the others
bool has_archive(const std::string &boot, std::vector<std::string> &paths) {
    DiscArchive archives[DISC_LANGUAGE_COUNT];
    return disc_archives_of(boot.c_str(), listed, &paths, archives) > 0;
}

DiscCheck check_image(const fs::path &path) {
    FILE *file = open_file(path, "rb");
    if (file == nullptr)
        return {DiscVerdict::unreadable, OWN_WORD("The disc image cannot be opened."), {}};
    DiscImage *opened = nullptr;
    DiscImageResult result = disc_image_open(file, &opened); // (owns the file from here)
    if (result != DISC_IMAGE_OK) {
        // (the reason in the image reader's own words, a line under the sentence)
        return {DiscVerdict::unreadable,
                std::string(OWN_WORD("The disc image cannot be read.")) + "\n" + disc_image_result_text(result), {}};
    }
    std::unique_ptr<DiscImage, ImageCloser> image(opened);
    IsoListing listing;
    if (iso9660_list(image.get(), nullptr, note_file, &listing) != ISO9660_OK)
        return {DiscVerdict::unreadable,
                OWN_WORD("This file is not a disc image the game can read. Use an ISO (.iso) or CHD (.chd) image of "
                         "the disc."),
                {}};
    std::string system_cnf;
    if (listing.has_system_cnf && listing.system_cnf_size <= kMaxSystemCnf) {
        std::uint32_t sectors = (listing.system_cnf_size + ISO9660_SECTOR_SIZE - 1) / ISO9660_SECTOR_SIZE;
        std::string buffer((std::size_t)(sectors ? sectors : 1) * ISO9660_SECTOR_SIZE, '\0');
        if (disc_image_read(image.get(), listing.system_cnf_lsn, sectors, buffer.data()))
            system_cnf = buffer.substr(0, listing.system_cnf_size);
    }
    return judge_disc(system_cnf, has_archive(boot_of(system_cnf), listing.paths));
}

// a file in `dir` by name in any case
std::optional<fs::path> find_any_case(const fs::path &dir, std::string_view name) {
    std::error_code error;
    for (fs::directory_iterator it(dir, error), end; !error && it != end; it.increment(error)) {
        if (upper(it->path().filename().u8string()) == upper(name))
            return it->path();
    }
    return std::nullopt;
}

DiscCheck check_folder(const fs::path &dir) {
    std::string system_cnf;
    if (auto file = find_any_case(dir, "SYSTEM.CNF")) {
        std::error_code error;
        if (fs::file_size(*file, error) <= kMaxSystemCnf && !error) {
            std::unique_ptr<FILE, FileCloser> f(open_file(*file, "rb"));
            char buffer[kMaxSystemCnf];
            if (f)
                system_cnf.assign(buffer, std::fread(buffer, 1, sizeof(buffer), f.get()));
        }
    }
    std::vector<std::string> paths;
    std::error_code error;
    if (auto data = find_any_case(dir, "DATA"))
        for (fs::directory_iterator it(*data, error), end; !error && it != end; it.increment(error))
            paths.push_back("\\DATA\\" + upper(it->path().filename().u8string()));
    return judge_disc(system_cnf, has_archive(boot_of(system_cnf), paths));
}

} // namespace

fs::path disc_meant(const fs::path &path) {
    std::error_code error;
    if (fs::is_regular_file(path, error) && upper(path.filename().u8string()) == "SYSTEM.CNF")
        return path.parent_path();
    return path;
}

namespace {

// (a message is a sentence a line, each translated whole where it is shown: launcher/window.h's set_text)
constexpr const char *kNeeded = OWN_WORD("Holyland plays the North American (SLUS-20318), European (SLES-50920) and "
                                         "Japanese (SLPS-25057) releases.");

// What a release Holyland does not know is, by its PS2 product code's prefix ("SLPS_250.57": a Japanese one)
std::string unknown_release(std::string_view boot) {
    struct Prefix {
        std::string_view code;
        const char *sentence;
    };
    static const Prefix kPrefixes[] = {
        {"SLUS", OWN_WORD("This is a North American release of King's Field IV that Holyland does not know.")},
        {"SCUS", OWN_WORD("This is a North American release of King's Field IV that Holyland does not know.")},
        {"SLES", OWN_WORD("This is a European release of King's Field IV that Holyland does not know.")},
        {"SCES", OWN_WORD("This is a European release of King's Field IV that Holyland does not know.")},
        {"SLPS", OWN_WORD("This is a Japanese release of King's Field IV that Holyland does not know.")},
        {"SLPM", OWN_WORD("This is a Japanese release of King's Field IV that Holyland does not know.")},
        {"SCPS", OWN_WORD("This is a Japanese release of King's Field IV that Holyland does not know.")},
        {"SLKA", OWN_WORD("This is a Korean release of King's Field IV that Holyland does not know.")}};
    std::string code = upper(std::string(boot.substr(0, 4)));
    for (const Prefix &prefix : kPrefixes)
        if (code == prefix.code)
            return prefix.sentence;
    return OWN_WORD("This is a release of King's Field IV that Holyland does not know.");
}

} // namespace

DiscCheck judge_disc(std::string_view system_cnf, bool has_archive) {
    std::string boot = boot_of(system_cnf);
    const DiscRelease *release = disc_release_by_boot(boot.c_str());
    if (release != nullptr && !has_archive)
        return {DiscVerdict::not_kf4,
                OWN_WORD("This is King's Field IV's disc, but its DATA folder has no game data: the copy is "
                         "incomplete. Copy the whole disc again."),
                boot};
    if (system_cnf.empty())
        return {DiscVerdict::not_kf4, OWN_WORD("This is not a PlayStation 2 disc: it has no SYSTEM.CNF."), boot};
    if (!has_archive)
        return {DiscVerdict::not_kf4,
                std::string(OWN_WORD("This is a PlayStation 2 disc, but not King's Field IV.")) +
                    (boot.empty() ? std::string() : "\n" + boot) + "\n" + kNeeded,
                boot};
    if (release == nullptr) {
        return {DiscVerdict::other_release,
                unknown_release(boot) + (boot.empty() ? std::string() : "\n" + boot) + "\n" + kNeeded, boot};
    }
    return {DiscVerdict::ok, {}, boot};
}

DiscCheck check_disc(const fs::path &given) {
    fs::path path = disc_meant(given);
    std::error_code error;
    if (path.empty() || !fs::exists(path, error))
        return {DiscVerdict::missing, std::string(OWN_WORD("There is no disc there.")) + "\n" + path.u8string(), {}};
    if (fs::is_directory(path, error))
        return check_folder(path);
    return check_image(path);
}

} // namespace launcher
