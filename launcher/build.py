"""Builds the launcher (GunRun), the program that starts each game for it (slug-go) and the one that switches a CRT's
mode (slug-crt; not for the Mac).

    launcher/build.py [launcher] [slug-go] [slug-crt]      (all, if none is named)

The programs go into ../../slug-private/out. How a file is compiled and linked is in tools/slugbuild.py.
The order of the flags and of the things to link matters: the finished programs are compared with
slug-private/expected.txt, byte for byte.
"""
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent / 'tools'))
import slugbuild

LIB = slugbuild.S / 'lib'
PRIVATE = slugbuild.P
EXPECTED = PRIVATE / 'expected.txt'
LINUX = slugbuild.LINUX
MAC = slugbuild.MAC

GAMES = ('mslug', 'mslug2', 'mslug3', 'mslug4', 'mslug5', 'mslug6', 'mslugx', 'mslugxx')

BASE = ['-DNEOGECOMP_68K']
OPTIMIZE = ['-O3', '-DNDEBUG']
WARNINGS = ['-Wall', '-Wextra', '-Wno-unused-parameter']
ZLIB = ['-isystem', LIB / 'zlib']
COMMON = [f'-I{HERE / "recomp-common"}']
MACHINE = [f'-I{HERE / "machine"}', *COMMON]
IMGUI = [
    '-DIMGUI_DEFINE_MATH_OPERATORS',
    '-DIMGUI_DISABLE_DEBUG_TOOLS',
    '-DIMGUI_DISABLE_DEMO_WINDOWS',
    '-DIMGUI_DISABLE_OBSOLETE_FUNCTIONS',
]
IMGUI_FOLDERS = [f'-I{LIB / "imgui"}', f'-I{LIB / "imgui/backends"}', f'-I{slugbuild.SDL3 / "include"}']

WINDOWS_LIBRARIES = [
    '-lkernel32', '-luser32', '-lgdi32', '-lwinspool', '-lshell32', '-lole32', '-loleaut32', '-luuid', '-lcomdlg32',
    '-ladvapi32',
]
IMAGE_VERSION = ['-Wl,--major-image-version,0,--minor-image-version,0']

ARCHIVE_SOURCES = (
    '7zAlloc', '7zArcIn', '7zBuf', '7zCrc', '7zCrcOpt', '7zDec', '7zStream', 'Bcj2', 'Bra', 'Bra86', 'BraIA64',
    'CpuArch', 'Delta', 'Lzma2Dec', 'LzmaDec', 'Ppmd7', 'Ppmd7Dec',
)
IMGUI_SOURCES = (
    'imgui', 'imgui_draw', 'imgui_tables', 'imgui_widgets', 'backends/imgui_impl_sdl3',
    'backends/imgui_impl_sdlrenderer3',
)
MACHINE_SOURCES = (
    'runtime/romset', 'machine/m68k', 'machine/neogeo', 'machine/neogeo_cart', 'machine/neogeo_video',
    'machine/neogeo_sound', 'machine/soundtrack', 'machine/z80', 'third_party/ymfm_opn', 'third_party/ymfm_ssg',
    'third_party/ymfm_adpcm', 'runtime/recomp68k', 'runtime/recomp_z80',
)
# Stand-ins for the translated games: the launcher contains none
NO_GAME_SOURCES = ('no_blocks68k', 'no_bios68k', 'no_z80_blocks')
LAUNCHER_SOURCES = (
    'main', 'app', 'big_picture', 'preview', 'clips', 'game_process', 'chime', 'startup', 'steam', 'online', 'covers',
    'jpeg_to_png', 'flags', 'run_program', 'ui', 'update',
)


def text_define(name, value):
    """-D for a macro that is a text"""
    return f'-D{name}="{value}"'


def build_archive(build):
    """The library that opens .zip and .7z"""
    flags = [*BASE, '-DZ7_EXTRACT_ONLY', '-DZ7_PPMD_SUPPORT', *COMMON, *ZLIB, *OPTIMIZE]
    objects = [build.cc('launcher/recomp-common/archive.cpp', [*flags, '-std=gnu++20', *WARNINGS])]
    for name in ARCHIVE_SOURCES:
        objects.append(build.cc(f'launcher/recomp-common/lzma/{name}.c', [*flags, *WARNINGS]))
    return build.lib('recomp_archive', objects)


def fonts_source():
    """The C++ file with the fonts and the flags as bytes"""
    files = (
        ('font_regular', LIB / 'inter/extras/ttf/Inter-Regular.ttf'),
        ('font_semibold', LIB / 'inter/extras/ttf/Inter-SemiBold.ttf'),
        ('flags', HERE / 'recomp-common/launcher/flags.png'),
    )
    text = '#include <cstddef>\n#include <cstring>\n#include <string_view>\n\nnamespace {\n'
    for name, file in files:
        data = file.read_bytes()
        text += f'const unsigned char k_{name}[{len(data)}] = {{' + ''.join(f'0x{byte:02x},' for byte in data) + '};\n'
        text += f'const size_t k_{name}_size = {len(data)};\n'
    text += '}\n\nconst char* source_revision() { return ""; }\n\nstd::string_view blob(const char* name) {\n'
    for name, _ in files:
        text += f'    if (std::strcmp(name, "{name}") == 0) '
        text += f'return {{reinterpret_cast<const char*>(k_{name}), k_{name}_size}};\n'
    return text + '    return {};\n}\n'


def make_sources(folder):
    """Writes the sources that are made from data: the games' settings, the fonts and the name of the icon"""
    folder.mkdir(parents=True, exist_ok=True)

    def write(name, text):
        (folder / name).write_bytes(text.encode())

    def config(game):
        return (HERE / f'games/{game}/game.cfg').read_text('utf8')

    write('all_games.inc', ''.join(f'{{"{game}", R"cfg({config(game)})cfg"}},\n' for game in GAMES))
    write('game_cfg.inc', f'R"cfg({config("mslug3")})cfg"\n')
    write('fonts.cpp', fonts_source())
    write('icon.rc', f'1 ICON "{(HERE / "assets/icon/icon.ico").as_posix()}"\n')
    return folder


def build_launcher():
    build = slugbuild.Build('gunrun' if LINUX else 'GunRun', slugbuild.OUT)
    made = make_sources(build.obj / 'made')

    imgui_flags = [*IMGUI, *BASE, *IMGUI_FOLDERS, *OPTIMIZE, '-std=gnu++20', *WARNINGS]
    imgui = build.lib('launcher_imgui', [build.cc(f'lib/imgui/{name}.cpp', imgui_flags) for name in IMGUI_SOURCES])

    config_flags = [*BASE, f'-I{made}', *MACHINE, *ZLIB, *OPTIMIZE, '-std=gnu++20', *WARNINGS]
    config = build.lib('neogecomp_game_config', [build.cc('launcher/runtime/game_config.cpp', config_flags)])

    machine_flags = [*BASE, *MACHINE, *ZLIB, *OPTIMIZE, '-std=gnu++20', *WARNINGS]
    objects = []
    for name in MACHINE_SOURCES:
        extra = ['-w'] if 'third_party' in name else []
        # On Linux every thread would need 1.6 MB of its stack for the picture. The launcher shows no game, so one
        # picture for all threads is enough.
        if LINUX and name == 'machine/neogeo_video':
            extra = [*extra, '-Dthread_local=']
        objects.append(build.cc(f'launcher/{name}.cpp', machine_flags + extra))
    machine = build.lib('neogecomp_machine', objects)
    no_game = build.lib('neogecomp_gen',
                        [build.cc(f'launcher/runtime/{name}.cpp', machine_flags) for name in NO_GAME_SOURCES])
    archive = build_archive(build)

    version = (HERE / 'VERSION').read_text().split('\n')[0].strip()
    flags = [
        *IMGUI,
        text_define('LAUNCHER_APP_ID', 'local.gunrun'),
        '-DLAUNCHER_COLLECTION=1',
        text_define('LAUNCHER_DISCLAIMER', 'Not affiliated with SNK.'),
        text_define('LAUNCHER_GAME_EXE', 'slug'),
        text_define('LAUNCHER_GAME_NAME', 'GunRun'),
        text_define('LAUNCHER_HOME_ENV', 'SLUG_LAUNCHER_HOME'),
        text_define('LAUNCHER_OLD_NAME', 'Slug Launcher'),
        text_define('LAUNCHER_PROGRAM', 'gunrun' if LINUX else 'GunRun' if MAC else 'GunRun.exe'),
        text_define('LAUNCHER_UPDATE_REPO', 'nodesire7/GunRun-Launcher-ZH'),
        text_define('LAUNCHER_VERSION', version),
        *BASE,
        text_define('RECOMP_MENU_BUTTON_DEFAULT', 'guide'),
        '-DRECOMP_WINHTTP=1',
        f'-I{HERE / "recomp-common/launcher/src"}',
        f'-I{HERE / "recomp-common"}',
        f'-I{LIB / "stb"}',
        *IMGUI_FOLDERS, *MACHINE, *ZLIB, *OPTIMIZE, '-std=gnu++17', *WARNINGS,
    ]
    sources = [f'recomp-common/launcher/src/{name}' for name in LAUNCHER_SOURCES]
    sources += ['recomp-common/settings', 'slug/description', 'slug/shortcuts']
    own = [build.cc(f'launcher/{name}.cpp', flags) for name in sources]
    own.append(build.cc(made / 'fonts.cpp', flags))

    if MAC:
        return build.link([
            *OPTIMIZE, *own, imgui, config, machine, no_game, archive, slugbuild.SDL3 / 'lib/libSDL3.0.dylib', '-lz',
        ])
    if LINUX:
        return build.link([
            *OPTIMIZE, *own, imgui, '-Wl,--start-group', config, machine, no_game, archive, '-Wl,--end-group',
            '-lSDL3', '-lz', '-lpthread', '-ldl', '-lm',
        ])
    icon = build.obj / 'icon.obj'
    subprocess.run([slugbuild.BIN / 'windres.exe', '-O', 'coff', made / 'icon.rc', icon], check=True)
    return build.link([
        *OPTIMIZE, '-static', '-mwindows', *own, icon, build.utf8(), *IMAGE_VERSION, imgui, '-liphlpapi', '-lws2_32', '-lwinhttp',
        config, machine, no_game, '-lole32', '-luuid', '-lshell32', '-ladvapi32',
        slugbuild.SDL3 / 'lib/libSDL3.dll.a', machine, no_game, archive, PRIVATE / 'sdk/zlib/libz.a',
        *WINDOWS_LIBRARIES,
    ], EXPECTED)


def build_starter():
    build = slugbuild.Build('slug-go', slugbuild.OUT)
    flags = [*BASE, *COMMON, *ZLIB, *OPTIMIZE, '-std=gnu++17', *WARNINGS]
    if LINUX or MAC:
        flags += ['-w', f'-I{slugbuild.SDL3 / "include"}']
    own = [build.cc('launcher/' + name, flags) for name in ('slug/go.cpp', 'recomp-common/settings.cpp')]
    archive = build_archive(build)
    if MAC:
        return build.link([*OPTIMIZE, *own, archive, '-lz'])
    if LINUX:
        return build.link([*OPTIMIZE, *own, archive, '-lz', '-lpthread', '-ldl'])
    return build.link([
        *OPTIMIZE, '-static', '-mwindows', *own, build.utf8(), *IMAGE_VERSION, archive, '-lshell32', PRIVATE / 'sdk/zlib/libz.a',
        *WINDOWS_LIBRARIES,
    ], EXPECTED)


def build_crt():
    """The only program with Switchres in it (crt/crt.cpp). It lies in engine/, beside the games."""
    build = slugbuild.Build('slug-crt', slugbuild.OUT)
    flags = [f'-I{LIB / "switchres"}', *OPTIMIZE, '-std=gnu++20', '-w']
    names = ['monitor', 'modeline', 'switchres', 'display', 'custom_video', 'log', 'edid']
    if LINUX:
        # X11's own libraries are opened when it runs, so it starts without them as well.
        flags.append('-DSR_WITH_XRANDR')
        names += ['display_linux', 'custom_video_xrandr']
    else:
        names += [
            'display_windows', 'custom_video_ati_family', 'custom_video_ati', 'custom_video_adl',
            'custom_video_pstrip', 'resync_windows',
        ]
    own = [build.cc(f'launcher/crt/{name}.cpp', flags) for name in ('crt', 'crt_switchres')]
    own += [build.cc(f'lib/switchres/{name}.cpp', flags) for name in names]
    if LINUX:
        return build.link([*OPTIMIZE, *own, '-lpthread', '-ldl'])
    return build.link([*OPTIMIZE, '-static', '-mwindows', *own, build.utf8(), *IMAGE_VERSION, *WINDOWS_LIBRARIES],
                      EXPECTED)


def main():
    wanted = sys.argv[1:] or ['launcher', 'slug-go', *([] if MAC else ['slug-crt'])]
    good = True
    if 'launcher' in wanted:
        good &= build_launcher()
    if 'slug-go' in wanted:
        good &= build_starter()
    if 'slug-crt' in wanted:
        good &= build_crt()
    sys.exit(not good)


main()
