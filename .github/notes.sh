#!/bin/sh
# usage: .github/notes.sh release|nightly VERSION [TAG]   (from the tree's root)
# A release's notes on stdout. For a release, the message of TAG without its first line: an annotated tag's, or, when that has
# only the one line, its commit's. For a nightly, the commit it was built from and a link to the latest release (GH_REPO:
# owner/name). Then the install steps, each package named with VERSION, unless the message has its own ("## Windows").
set -eu
usage="usage: notes.sh release|nightly VERSION [TAG]"
kind=${1:?$usage} version=${2:?$usage} tag=${3:-$2} said=
if [ "$kind" = nightly ]; then
    cat <<EOF
**Nightly build: untested, for trying what's new.** Built from \`main\` at $(git rev-parse --short=7 HEAD) on $(date -u +%F). It can have
bugs the releases don't. In the lobby it can't play the releases. For playing, take the [latest release](https://github.com/${GH_REPO:?set GH_REPO}/releases/latest).
EOF
else
    [ "$(git cat-file -t "refs/tags/$tag")" != tag ] || said=$(git for-each-ref --format='%(contents:body)' "refs/tags/$tag")
    [ -n "$said" ] || said=$(git show -s --format=%b "refs/tags/$tag^{commit}")
    case $version in *-rc*) cat <<EOF ;; esac
**This is a release candidate, for trying before ${version%-rc*} is out.** The game's own updater doesn't offer it, so install it by hand, as below.

EOF
    printf '%s\n' "${said:-Dead or Alive 2 $version for Windows, Linux and the MiSTer.}"
fi
printf '%s\n' "$said" | grep -q '^## Windows' && exit 0
cat <<EOF

## Install

You need your own copy of the arcade game: MAME's set \`doa2m\`, as \`doa2m.zip\` or \`doa2m.7z\`. No game data is included.

- **Windows:** unpack \`doa2-windows-$version.zip\` into a folder of its own, put the set in \`roms\` beside \`doa2.exe\` and start it. \`PLAYING.md\` has the keys, the menus and the settings.
- **Linux:** unpack \`doa2-linux-$version.tar.gz\` into a folder of its own, put the set in \`roms\` beside \`DoA2-i686.AppImage\` and start it. It's a 32-bit program: your system needs 32-bit versions of glibc (2.31 or later), your graphics driver and the sound libraries.
- **MiSTer:** install [Pinedra GPU](https://www.patreon.com/pinedragpu) first. Copy \`doa2-mister-$version.tar.gz\` and \`doa2_setup.sh\` into \`/media/fat/Scripts\` and run \`doa2_setup\` from the Scripts menu. Put the set in \`games/doa2/roms\` and start "DOA2 (Pinedra)" under _Other.

Updating on Windows or Linux: from 0.1.1 on the game does it itself. Pick UPDATE NOW when it asks at the start, or in F1. Version 0.1 can't yet, so do it by hand, once: unpack the new version over the old one, or copy your \`roms\` folder, \`doa2.cfg\`, \`backup.bin\` and \`lobby.key\` into the new folder. On the MiSTer, run \`doa2_setup\` with the new package; it keeps your settings and saves. To play online, both of you need the same version.
EOF
