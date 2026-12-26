#!/bin/bash
# emulator_test.sh OUT SECONDS "shot seconds" "AUTO script" [more flags]
# Builds a copy with scripted button presses in the new folder OUT, runs it in PPSSPPHeadless and saves screenshots there.
# DISC=file.iso puts a disc into the drive.
# Example: tools/emulator_test.sh /tmp/hc1 10 "1 4 8" "{2000,PSP_CTRL_CROSS}"      -DFAULT as the last argument plants errors.
set -e
root=$(dirname "$(dirname "$(realpath "$0")")"); out=${1:?}
[ -e "$out" ] && { echo "$out exists, give a new folder"; exit 1; }
app=$out/ms/PSP/GAME/PSPHealthCheck; mkdir -p "$app" "$out/src"
cp "$root"/src/*.[chS] "$out/src/"; cp "$root"/{Makefile,ICON0.PNG,PIC1.PNG} "$out/"; cd "$out"
make EXTRA="-DAUTO='$4' $5" > build.txt 2>&1 || { cat build.txt; exit 1; }
grep -iE "warning|error" build.txt || true
cp EBOOT.PBP "$app/"
for t in $3; do shots+="$t:$out/shot_$t.png,"; done
timeout 250 PPSSPPHeadless ${DISC:+--mount "$DISC"} --memstick "$out/ms" --timeout-emulated="$2" --screenshot-at="${shots%,}" "$app/EBOOT.PBP" > emulator.txt 2>&1 || true
cat "$app/health.txt"; ls "$app"
