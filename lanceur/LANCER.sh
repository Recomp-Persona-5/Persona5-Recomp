#!/usr/bin/env bash
# Linux and Steam Deck, experimental: starts the Windows game through Proton (or umu-launcher, or Wine).
# Linux et Steam Deck, experimental : lance le jeu Windows avec Proton (ou umu-launcher, ou Wine).
# P5_PROTON=/path/to/proton or P5_WINE=wine chooses the program. Le choisir soi-meme.
set -u
export LC_ALL=C
dir=$(cd "$(dirname "$(readlink -f "$0")")" && pwd) && cd "$dir" || exit 1
stop() { echo "ERROR: $1"; command -v zenity >/dev/null && [ -n "${DISPLAY:-}${WAYLAND_DISPLAY:-}" ] && zenity --error --no-markup --text="$1" 2>/dev/null; exit 1; }
for f in Persona5Recomp.exe input/EBOOT.elf Game/PS3_GAME/USRDIR/hdd.cpk; do
    [ -f "$f" ] || stop "$f is missing. Install the game on a Windows PC first, then copy the whole travail/jeu folder here."
done
grep -qw avx2 /proc/cpuinfo || stop "This processor has no AVX2: the game cannot start."
mkdir -p hdd0/game logs shaders hdd1/cache/NPEB02436

win="Z:${dir//\//\\}"                       # Wine shows the whole disk as Z:
export PS3_VFS_ROOT="$win\\Game" PS3_HDD0_ROOT="$win\\hdd0" PS3_HDD1_ROOT="$win\\hdd1" PS3_TITLE="Persona 5 Recomp"
export PS3_FSLOG=1 PS3_VERBOSE=0 PS3RECOMP_DXBC_CACHE="$win\\shaders" P5_CRASH_FILE="$win\\logs\\crash1.txt"
export SPU_FLOAT_RZ=1 PS3RECOMP_REMAP_FLAT=1 RSX_ENCODE_THREAD=1 RSX_VCACHE=0 RSX_VFETCH_THREAD=2
if [ -f REGLAGES.txt ]; then                # NAME=value, same file as on Windows
    while IFS= read -r line || [ -n "$line" ]; do
        line=${line%$'\r'}
        [[ $line =~ ^[A-Z][A-Z0-9_]*= ]] && export "${line?}"
    done < REGLAGES.txt
fi

# The newest Proton that Steam has here.
find_proton() {
    local p
    for p in "$HOME/.steam/root" "$HOME/.local/share/Steam" "$HOME/.var/app/com.valvesoftware.Steam/.local/share/Steam"; do
        [ -d "$p" ] || continue
        steam=$p
        ls -1dt "$p"/compatibilitytools.d/*/proton "$p"/steamapps/common/Proton*/proton 2>/dev/null | head -n 1
        return
    done
}
steam="$HOME/.steam/root"
proton=${P5_PROTON:-}
if [ -z "$proton" ] && [ -z "${P5_WINE:-}" ]; then
    if command -v umu-run >/dev/null; then proton=umu-run; else
        proton=$(find_proton); [ -d "$HOME/.local/share/Steam" ] && steam="$HOME/.local/share/Steam"
    fi
fi
mkdir -p prefixe
case "$proton" in
    '') w=${P5_WINE:-wine}; command -v "$w" >/dev/null || stop "No Proton found. In Steam, install Proton Experimental, then start this again."
        export WINEPREFIX="$dir/prefixe"; run=("$w"); name=$("$w" --version 2>/dev/null) ;;
    umu-run) export WINEPREFIX="$dir/prefixe" GAMEID=umu-persona5recomp; run=(umu-run); name=umu-launcher ;;
    *)  export STEAM_COMPAT_DATA_PATH="$dir/prefixe" STEAM_COMPAT_CLIENT_INSTALL_PATH="$steam" STEAM_COMPAT_MOUNTS="$dir"
        run=("$proton" run); name=$(basename "$(dirname "$proton")") ;;
esac
echo "Starting with $name..."
"${run[@]}" ./Persona5Recomp.exe 'input\EBOOT.elf' "$win\\Game" > logs/run1.log 2>&1
code=$?
{ echo "[sh] exit code $code"; echo "[sh] $name"; for v in version-*.txt; do [ -f "$v" ] && echo "[bat] ${v%.txt}"; done
  echo "[bat] reglages RSX_SCALE=${RSX_SCALE:-1} RSX_DISPLAY=${RSX_DISPLAY:-windowed}"; } >> logs/run1.log

# A few lines to share: PC and FPS, no name, no path, no game data. Nothing is sent.
tr -d '\r' < logs/run1.log | awk -v cpu="$(sed -n 's/^model name[^:]*: //p' /proc/cpuinfo | head -n 1)" \
    -v ram="$(awk '/^MemTotal/ { printf "%.1f", $2 / 1048576 }' /proc/meminfo)" \
    -v os="$(. /etc/os-release 2>/dev/null; echo "${PRETTY_NAME:-Linux}")" -v name="$name" -v scale="${RSX_SCALE:-1}" -v limit="${P5_FPS:-?}" '
    /^\[bat\] version-/ { version = substr($2, 9) }
    /adapter: / { gpu = $0; sub(/.*adapter: /, "", gpu) }
    /^\[autoboot\] done/ { n = 0; skip = 1; next }
    /^\[frametime\]/ { if (skip) { skip = 0; next } fps[++n] = $3 + 0; if ($0 ~ /worst/) { w = $0; sub(/.*worst /, "", w); worst[n] = w + 0 } }
    END {
        print "### Persona 5 Recomp : FPS report"
        print "Version: " version "\nProcessor: " cpu "\nGraphics card: " gpu "\nMemory: " ram " GB\nSystem: " os ", " name
        print "Settings: " int(720 * scale) "p, FPS limit " (limit == "0" ? "none" : limit)
        if (n < 2) { print "FPS: session too short"; exit }
        from = n > 12 ? n - 11 : 1; lo = 1e9
        for (i = from; i <= n; i++) { s += fps[i]; if (fps[i] < lo) lo = fps[i]; if (fps[i] > hi) hi = fps[i]; if (worst[i] > ww) ww = worst[i] }
        printf "Last minute: %.1f FPS on average (min %.1f, max %.1f), longest frame %.1f ms\n", s / (n - from + 1), lo, hi, ww
    }' > rapport_fps.txt
echo; cat rapport_fps.txt; echo
if [ "$code" -ne 0 ]; then echo "The game stopped with code $code: see logs/run1.log"; fi
echo "Share rapport_fps.txt: https://github.com/Recomp-Persona-5/Persona5-Recomp/issues/11"
exit "$code"
