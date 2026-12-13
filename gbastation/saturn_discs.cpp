#include "saturn_discs.h"
#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace {
struct Disc { std::string path, label; uint32_t tag; };
std::vector<Disc> discs;
unsigned current;

std::string extension(const std::filesystem::path& path) {
    auto ext = path.extension().u8string();
    std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c) {return char(std::tolower(c));});
    return ext;
}
}

const char *woplay_disc_load(const char *content) {
    discs.clear();
    current = 0;
    const auto playlist = std::filesystem::u8path(content);
    if (extension(playlist) != ".m3u") return content;
    std::ifstream in(playlist, std::ios::binary);
    std::vector<Disc> entries;
    for (std::string line; std::getline(in, line);) {
        if (line.compare(0,3,"\xef\xbb\xbf") == 0) line.erase(0,3);
        const auto first = line.find_first_not_of(" \t\r");
        if (first == std::string::npos || line[first] == '#') continue;
        line = line.substr(first, line.find_last_not_of(" \t\r") - first + 1);
        std::replace(line.begin(), line.end(), '\\', '/');
        const auto entry = std::filesystem::u8path(line).lexically_normal();
        const auto file = playlist.parent_path() / entry;
        const auto ext = extension(file);
        if (ext != ".cue" && ext != ".iso" && ext != ".chd" && ext != ".mds" && ext != ".ccd" && ext != ".bin") return nullptr;
        std::error_code error;
        if (!std::filesystem::is_regular_file(file, error)) return nullptr;
        uint32_t tag = 2166136261u;
        for (unsigned char c : entry.generic_u8string()) tag = (tag ^ c) * 16777619u;
        if (std::any_of(entries.begin(), entries.end(), [tag](const Disc& disc){ return tag == disc.tag; })) return nullptr;
        entries.push_back({file.generic_u8string(),entry.filename().u8string(),tag});
    }
    if (!in.eof() || entries.empty()) return nullptr;
    discs = std::move(entries);
    return discs.front().path.c_str();
}

unsigned woplay_disc_count(void) { return unsigned(discs.size()); }
unsigned woplay_disc_index(void) { return current; }
const char *woplay_disc_label(unsigned index) { return discs.at(index).label.c_str(); }
uint32_t woplay_disc_tag(void) { return discs.at(current).tag; }

bool woplay_select_disc(unsigned index) {
    if (index >= discs.size()) return false;
    if (current == index) return true;
    if (!woplay_mount_disc(discs[index].path.c_str())) {
        woplay_mount_disc(discs[current].path.c_str());
        return false;
    }
    current = index;
    return true;
}

bool woplay_restore_disc(uint32_t tag) {
    for (unsigned i = 0; i < discs.size(); ++i)
        if (discs[i].tag == tag) return woplay_select_disc(i);
    return false;
}
