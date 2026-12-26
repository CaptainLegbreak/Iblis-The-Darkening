export DISPLAY=:78
cd /home/claude/iblis-engine-dk; export PATH=/home/claude/wb/msvc/bin/x64:$PATH WINEDEBUG=-all
python3 tools/x64_apply.py | tail -1; ninja -C build -k 0 2>&1 | grep -E "FAILED| error |^\[.*Linking CXX exec" ; bash /home/claude/playtest/wrp.sh; echo WINEND
bash tools/linux_build.sh > /tmp/lbuild.log 2>&1; tail -1 /tmp/lbuild.log | cut -c1-80
tools/linux_replay.sh build-linux/replay_engine /home/claude/dkgame /home/claude/rpdk /tmp/rp; echo ALLEND
