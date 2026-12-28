#!/usr/bin/env bash
# Builds the board from design.py, checks it, and makes the factory files and pictures.
# KICAD is the folder of KiCad 10. Stops at the first check that is not clean.
set -euo pipefail
cd "$(dirname "$0")"
KICAD=${KICAD:-/d/KiCad}
cli="$KICAD/bin/kicad-cli.exe" python="$KICAD/bin/python.exe" name=presence-sensor
mkdir -p build fab images

"$python" make_schematic.py
"$cli" sch erc --severity-all --exit-code-violations -o build/erc.rpt $name.kicad_sch
"$cli" sch export netlist --format kicadxml -o build/net.xml $name.kicad_sch
"$python" make_board.py
"$cli" pcb drc --severity-all --schematic-parity --exit-code-violations -o build/drc.rpt $name.kicad_pcb

rm -rf build/gerbers && mkdir build/gerbers
"$cli" pcb export gerbers --layers F.Cu,B.Cu,F.Mask,B.Mask,F.Paste,B.Paste,F.Silkscreen,B.Silkscreen,Edge.Cuts -o build/gerbers/ $name.kicad_pcb > build/fab.log
"$cli" pcb export drill --excellon-separate-th -o build/gerbers/ $name.kicad_pcb >> build/fab.log
"$python" -m zipfile -c fab/$name-gerbers.zip build/gerbers/*
"$cli" sch export bom --fields 'Reference,Value,Footprint,${QUANTITY},${DNP}' --labels 'Ref,Part,Footprint,Quantity,Not fitted' \
  --group-by Value,Footprint -o fab/$name-bom.csv $name.kicad_sch >> build/fab.log
"$python" make_assembly.py
"$cli" pcb export pos --format csv --units mm -o fab/$name-positions.csv $name.kicad_pcb >> build/fab.log &
"$cli" sch export svg --no-background-color -o build/ $name.kicad_sch >> build/fab.log &
"$cli" pcb export step --subst-models --force -o build/$name.step $name.kicad_pcb > build/step.log 2>&1 &
for side in top bottom; do
  "$cli" pcb render --side $side -w 1400 --height 1090 --background opaque -o images/board-$side.png $name.kicad_pcb > /dev/null 2>&1 &
done
wait
cp build/$name.svg images/schematic.svg
ls -l fab images build/$name.step
