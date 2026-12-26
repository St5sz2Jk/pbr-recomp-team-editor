#!/bin/bash
# build.sh [PORT]: builds the mod for Linux with the folder of pbr-recomp (default: ../pbr-recomp; build the game there first)
# and puts it into the mods folder of the game
set -e; H=$(readlink -f "$(dirname "$0")"); P=$(readlink -f "${1:-$H/../pbr-recomp}")
[ -f "$P/work/out/pbr-recomp" ] || { echo "build pbr-recomp first: there is no $P/work/out/pbr-recomp"; exit 1; }
. "$P/tools/env.sh"; mkdir -p "$H/out"
IM=$(sed -n 's/^FETCHCONTENT_SOURCE_DIR_IMGUI:PATH=//p' "$AURORA_BUILD/CMakeCache.txt"); IM=${IM:-$AURORA_BUILD/_deps/imgui-src}
box --ro-bind "$H" "$H" --bind "$H/out" "$H/out" --ro-bind "$IM" "$IM" --setenv BUILDER "$BUILDER" --setenv PAGE "$PAGE" -- bash -c '
set -e; R=$PWD; H=$1; IM=$2; O=$H/out; G="$(tr "\n" " " < tools/game-flags.txt) -I$R/work/gen"; rm -f "$O"/*.o
(cd work/decomp; eval clang++ $G -w -fPIC -fvisibility=default -std=gnu++98 -fno-exceptions "-I\"$H\"" $BUILDER -c "\"$H/team_builder.cpp\"" -o "\"$O/builder.o\""); objcopy --redefine-syms="$R/tools/rename-symbols.txt" "$O/builder.o"
A="-I$IM -DIMGUI_USER_CONFIG=\"aurora/imgui_config.h\" -m64 -fPIC -O2 -w -fvisibility=hidden -std=c++20 -ffile-prefix-map=$IM=imgui -ffile-prefix-map=$H=. -I$AURORA_DIR/include -I$R/src/pc -I$H"
for f in "$H/teams.cpp" "$IM"/imgui{,_draw,_tables,_widgets}.cpp; do eval clang++ "$(printf "%q " $A)" $PAGE -c "\"$f\"" -o "\"$O/$(basename "$f").o\""; done
clang++ -shared -m64 -s -Wl,-Bsymbolic -Wl,--exclude-libs,ALL "$O"/*.o -o "$O/linux-x86_64.so"
nm -D --undefined-only "$O/linux-x86_64.so" | awk "{print \$2}" | grep -v @ | sort > "$O/needs"; nm -D --defined-only work/out/pbr-recomp | awk "{print \$3}" | sort > "$O/has"
comm -23 "$O/needs" "$O/has" | grep -v "^_ITM\|^__gmon\|^__cxa\|^_Unwind" | sed "s/^/missing in the game: /"' x "$H" "$IM"
for m in ${MODS:-"$P/mods"}; do d="$m/Team editor"; mkdir -p "$d/code"; cp "$H/mod.ini" "$d/"; cp --remove-destination "$H/out/linux-x86_64.so" "$d/code/"; ls -la "$d/code/linux-x86_64.so"; done
