#include "mods/mods.h"

int main(int argc, char** argv) {
    gbarecomp::RunOptions opts;
    opts.builtin_game_name = "Slug Extra Advance";
    opts.builtin_rom_sha1 = "0719aee29b0da365e7ad52bb0ae9545bcd377152";
    opts.builtin_rom_crc32 = 0x3806F4AEu;
    msa::load_settings(argc > 0 ? argv[0] : "");
    msa::configure_features(opts);
    std::vector<char*> arguments = msa::arguments_with_settings(argc, argv);
    const int result = gbarecomp::run_game(static_cast<int>(arguments.size()) - 1, arguments.data(), opts);
    msa::finish_saving();
    return result;
}
