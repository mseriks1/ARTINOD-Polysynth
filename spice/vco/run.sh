#!/bin/sh
# usage: run.sh <tag> [param=value ...]   -> writes out_<tag>.txt (parameters override .param defaults)
# jfet=<model> picks TR2A's model (default J2SK30gr); every other name=value becomes a .param override.
tag=$1; shift
here=$(pwd)
jfet=J2SK30gr
: > /tmp/vco_$tag.par
for p in "$@"; do
  case $p in
    jfet=*) jfet=${p#jfet=} ;;
    *) echo ".param $p" >> /tmp/vco_$tag.par ;;
  esac
done
sed "s/OUTFILE/out_$tag.txt/; s/JFETMODEL/$jfet/" vco1.cir > /tmp/vco_$tag.cir
# overrides go after the defaults
sed -i "/^\.param c8/r /tmp/vco_$tag.par" /tmp/vco_$tag.cir
cp models.lib /tmp/models.lib
cd /tmp && ngspice -b vco_$tag.cir > /tmp/vco_$tag.log 2>&1
mv /tmp/out_$tag.txt "$here/"
