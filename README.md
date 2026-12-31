# GunRun 启动器 · 简体中文

**汉化作者 A-FEI** · [下载 Windows x64 最新版](https://github.com/nodesire7/GunRun-Launcher-ZH/releases/latest) · [网盘](https://pan.gbtgame.me) · [原作 deaconblue5/GunRun](https://github.com/deaconblue5/GunRun)

在上游多语言菜单中加入简体中文，保留英语、西班牙语和巴西葡萄牙语。从 v1.0.5.1 起，启动器和游戏内 GunRun 菜单共用语言选择。中文覆盖选关、挑战、存读档、按键、训练、作弊、录制等界面。游戏 ROM 内的标题图、台词、原生菜单不在本次翻译范围，未匹配的提示仍显示原文。安装包不含游戏 ROM 或 BIOS。

1. 下载本仓库发布页的 Windows x64 压缩包，解压后运行 `GunRun.exe`。请自备游戏文件。
2. 启动器默认跟随系统。要手动选择中文，请打开 **Global settings → Language → 简体中文**。Windows 需安装微软雅黑、宋体或黑体。切换语言后重新从启动器进入游戏，按 Esc 或手柄菜单键查看游戏内菜单。游戏设置中的「游戏语言」只控制原版游戏文字。
3. 在 **文件与网盘** 页查看作者、扫描二维码，或点击 **打开网盘**。只有点击按钮才会请求系统浏览器打开网页。
4. 使用 **检查更新** 获取本仓库发布的配套版本。首次从上游版迁移时请手动安装本仓库的版本。更新前请备份个人数据。

## 同步与构建

本仓库保留上游历史。维护者检查上游新版本后合并对应标签，更新译文，重新编译并发布。上游发布不会直接覆盖汉化版。源码用户可通过 `git pull --ff-only` 同步本仓库。

- 语言表在 [i18n_zh_cn.h](launcher/recomp-common/i18n_zh_cn.h)，语言识别在 [i18n.h](launcher/recomp-common/i18n.h)。设置环境变量 `RECOMP_I18N_MISSING` 为本地文件路径，可以收集缺失的界面文字。日志可能包含本机路径，请勿直接公开。
- 按下方上游构建说明准备依赖，克隆时改用本仓库的地址。在仓库根目录执行 `python launcher/build.py launcher slug-go`。使用 `GunRun.exe --screenshot test` 可生成各页面截图。
- 游戏内菜单另有 [中文词表](tools/zh_menu/zh-CN.json) 和[字形绘制代码](tools/zh_menu/menu.cpp)。设置 `SLUG_PRIVATE` 为构建目录，`SLUG_LLVM` 为 LLVM-MinGW 的 bin 目录。将上游 v1.0.5 的 `GunRun-v1.0.5-Windows-x64.zip` 放在构建目录，执行 `python -m pip install freetype-py pefile` 和 `python tools/zh_menu/build.py`。默认读取 `C:/Windows/Fonts/NotoSansSC-VF.ttf`，也可用 `GUNRUN_SC_FONT` 指向 Noto Sans SC 可变字体。字形许可见 [OFL](licenses/GunRun-CJK.txt)。
- 工具核对上游包 SHA-256，按符号定位官方 Windows x64 程序中的翻译和绘字函数，生成九个含中文字形的独立 `engine/*-zh.exe`（包括 2 Turbo）。原版引擎供其他语言使用。上游升级后须重新核对函数接口、布局与哈希并测试，不能直接套用其他版本。
- 使用上游 GitHub Release 公布的 SHA-256。执行 `python tools/package_zh.py <官方包路径> <官方SHA256> <新GunRun.exe路径> <输出目录>`，打包时从新启动器所在目录读取 slug-go.exe 和 engine 下的中文程序，不读取安装目录。将生成的 ZIP 和 `update-windows-x64.txt` 一起发布，版本标签须为 `v` 加 `launcher/VERSION` 的内容。
- 沿用 [GPL-3.0](LICENSE) 和[上游第三方声明](THIRD_PARTY_NOTICES.md)。以下为原项目文档，其中的发布链接指向上游。

---

<p align="center"><img src="docs/logo.png" alt="GunRun" width="420"></p>

<h1 align="center">GunRun</h1>

<p align="center"><b>A free fan project that recompiles the Metal Slug games and adds quality of life improvements, all in one
launcher. Metal Slug 1, 2, 2 Turbo, X, 3, 4, 5, 6 and XX as native PC programs, with real widescreen, 60fps, HDR,
shaders, training tools and Score attack.</b></p>

<p align="center">Created by <a href="https://github.com/deaconblue5">deaconblue5</a></p>

<p align="center">
  <a href="LICENSE"><img alt="License: GPL-3.0" src="https://img.shields.io/badge/license-GPL--3.0-blue"></a>
  <img alt="Platforms" src="https://img.shields.io/badge/platforms-Windows%20%7C%20Linux%20x86--64-informational">
</p>

<p align="center">
  <a href="../../releases">Download</a> ·
  <a href="https://youtu.be/s2hAoyg3i1Y">Trailer</a> ·
  <a href="#getting-started">Getting started</a> ·
  <a href="#system-requirements">Requirements</a> ·
  <a href="#the-games">Games</a> ·
  <a href="#widescreen">Widescreen</a> ·
  <a href="#controls">Controls</a> ·
  <a href="#menu">Menu</a> ·
  <a href="#how-it-works">How it works</a> ·
  <a href="#roadmap">Roadmap</a> ·
  <a href="#common-questions">Questions</a> ·
  <a href="../../issues">Report a bug</a>
</p>

<p align="center">
  <a href="https://youtu.be/s2hAoyg3i1Y"><img src="https://img.youtube.com/vi/s2hAoyg3i1Y/maxresdefault.jpg" alt="Watch the trailer" width="560"></a>
  <br><sub>Trailer (click to watch on YouTube)</sub>
</p>

This isn't a remake in a new engine. GunRun runs the games' own original code, recompiled into native PC code.

> [!IMPORTANT]
> **No game files are included.** You need your own ROM sets, and we can't help you find them. GunRun only reads them.
> This is an unofficial fan project. It isn't made, approved or supported by SNK, Sega or anyone else who owns the games.

## Getting started

1. Download GunRun for your system from [Releases](../../releases) and unpack it into a new folder.
2. Start `GunRun.exe`, or `gunrun.sh` on Linux.
3. Choose the folder with your ROM sets. GunRun finds the games in it and tells you if something is missing.
4. Pick a game and press Play. The default settings are fine, just play.

<p align="center"><img src="docs/launcher.png" alt="The launcher, with all eight games to choose from" width="800"></p>

## The games

| Game | From | Files you need |
| --- | --- | --- |
| Metal Slug | Neo Geo, 1996 | `mslug.zip` |
| Metal Slug 2 | Neo Geo, 1998 | `mslug2.zip` |
| Metal Slug 2 Turbo | hack of 2 with much less slowdown | `mslug2t.zip` and `mslug2.zip` |
| Metal Slug X | Neo Geo, 1999 | `mslugx.zip` |
| Metal Slug 3 | Neo Geo, 2000 | `mslug3.zip` |
| Metal Slug 4 | Neo Geo, 2002 | `mslug4.zip` |
| Metal Slug 5 | Neo Geo, 2003 | `mslug5.zip` |
| Metal Slug 6 | Atomiswave, 2006 | `mslug6.zip`, and `awbios.zip` if `bios0.ic23` isn't in it |
| Metal Slug XX | Xbox 360 download version, 2010 | `Metal Slug XX (World) (XBLA).zip`, the build of 22 or 10 February 2010 |

The Neo Geo games also need **`neogeo.zip`**, the system's own files, in the same folder. The names are those MAME uses.

### What has to be in each zip

Click a name to see its files. A current MAME set has all of them. The checksums (CRC-32) are what counts: in 1 to 5 and X, a
file with another name is fine if its checksum is the same. Extra files don't matter. 7-Zip shows the checksum in the CRC column when you open the zip.

<details>
<summary><b><code>neogeo.zip</code>: needed by 1 to 5, 2 Turbo and X</b></summary>

| File | CRC-32 |
|---|---|
| `000-lo.lo` | `5a86cff2` |
| `sfix.sfix` | `c2ea0cfd` |
| `sm1.sm1` | `94416d67` |
| `sp-s2.sp1` | `9036d879` |

Only for the home console setting (AES), one of these as well: `neo-epo.bin` (`d27a71f1`) or `neo-po.bin` (`16d0c132`).

</details>

<details>
<summary><b>Metal Slug: <code>mslug.zip</code></b></summary>

| File | CRC-32 |
|---|---|
| `201-c1.c1` | `72813676` |
| `201-c2.c2` | `96f62574` |
| `201-c3.c3` | `5121456a` |
| `201-c4.c4` | `f4ad59a3` |
| `201-m1.m1` | `c28b3253` |
| `201-p1.p1` | `08d8daa5` |
| `201-s1.s1` | `2f55958d` |
| `201-v1.v1` | `23d22ed1` |
| `201-v2.v2` | `472cf9db` |

</details>

<details>
<summary><b>Metal Slug 2: <code>mslug2.zip</code></b></summary>

| File | CRC-32 |
|---|---|
| `241-c1.c1` | `394b5e0d` |
| `241-c2.c2` | `e5806221` |
| `241-c3.c3` | `9f6bfa6f` |
| `241-c4.c4` | `7d3e306f` |
| `241-m1.m1` | `94520ebd` |
| `241-p1.p1` | `2a53c5da` |
| `241-p2.sp2` | `38883f44` |
| `241-s1.s1` | `f3d32f0f` |
| `241-v1.v1` | `99ec20e8` |
| `241-v2.v2` | `ecb16799` |

</details>

<details>
<summary><b>Metal Slug 2 Turbo: <code>mslug2t.zip</code></b></summary>

| File | CRC-32 |
|---|---|
| `941-p1.p1` | `df5d6fbc` |

Everything else comes from Metal Slug 2, so keep `mslug2.zip` in the same folder, or have its files in this zip too.

</details>

<details>
<summary><b>Metal Slug X: <code>mslugx.zip</code></b></summary>

| File | CRC-32 |
|---|---|
| `250-c1.bin` | `09a52c6f` |
| `250-c2.bin` | `31679821` |
| `250-c3.bin` | `fd602019` |
| `250-c4.bin` | `31354513` |
| `250-c5.bin` | `a4b56124` |
| `250-c6.bin` | `83e3e69d` |
| `250-m1.bin` | `fd42a842` |
| `250-p1.bin` | `81f1f60b` |
| `250-p2.bin` | `1fda2e12` |
| `250-s1.bin` | `fb6f441d` |
| `250-v1.bin` | `c79ede73` |
| `250-v2.bin` | `ea9aabe1` |
| `250-v3.bin` | `2ca65102` |

</details>

<details>
<summary><b>Metal Slug 3: <code>mslug3.zip</code></b></summary>

| File | CRC-32 |
|---|---|
| `256-c1.c1` | `5a79c34e` |
| `256-c2.c2` | `944c362c` |
| `256-c3.c3` | `6e69d36f` |
| `256-c4.c4` | `b755b4eb` |
| `256-c5.c5` | `7aacab47` |
| `256-c6.c6` | `c698fd5d` |
| `256-c7.c7` | `cfceddd2` |
| `256-c8.c8` | `4d9be34c` |
| `256-m1.m1` | `eaeec116` |
| `256-pg1.p1` | `b07edfd5` |
| `256-pg2.p2` | `6097c26b` |
| `256-v1.v1` | `f2690241` |
| `256-v2.v2` | `7e2a10bd` |
| `256-v3.v3` | `0eaec17c` |
| `256-v4.v4` | `9b4b22d4` |
| `neo-sma` | `9cd55736` |

</details>

<details>
<summary><b>Metal Slug 4: <code>mslug4.zip</code></b></summary>

| File | CRC-32 |
|---|---|
| `263-c1.c1` | `84865f8a` |
| `263-c2.c2` | `81df97f2` |
| `263-c3.c3` | `1a343323` |
| `263-c4.c4` | `942cfb44` |
| `263-c5.c5` | `a748854f` |
| `263-c6.c6` | `5c8ba116` |
| `263-m1.m1` | `46ac8228` |
| `263-p1.p1` | `27e4def3` |
| `263-p2.sp2` | `fdb7aed8` |
| `263-v1.v1` | `01e9b9cd` |
| `263-v2.v2` | `4ab2bf81` |

</details>

<details>
<summary><b>Metal Slug 5: <code>mslug5.zip</code></b></summary>

| File | CRC-32 |
|---|---|
| `268-c1c.c1` | `ab7c389a` |
| `268-c2c.c2` | `3560881b` |
| `268-c3c.c3` | `3af955ea` |
| `268-c4c.c4` | `c329c373` |
| `268-c5c.c5` | `959c8177` |
| `268-c6c.c6` | `010a831b` |
| `268-c7c.c7` | `6d72a969` |
| `268-c8c.c8` | `551d720e` |
| `268-m1.m1` | `4a5a6e0e` |
| `268-p1cr.p1` | `d0466792` |
| `268-p2cr.p2` | `fbf6b61e` |
| `268-v1c.v1` | `ae31d60c` |
| `268-v2c.v2` | `c40613ed` |

</details>

<details>
<summary><b>Metal Slug 6: <code>mslug6.zip</code></b></summary>

| File | CRC-32 |
|---|---|
| `ax3001m01.mrom1` | `e56417ee` |
| `ax3001p01.fmem1` | `af67dbce` |
| `ax3002m01.mrom2` | `1be3bbc1` |
| `ax3003m01.mrom3` | `4fe37370` |
| `ax3004m01.mrom4` | `2f4c4c6f` |
| `bios0.ic23` | `719b2b0b` |

`bios0.ic23` can also be in `awbios.zip` in the same folder.

</details>

<details>
<summary><b>Metal Slug XX: both builds that work</b></summary>

The Xbox 360 download version (XBLA), usually named `Metal Slug XX (World) (XBLA)`. Two builds of it work, from 10 and 22
February 2010. They have the same size, so compare the SHA-1 of `default.xex`:

| | `default.xex`, SHA-1 | Built on |
|---|---|---|
| Works | `7270c76955ca66100d79d1bcb0fe0e5e91340da0` | 2010-02-22 |
| Works, needs GunRun 1.0.2 or newer | `213ae150bc926b09603886906c8964a36aec20d6` | 2010-02-10 |

With any other build, the launcher tells you that it's a different one. Any of these forms works:

- the package as the console has it: one file with a long name, such as `6F367CCC...` or `58410972000D0000`
- a zip or 7z with that file in it
- the folder with the unpacked files: `default.xex` and a `media` folder next to it, also as a zip

The versions for other systems, like PSP and Steam, don't work. GunRun can't open rar files, so unpack those first.

</details>

If you have both versions of 2, you choose in the launcher. We recommend Turbo. Leona in XX is a separate add-on: put your
own copy in the `roms` folder and GunRun adds it when you start XX, or choose it in XX's Game settings, under Game file.

## Status

| Area | State |
| --- | --- |
| Metal Slug 1, 2, 2 Turbo, X, 3, 4, 5 | Working |
| Metal Slug 6 | Working |
| Metal Slug XX | Working |
| Widescreen, 16:9 and 16:10 | Working in every game. You may still see small faults at the sides |
| Walking and shooting across the whole wide picture | Working in every game |
| 60fps | Working in every game. Short stretches can still run without the extra pictures |
| HDR | Working, tested on the Steam Deck OLED |
| Shaders and borders | Working in every game |
| Save states | Working in 1 to 6. XX has its own save |
| Windows 10 and 11 | Tested the most |
| Linux, x86-64 | New, with much less testing than Windows |
| Mac | In the works |
| Online play | Planned for 1.1, see the [Roadmap](#roadmap) |

Please report anything that looks or plays wrong in [Issues](../../issues). Say which game and mission it was, and add the
log: it's in `user/GunRun/Games/<game>/logs`.

## Widescreen

<p align="center"><img src="docs/widescreen.png" alt="Six of the games in widescreen: Metal Slug, 2 Turbo, 3, 4, 5 and 6" width="960"></p>

<p align="center"><img src="docs/compare.png" alt="The same moment in Metal Slug X, in 4:3 and in 16:9. The wide picture shows a whole tank, 4:3 only its front" width="960"><br><sub>The same moment in Metal Slug X. In 4:3 you only see the front of the tank on the right.</sub></p>

The arcade games are 4:3. GunRun shows more of the level instead of stretching the picture. The sides are filled with the
level's own scenery, taken from your copy of the game. Where a game never had anything there, the scenery is continued.

- **Screen shape:** 16:9, 16:10 or the original 4:3. In 4:3 the Neo Geo games can also show the full 320x224 (Overscan).
- **Play area, Full width:** you walk and shoot across the whole wide picture. Enemies still come at the moment and place
  they did in the arcade, so they can pop in at the sides ([why](#common-questions)).
- **Play area, Original:** the same wide picture, but you can only go as far as in the arcade.
- **Demos** play exactly as they were recorded.

## What else it adds

- **60fps:** an extra picture between every two of the game's own, so everything moves more smoothly. The
  game itself plays the same.
- **Speed, 1 to 5 and X:** Optimized gets rid of most of the original slowdown. Arcade keeps it.
- **Less input lag:** several options, with a readout that shows what they do.
- **Pick a mission:** start any mission, at its beginning or at a later part such as "Part 2: Market". In 1 to 6 you can
  also start right at the boss.
- **Score attack** with a score table for each game.
- **Speedrun:** a whole game against the clock, from landing in Mission 1 to the last hit on the last boss.
- **Boss Rush:** every mission's boss, one after the other, against the clock. Or pick one boss and fight just that one.
- **Training:** practice point, rewind (1 to 6 and X), fast forward at the speed you choose, input display and hit boxes. There's also a debug page with the makers' own test switches.
- **Cheats:** first weapon, infinite ammo, grenades, lives, time and vehicle armor, invincibility, and calling in a Slug
  (not in 6). All off unless you turn them on.
- **Capture:** screenshots, videos, and the last 30 seconds as a video.
- **The picture:** RetroArch's shaders with their settings, bilinear filtering, your own shader presets,
  borders for 4:3 and for screens wider than the picture, HDR, V-Sync.
- **Boss health bar** with the boss's name. Off unless you turn it on. In Boss Rush it's always there.
- **Your own soundtrack:** play your own music files in place of a game's music. The game's page in the launcher has the
  folder for them, and a list of the songs is in there.
- **CRT output, experimental:** sends the games' real 15 kHz picture to a CRT, using
  [Switchres](https://github.com/antonioginer/switchres), the same tool GroovyMAME uses. On Windows it needs a Radeon card
  with CRT Emudriver, on Linux it needs X11. XX has no 15 kHz picture of its own, so there GunRun makes a 4:3 one from its wide one.
- **Comfort:** autosave at each mission, rapid fire, controller rumble, Vulcan Fix, a softer sound filter, blood color,
  game language, straight to the title.

Not every game has every option. The launcher says which games a setting is for.

## Download

| System | What to get |
| --- | --- |
| Windows 10 or 11, 64 bit | `GunRun-v1.0.5-Windows-x64.zip` |
| Linux, x86-64 | `GunRun-v1.0.5-Linux-x64.tar.gz` |

**Windows:** unpack it anywhere except Program Files, and start `GunRun.exe`. The programs aren't signed. If Windows warns
you, choose More info, then Run anyway.

**Linux:** unpack it on the computer it will run on, because copying through Windows or a USB stick can lose the files'
permissions. Double-click `gunrun.sh` and choose Execute, or type `bash gunrun.sh`. It's a native program, you don't need
Proton. On a Steam Deck, do this in Desktop Mode, then use Add to Steam in the launcher to get the games into Game Mode.

**RecompLauncher:** both downloads carry the file [RecompLauncher](https://github.com/elripalda/RecompLauncher) needs to
start each game by itself. Settings and saves then go into the folder it chooses.

### System requirements

| | Minimum, 1 to 6 | Minimum, XX | Recommended, all games with 60fps on |
| --- | --- | --- | --- |
| System | Windows 10 or Linux, 64 bit | the same | Windows 11 or a recent Linux, 64 bit |
| Processor | 64 bit, 2 cores | 4 cores (Intel Core or AMD, from about 2009) | Core i5-10400, Ryzen 5 3600 or better |
| Graphics | OpenGL 3.3 | Direct3D 12 on Windows, Vulkan on Linux | GeForce GTX 1650, Radeon RX 570 or better |
| Memory | 4 GB | 8 GB | 8 GB |
| Free space | 1 GB, plus your ROMs | the same | the same |

- **Tested on:** a Core i5-11400F with a GeForce RTX 3060 Ti at 1920x1080, and a Steam Deck OLED.
- **The rest is an estimate.** We don't have weaker computers to try. XX doesn't need AVX2 anymore.
- **Heavy shaders** such as crt-royale, and 4K screens, need a stronger graphics card.
- **If a game isn't smooth,** turn off 60fps first, then the shader.

Is yours below this and it still runs well, or the other way round? Please tell us in [Issues](../../issues).

The first start of Metal Slug 6 takes about half a minute. The first start of XX unpacks the game and makes the scenery for
the sides, which can take a few minutes. Both happen only once.

### Settings, Steam and starting a game directly

You can start a game from the launcher, from Steam, from a desktop shortcut or with its own program, such as `mslug.exe`.
They all use the same settings and saves, in the folder `user` next to the program.

- **Global settings** in the launcher apply to every game.
- **Game settings**, and what you change in a game's own menu, apply only to that game. "Use global settings" on the
  game's page takes that back.
- **Buttons** are shared by all games, also when you change them in a game's menu. To give one game its own, use the
  Controllers page.
- **Add to Steam** and **Add shortcut** start the game through GunRun without opening the launcher's window. If you move
  the folder, add them again.
- Some settings count from the next start of the game. The menu says so where that is the case.
- **A newer version:** the button at the top of the launcher says "Update available" when there is one. It shows what's new,
  installs it and opens GunRun again. In Big Picture it's in the Esc menu. You can also unpack a new version over the old
  folder. Settings and saves stay either way. To turn the check off, go to Global settings, Updates.
- **From a front-end or a command line:** `GunRun.exe --play mslug2` starts a game without the launcher's window, and
  quitting takes you back. On Linux it's `./gunrun --play mslug2`. The names are `mslug`, `mslug2`, `mslugx`, `mslug3`, `mslug4`, `mslug5`, `mslug6` and
  `mslugxx`. Add `--esc-quits` and Esc closes the game right away. F1 still opens the menu. There is also a setting for
  that, "Esc closes the game".
- Don't start the programs in the folder `engine` yourself. They need the launcher to tell them where your files are.

## Controls

Change them on the launcher's Controllers page or in a game's menu.

| Action | Player 1 | Player 2 | Gamepad (Xbox names) |
| --- | --- | --- | --- |
| Move | <kbd>↑</kbd> <kbd>↓</kbd> <kbd>←</kbd> <kbd>→</kbd> | <kbd>W</kbd> <kbd>A</kbd> <kbd>S</kbd> <kbd>D</kbd> | D-pad or left stick |
| Shoot | <kbd>Z</kbd> | <kbd>G</kbd> | X |
| Jump | <kbd>X</kbd> | <kbd>H</kbd> | A |
| Grenade | <kbd>C</kbd> | <kbd>J</kbd> | B |
| D (1 to 5 and X) | <kbd>V</kbd> | <kbd>K</kbd> | Y |
| Change weapon (6 and XX) | <kbd>V</kbd> | <kbd>K</kbd> | RB |
| Slug attack (6), Special / Frontal attack (XX) | <kbd>B</kbd> | <kbd>L</kbd> | LB |
| Special action (XX) | <kbd>N</kbd> | <kbd>Y</kbd> | Y |
| Throw weapon (XX) | <kbd>M</kbd> | <kbd>U</kbd> | LT |
| Special melee attack (XX) | <kbd>,</kbd> | <kbd>I</kbd> | RT |
| Start | <kbd>1</kbd> | <kbd>2</kbd> | Start |
| Coin (with Free play off) | <kbd>5</kbd> | <kbd>6</kbd> | None. The game asks you for a button if it needs one |

| Key | Does |
| --- | --- |
| <kbd>Esc</kbd> or <kbd>F1</kbd>, or Select / Back, Start and Select together, or Guide on the gamepad | The menu |
| <kbd>F11</kbd> or <kbd>Alt</kbd>+<kbd>Enter</kbd> | Full screen. As a window, drag it to the size you like: each game remembers it |
| <kbd>Tab</kbd> (held, with Fast forward on) | Fast forward |
| <kbd>R</kbd> (held, 1 to 6 and X) | Rewind. Turn it on under Training first |

Hotkeys. You can change these on the Controllers page too. If you give a hotkey's key to one of your buttons, the hotkey
is left without a key, and the page tells you so.

| Hotkey | Does |
| --- | --- |
| <kbd>P</kbd> | Pause. While it's paused, <kbd>O</kbd> goes on one picture at a time |
| <kbd>F5</kbd> / <kbd>F9</kbd> (1 to 6 and X) | Save state / load state |
| <kbd>F6</kbd> / <kbd>F7</kbd> (1 to 6 and X) | Save slot before / after |
| <kbd>F12</kbd> | A screenshot. With <kbd>Alt</kbd>, it starts and stops a video |
| <kbd>F8</kbd> (1 to 6 and X) | Record a run. With <kbd>Shift</kbd>, play it back |
| <kbd>-</kbd> / <kbd>=</kbd> (3, 4 and 5) | Slower / faster |
| <kbd>F2</kbd> / <kbd>F3</kbd> (1 to 6 and X) | The arcade machine's test and service buttons |

## Menu

Every game has the same menu. A game leaves out what it doesn't have.

- **Game:** screen shape, play area, speed, difficulty, lives, time limit, continues, free play, blood, game language,
  arcade (MVS) or home console (AES), and more.
- **Display:** picture size, borders, shaders, HDR, V-Sync, 60fps, boss health bar, input lag readout.
- **Audio:** volume, also for music and effects separately, your own soundtrack, sound filter, mute in the background.
- **Controls:** buttons, rapid fire, rumble, less input lag.
- **System:** autosave, pause when you switch away, Esc closes the game.
- **Training, Cheats, Capture:** see [above](#what-else-it-adds).

## How it works

### The recompilation

The arcade games are 68000 machine code. A translator goes through that code and writes C and C++ that does the same thing,
and a normal compiler turns the result into a PC program. It's called static recompilation, and it all happens before you
download anything. The translated code can be entered at about 34,000 places in Metal Slug 1, 50,000 in 2 and 64,000 in X.
6 was SH-4 code for the Atomiswave, and XX was PowerPC code for the Xbox 360.

Your ROM set still supplies the graphics, the sound and the game's other data. The translation, and the code that stands in
for the console's graphics and sound chips, are based on work done by:

- **sp00nznet:** [neogeorecomp](https://github.com/sp00nznet/neogeorecomp), for 1, 2, 2 Turbo and X, in
  [Danilo P. da Silva's version](https://github.com/danilopaulinodasilva/neogeorecomp)
- **Tommy McLeroy:** [neogecomp](https://github.com/tmcleroy/neogecomp) and recomp-common, for 3, 4, 5, the launcher and all
  the menus
- **PocketLucho, flyinghead and the Flycast contributors:**
  [Dolphin Blue - Recomp](https://github.com/PocketLucho/Dolphin-Blue---Recomp) and
  [Flycast](https://github.com/flyinghead/flycast), for 6
- **FluffyQuack, Tom Clay and the Xenia project:**
  [the Metal Slug XX port](https://github.com/FluffyQuack/rexglue-MetalSlugXX) and
  [ReXGlue](https://github.com/rexglue/rexglue-sdk), for XX

### Why we built on other recomps

People in this community had already worked out how to recompile these games, and they did it well. Starting over would have
meant spending that time on something that already existed.

So we started from their work and put our time into what we wanted to add: real widescreen, 60fps, training tools, Score
attack and one launcher for everything. That took a lot of time by itself. The sides of the picture alone were gone through
game by game, scene by scene. GunRun wouldn't exist without the people above, and we're very grateful to them.

### Making a 4:3 game wide

The Neo Geo draws a picture of 320x224 pixels. We draw 400x224 for 16:9, which adds 40 pixels on each side (360x224 for
16:10).

The Neo Geo has no background layers. Apart from the text on top, everything you see is made of sprites, backgrounds
included. The console can show 381 of them, with at most 96 on one line, and the game only sets up the ones that fit its
4:3 screen. If we asked it for more, it would run out. So we leave its list alone, look up the level's map, work out which
columns come next, and draw those ourselves with the tiles in your ROM. The game never knows they're there.

That works as long as the level goes on past the old screen, and mostly it does. In some places, boss rooms for example, the
artists stopped at the edge. There we continue or mirror what they drew, one scene at a time.

Walking and shooting is a separate job, because the games keep you inside the old screen and remove your shots at its edge.
With Full width we move those limits for you. Enemies keep theirs, so they still show up where and when they did in the
arcade.

6 and XX were made for bigger screens, but the idea is the same: draw the background and the characters that the game leaves
out because they're off its 4:3 screen.

### 60fps

The Neo Geo's screen refreshes about 59 times a second, but Metal Slug mostly moves things on every second refresh. With
60fps on, we keep the last two pictures' worth of sprites and backgrounds, match them up, and draw one more picture with
everything halfway between.

The game never sees that picture. Its logic, timing and difficulty stay as they were. It costs one picture of delay, about
17 milliseconds. If the extra picture isn't ready in time, or the match looks wrong, we show the game's own picture instead.

### How close to the arcade?

**Closest to the arcade:** Play area Original and Speed Arcade. We don't claim that it is exact.

## Roadmap

**Main focus now: Android, Mac and Linux on ARM**

These are built from 1.0.5. Work on 1.1 starts once GunRun runs on all of them.

- **Android version**
- **Mac version**, for Apple silicon first, then Intel.
- **Linux on ARM**

**Also coming**

- **Pictures of the starting places** in Pick a mission, so you see where you'll begin.

**Planned for 1.1, after that**

- **One shared engine for 1 to 5 and X:** you won't see it, but new features and fixes reach all of them at once. The next
  two build on it.
- **Online play** with rollback netcode
- **Close to arcade-perfect, 1 to 5 and X:** with every setting on arcade original, we'll compare the games side by side with
  the [Neo Geo core for MiSTer](https://github.com/MiSTer-devel/NeoGeo_MiSTer) and work through the differences we find.

**Planned, no date yet**

- **More explosions at once** in Full width, 1 to 5 and X: the arcade games leave some out when too much is going on. Enemies
  and shots keep their arcade limit. This comes after the shared engine.
- **90 and 120fps**
- **A low-latency option for 60fps:** we'll explore predicting the extra frames instead of waiting for the game's next
  one. That would cut the added delay, but a guessed frame can be slightly off when something turns or stops.
- **Less slowdown through optimized game code:** we'll look into rewriting the slow parts of the games, as another way to
  get rid of the slowdown. Only if you can still switch back to the original speed.

**Ideas, no promises**

- **Character select across all the games** ([requested here](../../issues/1)): play as characters from the other games.
  The hard part is the missing artwork, such as vehicles, weapons and being turned into a mummy or a zombie.
- **4-player mode:** the original games are built for two, so this one needs a lot of work inside each game.
- **Content from the home versions** that the arcade games don't have, such as Combat School. You'd need your own copy of
  those versions too.
- **Cut content:** some games, such as Metal Slug 5, are said to have unused parts left in their files. We'd like to see
  what's there and whether any of it can be brought back.
- **Metal Slug 7,** the Nintendo DS game that XX is based on. You'd need your own copy.
- **Custom levels** for the Neo Geo games.

Missing something? Suggest it in [Issues](../../issues).

## Repository layout

| Path | Contents |
| --- | --- |
| `games12/` | Metal Slug 1, 2, 2 Turbo and X |
| `games345/` | Metal Slug 3, 4 and 5 |
| `ms6/` | our part of Metal Slug 6, and our changes to Flycast |
| `msxx/` | our part of Metal Slug XX, and our changes to ReXGlue |
| `shared/` | what the games share: menu, shaders, recording, training, wide picture |
| `launcher/` | the launcher, and `slug-go`, which starts the games |
| `lib/` | other people's code, with our changes in it |
| `ready/`, `tools/`, `tests/` | building and checking |
| `docs/` | building instructions |

## Common questions

**GunRun doesn't find my ROMs.** Check the names against [the list](#the-games), and don't unpack or rename the zips. The Neo
Geo games also need `neogeo.zip` in the same folder. If a set is there but incomplete, GunRun tells you what is missing.
[docs/ROMS.md](docs/ROMS.md) lists the files that belong in each zip.

**Can you tell me where to get the ROMs?** No, sorry. Please don't ask for them in Issues either.

**Windows warns me about the program.** That's because it isn't signed. If you got it from this page, choose More info, then
Run anyway.

**Where are my saves?** In the folder `user`, next to the program, together with your settings. To move to another computer,
take the whole GunRun folder with you.

**Can I play it like the original?** Yes. Set the screen shape to 4:3 and the speed to Arcade.

**Why do some things pop in at the sides in Full width?** The games were made for a 4:3 screen. They create enemies, prisoners,
items and anything else you can shoot just outside that picture, where you couldn't see it happen. The wide picture shows
that spot, so there you can see them appear. They only disappear past the edge of the wide picture, though. We leave the
way they appear as it is on purpose:

- Creating them earlier changes how the game plays. When we tried it, Metal Slug 1 got stuck.
- Drawing them earlier would show you things you can't hit yet.

Scenery that you can't shoot and that doesn't set anything off is drawn all the way to the edges.

**Why not wait for the Metal Slug Ultimate Collection?** We're looking forward to it too, and if you like these games, it's
worth buying. [SNK has announced it for 2027](https://www.snk-corp.co.jp/us/games/metalslug_ultimate_collection/), with quick
save, rewind and online rankings among other things. What we haven't seen announced is what GunRun is about: real widescreen,
60fps, HDR and options for less input lag. Once it's out, we'd like to bring as much of that to the collection as we can, if
it turns out to be possible.

**Why is 60fps off?** It adds about 17 ms of delay. Turn it on under Display and see if you like it.

## Building it

If you just want to play, get the finished [download](#download). You don't have to build anything.

The steps below build the launcher and the small program that starts the games. The games' translated code comes from the ROMs
and isn't published, but for 1 to 5 and X you can make it yourself from your own ROMs:
[docs/BUILDING.md](docs/BUILDING.md#metal-slug-1-to-5-and-x) has the steps.

### Windows

1. Install [Git](https://git-scm.com) and [Python](https://www.python.org) 3.12 or newer. Make a new folder and open
   PowerShell in it.
2. Get GunRun and the compiler, [llvm-mingw](https://github.com/mstorsjo/llvm-mingw). The compiler has to end up beside the
   `GunRun` folder:

   ```powershell
   git clone https://github.com/deaconblue5/GunRun.git
   curl.exe -LO https://github.com/mstorsjo/llvm-mingw/releases/download/20250613/llvm-mingw-20250613-ucrt-x86_64.zip
   tar -xf llvm-mingw-20250613-ucrt-x86_64.zip
   ```

3. Get SDL3 and zlib, and put them into a second folder named `slug-private`:

   ```powershell
   curl.exe -LO https://github.com/libsdl-org/SDL/releases/download/release-3.4.16/SDL3-devel-3.4.16-mingw.zip
   curl.exe -LO https://github.com/madler/zlib/releases/download/v1.3.1/zlib131.zip
   tar -xf SDL3-devel-3.4.16-mingw.zip
   tar -xf zlib131.zip
   mkdir slug-private/sdk/zlib
   Copy-Item -Recurse SDL3-3.4.16/x86_64-w64-mingw32 slug-private/sdk/SDL3
   $env:PATH = "$PWD\llvm-mingw-20250613-ucrt-x86_64\bin;$env:PATH"
   mingw32-make -C zlib-1.3.1 -f win32/Makefile.gcc libz.a
   Copy-Item zlib-1.3.1/libz.a slug-private/sdk/zlib
   ```

4. Build:

   ```powershell
   cd GunRun
   python launcher/build.py
   ```

`GunRun.exe` and `slug-go.exe` are now in `slug-private/out`. To try them, put `GunRun.exe` into an unpacked GunRun download in
place of the one there. `slug-go.exe` is the program behind `mslug.exe`, `mslug2.exe` and so on.

### Linux x86-64 and Steam Deck

On a Steam Deck, switch to Desktop Mode and open Konsole. You need Git, Python 3.12 or newer and about 6 GB of free space.
Everything stays in the folder you start in, and nothing is installed into the system.

1. Get GunRun and the compiler:

   ```bash
   git clone https://github.com/deaconblue5/GunRun.git
   curl -LO https://github.com/mstorsjo/llvm-mingw/releases/download/20250613/llvm-mingw-20250613-ucrt-ubuntu-22.04-x86_64.tar.xz
   tar -xf llvm-mingw-20250613-ucrt-ubuntu-22.04-x86_64.tar.xz
   ```

2. Get the libraries of Steam Runtime 3 "sniper" (1.2 GB). SDL and zlib are in there:

   ```bash
   curl -L -o sniper.tar.gz "https://repo.steampowered.com/steamrt3/images/3.0.20261110.268881/com.valvesoftware.SteamRuntime.Sdk-amd64,i386-sniper-sysroot.tar.gz"
   mkdir -p linux-sdk/sniper slug-private
   tar -xf sniper.tar.gz -C linux-sdk/sniper
   ```

3. Build:

   ```bash
   export SLUG_TARGET=linux
   export SLUG_LLVM="$PWD/llvm-mingw-20250613-ucrt-ubuntu-22.04-x86_64/bin"
   export SLUG_SYSROOT="$PWD/linux-sdk/sniper"
   cd GunRun
   python3 launcher/build.py
   ```

`gunrun` and `slug-go` are now in `slug-private/linux/out`. To try them, put `gunrun` into an unpacked GunRun download in place
of the one there, and start `gunrun.sh`.

Our own Linux programs are made on Windows with the same scripts and the same libraries. We haven't tried these steps on a
Linux machine yet, so please [tell us](../../issues) if one of them doesn't work.

## How it's made

GunRun is made by [deaconblue5](https://github.com/deaconblue5), with the help of AI coding tools. New builds are compared with earlier ones on recorded runs, picture by picture and
with the game's memory, so that an option that is off changes nothing.

## Credits

GunRun stands on other people's work:

- [neogecomp](https://github.com/tmcleroy/neogecomp), [cps2recomp](https://github.com/tmcleroy/cps2recomp) and
  [recomp-common](https://github.com/tmcleroy/recomp-common) by Tommy McLeroy: the base of 3, 4 and 5, of the launcher
  and of all the menus
- [neogeorecomp](https://github.com/sp00nznet/neogeorecomp) by sp00nznet, and
  [Danilo P. da Silva's version of it](https://github.com/danilopaulinodasilva/neogeorecomp), which we started from: the
  base of 1, 2 and X
- [Flycast](https://github.com/flyinghead/flycast) by flyinghead and its contributors, and
  [Dolphin Blue - Recomp](https://github.com/PocketLucho/Dolphin-Blue---Recomp) by PocketLucho: the base of 6
- [ner0](https://forums.libretro.com/t/flycast-atomiswave-service-button-transparant-character/25088) on the Libretro
  forums: found the hidden red blood setting of 6
- [Tzeentchnet](https://github.com/Tzeentchnet): two fixes in 6, picking up weapons with Invincibility on and the black box
  in Mission 1
- [ReXGlue](https://github.com/rexglue/rexglue-sdk) by Tom Clay, which comes from [Xenia](https://xenia.jp), and
  [FluffyQuack's Metal Slug XX port](https://github.com/FluffyQuack/rexglue-MetalSlugXX): the base of XX
- [MAME](https://www.mamedev.org), [Neo Geo Launcher](https://github.com/vornoff/neogeo-launcher) and the MiSTer cores:
  how the machines work
- [Musashi](https://github.com/kstenerud/Musashi), [z80](https://github.com/superzazu/z80) and
  [ymfm](https://github.com/aaronsgiles/ymfm): the processors and the sound chip
- [librashader](https://github.com/SnowflakePowered/librashader) and RetroArch's
  [slang-shaders](https://github.com/libretro/slang-shaders)
- [SDL](https://www.libsdl.org), [Dear ImGui](https://github.com/ocornut/imgui), [Inter](https://rsms.me/inter/),
  [stb](https://github.com/nothings/stb), [FAAC](https://github.com/knik0/faac),
  [minih264](https://github.com/lieff/minih264), [minimp4](https://github.com/lieff/minimp4),
  [Switchres](https://github.com/antonioginer/switchres), FFmpeg, libmspack, zlib and the LZMA SDK

The details and licence texts are in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) and beside each project's code.

Metal Slug is a trademark of SNK. This project is not affiliated with or endorsed by SNK, Sega or anyone else who owns the
games.

## License

Our own code is under the [GNU GPL, version 3](LICENSE). Code from other projects keeps its own licence: see the notices,
[ms6/README.md](ms6/README.md) and [msxx/README.md](msxx/README.md). The licence covers the code here, not the games.
