# wb.sh: Iblis Engine for Windows, built here
export DISPLAY=:78
export PATH=/home/claude/wb/msvc/bin/x64:$PATH WINEDEBUG=-all
ninja -C /home/claude/iblis-engine-dk/build -k 0 2>&1 | grep -E "FAILED| error |unresolved|Linking CXX exec|no work"; echo WBEND
