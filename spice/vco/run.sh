#!/bin/sh
# usage: run.sh <tag> [param=value ...]   -> writes out_<tag>.txt (parameters override .param defaults)
tag=$1; shift
here=$(pwd)
sed "s/OUTFILE/out_$tag.txt/" vco1.cir > /tmp/vco_$tag.cir
for p in "$@"; do echo ".param $p" ; done > /tmp/vco_$tag.par
# overrides go after the defaults
sed -i "/^\.param cstray/r /tmp/vco_$tag.par" /tmp/vco_$tag.cir
cp models.lib /tmp/models.lib
cd /tmp && ngspice -b vco_$tag.cir > /tmp/vco_$tag.log 2>&1
mv /tmp/out_$tag.txt "$here/"
