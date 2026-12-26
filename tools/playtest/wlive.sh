#!/bin/bash
# wlive.sh start|stop SWITCHES: the Windows build under Wine
export DISPLAY=:78 WINEDEBUG=${WD:--all}; cd /home/claude/dkwin; m=$1; shift
case $m in
start) rm -f ModLog.txt; setsid wine Game.exe ${SCR:--w} -ns -profile ${PROF:-dk} -modlog "$@" > run.log 2>&1 < /dev/null & ;;
stop) python3 /home/claude/playtest/wkill.py; sleep 1; cp ModLog.txt /tmp/wlive.log;;
esac
