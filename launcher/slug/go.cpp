// SPDX-License-Identifier: GPL-3.0-only
// Starts the games for the launcher. The launcher runs this one program, copied under each game's name (mslug2.exe,
// mslug3.exe...). It reads the player's settings and starts the game itself, which is in engine/.
// With --list-features it prints the list of settings for the launcher instead. The player's ROM sets are only read.
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#define SLUG_EXE ".exe"
#define LAUNCHER_FILE "GunRun.exe"
#else
#include "go_linux.h"
#define SLUG_EXE ""
#ifdef __APPLE__
#define LAUNCHER_FILE golinux::Launcher()
#else
#define LAUNCHER_FILE "gunrun"
#endif
#endif
#include "archive.h"
#include "crt_link.h"
#include "settings.h"
#include "../runtime/slug_shader_names.h"
#include "../../shared/slug_operator.h"
#include "../../shared/slug_qol.h"
#include "../../shared/slug_lag.h"
#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <string>
#include <vector>
#ifdef __APPLE__ // GunRun.app lies beside the roms folder, not round it, or the folder is in the Library (folders.h)
#include "../recomp-common/folders.h"
#define ROMS_IN(here) (recomp::RomsBeside(here, "GunRun"))
#else
#define ROMS_IN(here) (here / "roms")
#endif
namespace fs = std::filesystem;

// Only the menu text and glyphs differ. Keep the stock engine for every other locale.
static fs::path MenuProgram(const fs::path &original) {
#ifdef _WIN32
    char locale[32] = {};
    if (GetEnvironmentVariableA("RECOMP_LANGUAGE", locale, sizeof(locale)) == 5 &&
        std::string(locale) == "zh-CN") {
        auto chinese = original.parent_path() / (original.stem().wstring() + L"-zh.exe");
        std::error_code ec;
        if (fs::is_regular_file(chinese, ec)) return chinese;
    }
#endif
    return original;
}

// The settings that are read by their place in the list below. The operator's settings (SLUG_OP_...) follow after
// kOperator.
enum SettingIndex {
    kShape,
    kArea,
    kSpeed,
    kBoot,
    kStretch,
    kDifficulty,
    kLives,
    kVolume,
    kMusicVolume,
    kEffectsVolume,
    kMachine,
    kVulcanFix,
    kOperator
};

// Exit codes the game uses to be started again: with other settings, for Score attack, at the title, for a Speedrun or for
// a Boss Rush
static constexpr DWORD kStartAgain = 77, kStartAttack = 78, kStartTitle = 79, kStartSpeedrun = 80, kStartBossRush = 81;
static constexpr DWORD kStartLastBoss = kStartBossRush + 7; // (82 on: a Boss Rush against the boss of Mission 1, 2 ... alone)

static const std::vector<recomp::FeatureInfo> &Settings() {
    const unsigned flags = recomp::kFeatureLauncher;
    static const std::vector<recomp::FeatureInfo> list = [] {
        std::vector<recomp::FeatureInfo> all = {
            {"shape", "Game", "Screen shape", "The shape of the picture. The arcade games were 4:3.", flags,
                {"16:9", "16:10", "4:3"}},
            {"area", "Game", "Play area",
                "Full width lets you walk and shoot across the whole wide picture. "
                "Original shows the same wide picture, but you can only go as far as you could in the "
                "arcade. 4:3 always uses Original. Each has its own saves, because a save includes the game's limits "
                "and only works in the play area it was made in.",
                flags, {"Full width", "Original"}},
            {"speed", "Game", "Speed",
                "Optimized overclocks the Neo Geo's CPU to 200%, which gets rid of most of the original slowdown. "
                "Arcade keeps it at 100%, slowdown and all. For the closest timing to the real machine, use Arcade "
                "with the Original play area. We recommend Optimized.",
                flags, {"Optimized", "Arcade"}},
            // 3, 4 and 5 have a "screen" setting of their own, which turns the picture. So this one is called "shape".
            // "boot" is named as in 3, 4 and 5, which read the same file.
            {"boot", "Game", "Straight to the title",
                "Skips the green hardware screen and the logos, and opens the game at its title.", flags,
                {"On", "Off"}},
            {"picture", "Game", SLUG_SIZE, SLUG_SIZE_WORDS, flags, {"Off", "On"}},
            {"difficulty", "Game", "Difficulty",
                "The arcade board's own difficulty setting. The machines were set to 4.", flags,
                {"4 (normal)", "1 (easiest)", "2", "3", "5", "6", "7", "8 (hardest)"}},
            {"lives", "Game", "Lives", "How many lives you get per credit. The machines were set to 3.", flags,
                {"3 (normal)", "1", "2", "4", "5", "6", "7", "8", "9"}},
            {"volume", "Game", "Volume", "How loud the game is.", flags,
                {"100%", "90%", "80%", "70%", "60%", "50%", "40%", "30%", "20%", "10%", "Muted"}},
            {"music_volume", "Game", "Music volume", "How loud the music is.", flags,
                {"100%", "90%", "80%", "70%", "60%", "50%", "40%", "30%", "20%", "10%", "Muted"}},
            {"effects_volume", "Game", "Effects volume", "How loud the sound effects and voices are.", flags,
                {"100%", "90%", "80%", "70%", "60%", "50%", "40%", "30%", "20%", "10%", "Muted"}},
            // "system_mode" is also named as in 3, 4 and 5.
            {"system_mode", "Game", "Machine",
                "Arcade is the coin-op machine. Home console is the version people had at home, with its own options "
                "screen and a set number of credits. Each has its own saves. The Difficulty and Lives settings here "
                "are the arcade's.",
                flags, {"Arcade (MVS)", "Home console (AES)"}, {"mvs", "aes"}},
            // Every game reads this one from settings.ini by itself.
            {"vulcan_fix", "Game", "Vulcan Fix",
                "Hold fire in a Slug to lock the Vulcan's angle and keep firing while you move. Let go to turn it "
                "again. Off is how the arcade played.",
                flags, {}},
        // The operator's settings, from kOperator on.
#define X(key, title, words, ...) {#key, "Game", title, words, flags, {__VA_ARGS__}},
            SLUG_OPERATOR(X)
#undef X
        };
        all.push_back({"integer_scale", "Game", SLUG_SIZE, SLUG_SIZE_WORDS, flags, {}});
        wchar_t self[32768];
        GetModuleFileNameW(nullptr, self, 32768);
        const std::string game = fs::path(self).stem().u8string();
        const bool has60 = game == "mslug" || game == "mslug5" || game == "mslug4" || game == "mslug2" ||
            game == "mslugx" || game == "mslug3";
#define X(key, tab, title, words, ...)                                                                                 \
    if (has60 || std::string(#key) != "fps60") all.push_back({#key, tab, title, words, flags, {__VA_ARGS__}});
        SLUG_QOL(X)
        SLUG_LAG(X)
#undef X
        slug::EitherWords(all);
        // This one is saved by name, not by number.
        for (recomp::FeatureInfo &one : all)
            if (one.name == "run_ahead") one.ids = {SLUG_RUN_AHEAD_IDS}, one.numbered = {SLUG_RUN_AHEAD_NUMBERS};
        all.push_back({"hdr", "Game", "HDR",
#ifdef __APPLE__
            "HDR doesn't work on a Mac yet. The picture stays the normal one.",
#else
            "Brighter highlights on an HDR screen, like the Steam Deck OLED's. On any other screen the picture stays "
            "as it is. Set the brightness in the game's own menu, under Display, Advanced.",
#endif
            flags, {"Off", "On"}});
        // New settings go here at the end: the ones above are read by their place in the list.
        all.push_back(neogecomp::SlugShaderFeature("Game", flags));
        all.push_back(neogecomp::SlugShaderDriver("Game", flags));
        all.push_back({"overscan", "Game", SLUG_OVERSCAN, SLUG_OVERSCAN_WORDS, flags, {SLUG_OVERSCAN_CHOICES}});
        if (CrtLink::Possible(fs::path(self).parent_path() / "engine")) {
            all.push_back({"crt_output", "Game", SLUG_CRT_OUTPUT, SLUG_CRT_OUTPUT_WORDS, flags, {"Off", "On"}});
            all.push_back({"crt_monitor", "Game", SLUG_CRT_MONITOR, SLUG_CRT_MONITOR_WORDS, flags, {SLUG_CRT_MONITORS}});
            all.push_back({"crt_display", "Game", SLUG_CRT_SCREEN, SLUG_CRT_SCREEN_WORDS, flags, {SLUG_CRT_SCREENS}});
        }
#define X(key, tab, title, words, ...) all.push_back({#key, tab, title, words, flags, {__VA_ARGS__}});
        SLUG_FLASH(X)
        SLUG_MUSIC(X)
#undef X
        return all;
    }();
    return list;
}

static std::wstring W(const std::string &s) { return fs::u8path(s).wstring(); }

static int Fail(const std::string &game, const std::string &why) {
    fprintf(stderr, "%s\n", why.c_str());
    if (!GetEnvironmentVariableA("SLUG_QUIET", nullptr, 0))
        MessageBoxW(nullptr, W(why).c_str(), W(game).c_str(), MB_ICONERROR);
    return 1;
}

static std::wstring Quote(const std::wstring &argument) {
    std::wstring quoted = L"\"";
    size_t slashes = 0;
    for (wchar_t c : argument) {
        if (c == L'\\') {
            slashes++;
            continue;
        }
        quoted.append(c == L'"' ? slashes * 2 + 1 : slashes, L'\\');
        slashes = 0;
        quoted += c;
    }
    quoted.append(slashes * 2, L'\\');
    return quoted + L"\"";
}

// What the CRT rows say
static CrtLink::Wish CrtWish(const std::vector<int> &values, const std::vector<recomp::FeatureInfo> &settings) {
    CrtLink::Wish wish;
    for (size_t i = 0; i < settings.size() && i < values.size(); i++) {
        if (settings[i].name == "crt_output") wish.output = values[i];
        if (settings[i].name == "crt_monitor") wish.monitor = values[i];
        if (settings[i].name == "crt_display") wish.screen = values[i];
    }
    return wish;
}

// All games in "user" share this one.
static fs::path Shared(const fs::path &folder) {
    const fs::path whole = fs::absolute(folder);
    return whole.parent_path().filename() == L"user" ? whole.parent_path() : whole;
}

// Keeps what the player changed in the game's own menu.
static void TakeChoices(const fs::path &choices, const fs::path &file, const std::vector<recomp::FeatureInfo> &settings,
    const std::function<void(int)> &fullscreen) {
    std::ifstream from(choices);
    if (!from) return;
    recomp::Ini after(file);
    after.load();
    for (std::string entry; std::getline(from, entry);) {
        const size_t equals = entry.find('=');
        if (equals == std::string::npos) continue;
        const std::string name = entry.substr(0, equals);
        const int value = atoi(entry.c_str() + equals + 1);
        if (name == "fullscreen") fullscreen(value);
        for (size_t i = 0; i < settings.size(); i++)
            if (settings[i].name == name && value >= 0 && value < static_cast<int>(settings[i].choices.size()) &&
                recomp::FeatureValues(after, settings)[i] != value)
                recomp::SetFeature(after, settings, i, value);
    }
    after.save();
    from.close();
    std::error_code error;
    fs::remove(choices, error);
}

#include "go6.h"
#include "goxx.h"

static const std::vector<recomp::FeatureInfo> &SettingsOf(const std::string &game) {
    static const std::vector<recomp::FeatureInfo> of6 = six::Settings(Settings());
    static const std::vector<recomp::FeatureInfo> ofxx = double_x::Settings(Settings());
    return game == "mslug6" ? of6 : game == "mslugxx" ? ofxx : Settings();
}

static void ListTraining(const fs::path &engine, const std::string &game) {
    const fs::path program = engine / ((game == "mslug6" ? "ms6play" : game) + SLUG_EXE);
    std::error_code error;
    if (!fs::exists(program, error)) return;
    std::wstring line = Quote(program.wstring()) + L" --list-training";
    STARTUPINFOW startup = {};
    PROCESS_INFORMATION process;
    startup.cb = sizeof startup;
    startup.dwFlags = STARTF_USESTDHANDLES;
    startup.hStdOutput = GetStdHandle(STD_OUTPUT_HANDLE);
    startup.hStdError = GetStdHandle(STD_ERROR_HANDLE);
    if (!CreateProcessW(program.c_str(), line.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW, nullptr,
            engine.c_str(), &startup, &process))
        return;
    WaitForSingleObject(process.hProcess, INFINITE);
    CloseHandle(process.hProcess);
    CloseHandle(process.hThread);
}

struct Part {
    const char *name;
    uint32_t crc;
};

// Unpacks the ROM files that 1, 2 and X read one by one from the player's archives into the game's own folder. Files
// that are there already are kept.
static bool Unpack(const std::vector<Part> &parts, const std::vector<std::string> &archives, const fs::path &folder,
    std::string &why) {
    std::vector<recomp::Archive> open(archives.size());
    std::vector<bool> tried(archives.size()), opened(archives.size());
    std::error_code error;
    fs::create_directories(folder, error);
    for (const Part &wanted : parts) {
        const fs::path target = folder / wanted.name;
        // It is complete: it was renamed only after everything was written.
        if (fs::exists(target, error)) continue;
        bool done = false;
        for (size_t i = 0; i < archives.size() && !done; i++) {
            if (!tried[i]) {
                tried[i] = true;
                opened[i] = fs::exists(fs::u8path(archives[i]), error) && open[i].Open(archives[i]);
            }
            if (!opened[i]) continue;
            for (const auto &entry : open[i].entries) {
                std::vector<uint8_t> data;
                if (!entry.hasCrc || entry.crc != wanted.crc || !open[i].Read(entry, data)) continue;
                const fs::path unfinished = folder / (std::string(wanted.name) + ".part");
                std::ofstream file(unfinished, std::ios::binary);
                file.write(reinterpret_cast<const char *>(data.data()), static_cast<std::streamsize>(data.size()));
                file.close();
                if (!file) {
                    why = "Couldn't write the game's files to " + folder.u8string();
                    return false;
                }
                fs::rename(unfinished, target, error);
                done = !error;
                break;
            }
        }
        if (!done) {
            why = std::string("Missing from your ROM sets: ") + wanted.name;
            return false;
        }
    }
    return true;
}

// Writes the speed (1 Arcade, 2 Optimized) into a save that doesn't have it. The first trial only had it in the
// folder's name.
static void MarkSpeed(const fs::path &save, char speed) {
    std::fstream file(save, std::ios::in | std::ios::out | std::ios::binary);
    file.seekg(14);
    if (file.get() == 0) {
        file.seekp(14);
        file.put(speed);
    }
}

// The first trial had a folder of saves for each speed and screen shape ("turbo-optimized-400-full"). Copies the newest
// save of each slot into the folder of its play area. The old files stay where they are.
static void TakeOldSaves(const fs::path &saves) {
    std::error_code error;
    std::vector<fs::path> old;
    for (const auto &folder : fs::directory_iterator(saves, error)) {
        const std::string folder_name = folder.path().filename().u8string();
        if (folder.is_directory(error) &&
            (folder_name.find("optimized-") != std::string::npos || folder_name.find("arcade-") != std::string::npos))
            for (const auto &save : fs::directory_iterator(folder.path(), error))
                if (save.is_regular_file(error) &&
                    (save.path().extension() == ".slot" ||
                        (save.path().extension() == ".bin" &&
                            save.path().filename().u8string().rfind("state", 0) == 0)))
                    old.push_back(save.path());
    }
    std::sort(old.begin(), old.end(), [](const fs::path &a, const fs::path &b) {
        std::error_code ignored;
        return fs::last_write_time(a, ignored) > fs::last_write_time(b, ignored);
    });
    for (const fs::path &save : old) {
        const std::string old_folder = save.parent_path().filename().u8string();
        std::string name = save.filename().u8string();
        const size_t opt_at = name.find(".opt.slot");
        if (opt_at != std::string::npos) name.erase(opt_at, 4);
        const bool full = old_folder.size() > 5 && old_folder.compare(old_folder.size() - 5, 5, "-full") == 0;
        const fs::path copy = saves /
            (std::string(old_folder.rfind("turbo-", 0) == 0 ? "turbo-" : "") + (full ? "full" : "original")) / name;
        fs::create_directories(copy.parent_path(), error);
        if (fs::exists(copy, error) || !fs::copy_file(save, copy, error)) continue;
        if (copy.extension() == ".slot") MarkSpeed(copy, old_folder.find("optimized-") != std::string::npos ? 2 : 1);
        fs::last_write_time(copy, fs::last_write_time(save, error), error);
        for (const char *extension : {".info", ".thumb"}) {
            fs::path extra = save, extra_copy = copy;
            extra += extension;
            extra_copy += extension;
            if (fs::exists(extra, error)) fs::copy_file(extra, extra_copy, error);
        }
    }
}

// neogeo.zip: beside the game's file, or in GunRun's roms folder. For the archives a game is unpacked from.
static std::vector<std::string> Neogeo(const fs::path &rom, const fs::path &here) {
    std::vector<std::string> all;
    for (const fs::path &folder : {rom.parent_path(), ROMS_IN(here)})
        for (const char *name : {"neogeo.zip", "neogeo.7z"}) all.push_back((folder / name).u8string());
    return all;
}

// The programs of 3, 4 and 5 look for neogeo.zip only beside the game's file. If it is in GunRun's roms folder instead,
// both get a name side by side in our own folder: a link, or a copy where the drive can't link. (6 does the same.)
static fs::path Together(const fs::path &rom, const fs::path &here, const fs::path &files) {
    std::error_code error;
    for (const char *name : {"neogeo.zip", "neogeo.7z"})
        if (fs::exists(rom.parent_path() / name, error)) return rom;
    for (const char *name : {"neogeo.zip", "neogeo.7z"}) {
        const fs::path neogeo = ROMS_IN(here) / name;
        if (!fs::exists(neogeo, error)) continue;
        fs::create_directories(files, error);
        for (const fs::path &from : {rom, neogeo}) {
            const fs::path to = files / from.filename();
            if (fs::exists(to, error) &&
                (fs::equivalent(from, to, error) ||
                    (fs::file_size(to, error) == fs::file_size(from, error) &&
                        fs::last_write_time(to, error) >= fs::last_write_time(from, error))))
                continue;
            fs::remove(to, error);
            fs::create_hard_link(from, to, error);
            if (error && !fs::copy_file(from, to, error)) return rom;
        }
        return files / rom.filename();
    }
    return rom;
}

int main(int argc, char **argv) {
    if (argc > 1 && std::string(argv[1]) == "--list-features") {
        wchar_t own[32768];
        GetModuleFileNameW(nullptr, own, 32768);
        const std::string game = fs::path(own).stem().u8string();
        // Show credits is shown after Show level. (The programs read the list by its places, so only the copy changes.)
        std::vector<recomp::FeatureInfo> shown = SettingsOf(game);
        const auto named = [&shown](const char *name) {
            return std::find_if(shown.begin(), shown.end(), [name](const auto &one) { return one.name == name; });
        };
        if (const auto level = named("show_level"), credits = named("show_credits");
            level != shown.end() && credits != shown.end())
            std::rotate(level + 1, credits, credits + 1);
        fputs(recomp::FeatureListText(shown).c_str(), stdout);
        fflush(stdout);
        // The game itself prints the rows of Training and Cheats, which it reads from settings.ini by itself. XX's are
        // in its list already.
        if (game != "mslugxx") ListTraining(fs::path(own).parent_path() / "engine", game);
        return 0;
    }
    wchar_t self[32768];
    GetModuleFileNameW(nullptr, self, 32768);
    const fs::path here = fs::path(self).parent_path(), engine = here / "engine";
    const std::string id = fs::path(self).stem().u8string();
    int arg_count = 0;
    wchar_t **args = CommandLineToArgvW(GetCommandLineW(), &arg_count);
    fs::path rom, folder;
    bool turbo = false, full = false;
    std::string console_rom;
    // load: the number of a save slot. start: "attack" (Score attack), "speedrun", "bossrush" (bossrush3: Mission 3's boss alone),
    // or the number of a mission.
    // from: where in that mission, 0 its beginning.
    std::wstring load, start, from;
    std::vector<std::wstring> rest;
    for (int i = 1; i < arg_count; i++) {
        const std::wstring option = args[i];
        if (option == L"--rom" && i + 1 < arg_count)
            rom = args[++i];
        else if (option == L"--folder" && i + 1 < arg_count)
            folder = args[++i];
        else if (option == L"--version" && i + 1 < arg_count)
            turbo = std::wstring(args[++i]) == L"turbo";
        else if (option == L"--soundtrack" && i + 1 < arg_count)
            SetEnvironmentVariableW(L"SLUG_SOUNDTRACK", args[++i]);
        else if (option == L"--fullscreen")
            full = true;
        else if (option == L"--load" && i + 1 < arg_count)
            load = args[++i];
        else if (option == L"--start" && i + 1 < arg_count)
            start = args[++i];
        else if (option == L"--from" && i + 1 < arg_count)
            from = args[++i];
        else
            rest.push_back(option);
    }
    // Started without the launcher (from the folder, or from Steam): let the launcher start this game, because it knows
    // the ROM and the settings. SLUG_ALONE stops the two from starting each other forever.
    if (arg_count == 1 && fs::exists(here / LAUNCHER_FILE) &&
        !GetEnvironmentVariableA("SLUG_ALONE", nullptr, 0)) {
        SetEnvironmentVariableA("SLUG_ALONE", "1");
        const fs::path launcher = here / LAUNCHER_FILE;
        std::wstring line = Quote(launcher.wstring()) + L" --play " + W(id);
        STARTUPINFOW startup = {};
        PROCESS_INFORMATION process;
        startup.cb = sizeof startup;
        if (!CreateProcessW(
                launcher.c_str(), line.data(), nullptr, nullptr, FALSE, 0, nullptr, here.c_str(), &startup, &process))
            return Fail(id, "Open the launcher to play.");
        AllowSetForegroundWindow(process.dwProcessId);
        // Wait for it: for Steam, the game runs as long as this program does.
        WaitForSingleObject(process.hProcess, INFINITE);
        DWORD code = 1;
        GetExitCodeProcess(process.hProcess, &code);
        return static_cast<int>(code);
    }
    if (rom.empty() || folder.empty()) return Fail(id, "Open the launcher to play.");
    // The launcher may give the folder of the ROM sets instead of a file.
    {
        std::error_code error;
        const fs::path one = rom / (turbo ? std::string("mslug2t.zip") : id + ".zip");
        if (fs::is_directory(rom, error) && fs::exists(one, error)) rom = one;
    }
    // Full screen turned on or off in the game stays so for this game. The launcher reads it (arguments_for).
    struct KeepFull {
        const fs::path file;
        const bool &now, given;
        ~KeepFull() {
            if (now == given) return;
            recomp::Ini ini(file);
            ini.load();
            ini.set("launcher", "fullscreen", now ? "1" : "0");
            ini.save();
        }
    };
    const bool full_given = full;
    const KeepFull keep_full{folder / "settings.ini", full, full_given};
    if (id == "mslugxx") return double_x::Run(id, engine, rom, folder, full, start, from, rest, SettingsOf(id));
    if (id == "mslug6") return six::Run(id, engine, rom, folder, full, load, start, from, rest, SettingsOf(id));
    CrtLink crt(engine, Shared(folder));
    // Once for each start. The game can ask to be started again with other settings (kStartAgain).
    for (;;) {
        recomp::Ini ini(folder / "settings.ini");
        ini.load();
        // The launcher only saves the buttons that differ from its own defaults, and the engine's defaults are
        // different. So write the missing ones into the file.
        {
            bool added = false;
            const auto fill_in = [&](const char *section, const char *key, const char *value) {
                if (!ini.has(section, key)) {
                    ini.set(section, key, value);
                    added = true;
                }
            };
            fill_in("keyboard1", "start", "1");
            for (const char *pad : {"gamepad1", "gamepad2"}) {
                fill_in(pad, "b3", "b");
                fill_in(pad, "b4", "y");
            }
            // In the first trial, "screen" was our screen shape.
            if (!ini.get("features", "screen").empty() && ini.get("features", "screen") != "0") {
                ini.set("features", "screen", "0");
                added = true;
            }
            if (SlugOldChoices(ini)) added = true;
            if (slug::NewButtons(id, ini)) added = true;
            if (slug::HotKeys(ini)) added = true;
            static const char *const second[][2] = {{"up", "W"}, {"down", "S"}, {"left", "A"}, {"right", "D"},
                {"b1", "G"}, {"b2", "H"}, {"b3", "J"}, {"b4", "K"}, {"start", "2"}, {"coin", "6"}};
            for (const auto &key : second) fill_in("keyboard2", key[0], key[1]);
            fill_in("keyboard1", "rapid", "F");
            if (added) ini.save();
        }
        const std::vector<int> values = recomp::FeatureValues(ini, Settings());
        // On a CRT the picture is the arcade's own, whatever is chosen: shared/slug_crt.h.
        const bool on_crt = crt.On(CrtWish(values, Settings()));
        const int width = on_crt ? 320 : values[kShape] == 0 ? 400 : values[kShape] == 1 ? 360 : 320;
        // 0: 4:3. 1: wide picture with the original play area. 2: wide picture, full width.
        const int view = width == 320 ? 0 : values[kArea] == 0 ? 2 : 1;
        const bool fast = values[kSpeed] == 0;
        // A save works with every speed and screen shape. But it only fits the play area, the version of 2 and the
        // machine it was made with, so those have folders of their own.
        std::error_code error;
        bool console = values[kMachine] == 1;
        // The home console needs its own system ROM: the export one or Japan's. Without either, play the arcade
        // version.
        if (console) {
            std::string why;
            std::vector<std::string> from = Neogeo(rom, here);
            from.insert(from.begin(), rom.u8string());
            if (Unpack({{"neo-epo.bin", 0xd27a71f1}}, from, folder / "files" / (turbo ? "turbo" : id), why))
                console_rom = "neo-epo.bin";
            else if (Unpack({{"neo-po.bin", 0x16d0c132}}, from, folder / "files" / (turbo ? "turbo" : id), why))
                console_rom = "neo-po.bin";
            else {
                console = false;
                recomp::SetFeature(ini, Settings(), kMachine, 0);
                ini.save();
                Fail(id,
                    "Your neogeo.zip doesn't have the home console's system ROM (neo-epo.bin or neo-po.bin), so the "
                    "game will start as the arcade version.");
            }
        }
        const auto folder_name = [&](bool full_width, bool home_console) {
            return std::string(turbo ? "turbo-" : "") + (full_width ? "full" : "original") +
                (home_console ? "-console" : "");
        };
        const fs::path saves = folder / "saves" / folder_name(view == 2, console);
        fs::create_directories(saves, error);
        TakeOldSaves(folder / "saves");
        SetEnvironmentVariableW(L"SLUG_LOAD", load.empty() ? nullptr : load.c_str());
        SetEnvironmentVariableW(L"SLUG_START", start.empty() ? nullptr : start.c_str());
        SetEnvironmentVariableW(L"SLUG_FROM", start.empty() || from.empty() ? nullptr : from.c_str());
        const bool new_engine = id == "mslug3" || id == "mslug4" || id == "mslug5";
        fs::path program;
        std::vector<std::wstring> arguments;
        static const int levels[] = {4, 1, 2, 3, 5, 6, 7, 8}, lives[] = {3, 1, 2, 4, 5, 6, 7, 8, 9};
        const std::string volume = std::to_string(100 - 10 * values[kVolume]);
        const auto operator_setting = [&](int which) {
            return kOperator + which < static_cast<int>(values.size()) ? values[kOperator + which] : 0;
        };
        // Score attack has one table of scores for each game. SLUG_ATTACK_KIND is what is written beside a score
        // (shared/training/slug_attack_table.h).
        SetEnvironmentVariableW(L"SLUG_ATTACK_TABLE", (folder / "saves" / "score_attack.txt").c_str());
        SetEnvironmentVariableA("SLUG_ATTACK_KIND",
            (std::string("area=") + (view == 2 ? "full" : "original") + " shape=" +
                (width == 400          ? "16:9"
                        : width == 360 ? "16:10"
                                       : "4:3") +
                " machine=" + (console ? "console" : "arcade") +
                (id == "mslug2" ? turbo ? " version=turbo" : " version=original" : ""))
                .c_str());
        // A Score attack always has the usual difficulty, lives and time limit.
        const bool attack = start == L"attack",
                   normal_rules =
                       values[kDifficulty] == 0 && values[kLives] == 0 && operator_setting(SLUG_OP_play_time) == 0;
        // Scores only count with the usual difficulty, lives and time limit (shared/training/slug_attack.h).
        SetEnvironmentVariableA("SLUG_ATTACK_BOARD", normal_rules ? nullptr : attack ? "run" : "other");
        // A Speedrun or Boss Rush has the player's own, and its box says so
        SetEnvironmentVariableA("SLUG_RUN_LEVEL", std::to_string(levels[values[kDifficulty]]).c_str());
        SetEnvironmentVariableA("SLUG_RUN_LIVES", std::to_string(lives[values[kLives]]).c_str());
        // Free play, difficulty, lives, continue, time limit, and whether Show level differs from what the game does by
        // itself (only the first game shows the level).
        SetEnvironmentVariableA("MSLUG_DIPS",
            (std::string(operator_setting(SLUG_OP_coins) ? "0 " : "1 ") +
                std::to_string(levels[attack ? 0 : values[kDifficulty]]) + " " +
                std::to_string(lives[attack ? 0 : values[kLives]]) +
                (operator_setting(SLUG_OP_continues) ? " 0 " : " 1 ") +
                std::to_string(60 + 10 * (attack ? 0 : operator_setting(SLUG_OP_play_time))) +
                (operator_setting(SLUG_OP_show_level) == (id == "mslug" ? 2 : 1) ? " 1" : " 0"))
                .c_str());
        // Demo sound, How to Play, blood, language. "-" keeps what the game does by itself.
        static const char *const languages[] = {" -", " 0", " 2", " 3"};
        SetEnvironmentVariableA("SLUG_DIPS_MORE",
            (std::string(operator_setting(SLUG_OP_demo_sound) ? "0" : "-") +
                (operator_setting(SLUG_OP_how_to_play) ? " 0" : " -") +
                (operator_setting(SLUG_OP_blood) ? " 0" : " 1") + languages[operator_setting(SLUG_OP_game_language)])
                .c_str());
        // 5's program lists Portuguese and Spanish too, but has no text for them. So its menu leaves them out.
        SetEnvironmentVariableA("SLUG_LANGUAGES", id == "mslug5" ? "2" : nullptr);
        SetEnvironmentVariableA("SLUG_STRETCH", values[kStretch] && !on_crt ? "1" : nullptr);
        SetEnvironmentVariableA("SLUG_VOLUME", volume.c_str());
        // For the settings in the game's own menu: the values now, and the file where the menu writes what the player
        // changes.
        const fs::path choices = folder / "choices.txt";
        fs::remove(choices, error);
        const fs::path crt_choices = fs::absolute(folder) / "crt-choices.txt";
        fs::remove(crt_choices, error);
        crt.Environment(crt_choices);
        std::string now = std::to_string(values[kShape]) + " " + std::to_string(values[kArea]) + " " +
            std::to_string(values[kSpeed]) + " " + std::to_string(values[kStretch]) + " " +
            std::to_string(values[kDifficulty]) + " " + std::to_string(values[kLives]) + " " + std::to_string(console);
        for (int i = 0; i < SLUG_OP_COUNT; i++) now += " " + std::to_string(operator_setting(i));
        SetEnvironmentVariableA("SLUG_NOW", now.c_str());
        SetEnvironmentVariableA("SLUG_AES", console ? console_rom.c_str() : nullptr);
        SetEnvironmentVariableW(L"SLUG_CHOICES", choices.c_str());
        // The window's last size (shared/slug_winsize.h)
        SetEnvironmentVariableW(L"SLUG_WINDOW", (fs::absolute(folder) / "window.txt").c_str());
        SetEnvironmentVariableA("SLUG_WINDOW_SHAPE", std::to_string(values[kShape]).c_str());
        // The folder for videos and screenshots (shared/slug_capture.h). All games in "user" share one.
        SetEnvironmentVariableW(L"SLUG_CAPTURES",
            (Shared(folder) / "Recordings").c_str());
        if (new_engine) {
            program = MenuProgram(engine / (id + SLUG_EXE));
            SetEnvironmentVariableA("NEOGEOMP_WIDTH", std::to_string(width).c_str());
            SetEnvironmentVariableA("NEOGEOMP_EXTENDED", view ? "1" : "0");
            // 0 keeps the game's own limits.
            SetEnvironmentVariableA("NEOGEOMP_REACH", view == 1 ? "0" : nullptr);
            arguments = {L"--roms", Together(rom, here, folder / "files" / "roms").wstring(), L"--cpu-speed", fast ? L"2" : L"1", L"--settings",
                (folder / "settings.ini").wstring(), L"--saves", saves.wstring()};
            if (full || on_crt) arguments.push_back(L"--fullscreen");
#ifdef __linux__
            // (4:3 as well: old graphics chips that Vulkan only half supports show it scrambled)
            arguments.push_back(L"--software");
#else
            if (view) arguments.push_back(L"--software");
#endif
        } else {
            std::vector<Part> parts;
            if (id == "mslug2") {
                parts = {{"241-c1.c1", 0x394b5e0d}, {"241-c2.c2", 0xe5806221}, {"241-c3.c3", 0x9f6bfa6f},
                    {"241-c4.c4", 0x7d3e306f}, {"241-m1.m1", 0x94520ebd},
                    {"241-p1.p1", turbo ? 0xdf5d6fbcu : 0x2a53c5dau}, {"241-p2.sp2", 0x38883f44},
                    {"241-s1.s1", 0xf3d32f0f}, {"241-v1.v1", 0x99ec20e8}, {"241-v2.v2", 0xecb16799}};
            } else if (id == "mslug") {
                parts = {{"201-c1.c1", 0x72813676}, {"201-c2.c2", 0x96f62574}, {"201-c3.c3", 0x5121456a},
                    {"201-c4.c4", 0xf4ad59a3}, {"201-m1.m1", 0xc28b3253}, {"201-p1.p1", 0x08d8daa5},
                    {"201-s1.s1", 0x2f55958d}, {"201-v1.v1", 0x23d22ed1}, {"201-v2.v2", 0x472cf9db}};
            } else if (id == "mslugx") {
                parts = {{"250-c1.bin", 0x09a52c6f}, {"250-c2.bin", 0x31679821}, {"250-c3.bin", 0xfd602019},
                    {"250-c4.bin", 0x31354513}, {"250-c5.bin", 0xa4b56124}, {"250-c6.bin", 0x83e3e69d},
                    {"250-m1.bin", 0xfd42a842}, {"250-p1.bin", 0x81f1f60b}, {"250-p2.bin", 0x1fda2e12},
                    {"250-s1.bin", 0xfb6f441d}, {"250-v1.bin", 0xc79ede73}, {"250-v2.bin", 0xea9aabe1},
                    {"250-v3.bin", 0x2ca65102}};
            } else {
                return Fail(id, "This game isn't in the trial yet.");
            }
            for (const Part &part : {Part{"000-lo.lo", 0x5a86cff2}, Part{"sfix.sfix", 0xc2ea0cfd},
                     Part{"sm1.sm1", 0x94416d67}, Part{"sp-s2.sp1", 0x9036d879}})
                parts.push_back(part);
            const fs::path beside = rom.parent_path(), files = folder / "files" / (turbo ? "turbo" : id);
            std::string why;
            std::vector<std::string> from = {rom.u8string(),
                (beside / (turbo ? "mslug2t.zip" : id + ".zip")).u8string(), (beside / "mslug2.zip").u8string()};
            for (const std::string &one : Neogeo(rom, here)) from.push_back(one);
            if (!Unpack(parts, from, files, why))
                return Fail(id, why);
            program = MenuProgram(engine / (turbo ? "mslug2t" SLUG_EXE : id + SLUG_EXE));
            SetEnvironmentVariableA("SLUG_SETUP",
                (std::to_string(fast) + " " + std::to_string(view) + " " + (width == 400 ? "1" : "0") +
                    (full || on_crt ? " 1" : " 0"))
                    .c_str());
            // Straight to the title: the number of frames to skip, up to the last empty picture before the title. With
            // the language set to Japanese, 1 first shows a notice for 300 frames.
            const bool japan = values[kOperator + SLUG_OP_game_language] == 1;
            if (values[kBoot] == 0) {
                // clang-format off
                SetEnvironmentVariableA("SLUG_BOOT",
                    console          ? (id == "mslug"  ? (fast ? "977" : "999")
                                      : id == "mslugx" ? (fast ? "779" : "867")
                                      :                   fast ? "691" : "812")
                    : id == "mslug"  ? (japan ? (fast ? "1512" : "1620")
                                              :  fast ? "1212" : "1320")
                    : id == "mslugx" ? (fast ? "176" : "260")
                    :                   fast ? "816" : "958");
                // clang-format on
            } else
                SetEnvironmentVariableA("SLUG_BOOT", nullptr);
            SetEnvironmentVariableW(L"SLUG_HOME", saves.c_str());
            SetEnvironmentVariableW(L"SLUG_SETTINGS", (folder / "player.ini").c_str());
            // The buttons from the launcher's Controllers page: the keys go into player.ini, the gamepad's buttons into
            // SLUG_PADS. Each row: the name in settings.ini, the name in player.ini.
            static const char *const names[][2] = {{"up", "up"}, {"down", "down"}, {"left", "left"}, {"right", "right"},
                {"b1", "a"}, {"b2", "b"}, {"b3", "c"}, {"b4", "d"}, {"start", "start"}, {"coin", "select"}};
            static const char *const pads[] = {
                "dpup", "dpdown", "dpleft", "dpright", "x", "a", "b", "y", "start", "none"};
            std::vector<std::string> lines;
            {
                std::ifstream file(folder / "player.ini");
                std::string entry;
                while (std::getline(file, entry)) lines.push_back(entry);
            }
            std::string buttons;
            for (int player = 0; player < 2; player++)
                for (int button = 0; button < 10; button++) {
                    const std::string number = std::to_string(player + 1),
                                      key = ini.get("keyboard" + number, names[button][0]);
                    if (!key.empty()) {
                        const std::string prefix = "p" + number + "_" + names[button][1] + "=";
                        bool found = false;
                        for (std::string &entry : lines)
                            if (entry.rfind(prefix, 0) == 0) {
                                entry = prefix + key;
                                found = true;
                            }
                        if (!found) lines.push_back(prefix + key);
                    }
                    const std::string pad = ini.get("gamepad" + number, names[button][0]);
                    buttons += (pad.empty() ? pads[button] : pad) + " ";
                }
            lines.erase(std::remove_if(lines.begin(), lines.end(),
                            [](const std::string &one) { return one.rfind("volume=", 0) == 0; }),
                lines.end());
            lines.push_back("volume=" + volume);
            {
                std::ofstream file(folder / "player.ini");
                for (const auto &entry : lines) file << entry << "\n";
            }
            SetEnvironmentVariableA("SLUG_PADS", buttons.c_str());
            arguments = {L"--rom-path", files.wstring(), L"--bios-path", files.wstring()};
        }
        if (!fs::exists(program, error)) return Fail(id, "The game's program is missing: " + program.u8string());
        std::wstring line = Quote(program.wstring());
        for (const auto &argument : arguments) line += L" " + Quote(argument);
        for (const auto &argument : rest) line += L" " + Quote(argument);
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
        // Keep a volume that was changed in the game's own menu.
        if (!new_engine) {
            std::ifstream file(folder / "player.ini");
            for (std::string entry; std::getline(file, entry);)
                if (entry.rfind("volume=", 0) == 0 && entry != "volume=" + volume) {
                    recomp::Ini after(folder / "settings.ini");
                    after.load();
                    after.set(
                        "features", "volume", std::to_string(std::clamp(10 - atoi(entry.c_str() + 7) / 10, 0, 10)));
                    after.save();
                }
        }
        // (a CRT is always full screen: that says nothing about the player's own choice)
        TakeChoices(choices, folder / "settings.ini", Settings(), [&](int value) { full = on_crt ? full : value != 0; });
        TakeChoices(crt_choices, folder / "settings.ini", Settings(), [](int) {});
        crt.Ended();
        DWORD code = 1;
        GetExitCodeProcess(process.hProcess, &code);
        CloseHandle(process.hProcess);
        CloseHandle(process.hThread);
        if (code < kStartAgain || code > kStartLastBoss) return static_cast<int>(code);
        // A mission chosen in the launcher is only for the first start.
        start.clear();
        // Go on where the player was (slot 0). A save from the other play area or machine doesn't work here. In that
        // case, leave a mark for the next time and look for a mark in the other folder.
        recomp::Ini next(folder / "settings.ini");
        next.load();
        const std::vector<int> next_values = recomp::FeatureValues(next, Settings());
        const bool crt_next = crt.On(CrtWish(next_values, Settings()));
        const bool full_next = !crt_next && next_values[kShape] != 2 && next_values[kArea] == 0,
                   console_next = next_values[kMachine] == 1;
        if (new_engine && !on_crt && next.has("features", "fullscreen")) full = next.get("features", "fullscreen") != "0";
        if (full_next == (view == 2) && console_next == console) {
            load = L"0";
        } else {
            std::ofstream(saves / "left-here") << "0";
            const fs::path mark = folder / "saves" / folder_name(full_next, console_next) / "left-here";
            load = fs::remove(mark, error) ? L"0" : L"";
        }
        // The save still has the text in the old language in it, so start from the title.
        if (next_values[kOperator + SLUG_OP_game_language] != values[kOperator + SLUG_OP_game_language]) load = L"";
        if (code != kStartAgain) load = L"";
        if (code == kStartAttack) start = L"attack";
        if (code == kStartSpeedrun) start = L"speedrun";
        if (code >= kStartBossRush) start = L"bossrush" + (code > kStartBossRush ? std::to_wstring(code - kStartBossRush) : L"");
    }
}
