# both.sh TITLE BODYFILE: Iblis-Engine's branch built for Windows and Linux, the replays on both (30 "identical"), then its PR opened and merged. Log /tmp/all.log, ends MERGEND
bash /home/claude/playtest/all.sh > /tmp/all.log 2>&1
cd /home/claude/iblis-engine-dk; [ $(grep -c identical /tmp/all.log) = 30 ] && bash /home/claude/playtest/merge.sh $PWD Iblis-Engine "$1" "$2" >> /tmp/all.log 2>&1; echo MERGEND >> /tmp/all.log
