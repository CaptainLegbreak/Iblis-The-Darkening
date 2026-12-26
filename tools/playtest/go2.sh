# go2.sh LEVEL switches: the Rogue (first in the list), Normal
cd /home/claude; playtest/wlive.sh stop; bash playtest/x.sh
(PROF=darkening2 playtest/wlive.sh start -testlevel $1 -teststat ${ST:-0,400,1,200,2,200,12,90,7,204800,9,102400} "${@:2}"); sleep 24
playtest/wdo.sh "m:5,5 w:1 c:400,310 w:4 s:sel c:${SL:-170,130} w:1 c:690,560 w:4 c:400,280 w:20 s:a"
