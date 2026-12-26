# m1.sh LEVEL SWITCHES: the Monk into that level, ICON=x,y the skill to pick from the right-hand list
cd /home/claude; export SL=170,130 ST=0,200,1,300,2,200,12,90,13,1764543065,7,2048000,9,204800,8,256000
bash /home/claude/playtest/svm.sh; bash /home/claude/playtest/go2.sh "$@"; playtest/wdo.sh "w:2 c:5,560 c:660,578 w:1 s:pop c:${ICON:-361,394} w:1 s:ready"; echo READY
