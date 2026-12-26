# mkpatch.sh NNNN-name EDITS.py: a new engine patch from edits (ed.py's ed(file, [(old, new)])) made to a copy of the tree the patches so far give
set -e
cd /home/claude/iblis-engine-dk; python3 tools/x64_apply.py | tail -1
rm -rf /tmp/g/a /tmp/g/b; mkdir -p /tmp/g; cp -r x64/tree /tmp/g/a; cp -r x64/tree /tmp/g/b
python3 "$2"
cd /tmp/g; diff -ruN a/Source b/Source > /home/claude/iblis-engine-dk/engine/patches/$1.patch || true
cd /home/claude/iblis-engine-dk; python3 tools/x64_apply.py | tail -2
