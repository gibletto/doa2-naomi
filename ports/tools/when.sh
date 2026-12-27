#!/bin/sh
# usage: tools/when.sh   the time that every file in a package gets, in seconds since 1970: SOURCE_DATE_EPOCH, else that of this
# tree's last commit. It stops when it has neither, as in a copy without git, or one that lies inside another repository
port=$(cd "$(dirname "$0")/.." && pwd)
t=${SOURCE_DATE_EPOCH:-}
if [ -z "$t" ] && git -C "$port" ls-files --error-unmatch tools/when.sh > /dev/null 2>&1; then
    t=$(git -C "$port" log -1 --format=%ct)
fi
case $t in
'' | *[!0-9]*) echo "no time for the files: set SOURCE_DATE_EPOCH, in the shell that runs this" >&2; exit 1 ;;
esac
echo "$t"
