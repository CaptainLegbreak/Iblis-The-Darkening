# pack.sh REPO OUT [--classes diablo2] [--preview-skills] [--private --convert DLLS]: the mod's pack (absolute paths)
cd $1; python3 tools/engine_pack.py --out $2 --art /home/claude/dkart/pack --d2-pal /home/claude/D2PAL/pal.dat --native /home/claude/wb/dkbuild --d2-data /home/claude/game "${@:3}" > $2.log 2>&1; echo "$2 exit $?"; tail -3 $2.log
