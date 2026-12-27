#!/bin/bash
# doa2_setup.sh - Dead or Alive 2 on the Pinedra GPU, from MiSTer's Scripts menu (MISTER.md).
#
#     doa2_setup.sh [PACKAGE]      install or update from PACKAGE, else the newest doa2-mister-*.tar.gz
#                                  beside this script, in /media/fat or on a USB drive
#     doa2_setup.sh --uninstall    our files and MiSTer.ini's [DOA2 Pinedra] removed; the game's data,
#                                  saves and settings in games/doa2 stay
#
# The package holds files below /media/fat, games/doa2/MANIFEST (each one's SHA-256 and path) among them. Only
# those files are written, and only the files a version before listed are removed. MiSTer.ini gets [DOA2 Pinedra]
# appended, once, after a dated copy of it is kept beside it. The ROMs, doa2.cfg, env.txt and the saves
# are never touched. Log: games/doa2/logs/install.log.
#
# For tests: DOA2_FAT=DIR installs into DIR instead of /media/fat.
FAT=${DOA2_FAT:-/media/fat}
GAME=$FAT/games/doa2
INI=$FAT/MiSTer.ini
SECTION='DOA2 Pinedra'
STAGE=$FAT/.doa2_stage
LOG=$GAME/logs/install.log
CORE='pinedra/vr2core/Pinedra SPEC VR2.rbf'

say() {
	echo "$*"
	[ -d "$GAME/logs" ] && echo "$(date '+%F %T') $*" >> "$LOG"
}
refuse() {
	say "$*"
	say "Nothing was changed."
	rm -rf "$STAGE"
	exit 1
}
fail() {
	say "ERROR: $*"
	say "The installation did not finish. Run it again; the log is $LOG."
	rm -rf "$STAGE"
	exit 1
}

# 0 when one of the paths is there
lists() {
	timeout 10 ls "$1" 2> /dev/null | grep -iqE "$2"
}
has_section() { grep -q "^\[$SECTION\]" "$INI" 2> /dev/null; }

ini_backup() {
	[ -f "$INI" ] || return 0
	b="$INI.doa2-$(date +%Y%m%d-%H%M%S)"
	cp -p "$INI" "$b" || fail "MiSTer.ini could not be copied"
	say "MiSTer.ini kept as $(basename "$b")."
}

# a manifest's paths: each relative, below FAT, none climbing out
paths() {
	cut -c67- "$1" | grep -v -e '^/' -e '\.\.' -e '^$'
}

pinedra() {
	# its PowerVR core, which this never writes to
	[ -f "$FAT/$CORE" ] ||
		refuse "Pinedra GPU SPEC VR2 is not installed (no $FAT/$CORE). Install Pinedra GPU first, then run this again."
	release=$(head -n 1 "$FAT/pinedra/VERSION" 2> /dev/null)
	say "Pinedra GPU ${release:-of an unknown release}, with its core SPEC VR2."
}

find_package() {
	# shellcheck disable=SC2012
	ls -t "$(dirname "$0")"/doa2-mister-*.tar.gz "$FAT"/doa2-mister-*.tar.gz /media/usb*/doa2-mister-*.tar.gz \
		2> /dev/null | head -n 1
}

uninstall() {
	[ -f "$GAME/MANIFEST" ] || refuse "Dead or Alive 2 is not installed here."
	if has_section; then
		ini_backup
		# the section is ours from its header to the next one
		awk -v s="[$SECTION]" '/^\[/ { h = $0; sub(/[ \t\r]+$/, "", h); skip = h == s } !skip' "$INI" > "$INI.doa2-new" &&
			cat "$INI.doa2-new" > "$INI" && rm -f "$INI.doa2-new" || fail "MiSTer.ini could not be written"
		say "[$SECTION] is out of MiSTer.ini."
	fi
	paths "$GAME/MANIFEST" | while IFS= read -r p; do rm -f "$FAT/$p"; done
	rm -f "$GAME/MANIFEST" "$FAT/config/$SECTION".*
	rmdir "$GAME/bin" "$GAME/licenses/MiSTer_DOA2/source" "$GAME/licenses/MiSTer_DOA2" "$GAME/licenses" 2> /dev/null
	sync
	say "Removed. The game's data, saves and settings are still in $GAME: delete that folder to remove them too."
}

install() {
	pkg=$1
	[ -z "$pkg" ] || [ -f "$pkg" ] || refuse "No package $pkg."
	[ -n "$pkg" ] || pkg=$(find_package)
	[ -n "$pkg" ] || refuse "No doa2-mister-*.tar.gz found: put it beside this script (in Scripts) and run this again."
	say "Package: $pkg"
	pidof doa2-pinedra MiSTer_DOA2 > /dev/null && refuse "The game is running: quit it first."
	pinedra

	need=$(($(du -k "$pkg" | cut -f1) * 4 + 1024))
	free=$(df -k "$FAT" | awk 'NR == 2 { print $4 }')
	[ "${free:-0}" -gt "$need" ] || refuse "The card needs $need KB free, and has ${free:-?}."

	rm -rf "$STAGE"
	mkdir -p "$STAGE" && tar -xzf "$pkg" -C "$STAGE" || refuse "The package could not be unpacked."
	[ -f "$STAGE/games/doa2/MANIFEST" ] || refuse "The package has no games/doa2/MANIFEST."
	(cd "$STAGE" && sha256sum -c games/doa2/MANIFEST > /dev/null 2>&1) ||
		refuse "The package is damaged (a file's SHA-256 differs): download it again."
	version=$(cat "$STAGE/games/doa2/VERSION" 2> /dev/null)

	mkdir -p "$GAME/logs" "$GAME/roms"
	[ -f "$GAME/MANIFEST" ] && say "Updating $(cat "$GAME/VERSION" 2> /dev/null) to $version." || say "Installing $version."

	# each file put in place, the old one removed first (a rename over a file leaks space on exFAT)
	paths "$STAGE/games/doa2/MANIFEST" > "$STAGE/new.txt"
	[ -f "$GAME/MANIFEST" ] && paths "$GAME/MANIFEST" > "$STAGE/old.txt"
	echo games/doa2/MANIFEST >> "$STAGE/new.txt"
	while IFS= read -r p; do
		mkdir -p "$(dirname "$FAT/$p")" && rm -f "$FAT/$p" && mv "$STAGE/$p" "$FAT/$p" || fail "$p could not be written"
	done < "$STAGE/new.txt"
	# the files of the version before that this one doesn't have
	[ -f "$STAGE/old.txt" ] && grep -vxF -f "$STAGE/new.txt" "$STAGE/old.txt" | while IFS= read -r p; do
		rm -f "$FAT/$p" && say "Removed $p (not in this version)."
	done
	chmod +x "$FAT/MiSTer_DOA2" "$GAME/doa2-pinedra" "$GAME/bin/doa2-pinedra" "$GAME/bin/clock.sh" "$FAT/Scripts/doa2_setup.sh" 2> /dev/null

	if has_section; then
		say "MiSTer.ini has [$SECTION] already."
	else
		ini_backup
		# after a blank line
		[ -f "$INI" ] && [ -n "$(tail -c 1 "$INI")" ] && echo >> "$INI"
		[ -f "$INI" ] && [ -n "$(tail -n 1 "$INI" | tr -d '\r \t')" ] && echo >> "$INI"
		printf '[%s]\nmain=MiSTer_DOA2\n' "$SECTION" >> "$INI" || fail "MiSTer.ini could not be written"
		say "[$SECTION] added to MiSTer.ini."
	fi
	rm -rf "$STAGE"
	sync

	echo
	say "Done: $version. In the menu: _Other, then \"DOA2 (Pinedra)\"."
	# where the game's launcher will find it: a USB drive or a network share, then the SD card
	local m d
	for m in /media/usb0 /media/usb1 /media/usb2 /media/usb3 /media/usb4 /media/usb5 /media/network "$FAT/cifs" "$FAT"; do
		d=$m/games/doa2/roms
		if lists "$d" '^doa2m\.(zip|7z)$'; then
			say "The game's data is in $d."
			return
		fi
	done
	say "Put MAME's doa2m.zip (or doa2m.7z) in games/doa2/roms, on the SD card, a USB drive or a network share."
}

main() {
	echo "Dead or Alive 2 for Pinedra GPU"
	echo
	[ -d "$GAME/logs" ] && : > "$LOG"	# this run's only
	if [ "${1:-}" = --uninstall ]; then
		uninstall
	else
		install "${1:-}"
	fi
}

# read whole before it runs: an update replaces this file
main "$@"; exit $?
