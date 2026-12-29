// What the setup does, apart from its window: it looks at the ROM and the BIOS that somebody chose, makes the game out of them with the small compiler that
// comes in kit/, tries it, and puts it in a folder. It asks for no administrator's rights, sends nothing anywhere and leaves the registry alone.
#pragma once

#include <atomic>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <map>
#include <string>
#include <vector>

namespace setup {

using Path = std::filesystem::path;
using Bytes = std::vector<std::uint8_t>;

// This port's name. The game it makes, and the ROM it needs, are Metal Slug Advance.
inline const wchar_t* const kName = L"Slug Extra Advance";

// The languages of all that is shown, with setup/texts.txt. The game's own menus are in English.
struct Language {
    std::string code;
    std::wstring name;
    unsigned short primary;  // Windows' number for it.
    std::wstring face;       // A typeface that has its letters.
};
const std::vector<Language>& languages();
const Language& language();
void set_language(const std::string& code);
void use_language_of_windows();
// A text in the language now, by its English.
const wchar_t* tr(const wchar_t* english);
// With %1 changed for something.
std::wstring sentence(const wchar_t* format, const std::wstring& one);

// What went wrong, told so that whoever installs can do something about it.
struct Failed {
    std::wstring says;
};
struct Cancelled {};

// A ROM or a BIOS, or the zip that has it: whether it is the one needed, and if not, what it is.
struct Checked {
    bool good = false;
    std::wstring says;
    Bytes bytes;
};
Checked check_rom(const Path& file);
Checked check_bios(const Path& file);

// Where the game is inside of the folder where it is installed. The exe beside it is this program again, as the launcher.
inline const wchar_t* const kGameExe = L"game\\SlugExtraAdvance.exe";
inline const wchar_t* const kLauncherExe = L"Slug Extra Advance.exe";
bool is_installed(const Path& folder);

enum class Step { Kit, Code, Compile, Link, Try, Copy, Mods, Count };

// What the window asks for as it goes: one writes, in the thread that installs.
struct Report {
    std::function<void(Step step, double part, int seconds_left)> at;
    std::function<void(const std::wstring& line)> log;
    std::atomic<bool>* cancel = nullptr;
};

struct Order {
    Path exe;     // This program's own file.
    Bytes rom, bios;
    Path folder;  // Where to.
    int jobs = 0;  // How many files at once, or 0 for what this PC can take.
};

// The code of the game that was compiled the last time stays in the folder, in parts/, with what each file of it was made from: an update compiles only what is another, most times
// nothing, and joins it with what is new, in seconds. In here, the ROM and the BIOS that an installed game has, to update it with nothing to choose.
inline const wchar_t* const kParts = L"parts";
Path rom_of(const Path& folder);
Path bios_of(const Path& folder);
// The game that is installed, by the shortcut on the desktop or in the folder that is proposed, or nothing.
Path installed_game();

// All of it. It throws Failed or Cancelled, and until its last step it has written nothing in the folder.
void install(const Order& order, const Report& report);

// A zip with pictures, sounds or music goes in mods/, in a folder of its own. It gives back that folder's name.
std::string install_mod(const Path& zip, const Path& folder, const Report& report);
struct Mod {
    std::string name;
    std::wstring title;
    bool on = true;
};
std::vector<Mod> mods_in(const Path& folder);
// An add-on's title, from its mod.txt, in the language now.
std::wstring title_of(const Bytes& card, const std::wstring& otherwise);

// A line of an ini file: the rest of it stays as it is.
std::string read_setting(const Path& file, const std::string& section, const std::string& name);
void write_setting(const Path& file, const std::string& section, const std::string& name, const std::string& value);

// For tests: the variables of whoever starts this reach the game too, as SDL's for no window.
extern bool g_testing;

// It starts the game of that folder, with no black window behind it, and gives its process, to be closed by who asks.
void* play(const Path& folder);
void make_shortcut(const Path& folder, const Path& link);

// A folder to propose, one that nobody needs rights for, and the folder to really use when somebody chooses one with other things in it.
Path proposed_folder();
Path folder_for(const Path& chosen);
std::uint64_t free_space(Path folder);

std::string narrow(const std::wstring& text);
std::wstring wide(const std::string& text);
Bytes read_whole(const Path& file);
void write_whole(const Path& file, const void* data, std::size_t size);

}  // namespace setup
