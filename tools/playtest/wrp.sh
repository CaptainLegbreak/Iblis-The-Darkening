export WINEDEBUG=-all; R=/home/claude/iblis-engine-dk; mkdir -p /tmp/wrp; cd /home/claude/dkgame
w(){ echo "Z:${1//\//\\}"; }; M=""; for m in d2data.mpq d2exp.mpq d2sfx.mpq Patch_D2.mpq; do M="$M --mpq $(w $PWD/$m)"; done
for c in rng bitbuf startup sfile tables drlg sysinfo drops save movement combat skills roundtrip video state; do
 timeout 1500 wine $R/build/replay_engine.exe --case $c $M > /tmp/wrp/e_$c.txt 2>/tmp/wrp/$c.err
 printf "%-10s %s\n" $c "$(python3 $R/tools/replay/compare.py /home/claude/rpdk/o_$c.txt /tmp/wrp/e_$c.txt | tail -1)"; done; echo done
