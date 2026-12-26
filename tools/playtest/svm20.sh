# svm20.sh: the Monk's kept save given its ranks in skills added since
cd /home/claude; bash /home/claude/playtest/svm.sh; SL=170,130 timeout 115 bash /home/claude/playtest/go2.sh 3 -testskills 20 | tail -1; playtest/wdo.sh "w:2 c:5,560 w:2 k:Escape w:2 c:400,260 w:5"; playtest/wlive.sh stop; cp "/root/.wine/drive_c/users/root/Saved Games/Diablo II/Profiles/darkening2/"Monk.* savebak-monk/
