#!/bin/sh
# fn.sh ADDR : print the disassembly of the function starting at ADDR (from the map)
a=$1
end=$(awk -F'\t' -v a=$a '$1==a{print $2}' ${MAP:-analysis/exe_map/map}/functions.tsv)
awk -v s=$a -v e=$end '{split($1,x,":"); if (x[1]==s) f=1; if (x[1]==e) f=0} f' ${ASM:-sk.asm} | sed 's/^ *//'
