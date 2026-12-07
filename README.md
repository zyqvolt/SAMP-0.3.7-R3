# SA-MP 0.3.7-R5

This branch archives the SA-MP 0.3.7-R5 client reconstructed from the original binary. Fixes and improvements are developed on `master`.

The 0.2x sources serve as reference material for names, organization and some code\
(`source/archive`, `tools/arctool2`, `tools/rcon`).

## Dependencies

RakNet, zlib, LZMA, and TTMath are pinned Git submodules under `third-party/`.\
BASS, Detours, and the modified DXUT sources are included directly.\
The DirectX SDK supplies D3DX9.\
The MSVC runtime is linked statically.

| Dependency | Match status |
| --- | --- |
| zlib 1.2.11 | All verified function bodies match the original. |
| LZMA 16.04 | All verified function bodies match the original. |
| BASS | The project uses [BASS 2.4.7](http://www.un4seen.com/stuff/bass247.zip), the same build shipped with the original client. |
| TTMath | Uses the [open.mp fork of TTMath 0.9.3](https://github.com/openmultiplayer/ttmath), which includes small source changes. |
| RakNet and DXUT | Closely match the client-specific versions in the original binary. Some implementations still differ. |
| Detours | The project uses the same Detours version as the original client (1.5 Build 46). |

## Utilities

The repository also includes the server browser and supporting tools:

| Tool | Source | Purpose |
| --- | --- | --- |
| `samp.exe` | [`tools/exgui`](tools/exgui) | Server browser, favorites, server queries and game launcher. |
| `rcon.exe` | [`tools/rcon`](tools/rcon) | Console client for remote server administration. |
| `arctool2.exe` | [`tools/arctool2`](tools/arctool2) | Builds SA-MP archives from a file list. |
| `launch3.exe` | [`tools/launch3`](tools/launch3) | Alternative game launcher with DLL injection. |

## Building an identical samp.dll (Linux, recommended)

This is how CI builds it: the result is byte-for-byte identical to the original 0.3.7-R5 `samp.dll`
(1,204,224 bytes, SHA-256 `b72b5dbe725f81864ca3f78bc7063bda56cc05fc7188af822fa7a754432553a2`).

1. Packages (Ubuntu/Debian; the 32-bit Wine is needed):

   ```console
   sudo dpkg --add-architecture i386 && sudo apt-get update
   sudo apt-get install wine32 wine aria2 p7zip-full cabextract msitools python3 python3-pip
   python3 -m pip install capstone pefile
   ```

2. Source and submodules:

   ```console
   git clone <this repo> samp && cd samp
   git submodule update --init --recursive
   ```

3. Toolchain (downloads VS .NET 2003, the Platform SDKs, the DirectX 9.0 SDK April 2005 and VC6 SP6 from
   archive.org and unpacks them; nothing is installed or run, every file is checked by MD5):

   ```console
   bash tools/progress/setup-toolchain.sh ~/r5-tools
   ```

4. Build (runs cl/link through Wine exactly like Visual Studio .NET 2003, then `tools/progress/stamp.py`):

   ```console
   python3 tools/progress/build.py . ~/r5-tools
   ```

   The DLL is written to `build/binaries/Release/samp.dll`. Rebuild everything after changing a header:
   build.py does not track header dependencies (`find source third-party -name '*.cpp' -exec touch {} +`).

5. Check it against the original (fetched from the official installer, which is only unpacked, never run):

   ```console
   bash tools/progress/get-original.sh ~/r5-original
   cmp ~/r5-original/samp.dll build/binaries/Release/samp.dll && echo identical
   python3 tools/progress/compare.py ~/r5-original/samp.dll build/binaries/Release/samp.dll \
       build/binaries/Release/samp.map --list functions.tsv
   python3 tools/progress/layout.py ~/r5-original/samp.dll build/binaries/Release/samp.dll functions.tsv
   ```

   `compare.py` scores the code function by function, `layout.py` checks addresses and the whole file.

What makes it identical, besides the source: the link order in `source/saco.order`, R5's PDB path
(`c:\sampcvs037R4\sampcvs\main\saco\Release\samp.pdb`, created inside the Wine prefix), the Win32 import
libraries that ship inside VS .NET 2003 (not the standalone Platform SDK), and `stamp.py`, which writes the
two values that come from when R5 was linked (link time and PDB GUID) and recalculates the checksum.

## Building in Visual Studio .NET 2003 (Windows)

Build requirements:

- [Git](https://git-scm.com/install/windows).
- [Visual Studio .NET 2003 RTM](https://archive.org/details/microsoft-visual-studio-.-net-2003-professional-disc-1).
- [DirectX 9.0 SDK, April 2005](https://web.archive.org/web/20111118175754/https://download.microsoft.com/download/a/c/d/acdfb557-266f-4af4-8673-6ab8009b4ddd/dxsdk_apr2005.exe).
- [Delphi 7 (optional)](https://altd.embarcadero.com/download/delphi/d7/english/ent/delphi_7_ent_en.iso).

Initialize the dependencies:

```console
git submodule update --init --recursive
```

Open `sa-mp.sln` in Visual Studio .NET 2003 and build `Release`. The client DLL is written to `build/binaries/Release/samp.dll`.

To get the identical file on Windows: create the folder `c:\sampcvs037R4\sampcvs\main\saco\Release` first, use the
Platform SDK that comes with VS .NET 2003 (`Vc7\PlatformSDK`), then run `python tools/progress/stamp.py build/binaries/Release/samp.dll`.

The solution includes `rcon`, `arctool2` and `launch3`.

To build the server browser, open `tools/exgui/samp.dpr` in Delphi 7 and build the project.

## Formatting

Run `format.cmd` to format `source/` and `tools/` using the included `.clang-format`.
