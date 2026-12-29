// A report of a bug, for whoever plays to send: what they marked with a key as they played (src/mods/bug_marks.cpp), or the last game if it closed by itself, in one .zip.
#pragma once

#include "core.h"

namespace setup {

// Where the reports are to be sent: the invitation to the project's Discord, once there is one. With none, the launcher says that it is coming soon.
inline const wchar_t* const kReportsAt = L"";

struct Mark {
    Path folder;         // Of the mark, or nothing for a game that closed by itself.
    std::string when;    // As "2026-12-29 13:50".
    std::wstring note;   // What was written as it was closed.
};

// The marks of the game in that folder, the newest first, and ahead of them the last game if it did not end well.
std::vector<Mark> marks_in(const Path& folder);
bool last_game_broke(const Path& folder);

// The .zip, in reports/ of that folder. It has nothing of the ROM or the BIOS, nor the name of whoever uses this PC.
Path make_report(const Path& folder, const Mark& mark, const std::wstring& note);

}  // namespace setup
