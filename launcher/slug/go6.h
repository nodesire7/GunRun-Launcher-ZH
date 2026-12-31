// SPDX-License-Identifier: GPL-3.0-only
// Metal Slug 6 for go.cpp: its list of settings, and how it is started. The game (engine/ms6play.exe) reads
// settings.ini itself and writes there what is changed in its own menu.
#pragma once
#include "newbuttons.h"

namespace six {
// others: the settings of 1 to 5. Those that are the same in 6 are taken from there.
inline std::vector<recomp::FeatureInfo> Settings(const std::vector<recomp::FeatureInfo> &others) {
    const unsigned flags = recomp::kFeatureLauncher;
    std::vector<recomp::FeatureInfo> all;
    for (const char *name : {"shape", "area", "picture", "difficulty", "lives", "volume", "music_volume", "effects_volume", "continues", "play_time",
             "coins", "blood", "demo_sound", "show_credits", "game_language", "boot", "integer_scale", "pause_unfocused", "autosave", "esc_quits",
             "mute_unfocused", "custom_soundtrack", "rapid_fire", "hdr", "shader", "vsync", "late_reading", "early_frame", "input_lag",
             "crt_output", "crt_monitor", "crt_display", "boss_health"})
        for (const recomp::FeatureInfo &setting : others)
            if (setting.name == name) all.push_back(setting);
    all.push_back({"black_bars", "Display", "Arcade black bars",
        "The arcade game leaves a thin black bar at the top and bottom of the picture. Off shows the level there "
        "instead. On keeps the bars, like in the arcade. Changes right away.",
        flags, {"Off", "On"}});
    all.push_back({"brighter_picture", "Display", "Brighter picture",
        "Matches the brightness of the Neo Geo games. Off shows the picture as dark as Metal Slug 6 originally is.",
        flags, {"On", "Off"}});
    all.push_back({"fps60", "Display", "60fps",
        "Draws an extra picture between every two of the game's own, so everything moves more smoothly. The game "
        "itself doesn't change. It adds 1/60 of a second of input lag, and you may see glitches. Turns the options "
        "under Less input lag off.",
        flags, {"Off", "On"}});
    if (std::none_of(
            all.begin(), all.end(), [](const recomp::FeatureInfo &setting) { return setting.name == "late_reading"; }))
        all.push_back({"late_reading", "Controls", SLUG_LATER,
            "Reads your buttons as late as it can before each picture, which cuts some of the input lag (also called "
            "late reading). It takes almost no extra power. The game itself plays exactly the same. Turns 60fps off.",
            flags, {"Off", "On"}});
    // 6 has a rumble setting of its own, with two choices.
    all.push_back({"rumble", "Controls", "Controller rumble",
        "Shakes your controller when you fire and when you get hit.", flags, {"Off", "On"}});
    all.push_back({"screen_flashes", "Display", "Screen flashes",
        "The white flashes that fill the screen, for example when you choose your soldier. Turn them off if they "
        "bother your eyes. Smaller flashes, like the ones on enemies you hit, stay.",
        flags, {"On", "Off"}});
    all.push_back({"mode", "Game", "Mode",
        "The mode Pick a mission starts in. Easy gives you a Heavy Machine Gun that never runs out, and other weapons "
        "come with twice the ammo. Some enemies also attack less. Easy ends after Mission 4, unless you pick Mission "
        "5. When you start the game yourself, you still choose on its own screen.",
        flags, {"Hard", "Easy"}});
    for (recomp::FeatureInfo &setting : all) {
        if (setting.name == "area")
            setting.description =
                "Full width lets you walk and shoot across the whole wide picture. "
                "Original shows the same wide picture, but you can only go as far as you could in the "
                "arcade. 4:3 always uses Original. Each has its own saves.";
        if (setting.name == "game_language")
            setting.description =
                "The language of the text inside the game. Metal Slug 6 only has English and Japanese.",
            setting.choices = {"English", "Japanese"};
        if (setting.name == "blood")
            setting.description = "The color of the blood. White is how the arcade machine came.";
        if (setting.name == "boot")
            setting.description = "Skips the logos and the opening, and opens the game at its title.";
        if (setting.name == "early_frame")
            setting.description = "Cuts some of the input lag (also called early frame). The next frame starts the "
                                  "moment you press or let go of a button, instead of up to a frame later. The game's "
                                  "speed stays the same. It does nothing while Rapid fire is on. Turns 60fps off.";
        if (setting.name == "input_lag")
            setting.description =
                "Shows the input lag at the bottom of the picture: the total, how many frames the game takes to react, "
                "and how long this program takes. Your screen adds a little on top of that.";
        if (setting.name == "rapid_fire")
            setting.description = "Hold the shoot button to keep firing.";
    }
    return all;
}

inline int Run(const std::string &id, const fs::path &engine, const fs::path &rom, const fs::path &folder, bool &full,
    std::wstring load, std::wstring start, const std::wstring &from, const std::vector<std::wstring> &rest,
    const std::vector<recomp::FeatureInfo> &settings) {
    const fs::path program = MenuProgram(engine / "ms6play" SLUG_EXE);
    std::error_code error;
    if (!fs::exists(program, error)) return Fail(id, "The game's program is missing: " + program.u8string());
    // The game looks for a file called mslug6.zip. If the player's file has another name, give it that name in our own
    // folder.
    fs::path roms = rom.parent_path();
    if (rom.filename().u8string() != "mslug6.zip") {
        roms = folder / "files";
        const fs::path named = roms / "mslug6.zip";
        fs::create_directories(roms, error);
        if (!fs::exists(named, error) || fs::file_size(named, error) != fs::file_size(rom, error)) {
            fs::remove(named, error);
            fs::create_hard_link(rom, named, error);
            if (error && !fs::copy_file(rom, named, error))
                return Fail(id, "Couldn't write the game's files to " + roms.u8string());
        }
    }
    // The memory of the arcade board is kept here.
    const fs::path board = folder / "board";
    fs::create_directories(board / "dc", error);
    // The board's system ROM, for ROM sets that don't include it.
    if (const fs::path bios = rom.parent_path() / "awbios.zip"; fs::exists(bios, error))
        fs::copy_file(bios, board / "dc" / "awbios.zip", fs::copy_options::update_existing, error);
    const auto choice = [&](const recomp::Ini &ini, const char *name) {
        for (size_t i = 0; i < settings.size(); i++)
            if (settings[i].name == name) return recomp::FeatureValues(ini, settings)[i];
        return 0;
    };
    // On a CRT: the board's own picture, 640 x 480, with the original play area
    CrtLink crt(engine, Shared(folder));
    const auto on_crt = [&](const recomp::Ini &ini) {
        CrtLink::Wish wish = CrtWish(recomp::FeatureValues(ini, settings), settings);
        wish.width = 640;
        wish.height = 480;
        wish.rate = 59.8266;
        return crt.On(wish);
    };
    const auto full_width = [&](const recomp::Ini &ini, bool with_crt) {
        return !with_crt && choice(ini, "shape") != 2 && choice(ini, "area") == 0;
    };
    const fs::path crt_choices = fs::absolute(folder) / "crt-choices.txt";
    SetEnvironmentVariableA("SLUG_RESTART", "1");
    SetEnvironmentVariableW(L"SLUG_CAPTURES",
        ((fs::absolute(folder).parent_path().filename() == L"user" ? fs::absolute(folder).parent_path() : folder) /
            "Recordings")
            .c_str());
    // Once for each start. The game can ask to be started again with other settings (kStartAgain).
    for (;;) {
        recomp::Ini ini(folder / "settings.ini");
        ini.load();
        slug::NewButtons(id, ini);
        slug::HotKeys(ini);
        // The launcher only saves the buttons that differ from its own defaults. Write the missing one into the file.
        for (const char *pad : {"gamepad1", "gamepad2"})
            if (!ini.has(pad, "b3")) ini.set(pad, "b3", "b");
        ini.set("features", "fullscreen", full ? "1" : "0");
        ini.save();
        // The window's last size (shared/slug_winsize.h)
        SetEnvironmentVariableW(L"SLUG_WINDOW", (fs::absolute(folder) / "window.txt").c_str());
        SetEnvironmentVariableA("SLUG_WINDOW_SHAPE", std::to_string(choice(ini, "shape")).c_str());
        const bool with_crt = on_crt(ini), was_full_width = full_width(ini, with_crt);
        fs::remove(crt_choices, error);
        crt.Environment(crt_choices);
        const fs::path saves = folder / "saves" / (was_full_width ? "full" : "original");
        fs::create_directories(saves, error);
        SetEnvironmentVariableW(L"SLUG_SAVES", saves.c_str());
        // Score attack has one table of scores for the game. SLUG_ATTACK_KIND is what is written beside a score. 6 has
        // no choice of speed or machine.
        SetEnvironmentVariableW(L"SLUG_ATTACK_TABLE", (folder / "saves" / "score_attack.txt").c_str());
        SetEnvironmentVariableA("SLUG_ATTACK_KIND",
            (std::string("area=") + (was_full_width ? "full" : "original") + " shape=" +
                (with_crt || choice(ini, "shape") == 2 ? "4:3"
                        : choice(ini, "shape") == 1 ? "16:10"
                                                    : "16:9"))
                .c_str());
        SetEnvironmentVariableW(L"SLUG_LOAD", load.empty() ? nullptr : load.c_str());
        SetEnvironmentVariableA("SLUG_TITLE", choice(ini, "boot") == 0 ? "1" : nullptr);
        SetEnvironmentVariableW(L"SLUG_START", start.empty() ? nullptr : start.c_str());
        SetEnvironmentVariableW(L"SLUG_FROM", start.empty() || from.empty() ? nullptr : from.c_str());
        std::vector<std::wstring> arguments = {
            L"--roms", roms.wstring(), L"--save", board.wstring(), L"--settings", (folder / "settings.ini").wstring()};
        if (!load.empty()) {
            arguments.push_back(L"--load");
            arguments.push_back(load);
        }
        arguments.insert(arguments.end(), rest.begin(), rest.end());
        std::wstring line = Quote(program.wstring());
        for (const auto &argument : arguments) line += L" " + Quote(argument);
        // The game must not stay open when the launcher closes this program. The job object closes it too.
        HANDLE job = CreateJobObjectW(nullptr, nullptr);
        JOBOBJECT_EXTENDED_LIMIT_INFORMATION limit = {};
        limit.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
        SetInformationJobObject(job, JobObjectExtendedLimitInformation, &limit, sizeof limit);
        STARTUPINFOW startup = {};
        PROCESS_INFORMATION process;
        startup.cb = sizeof startup;
        startup.dwFlags = STARTF_USESTDHANDLES;
        startup.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
        startup.hStdOutput = GetStdHandle(STD_OUTPUT_HANDLE);
        startup.hStdError = GetStdHandle(STD_ERROR_HANDLE);
        if (!CreateProcessW(program.c_str(), line.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW | CREATE_SUSPENDED,
                nullptr, engine.c_str(), &startup, &process))
            return Fail(id, "Couldn't start the game's program.");
        AssignProcessToJobObject(job, process.hProcess);
        AllowSetForegroundWindow(process.dwProcessId);
        ResumeThread(process.hThread);
        WaitForSingleObject(process.hProcess, INFINITE);
        DWORD code = 1;
        GetExitCodeProcess(process.hProcess, &code);
        CloseHandle(process.hProcess);
        CloseHandle(process.hThread);
        CloseHandle(job);
        recomp::Ini next(folder / "settings.ini");
        next.load();
        full = next.get("features", "fullscreen") != "0";
        TakeChoices(crt_choices, folder / "settings.ini", settings, [](int) {});
        crt.Ended();
        if (code != kStartAgain) return static_cast<int>(code);
        next.load();
        // CRT output was turned on or off before the game was there: start as before.
        if ((with_crt || on_crt(next)) && !fs::exists(saves / "mslug6-0.slot", error)) continue;
        // A mission chosen in the launcher is only for the first start.
        start.clear();
        // Go on where the player was (slot 0). A save from the other play area doesn't work here. In that case, leave a
        // mark for the next time and look for a mark in the other folder.
        const bool full_next = full_width(next, on_crt(next));
        if (full_next == was_full_width)
            load = L"0";
        else {
            std::ofstream(saves / "left-here") << "0";
            load = fs::remove(folder / "saves" / (full_next ? "full" : "original") / "left-here", error) ? L"0" : L"";
        }
    }
}
} // namespace six
