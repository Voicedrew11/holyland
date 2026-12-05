// group_skin_passes (port/gs/scene/scn_group.h)
#include "scn_group.h"

#include <cstdio>
#include <string>
#include <vector>

namespace {

struct Fake {
    scn::SkinPass skin_pass;
    char name;
};

// "AaBb.Cc": capitals skins, small letters shines, anything else unmarked
std::string grouped(const std::string &in) {
    std::vector<Fake> draws;
    for (char c : in) {
        draws.push_back({c >= 'A' && c <= 'Z'   ? scn::SkinPass::skin
                         : c >= 'a' && c <= 'z' ? scn::SkinPass::shine
                                                : scn::SkinPass::none,
                         c});
    }
    scn::group_skin_passes(std::span<Fake>(draws));
    std::string out;
    for (const Fake &d : draws) {
        out += d.name;
    }
    return out;
}

} // namespace

int main() {
    const char *cases[][2] = {{"", ""},       {"..", ".."},           {"AaBbCc", "ABCabc"},
                              {"AaBb.CcDd", "ABab.CDcd"}, {".Aa.", ".Aa."}, {"AaBb1CcDd2", "ABab1CDcd2"}};
    int failed = 0;
    for (const auto &c : cases) {
        const std::string out = grouped(c[0]);
        if (out != c[1]) {
            std::fprintf(stderr, "grouped(\"%s\") = \"%s\", not \"%s\"\n", c[0], out.c_str(), c[1]);
            failed++;
        }
    }
    return failed != 0;
}
