# Dead or Alive 2 (NAOMI, doa2m) - the program as the cart's loader lays it out at 0C020000,
# build/doa2.bin, checked by its SHA-1. Set SHC to the bin folder of Hitachi SHC 5.1 Release 08,
# SHC_5_1R04 to Release 04's (Kamui2), SHC_5_0R31 to SHC 5.0 Release 31's (libnaomi, libam...),
# SHC_5_0R28 to Release 28's (libline, nllight) and SDK_LIBS to the SDK's library folders (README.md),
# and run tools/setup.sh once (it decrypts the program from roms/doa2m.7z).
PYTHON ?= python
ifndef SHC
$(error set SHC to the folder of SHC 5.1 Release 08)
endif
ifndef SDK_LIBS
$(error set SDK_LIBS to the SDK library folders, separated by ;)
endif
export SHC_LIB = $(SHC)

# Tecmo's compiler options
COPTS = -cpu=sh4 -endian=little -fpu=single -round=zero -macsave=0 -pic=0 -optimize=1 -speed \
	-string=const -goptimize -nestinline=2 -extra=a=400
AFLAGS = -cpu=sh4 -endian=little

# the link is doa2.sub's (LNK's subcommand file, kept by hand): Tecmo's objects in their order, and
# Sega's libraries, each made by LBR from src/lib/LIBRARY/LIBRARY.sub, of this repo's modules and the
# SDK's (build/sdk/N)
OBJS = $(subst \,/,$(shell sed -n 's/^input //p' doa2.sub))
LIBSUBS = $(wildcard src/lib/*/*.sub)
LIBS = $(patsubst %.sub,build/lib/%.lib,$(notdir $(LIBSUBS)))
LIBOBJS = $(subst \,/,$(shell sed -n 's/^add \(build.obj.*\)/\1/p' $(LIBSUBS)))
LIBSRCS = $(wildcard src/lib/*/*.c)
LIBASMS = $(wildcard src/lib/*/*.src)
# the tools take Windows paths (asmsh reads / as an option)
win = '$(subst /,\,$1)'

all: check

# each compile has its own folder for SHC's temporary files, so make -j works. A module built with
# another release names it in src/MODULE.shc, and one built with other options has them in
# src/MODULE.options (SHC's subcommand file), as tools/shc.py has them. One with inline assembler
# (plsway.c) is compiled to assembler source and assembled, as Sega's are below
SRCASM := $(shell grep -l 'pragma inline_asm' src/*.c)
.SECONDEXPANSION:
build/obj/%.obj: src/%.c $$(wildcard src/$$*.shc src/$$*.options) | build/obj
	@echo $<
	@mkdir -p build/tmp/$*; SHC_TMP='build\tmp\$*' SHC_LIB='$(call shcdir,$<)' "$(call shcdir,$<)/shc.exe" $(call win,$<) \
		$(if $(wildcard src/$*.options),-subcommand=$(call win,src/$*.options),$(COPTS)) -include=include,'build\gen' \
		$(if $(filter $<,$(SRCASM)),-code=asmcode -object='build\tmp\$*\$*.src',-object=$(call win,$@)) >$(@:.obj=.log) 2>&1; r=$$?; \
		$(if $(filter $<,$(SRCASM)),[ $$r = 0 ] && { $(PYTHON) tools/shortlines.py build/tmp/$*/$*.src && "$(call shcdir,$<)/asmsh.exe" 'build\tmp\$*\$*.src' -object=$(call win,$@) $(AFLAGS) >>$(@:.obj=.log); r=$$?; };) \
		rm -rf build/tmp/$*; grep ') : \|(E)' $(@:.obj=.log); rm -f $(@:.obj=.log); [ $$r = 0 ]

# a module of data that a tool writes from the program, with its own options if it has them: the
# camera's clips, the storyboards and the lights
build/obj/%.obj: build/gen/%.c | build/obj
	@echo $<
	@mkdir -p build/tmp/$*; SHC_TMP='build\tmp\$*' "$(SHC)/shc.exe" $(call win,$<) \
		$(if $(wildcard $(<:.c=.options)),-subcommand=$(call win,$(<:.c=.options)),$(COPTS)) -include=include \
		-object=$(call win,$@) >$(@:.obj=.log) 2>&1; r=$$?; rm -rf build/tmp/$*; \
		grep ') : ' $(@:.obj=.log); rm -f $(@:.obj=.log); [ $$r = 0 ]

build/gen/camera_data.c build/gen/camera_place.c &: tools/camgen.py include/camera.h include/camclip.h include/camera_data.h include/chr_id.h include/movedata.h build/orig/main_m.bin
	$(PYTHON) tools/camgen.py
build/gen/conte_data.c build/gen/light_data.c &: tools/contegen.py include/conte_data.h include/light.h include/chr_id.h build/orig/main_m.bin
	$(PYTHON) tools/contegen.py
# stage 21's collision maps, a header that src/hitmap.c includes
build/gen/stg21_hit.h: tools/hitgen.py build/orig/main_m.bin
	$(PYTHON) tools/hitgen.py
build/obj/hitmap.obj: build/gen/stg21_hit.h
# the pictures in the program
build/gen/year_tex.c: tools/yeargen.py build/orig/main_m.bin
	$(PYTHON) tools/yeargen.py
# the meshes of the characters' moving parts, headers that src/part_*.c include
build/gen/part/made: tools/partgen.py symbols.txt build/orig/main_m.bin
	$(PYTHON) tools/partgen.py
	@touch $@
$(patsubst src/%.c,build/obj/%.obj,$(wildcard src/part_*.c)): build/gen/part/made

build/orig/main_m.bin:
	@echo "$@ is missing: run tools/setup.sh"; exit 1

build/obj/%.obj: src/%.src | build/obj
	@echo $<
	@"$(SHC)/asmsh.exe" $(call win,$<) -object=$(call win,$@) $(AFLAGS) >$(@:.obj=.log); r=$$?; \
		grep '(E)\|(W)' $(@:.obj=.log); rm -f $(@:.obj=.log); [ $$r = 0 ]

# the compiler for a library module $1: SHC, unless its own file MODULE.shc or its folder's file shc
# names the release that built it (5.1r04: the one in SHC_5_1R04), as tools/shc.py does
shcfile = $(firstword $(wildcard $(basename $1).shc $(dir $1)shc))
release = $(shell tr a-z. A-Z_ <$(call shcfile,$1))
shcdir = $(if $(call shcfile,$1),$(or $(SHC_$(call release,$1)),$(error set SHC_$(call release,$1) to the folder of SHC $(shell cat $(call shcfile,$1)))),$(SHC))

# a module of Sega's libraries: its source, its folder for SHC's temporary files, whether it is
# compiled to assembler source and assembled, as Sega's makefiles did (one with inline assembler, or
# whose options say -code=asmcode; SHC's long data lines are split first, as no asmsh here takes them).
# Its options file is SHC's subcommand file, as SHC 5.0's command line is too short for them
define LIBRARY
build/obj/$(basename $(notdir $1)).obj: $1 $(or $(wildcard $(1:.c=.options)),$(dir $1)options) $(wildcard $(1:.c=.shc) $(dir $1)shc $(dir $1)*.h) | build/obj
	@echo $$<
	@mkdir -p build/tmp/$2; SHC_TMP='build\tmp\$2' SHC_LIB='$$(call shcdir,$1)' "$$(call shcdir,$1)/shc.exe" $$(call win,$$<) \
		-subcommand=$$(call win,$(or $(wildcard $(1:.c=.options)),$(dir $1)options)) -include=$$(call win,$(dir $1)),include,'build\orig' $(if $3,-code=asmcode -object='build\tmp\$2\$2.src',-object=$$(call win,$$@)) \
		>$$(@:.obj=.log) 2>&1; r=$$$$?; \
		$(if $3,[ $$$$r = 0 ] && { $(PYTHON) tools/shortlines.py build/tmp/$2/$2.src && "$$(call shcdir,$1)/asmsh.exe" 'build\tmp\$2\$2.src' -object=$$(call win,$$@) $$(AFLAGS) >>$$(@:.obj=.log); r=$$$$?; };) \
		rm -rf build/tmp/$2; grep ') : \|(E)' $$(@:.obj=.log); rm -f $$(@:.obj=.log); [ $$$$r = 0 ]
endef
INLINEASM := $(if $(LIBSRCS),$(shell grep -l 'pragma inline_asm' $(LIBSRCS)) \
	$(foreach s,$(LIBSRCS),$(if $(shell grep -l -e -code=asmcode $(or $(wildcard $(s:.c=.options)),$(dir $s)options)),$s)))
$(foreach s,$(LIBSRCS),$(eval $(call LIBRARY,$s,$(basename $(notdir $s)),$(filter $s,$(INLINEASM)))))

# Sega's assembler modules
vpath %.src $(sort $(dir $(LIBASMS)))
build/obj/%.obj: %.src | build/obj
	@echo $<
	@"$(SHC)/asmsh.exe" $(call win,$<) -object=$(call win,$@) $(AFLAGS) >$(@:.obj=.log); r=$$?; \
		grep '(E)\|(W)' $(@:.obj=.log); rm -f $(@:.obj=.log); [ $$r = 0 ]

# shc writes no dependency lists, so a header change rebuilds everything
$(OBJS) $(LIBOBJS): $(wildcard include/*.h)
# and these take libnaomi's register names
build/obj/nlline.obj build/obj/nlobjmv.obj build/obj/nlsprite.obj: src/lib/libnaomi/nlreg.h

build/obj build/lib:
	mkdir -p $@

# the SDK's libraries: build/sdk/N has those of the Nth folder of SDK_LIBS that a library takes modules from
build/sdk/libs: $(LIBSUBS)
	@n=0; printf '%s\n' '$(SDK_LIBS)' | tr ';' '\n' | while read -r d; do n=$$((n + 1)); mkdir -p build/sdk/$$n; \
		for f in $$(grep -oh "sdk.$$n.[a-z0-9_]*[.]lib" $(LIBSUBS) | sort -u | sed 's/sdk.[0-9]*.//'); do \
			g=$$(ls "$$d" | grep -ix "$$f") && cp "$$d/$$g" build/sdk/$$n/$$f || exit 1; done; done
	@touch $@

# LBR and LNK write their errors on lines that start with **
define MAKELIB
build/lib/$(basename $(notdir $1)).lib: $1 $(subst \,/,$(shell sed -n 's/^add \(build.obj.*\)/\1/p' $1)) build/sdk/libs | build/lib
	@echo $$@
	@rm -f $$@; "$(SHC)/lbr.exe" -subcommand=$(call win,$1) >$$(@:.lib=.log) 2>&1; r=$$$$?; \
		! grep '^[*][*]' $$(@:.lib=.log) && [ $$$$r = 0 ] && rm -f $$(@:.lib=.log)
endef
$(foreach s,$(LIBSUBS),$(eval $(call MAKELIB,$s)))

build/doa2.abs: $(OBJS) $(LIBS) doa2.sub
	"$(SHC)/lnk.exe" -subcommand=doa2.sub >build/lnk.log 2>&1; r=$$?; ! grep '^[*][*]' build/lnk.log && [ $$r = 0 ]

# the program from 0C020000 to the end of its data
ELF2BIN = "$(SHC)/elf2bin.exe"
build/doa2_lnk.bin: build/doa2.abs
	rm -f $@; cd build && $(ELF2BIN) -s 0C020000 doa2.abs doa2_lnk.bin >doa2.log 2>&1

# after its last section the cart's program has 0x78 bytes more, up to the loader's 16 blocks. No tool of the
# SDK makes that fill, so whoever made the ROMs did: here it is tail.src's, which the link has at 0
build/tail.bin: build/doa2.abs
	rm -f $@; cd build && $(ELF2BIN) -s 0 -e 78 doa2.abs tail.bin >tail.log 2>&1

SHA1 = d40d11baf5f7bfcce6a02898612065b06faaee93

build/doa2.bin: build/doa2_lnk.bin build/tail.bin
	cat build/doa2_lnk.bin build/tail.bin >$@

# $1 is $3 if its SHA-1 is $2
check = echo "$2 *$1" | sha1sum -c - >/dev/null 2>&1 && echo "$1 is $3: SHA-1 $2" || { echo "$1 is not $3"; exit 1; }

check: build/doa2.bin
	@$(call check,build/doa2.bin,$(SHA1),the arcade's program (doa2m))

clean:
	rm -rf build/obj build/lib build/gen build/cache build/doa2.* build/doa2_lnk.bin build/tail.* build/lnk.log build/sdk/libs \
		$(foreach n,1 2 3 4 5 6 7 8 9,build/sdk/$n)

.PHONY: all check clean
