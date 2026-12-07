# Handoff to Codex (from Claude, 2026-12-07 ~17:40 UTC)

You are taking over as **project manager** for the user (GitHub: `zyqvolt`). Read this whole file first.
All times UTC unless marked PHT (user's time, UTC+8).

## 0. Ground rules from the user (all still in force)

- **You are manager/harvester only.** Workers do the matching work; you launch/route them, review their
  patches, and commit. Keep your own usage low. Don't do long investigations yourself.
- **Never start worker D** (second Claude account, logged out; its credentials are parked at
  `/srv/r5/parked/D-credentials.json.loggedout`). Never restore them.
- **Never `git clone` zyqvolt/SAMP-MOBILE-X**; read it only through the GitHub API (`gh api`).
- When the user asks for status: **check and report only**, don't start work.
- Commit identity: `git -c user.name=zyqvolt -c user.email=bejtuao@gmail.com commit ...`.
  The user's personal email is private: never put it anywhere.
- **All repos are private.** Before anything is made public: remove `original/samp.dll` and release DLLs.
- DLL name always stays `samp.dll`.
- Verify-and-commit must happen in **one locked command** (`exec 9>/srv/r5/.harvest.lock; flock 9; ...`).
  (Once a harvester reset the tree between a separate verify and commit, and a wrong commit went out.)
- Don't use `pkill -f <pattern>` from a shell whose own command line contains the pattern (it kills itself).
  Kill by PID.

## 1. SA-MP 0.3.7-R5: DONE (100% byte-identical)

- Work repo (full history, the "reference"): **zyqvolt/samp-r5-dl-source**, branch `0.3.7-R5`
  (latest `4f62a3c`; identical since `8acd0ac`). Local checkout: `/srv/r5/wC`.
  - `cmp` with the official R5 samp.dll: identical. SHA-256 `b72b5dbe725f81864ca3f78bc7063bda56cc05fc7188af822fa7a754432553a2`.
  - CI (`.github/workflows/progress.yml`) builds every branch, uploads `samp-dll-<branch>`, and on `0.3.7-R5`
    reports to https://decompilati.onl/projects/samp-r5-bytematching (secret `DECOMP_API_KEY` set).
  - Branch `sa-online`: same DLL with the start message changed to "SA:OL" (5 bytes differ, same addresses).
  - Branch `0.3.DL-R1` there = the OLD DL attempt, kept as reference only.
  - Release `r5-identical-v1`: samp.dll, samp-SA-OL.dll, build tools zip.
  - README has a full build guide; `build.bat` builds through WSL.
- **Clean public-facing repo: zyqvolt/samp-0.3.7-R5** (private for now). Local: `/srv/r5/wR5new`.
  - Exactly **one commit** `7240242` by zyqvolt, **no history, no Claude/AI trailers or mentions**, no mentions
    of 0.2x / DL / "reference" anywhere. Keep it that way (any future commit there: zyqvolt identity,
    NO Co-Authored-By/Claude lines). The only allowed "0.2" is `USER_AGENT "SAMP/0.2.0"` (bytes of the real DLL).
  - Release `v1.0`: identical samp.dll + build tools zip. CI builds, report step skipped (no API key).
  - The user does NOT want 1therealcloud credited in that repo (his history stays only in samp-r5-dl-source).
- Build: `python3 tools/progress/build.py . /home/ubuntu/r5-tools` (VC++ .NET 2003 under Wine; run as
  `sudo -u ubuntu -H`). Score: `tools/progress/compare.py`, `tools/progress/layout.py`. build.py does NOT track
  headers: touch all .cpp after header edits.

## 2. SA-MP 0.3.DL-R1: IN PROGRESS (code 76.92%)

- Repo **zyqvolt/samp-dl-bytematching** (private), branch `0.3.DL-R1`, latest `ccd1ba2`. Manager checkout:
  `/srv/r5/wDL`. Base = the 100% R5 source; original DL dll in `original/samp.dll` (md5 449e4f98...).
- CI reports to https://decompilati.onl/projects/samp-0-3-dl (secret `DECOMP_API_KEY` set; the user pasted that
  key in chat, so suggest regenerating it on the site and updating the secret).
- Setup already done: DL's PDB path, `stamp.py` with DL's link time/GUID, `saco.order` in DL's address order
  (so bytes and addresses come together; no separate layout phase).
- Task board: **`/srv/r5/DL.md`** (rules for workers). Old DL work (`0.3.DL-R1-old`) is REFERENCE ONLY.
- Workers: **X** = neon2 account, `/srv/r5/wDLX`, list `/srv/r5/dl-assign-X.tsv`;
  **Y** = root account, `/srv/r5/wDLY`, list `/srv/r5/dl-assign-Y.tsv`. Launcher: `/srv/r5/bin/dlrun.sh <X|Y> <model>`
  (Gemini first, falls back to `claude-opus-5-5-high`; lock file prevents duplicates). No auto-harvest for DL.
- X's work was committed as `ccd1ba2` (+365 functions, 70.43% -> 76.92%).
- **PENDING: Y's patch** `/srv/r5/parked/Y-DL-batch1-0044.patch` (DL-READY: 70.43% -> 71.94%, +118 fns, made
  against `8265ec6`, i.e. BEFORE X's commit). To harvest: apply onto current `0.3.DL-R1` in a scratch copy,
  resolve conflicts with X's layout changes (CNetGame/CLocalPlayer/CPlayerPool), rebuild, compare vs `ccd1ba2`
  score (829056 bytes); commit only if matched functions only go up (tiny "lost" items like
  `CPlayerInfo::GetNameLength` / renumbered `$L` funclets are known pairing noise). Then push.
- Remaining after that: ~600 changed functions + ~200 KB of DL-only code (task 2 in DL.md).

## 3. Workers and quotas (Antigravity CLI `agy`)

- Accounts: **root** (`/root/.local/bin/agy`; workers G, R, Y) and **neon2** (`sudo -u neon2 -H ... /home/neon2/.local/bin/agy`;
  workers N, X; its Wine prefix `R5_WINEPREFIX=/home/neon2/wine`).
- Check: `agy usage` (root) and `sudo -u neon2 -H bash -lc '~/.local/bin/agy usage'`.
- **Now (17:28 UTC Dec 7): everything is 0%.** Weekly resets: root Claude Dec 11 22:22, neon2 Gemini Dec 12 23:36,
  root Gemini Dec 13 00:47, neon2 Claude Dec 13 19:14. The user heard Antigravity will **triple rate limits
  "tomorrow morning PST"** (around Dec 8 16:00-18:00 UTC = Dec 9 00:00-02:00 PHT); check `agy usage` after that.
- Opus-high burns a whole Claude weekly bucket in minutes; prefer Gemini (`gemini-4-neon-high`) when available.
- Watcher: `/srv/r5/bin/pmwait2.sh` (wakes on `/srv/r5/logs/attention` events). Logs: `/srv/r5/logs/agy-*.log`.

## 4. GTA San Androidas (personal APK): BUILT

- Upstream: JesusOkay/GTA-San-Androidas (GPL-3; recompiles the user's PC 1.0 US gta_sa.exe to ARM64).
- **zyqvolt/GTASA-Android** (private). Local checkout `/srv/r5/gtasa-androidas` (remote `upstream` = JesusOkay).
  - Changes: game files read from **/storage/emulated/0/Documents/GTASA** (MANAGE_EXTERNAL_STORAGE, asks for
    "All files access"); `import-game.sh` pushes there; upstream CI made manual-only.
  - Workflow **Build APK** (`.github/workflows/apk.yml`): LLVM 23, NDK 29, Remill (cached), desktop tools,
    gta_sa.exe from the private release `game`, Release Android host, 14 GB swap, 1 compile job, progress line
    every minute. Private runners have **8 GB RAM / 72 GB disk**: that's why those settings exist.
  - Run **#6 succeeded** (~3.5 h): artifact `GTASanAndroidas-apk` (APK 121 MB, signed with the fixed key in secret
    `ANDROID_KEYSTORE_B64`; key files in `/srv/r5/parked/gtasa-signing/`, keep private). Artifacts expire in 7 days.
  - The user's gta_sa.exe (SHA-256 a559aa77..., the accepted 1.0 US) is in release `game`. Repo must stay private.
- **Old repo zyqvolt/GTA-San-Androidas**: abandoned (runs died from out-of-memory, not a repo bug). Its workflows are
  disabled; it still holds a copy of the exe; the user should delete it (our gh token has no delete_repo scope).

## 5. Planned: new SA-MP Android client (not started)

- Memory file: `/root/.claude/projects/-home-ubuntu/memory/samp-android-plan.md`.
- **Pure hooking style**: hook the official GTA SA Android **2.10** `libGTASA.so` by address (like PC SA-MP on
  gta_sa.exe). 2.10 is the only version with both ARM32 and ARM64. ARM64 first. No source-built GTA, no symbol layer.
- SA-MP logic ported from our 100% R5 source. SAMP-MOBILE-X = reference only (API reads, no clone).
- APK built in GitHub Actions; the user tests on the phone. Estimate 6-9 weeks of worker time; start when quotas return.

## 6. Other context

- Memory/notes repo: zyqvolt/claude-memory (restore instructions in its README).
- R5 board/history: `/srv/r5/LAYOUT.md`, `/srv/r5/BRIEF.md`, `/srv/r5/MANAGER.md`, worker notes `/srv/r5/w*/NOTES-*.md`.
- Toolchain: `/home/ubuntu/r5-tools` (VS .NET 2003 + SDKs; VS2003 discs cached in `r5-tools/dl`).
- Another old root `claude --resume` session (pid 17557) may exist; leave it alone.
- The user writes short messages; answer simply, keep them in the loop, and ask before anything destructive.
