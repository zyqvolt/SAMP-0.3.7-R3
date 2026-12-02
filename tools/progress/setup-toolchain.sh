#!/usr/bin/env bash
# Fetch and unpack the toolchain the R5 client is built with (no installers are run):
#   - Visual C++ .NET 2003 (7.1) compiler, headers, libs  <- VS .NET 2003 Professional disc 1 (+ msobj71.dll, disc 2)
#   - Platform SDK February 2003 (core + IE headers/libs)  <- what VS .NET 2003 shipped with
#   - DirectX 9.0 SDK April 2005 (Include, Lib/x86)
# Every download is checked against a known MD5. Needs: aria2c 7z cabextract msiextract.
# Usage: setup-toolchain.sh <dir>     -> <dir>/vs, <dir>/sdk, <dir>/dx
set -euo pipefail
D=$(realpath -m "$1")
DL="$D/dl"
mkdir -p "$DL"

fetch() { # <file> <md5> <url>
    local out=$1 md5=$2 url=$3
    if [ -f "$DL/$out" ] && echo "$md5  $DL/$out" | md5sum -c --quiet 2>/dev/null; then return; fi
    aria2c -q -x16 -s16 -k1M -d "$DL" -o "$out" --allow-overwrite=true "$url"
    echo "$md5  $DL/$out" | md5sum -c --quiet
}

IA=https://archive.org/download
fetch vs2003-disc1.iso 24ca99de678660770f874e84914e9181 \
    "$IA/microsoft-visual-studio-.-net-2003-professional-disc-1/Microsoft%20Visual%20Studio%20.NET%202003%20Professional%20-%20Disc%201.iso"
fetch vs2003-disc2.iso 20598ed3a862ecb650474578973ee4d4 \
    "$IA/microsoft-visual-studio-.-net-2003-professional-disc-2/Microsoft%20Visual%20Studio%20.NET%202003%20Professional%20-%20Disc%202.iso"
fetch dxsdk_apr2005.exe 5d16634b0b42e219a3f1893b50a543e6 \
    "https://web.archive.org/web/20111118175754/https://download.microsoft.com/download/a/c/d/acdfb557-266f-4af4-8673-6ab8009b4ddd/dxsdk_apr2005.exe"
while read -r n md5; do
    fetch "PSDK-FULL.$n.cab" "$md5" "$IA/psdk-full.-1/Feb%202003/PSDK-FULL.$n.cab"
done <<'EOF'
1 22faff1b6487e4a47d8d074588abebd9
2 ee20466f503e04d98ecea1ce4b88c602
3 a3f06ab1bfb8893a66319bdc247dd00a
4 eee891476d38d831dc23153a1429c16f
5 fe3c4788f7240c6a9e3f5a1a71b591c0
6 e4a5ff80b5b32f35b8d7ba1447ada0a9
7 272e8d096c093a09584a64b755d37f60
8 52550ce4127c17dc885a849f3a70d4bd
9 700ce8328128749e2e66929ac6d5168d
10 0c17fe0a254e4f88518277fa29e77adf
11 de2c5e495eebba138154429f290236be
12 da4be2ea3d80590ad3bf745e92ced1e3
13 66171583c3752f8e66aa09cb36b121b3
EOF

T=$(mktemp -d "$D/tmp.XXXX")
trap 'rm -rf "$T"' EXIT

# Visual C++ 7.1: plain files on the disc
VSP="Program Files/Microsoft Visual Studio .NET 2003"
7z x -y -bso0 -bsp0 -o"$T/vs" "$DL/vs2003-disc1.iso" "$VSP/Vc7/bin/*" "$VSP/Vc7/include/*" "$VSP/Vc7/lib/*" "$VSP/Common7/IDE/ms*.dll" -r
7z e -y -bso0 -bsp0 -o"$T/vs/$VSP/Vc7/bin" "$DL/vs2003-disc2.iso" "$VSP/Common7/IDE/msobj71.dll"
cp "$T/vs/$VSP/Common7/IDE/mspdb71.dll" "$T/vs/$VSP/Common7/IDE/msvcr71.dll" "$T/vs/$VSP/Vc7/bin/"
rm -rf "$D/vs"; mkdir -p "$D/vs"; mv "$T/vs/$VSP/Vc7" "$D/vs/Vc7"

# Platform SDK Feb 2003: cab chain -> CoreSDK/IESDK msi -> headers + libs
cabextract -q -d "$T/psdk" "$DL/PSDK-FULL.1.cab"
rm -rf "$D/sdk"; mkdir -p "$D/sdk/include" "$D/sdk/lib"
for msi in CoreSDK-x86 IESDK-x86; do
    msiextract -C "$T/$msi" "$T/psdk/setup/$msi.msi" >/dev/null
    C="$T/$msi/SOURCEDIR/Program Files/Microsoft SDK:./.:common"
    cp -an "$C/include/." "$D/sdk/include/"
    [ -d "$C/Lib" ] && find "$C/Lib" -maxdepth 1 -type f -exec cp -an {} "$D/sdk/lib/" \;
done

# DirectX SDK April 2005: self-extractor -> dxsdk.exe -> Include, Lib
7z x -y -bso0 -bsp0 -o"$T/dx1" "$DL/dxsdk_apr2005.exe"
7z x -y -bso0 -bsp0 -o"$T/dx2" "$T/dx1/dxsdk.exe" "Include/*" "Lib/*" -r
rm -rf "$D/dx"; mkdir -p "$D/dx/in"; mv "$T/dx2/Include" "$T/dx2/Lib" "$D/dx/in/"

[ -n "${KEEP_DOWNLOADS:-}" ] || rm -rf "$DL"
echo "toolchain ready in $D ($(du -sh "$D" | cut -f1))"
