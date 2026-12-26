# svs20.sh: the same for the Sorcerer
cd /home/claude; bash /home/claude/playtest/svs.sh; timeout 115 bash /home/claude/playtest/go2.sh 3 -testskills 20 | tail -1; playtest/wdo.sh "w:2 c:5,560 w:2 k:Escape w:1 c:400,260 w:5"; playtest/wlive.sh stop; cp "/root/.wine/drive_c/users/root/Saved Games/Diablo II/Profiles/darkening2/"Sorc.* savebak-sorc/
