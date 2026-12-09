#!/usr/bin/env bash
# Get the original SA-MP 0.3.7-R3-1 samp.dll to compare against. The installer is only unpacked
# with 7-Zip, never run. Both the installer and samp.dll are checked by SHA-256.
# Usage: get-original.sh <dir>   -> <dir>/samp.dll
set -euo pipefail
D=$(realpath -m "$1"); mkdir -p "$D"
DLL_SHA=9c9b2cc31a4ced6967420b1880c096b5c4e7630e227aa379be4019c21b6fddc1
if [ -f "$D/samp.dll" ] && echo "$DLL_SHA  $D/samp.dll" | sha256sum -c --quiet 2>/dev/null; then exit 0; fi
T=$(mktemp -d); trap 'rm -rf "$T"' EXIT
curl -fsSL -A "Mozilla/5.0" -o "$T/installer.exe" "https://gta-multiplayer.cz/downloads/sa-mp-0.3.7-R3-1-install.exe"
echo "db7d16f07f10ce4fb039cbb72acfcd9cdb94d0ad72f17ac19c3fa8c75929c5b9  $T/installer.exe" | sha256sum -c --quiet
7z e -y -bso0 -bsp0 -o"$T/x" "$T/installer.exe" samp.dll
echo "$DLL_SHA  $T/x/samp.dll" | sha256sum -c --quiet
cp "$T/x/samp.dll" "$D/samp.dll"
echo "original samp.dll ready: $D/samp.dll"
