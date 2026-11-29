# ogg-winmm — Visual Studio build

Visual Studio port of the build for [ayuanx/ogg-winmm](https://github.com/ayuanx/ogg-winmm)
(upstream commit `11c13ec`, 2025-06-20). The upstream project only ships a MinGW Makefile.
libogg and libvorbis are included as source, so there is nothing else to download or install.

## Requirements

- Visual Studio 2022 with the **Desktop development with C++** workload (v143 toolset, Windows 10/11 SDK)
- `ogg-winmm.slnx` needs VS 2022 **17.13 or newer**. For older versions, open `ogg-winmm.sln` (same project).

## Build

1. Open `ogg-winmm.slnx` (or `ogg-winmm.sln`).
2. Pick **Release | x86**. The project is 32-bit only, to match 32-bit games.
3. Build. Output:
   - `bin\Release\winmm.dll`
   - `bin\Release\winmm.ini` (copied by a post-build step)

The runtime is linked statically (`/MT`), so no VC++ redistributable is needed.

Command line alternative (Developer Command Prompt):

```
msbuild ogg-winmm.sln /p:Configuration=Release /p:Platform=x86
```

### Without Visual Studio (GCC)

The `Makefile` builds the same DLL with GCC (MinGW-w64), into `bin\gcc`, from
the same sources and `third_party/` libraries. On Windows, use the **x86**
edition of [w64devkit](https://github.com/skeeto/w64devkit) and run its
`make.exe` in this folder. From Linux: `make CROSS=i686-w64-mingw32-`.

## Install (e.g. HoMM2 GOG)

1. Back up the game's existing `WINMM.dll` (GOG's wrapper), then copy `winmm.dll` and `winmm.ini` into the game folder.
2. Put the music in a `Music` subfolder as `Track02.ogg`, `Track03.ogg`, … (track 1 is normally the data track).
   Change `CDDAPath` in `winmm.ini` if your music is in another folder.

## Debug builds log every MCI call

The **Debug** configuration defines `_DEBUG`, which turns on upstream's logging: every
`mciSendCommand` / `mciSendString` the game makes is written to `winmm.log` in the game's
working folder. Use it to see exactly how the game pauses, stops and resumes CD audio.

## What differs from upstream

| File | Change |
|---|---|
| `ogg-winmm.vcxproj`, `.filters`, `.slnx`, `.sln` | New Visual Studio project and solutions |
| `winmm.def` | Upstream `ogg-winmm.def` plus a header comment; exports unchanged |
| `ogg-winmm.rc` | Replaces `ogg-winmm.rc.in` (the Makefile filled in the version with `sed`; here it is fixed at 2025.06.20) |
| `compat/msvc_compat.h` | Force-included; maps `__attribute__` and `__builtin_return_address` to MSVC equivalents |
| `src/player.c` | One line added: `__declspec(align(4))` on `plr_buf`, replacing GCC's `aligned(4)` |
| `src/ogg-winmm.c` | **Position/resume fixes** (see "CD position fixes" below) |
| `third_party/` | libogg 1.3.5 and libvorbis 1.3.7 sources (decoder files only), compiled straight into the DLL |
| `Makefile` | Replaces upstream's MinGW Makefiles for this layout: builds from `src/` and `third_party/` |

All other sources in `src/` are unchanged from upstream.

## CD position fixes (`src/ogg-winmm.c`)

These make the emulated drive keep track of its position the way a real CD drive does:

1. **Mid-track starts report the right position.** The playback clock is backdated by the in-track start offset, so `MCI_STATUS_POSITION` is correct after `PLAY FROM` a point inside a track. (Fixes HoMM2 resuming the map music near the start of the track from the second resume on.)
2. **PAUSE freezes the position.** While paused, `MCI_STATUS_POSITION` and `MCI_STATUS_CURRENT_TRACK` report where playback was paused (upstream reported the start of the track: the old `FIXME`). `MCI_RESUME`, and `PLAY` without `MCI_FROM` while paused, re-anchor the clock so the position keeps counting from there.
3. **STOP keeps the position.** After `MCI_STOP` the position stays where playback stopped instead of jumping to the start of the track.
4. **PLAY without `MCI_FROM` continues from the current position** (where it was stopped, paused or seeked to) and plays to the end of the disc, as on real hardware. Upstream replayed from the previous `MCI_FROM`.
5. **SEEK sets the position**, and a millisecond/MSF `MCI_SEEK` now searches from the first track (upstream started the search at the last track, so it always landed on the last track).
6. **End of playback.** When playback runs to its `MCI_TO`, the position stays at that end point.
7. **Optional per-track resume** (`ResumeTracks` / `ResumeTimeout` in `winmm.ini`, off by default). For games that always replay a track from its start: when the game asks for the very start of a listed track that was stopped part-way earlier, playback continues from where it stopped. A track that plays to its end starts from the beginning next time. For HoMM2, `ResumeTracks = 5-10` covers the town themes.

## Licenses

- ogg-winmm: GPL-2.0, see `LICENSE.txt` (individual files carry their own notices)
- libogg, libvorbis: BSD-style, see `third_party/*/COPYING`
