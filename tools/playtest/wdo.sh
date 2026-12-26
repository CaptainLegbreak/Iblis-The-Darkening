#!/bin/bash
# wdo.sh "steps": s:NAME screenshot (/tmp/W-NAME.png), c: r: left and right click, m: move, k: key, w: seconds; at the window's X,Y
export DISPLAY=:78; P=$(xdotool search --name 'Diablo II' 2>/dev/null | tail -1); P=$(xdotool getwindowgeometry $P 2>/dev/null | grep -oE '[0-9]+,[0-9]+' | head -1); O=${OX:-${P%,*}},${OY:-${P#*,}}; ox=${O%,*}; oy=${O#*,}
mv_(){ xdotool mousemove $((${1%,*}+ox)) $((${1#*,}+oy)); }
for s in $1; do a=${s#*:}; case $s in
 w:*) sleep $a;; m:*) mv_ $a;; k:*) xdotool key $a;; kd:*) xdotool keydown $a;; ku:*) xdotool keyup $a;;
 c:*) mv_ $a; sleep .4; xdotool mousedown 1; sleep .15; xdotool mouseup 1; sleep .3;;
 r:*) mv_ $a; sleep .4; xdotool mousedown 3; sleep .15; xdotool mouseup 3; sleep .3;;
 s:*) import -window root -crop 800x600+$ox+$oy +repage /tmp/W-$a.png;; esac; done
ps -eo args | grep -q '[G]ame\.exe' && echo running || echo DEAD
