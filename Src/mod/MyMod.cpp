#include "mod/MyMod.h"

#include <array>
#include <filesystem>
#include <fstream>
#include <string>

#include <pl/Mod.hpp>

namespace clange_me {

// Checks the player's own ROM. The ROM is never bundled with the mod.
static std::string checkRom(const std::filesystem::path &rom) {
    std::ifstream in(rom, std::ios::binary);
    if (!in) return "ROM not found. Copy your US ROM to: " + rom.string();
    std::array<unsigned char, 64> h{};
    if (!in.read(reinterpret_cast<char *>(h.data()), h.size())) return "ROM too small";
    std::error_code ec;
    if (std::filesystem::file_size(rom, ec) != 8388608 || ec) return "Wrong ROM size (need 8 MB)";
    if (h[0] != 0x80 || h[1] != 0x37 || h[2] != 0x12 || h[3] != 0x40) return "Not a .z64 ROM";
    if (std::string(reinterpret_cast<char *>(&h[32]), 14) != "SUPER MARIO 64" || h[62] != 'E')
        return "Not the US version";
    return "ROM OK";
}

ClangeMeMod &ClangeMeMod::instance() {
    static ClangeMeMod instance;
    return instance;
}

ClangeMeMod::ClangeMeMod() : mSelf(*ll::mod::NativeMod::current()) {}

bool ClangeMeMod::load() {
    auto &self = getSelf();
    std::error_code ec;
    std::filesystem::create_directories(self.getDataDir(), ec);
    std::filesystem::create_directories(self.getConfigDir(), ec);

    mConfigFile.emplace();
    if (!mConfigFile->load()) return false;
    mConfig = mConfigFile->value();

    const auto result = checkRom(self.getDataDir() / "sm64.z64");
    std::ofstream(self.getDataDir() / "rom_check.txt") << result << '\n';
    self.getLogger().info("Mario stage 1: {}", result);
    return true;
}

bool ClangeMeMod::enable() { return true; }
bool ClangeMeMod::disable() { return true; }

bool ClangeMeMod::unload() {
    mConfigFile.reset();
    return true;
}

} // namespace clange_me
