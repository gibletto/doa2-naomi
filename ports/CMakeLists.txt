# Dead or Alive 2 (NAOMI) on PC, Linux and MiSTer, from the decompilation (DOA2_DECOMP: by default the folder above).
#   cmake -G Ninja -B build/win -DCMAKE_C_COMPILER=gcc -DDOA2_DECOMP=FOLDER && ninja -C build/win    (MSYS2 mingw32)
cmake_minimum_required(VERSION 3.21)
project(doa2_port C)

set(PORT ${CMAKE_SOURCE_DIR}/port)
get_filename_component(DEFAULT_DECOMP ${CMAKE_SOURCE_DIR}/.. ABSOLUTE)
set(DOA2_DECOMP ${DEFAULT_DECOMP} CACHE PATH "the decompilation")
if(NOT EXISTS ${DOA2_DECOMP}/doa2.sub)
    message(FATAL_ERROR "no decompilation in ${DOA2_DECOMP} (its doa2.sub): give its folder with -DDOA2_DECOMP=")
endif()
set(GAME ${DOA2_DECOMP})
if(NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
    message(FATAL_ERROR "the game stores addresses in 32 bits: build for a 32-bit target (MSYS2 mingw32, or 32-bit x86 or ARM Linux)")
endif()
# the shared layers' own name for the MiSTer
option(CVS2_MISTER "the MiSTer front end" OFF)
if(CVS2_MISTER)
    add_compile_definitions(CVS2_MISTER)
    add_compile_options(-funwind-tables)
endif()
# Debian bullseye's gcc 10.2 made a loop into a memmove to the wrong place under -fwrapv: no loops made calls
if(CMAKE_C_COMPILER_ID STREQUAL "GNU" AND CMAKE_C_COMPILER_VERSION VERSION_LESS 11)
    add_compile_options(-fno-tree-loop-distribute-patterns)
endif()
set(LINUX_X86 OFF)
if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND CMAKE_SYSTEM_PROCESSOR MATCHES "x86|i.86|AMD64")
    set(LINUX_X86 ON)
endif()
find_package(Python3 COMPONENTS Interpreter REQUIRED)

# no fused multiply-add: the same results on each CPU
add_compile_options(-ffp-contract=off)
# the SH-4's float instructions (port/include/sh4_float.h)
set(DOA2_FLOAT board CACHE STRING "board: the SH-4's sums where the fight is computed; full: in what is drawn too; dojo: as Flycast Dojo plays Fightcade's replays")
if(DOA2_FLOAT STREQUAL "dojo")
    add_compile_definitions(DOA2_FLOAT_DOJO)
elseif(DOA2_FLOAT STREQUAL "fmac")
    add_compile_definitions(DOA2_FLOAT_DOJO DOA2_FLOAT_FMAC)
elseif(DOA2_FLOAT STREQUAL "fsrra")
    add_compile_definitions(DOA2_FLOAT_DOJO DOA2_FLOAT_FSRRA)
elseif(DOA2_FLOAT STREQUAL "full")
    add_compile_definitions(DOA2_FLOAT_FULL)
elseif(NOT DOA2_FLOAT STREQUAL "board")
    message(FATAL_ERROR "DOA2_FLOAT is board, full, dojo, fmac or fsrra, not ${DOA2_FLOAT}")
endif()
# the trees' own paths out of the program
foreach(map ${DOA2_DECOMP}=decomp ${CMAKE_SOURCE_DIR}=port ${CMAKE_BINARY_DIR}=build)
    add_compile_options(-ffile-prefix-map=${map})
endforeach()
# a fixed load address, so that the game's RAM is free
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    add_compile_options(-fno-pie)
    # nor an id made of the lines' numbers and the like: the same program from the same source
    add_link_options(-no-pie -Wl,--build-id=none)
    add_compile_definitions(_FILE_OFFSET_BITS=64)
endif()
if(LINUX_X86)
    add_link_options(-Wl,-Ttext-segment=0x400000)
endif()

# the game's C as SHC took it; every routine kept, in its place: the image's tables point at statics
set(GAME_OPTIONS
    -std=gnu89 -fwrapv -fno-strict-aliasing -fsigned-char -w -O1 -fno-delete-null-pointer-checks
    -include ${PORT}/include/port_prefix.h
    -fno-toplevel-reorder -fno-zero-initialized-in-bss -fkeep-static-functions -fno-inline-functions-called-once
    -frounding-math -fno-math-errno)
# floats in single precision, as the SH-4's
set(HOST_FLOAT)
if(WIN32 OR LINUX_X86)
    set(HOST_FLOAT -mfpmath=sse -msse2)
    list(APPEND GAME_OPTIONS -malign-data=abi ${HOST_FLOAT})
endif()

# a release's, such as 0.1: in the log, the menus, the lobby and the program's details
set(DOA2_VERSION "" CACHE STRING "the release's version; empty for any other build")
# any other build's: the commit, unless it is given
if(NOT DEFINED DOA2_BUILD AND DOA2_VERSION STREQUAL "")
    execute_process(COMMAND git -C ${CMAKE_SOURCE_DIR} describe --always --dirty OUTPUT_VARIABLE DOA2_BUILD
                    OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
endif()
# and the decompilation's, where it is one commit's copy (its hash in COMMIT)
if(DOA2_VERSION STREQUAL "" AND EXISTS ${DOA2_DECOMP}/COMMIT)
    file(READ ${DOA2_DECOMP}/COMMIT DECOMP_COMMIT)
    string(STRIP "${DECOMP_COMMIT}" DECOMP_COMMIT)
    string(APPEND DOA2_BUILD ", decomp ${DECOMP_COMMIT}")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${DOA2_DECOMP}/COMMIT)
endif()
# what the log and the profile say
if(DOA2_VERSION STREQUAL "")
    set(BUILD_WORDS "build ${DOA2_BUILD}")
elseif(DOA2_BUILD)
    set(BUILD_WORDS "version ${DOA2_VERSION} (${DOA2_BUILD})")
else()
    set(BUILD_WORDS "version ${DOA2_VERSION}")
endif()
option(DOA2_COUNT "count what each frame sends (port/nl/nl_count.h)" OFF)
if(DOA2_COUNT)
    add_compile_definitions(DOA2_COUNT)
endif()
option(DOA2_DEBUG "debug lines in the program" ON)
if(DOA2_DEBUG)
    add_compile_options(-g)
endif()

# ---- the game, and the plain C of Sega's libraries: copies of the decomp's files (port/tools/host_copy.py) ----
set(GEN ${CMAKE_BINARY_DIR}/gen)
set(COPY ${GEN}/copy)
file(GLOB GAME_MODULES RELATIVE ${GAME} CONFIGURE_DEPENDS ${GAME}/src/*.c)
set(LIB src/lib)
set(LIB_MODULES
    ${LIB}/libnaomi/nlmath.c ${LIB}/libnaomi/nlproj.c ${LIB}/libnaomi/nllight.c ${LIB}/libnaomi/nlcmntex.c
    ${LIB}/libnaomi/nlcmnpal.c ${LIB}/libnaomi/nlrendtx.c ${LIB}/libnaomi/nlsetgp.c ${LIB}/libnaomi/nlfog.c
    ${LIB}/libnaomi/nlxmtr.c ${LIB}/libnaomi/nlprint.c
    ${LIB}/libnlobj/nlobjput.c ${LIB}/libnlobj/nlobjtex.c ${LIB}/libnlobj/nlobjtcb.c ${LIB}/libnlobj/nlobjmv.c
    ${LIB}/libnlobj/nlobjputmlpr.c ${LIB}/libspr/nlsprite.c ${LIB}/libline/nlline.c)
file(GLOB HEADERS CONFIGURE_DEPENDS ${GAME}/include/*.h)
file(GLOB LIB_HEADERS RELATIVE ${GAME} CONFIGURE_DEPENDS ${GAME}/${LIB}/libnaomi/*.h ${GAME}/${LIB}/libnlobj/*.h
     ${GAME}/${LIB}/libspr/*.h ${GAME}/${LIB}/libline/*.h)
set(MODULES ${GAME_MODULES} ${LIB_MODULES})
list(TRANSFORM MODULES PREPEND ${COPY}/ OUTPUT_VARIABLE COPIES)
set(ORIGINALS ${MODULES} ${LIB_HEADERS})
list(TRANSFORM ORIGINALS PREPEND ${GAME}/)
add_custom_command(OUTPUT ${GEN}/copy.stamp
    BYPRODUCTS ${COPIES}
    COMMAND Python3::Interpreter ${PORT}/tools/host_copy.py ${GAME} ${COPY} ${PORT}/data ${GEN}/copy.stamp
            ${MODULES} ${LIB_HEADERS}
    DEPENDS ${ORIGINALS} ${HEADERS} ${PORT}/tools/host_copy.py ${PORT}/tools/fmac.py ${PORT}/data/edits.tsv
            ${PORT}/data/fmac.tsv ${PORT}/data/nlreg.h ${PORT}/data/image_tables.tsv
    COMMENT "Copying the decompilation's C for the host")
add_custom_target(game_copy DEPENDS ${GEN}/copy.stamp)
# the host runs the game's main() as a coroutine
set_source_files_properties(${COPY}/src/main.c PROPERTIES COMPILE_DEFINITIONS main=naomi_main)
# its cloth and hair by way of port/net/state_sway.c, which a frame run again may leave out
set_source_files_properties(${COPY}/src/plsway.c PROPERTIES
    COMPILE_DEFINITIONS "sway_main=sway_main_game;sway_main_wait=sway_main_wait_game")
set_source_files_properties(${COPY}/src/envpart.c PROPERTIES COMPILE_DEFINITIONS env_part_put=env_part_put_game)
set_source_files_properties(${COPY}/src/shadow.c PROPERTIES COMPILE_DEFINITIONS shadow_put=shadow_put_game)
set_source_files_properties(${COPY}/${LIB}/libspr/nlsprite.c PROPERTIES COMPILE_DEFINITIONS nlSprPut=nlSprPut_game)
add_library(arc_game OBJECT ${COPIES} ${PORT}/net/state_sway_game.c ${PORT}/net/net_match_game.c)
add_dependencies(arc_game game_copy)
if(CVS2_MISTER)
    target_sources(arc_game PRIVATE ${PORT}/mister/mister_set_game.c)
endif()
target_include_directories(arc_game PRIVATE ${COPY}/include)
target_compile_options(arc_game PRIVATE ${GAME_OPTIONS})
option(DOA2_COVERAGE "count the game's lines run while hunt.c traces (gcov)" OFF)
if(DOA2_COVERAGE)
    target_compile_options(arc_game PRIVATE --coverage)
endif()
if(EXISTS ${PORT}/sdl/bounds.c)
    option(DOA2_BOUNDS "say where the game goes past an array" OFF)
endif()
if(DOA2_BOUNDS)
    target_compile_options(arc_game PRIVATE -fsanitize=bounds)
endif()

# ---- the board, and what lies under Sega's libraries ----
set(LZMA ${PORT}/ext/libchdr/deps/lzma-26.02)
# what holds the game's things: put back as it was at the start when the game starts again (port/sys/restart.c)
add_library(doa2_host OBJECT
    ${PORT}/naomi/task.c ${PORT}/naomi/nl_am.c
    ${PORT}/nl/nl_matrix.c ${PORT}/nl/nl_ta.c ${PORT}/nl/nl_tex.c ${PORT}/nl/nl_sys.c ${PORT}/nl/nl_obj.c
    ${PORT}/snd/snd_nl.c ${PORT}/snd/snd_drv.c ${PORT}/snd/aica.c ${PORT}/snd/arm7.c)
if(CVS2_MISTER)
    # the sound CPU's translators to ARM code (arm7_jit.h); their tables go back to the start with arm7.c's
    target_sources(doa2_host PRIVATE ${PORT}/snd/arm7_jit.c ${PORT}/snd/arm7_jit2.c)
    set_property(SOURCE ${PORT}/snd/arm7.c APPEND PROPERTY COMPILE_DEFINITIONS ARM7_JIT)
endif()
# and what outlasts that
add_library(doa2_board OBJECT
    ${PORT}/naomi/naomi_board.c ${PORT}/naomi/naomi_rom.c ${PORT}/naomi/naomi_zip.c ${PORT}/naomi/naomi_7z.c ${PORT}/naomi/naomi_5881.c
    ${PORT}/ext/sh4fpu/sh4fpu.c
    ${PORT}/nl/nl_param.c ${PORT}/nl/nl_neon.c ${PORT}/nl/nl_count.c ${PORT}/nl/nl_mip.c ${PORT}/nl/nl_late.c
    ${PORT}/sys/host_log.c ${PORT}/sys/save_later.c ${PORT}/sys/prof.c ${PORT}/sys/who_runs.c ${PORT}/sys/restart.c ${PORT}/net/state.c ${PORT}/net/state_pages.c ${PORT}/net/state_sway.c
    ${PORT}/render/rd.c ${PORT}/render/rd_soft.c ${PORT}/snd/aica_dsp_jit.c)
if(WIN32)
    target_sources(doa2_board PRIVATE ${PORT}/sys/coro_win32.c ${PORT}/sys/divzero_win32.c)
elseif(LINUX_X86)
    target_sources(doa2_board PRIVATE ${PORT}/sys/coro_i386.c ${PORT}/sys/divzero_i386.c)
else()
    target_sources(doa2_board PRIVATE ${PORT}/sys/coro_arm.c ${PORT}/sys/divzero_arm.c)
endif()
foreach(part host board)
    target_include_directories(doa2_${part} PRIVATE ${PORT}/include ${PORT}/nl ${PORT}/render ${PORT}/snd ${PORT}/sys ${PORT}/net ${LZMA}/include)
    target_compile_options(doa2_${part} PRIVATE -O2 -std=gnu17 -fwrapv -fno-strict-aliasing -fsigned-char -Wall ${HOST_FLOAT})
endforeach()
# what the game's thread runs, at its rounding
set_source_files_properties(${PORT}/nl/nl_matrix.c ${PORT}/nl/nl_obj.c ${PORT}/nl/nl_ta.c ${PORT}/nl/nl_sys.c
                            PROPERTIES COMPILE_OPTIONS "-frounding-math;-fno-math-errno")
# the sound CPU's own parts aren't timed, as there are too many a frame
set_source_files_properties(${PORT}/snd/aica.c PROPERTIES COMPILE_DEFINITIONS PROF_OFF)
set_source_files_properties(${PORT}/sys/prof.c ${PORT}/sdl/run_log.c PROPERTIES COMPILE_DEFINITIONS "DOA2_BUILD=\"${BUILD_WORDS}\"")
add_library(doa2_ext STATIC ${LZMA}/src/LzmaDec.c)
target_include_directories(doa2_ext PRIVATE ${LZMA}/include)
target_compile_options(doa2_ext PRIVATE -O2 -w)

# ---- what the game's image and the host give the game's objects (port/tools/gen_host.py) ----
set(OUT ${GEN}/arc)
file(GENERATE OUTPUT ${OUT}/game_list.txt CONTENT "$<JOIN:$<TARGET_OBJECTS:arc_game>,\n>\n")
file(GENERATE OUTPUT ${OUT}/host_list.txt CONTENT "$<JOIN:$<TARGET_OBJECTS:doa2_host>,\n>\n$<JOIN:$<TARGET_OBJECTS:doa2_board>,\n>\n")
set(GAME_SOURCES ${GAME_MODULES})
list(TRANSFORM GAME_SOURCES PREPEND ${GAME}/)
list(JOIN GAME_SOURCES "\n" GAME_SOURCES)
file(WRITE ${OUT}/sources.txt "${GAME_SOURCES}\n")
set(UNDERSCORE)
if(WIN32)
    set(UNDERSCORE --underscore)
endif()
if(EXISTS ${GAME}/build/pointers.tsv)
    set(POINTERS ${GAME}/build/pointers.tsv)
else()
    set(POINTERS ${GAME}/pointers.tsv)
endif()
add_custom_command(OUTPUT ${OUT}/host_data.c ${OUT}/host_stubs.c ${OUT}/host_defsyms.rsp ${OUT}/host_alias.rsp
                          ${OUT}/game_objects.rsp
    COMMAND Python3::Interpreter ${PORT}/tools/gen_host.py ${GAME} ${CMAKE_NM} ${CMAKE_OBJCOPY} ${OUT}
            @${OUT}/game_list.txt @${OUT}/host_list.txt --program=arcade --pointers=${POINTERS}
            --sources=${OUT}/sources.txt ${UNDERSCORE}
    DEPENDS arc_game doa2_host doa2_board $<TARGET_OBJECTS:arc_game> $<TARGET_OBJECTS:doa2_host> $<TARGET_OBJECTS:doa2_board> ${PORT}/tools/gen_host.py
            ${PORT}/data/stub_values.tsv ${PORT}/data/image_tables.tsv ${GAME}/symbols.txt ${GAME}/symbols_lib.txt
            ${GAME}/doa2.sub ${POINTERS} ${OUT}/game_list.txt ${OUT}/host_list.txt
    COMMENT "Finding what the game uses that nothing defines")
add_library(arc_gen OBJECT ${OUT}/host_data.c ${OUT}/host_stubs.c ${PORT}/game/program.c)
target_include_directories(arc_gen PRIVATE ${PORT}/include)
target_compile_options(arc_gen PRIVATE -w)
add_library(arc_begin OBJECT ${PORT}/game/span_begin.c)
add_library(arc_end OBJECT ${PORT}/game/span_end.c)
target_compile_options(arc_begin PRIVATE -fno-zero-initialized-in-bss -w)
target_compile_options(arc_end PRIVATE -w)
foreach(part begin gen end)
    file(GENERATE OUTPUT ${OUT}/${part}.rsp CONTENT "\"$<JOIN:$<TARGET_OBJECTS:arc_${part}>,\"\n\">\"\n")
endforeach()
# the game as one relocatable, its data between the two spans' ends
add_custom_command(OUTPUT ${OUT}/arc.o
    COMMAND ${CMAKE_C_COMPILER} -r -nostdlib -Wl,-d @${OUT}/host_alias.rsp @${OUT}/begin.rsp @${OUT}/game_objects.rsp
            @${OUT}/gen.rsp @${OUT}/end.rsp -o ${OUT}/arc.o
    DEPENDS arc_begin arc_gen arc_end $<TARGET_OBJECTS:arc_begin> $<TARGET_OBJECTS:arc_gen> $<TARGET_OBJECTS:arc_end>
            ${OUT}/game_objects.rsp ${OUT}/host_alias.rsp
    COMMENT "Linking the game")
set_source_files_properties(${OUT}/arc.o PROPERTIES EXTERNAL_OBJECT ON GENERATED ON)
# what a rollback's state leaves out of its variables
if(NOT CMAKE_OBJDUMP)
    message(FATAL_ERROR "no objdump beside the compiler: port/tools/state_vars.py needs it")
endif()
add_custom_command(OUTPUT ${OUT}/state_out.c
    COMMAND Python3::Interpreter ${PORT}/tools/state_vars.py ${OUT}/arc.o ${OUT}/begin.rsp ${OUT}/game_objects.rsp ${OUT}/gen.rsp
            ${OUT}/end.rsp ${PORT}/data/state_out.tsv ${OUT}/state_out.c --nm=${CMAKE_NM} --objdump=${CMAKE_OBJDUMP} ${UNDERSCORE}
    DEPENDS ${OUT}/arc.o ${PORT}/data/state_out.tsv ${PORT}/tools/state_vars.py
    COMMENT "Placing what a state leaves out")

# the layers that start again with it, the same way
add_library(host_begin OBJECT ${PORT}/game/span_begin.c)
add_library(host_end OBJECT ${PORT}/game/span_end.c)
foreach(part begin end)
    foreach(section data bss)
        target_compile_definitions(host_${part} PRIVATE span_${section}_${part}=host_span_${section}_${part})
    endforeach()
    file(GENERATE OUTPUT ${OUT}/host_${part}.rsp CONTENT "\"$<JOIN:$<TARGET_OBJECTS:host_${part}>,\"\n\">\"\n")
endforeach()
target_compile_options(host_begin PRIVATE -fno-zero-initialized-in-bss -w)
target_compile_options(host_end PRIVATE -w)
file(GENERATE OUTPUT ${OUT}/host.rsp CONTENT "\"$<JOIN:$<TARGET_OBJECTS:doa2_host>,\"\n\">\"\n")
add_custom_command(OUTPUT ${OUT}/host.o
    COMMAND ${CMAKE_C_COMPILER} -r -nostdlib @${OUT}/host_begin.rsp @${OUT}/host.rsp @${OUT}/host_end.rsp -o ${OUT}/host.o
    DEPENDS host_begin doa2_host host_end $<TARGET_OBJECTS:host_begin> $<TARGET_OBJECTS:doa2_host> $<TARGET_OBJECTS:host_end>
    COMMENT "Linking the layers under the game")
set_source_files_properties(${OUT}/host.o PROPERTIES EXTERNAL_OBJECT ON GENERATED ON)

# ---- the front end ----
if(CVS2_MISTER)
    set_source_files_properties(${PORT}/mister/main_mister.c PROPERTIES COMPILE_DEFINITIONS "DOA2_BUILD=\"${BUILD_WORDS}\"")
    set(FRONT ${PORT}/mister/main_mister.c ${PORT}/sdl/hunt.c ${PORT}/mister/mister_sample.c ${PORT}/mister/mister_audio.c ${PORT}/mister/mister_input.c
        ${PORT}/mister/mister_set.c ${PORT}/sdl/menu_font.c ${PORT}/sdl/diag.c ${PORT}/net/state_test.c)
    option(DOA2_GL "drawn by Pinedra's GL core, not by SPEC VR2" OFF)
    if(DOA2_GL)
        list(APPEND FRONT ${PORT}/mister/mister_pinedra.c ${PORT}/render/rd_gl1.c ${PORT}/render/rd_gl1_tex.c)
        # -O3 vectorizes the translucent sort's box tests
        set_source_files_properties(${PORT}/render/rd_gl1.c PROPERTIES COMPILE_OPTIONS -O3)
    else()
        list(APPEND FRONT ${PORT}/mister/mister_vr2.c ${PORT}/mister/mister_screen.c ${PORT}/mister/mister_reset.c)
    endif()
else()
    set(FRONT ${PORT}/sdl/main_sdl.c ${PORT}/sdl/view_sdl.c ${PORT}/sdl/gl_sdl.c ${PORT}/render/rd_gpu.c ${PORT}/sdl/hunt.c ${PORT}/sdl/input_sdl.c ${PORT}/sdl/sdl_audio.c
        ${PORT}/sdl/pad_fix.c ${PORT}/sdl/pace_sdl.c ${PORT}/sdl/screens_sdl.c ${PORT}/sdl/menu_sdl.c ${PORT}/sdl/menu_font.c
        ${PORT}/sdl/menu_look.c ${PORT}/sdl/menu_words.c ${PORT}/sdl/front_art.c ${PORT}/sdl/page_look.c ${PORT}/sdl/diag.c ${PORT}/sdl/update_check.c
        ${PORT}/sdl/update_install.c ${PORT}/sdl/run_log.c ${PORT}/net/state_test.c
        ${PORT}/render/rd_gl1.c ${PORT}/render/rd_gl1_tex.c)
    # and here
    set_source_files_properties(${PORT}/render/rd_gpu.c PROPERTIES COMPILE_OPTIONS -O3)
endif()
add_executable(doa2 ${FRONT} ${PORT}/sdl/script.c ${PORT}/sdl/config.c ${PORT}/net/net_ask.c ${OUT}/arc.o ${OUT}/host.o ${OUT}/state_out.c)
# the game has a snd_frame of its own
target_compile_definitions(doa2 PRIVATE snd_frame=host_snd_frame)
target_compile_definitions(doa2_host PRIVATE snd_frame=host_snd_frame)
target_include_directories(doa2 PRIVATE ${PORT}/include ${PORT}/render ${PORT}/nl ${PORT}/snd ${PORT}/sys ${PORT}/sdl ${PORT}/net)
if(CVS2_MISTER)
    target_include_directories(doa2 PRIVATE ${PORT}/mister)
    target_link_libraries(doa2 PRIVATE pthread dl)
    # GCC's own libraries in the program, whatever the device's system has
    target_link_options(doa2 PRIVATE -static-libgcc -static-libstdc++)
else()
    find_package(SDL3 REQUIRED CONFIG)
    target_compile_definitions(doa2 PRIVATE CVS2_SDL3 RD_SDL3)
    target_compile_definitions(doa2_board PRIVATE RD_SDL3)
    target_include_directories(doa2_board PRIVATE ${SDL3_INCLUDE_DIRS} $<TARGET_PROPERTY:SDL3::SDL3,INTERFACE_INCLUDE_DIRECTORIES>)
    target_link_libraries(doa2 PRIVATE SDL3::SDL3)
    add_custom_command(OUTPUT ${GEN}/art/front_logo.h
        COMMAND ${CMAKE_COMMAND} -E make_directory ${GEN}/art
        COMMAND Python3::Interpreter -I ${PORT}/tools/art.py c-logo ${GEN}/art/front_logo.h
        DEPENDS ${PORT}/tools/art.py ${PORT}/data/art/doa2_logo.png)
    target_sources(doa2 PRIVATE ${PORT}/sdl/front_logo.c ${GEN}/art/front_logo.h)
    set_property(SOURCE ${PORT}/sdl/front_logo.c APPEND PROPERTY INCLUDE_DIRECTORIES ${GEN}/art)
    if(LINUX_X86)
        target_link_libraries(doa2 PRIVATE pthread dl)      # diag.c, update_check.c
        target_link_options(doa2 PRIVATE -static-libgcc -static-libstdc++)
        # a package has SDL's library beside it
        set_target_properties(doa2 PROPERTIES INSTALL_RPATH "$ORIGIN")
    endif()
endif()
target_compile_options(doa2 PRIVATE -O2 -std=gnu17 -Wall)
if(NOT DOA2_VERSION STREQUAL "")
    set_property(SOURCE ${PORT}/sdl/update_check.c ${PORT}/net/lobby.c APPEND PROPERTY COMPILE_DEFINITIONS "DOA2_VERSION_STR=\"${DOA2_VERSION}\"")
endif()
if(DOA2_COVERAGE)
    target_compile_definitions(doa2 PRIVATE DOA2_COVERAGE)
    target_link_libraries(doa2 PRIVATE gcov)
endif()
if(DOA2_BOUNDS)
    target_sources(doa2 PRIVATE ${PORT}/sdl/bounds.c)
endif()
target_link_libraries(doa2 PRIVATE doa2_board doa2_ext m)
target_link_options(doa2 PRIVATE @${OUT}/host_defsyms.rsp)
if(NOT WIN32 AND NOT LINUX_X86)
    # a division by 0 gives 0 (port/sys/divzero_arm.c)
    foreach(f idiv uidiv idivmod uidivmod)
        target_link_options(doa2 PRIVATE -Wl,--wrap=__aeabi_${f})
    endforeach()
endif()
if(WIN32)
    target_sources(doa2 PRIVATE ${PORT}/sdl/wasapi_win32.c ${PORT}/sdl/console_win32.c ${PORT}/sdl/display_win32.c)
    target_link_libraries(doa2 PRIVATE ole32 winhttp)
    set(RC_WORDS "${DOA2_BUILD}")
    set(RC_VERSION 0,0,0,0)
    if(NOT DOA2_VERSION STREQUAL "")
        string(REPLACE "version " "" RC_WORDS "${BUILD_WORDS}")
    endif()
    if(DOA2_VERSION MATCHES "^v?([0-9]+)\\.([0-9]+)(\\.([0-9]+))?")
        set(RC_VERSION ${CMAKE_MATCH_1},${CMAKE_MATCH_2},0,0)
        if(CMAKE_MATCH_4)
            set(RC_VERSION ${CMAKE_MATCH_1},${CMAKE_MATCH_2},${CMAKE_MATCH_4},0)
        endif()
    endif()
    configure_file(${PORT}/sdl/doa2.rc.in ${CMAKE_BINARY_DIR}/doa2.rc @ONLY)
    # the program's icon, and so its window's
    add_custom_command(OUTPUT ${CMAKE_BINARY_DIR}/doa2.ico
        COMMAND Python3::Interpreter -I ${PORT}/tools/art.py win-ico ${CMAKE_BINARY_DIR}/doa2.ico
        DEPENDS ${PORT}/tools/art.py ${PORT}/data/art/doa2_icon.png)
    set_property(SOURCE ${CMAKE_BINARY_DIR}/doa2.rc APPEND PROPERTY OBJECT_DEPENDS ${CMAKE_BINARY_DIR}/doa2.ico)
    target_sources(doa2 PRIVATE ${CMAKE_BINARY_DIR}/doa2.rc ${CMAKE_BINARY_DIR}/doa2.ico)
    # no console of its own (console_win32.c)
    set_target_properties(doa2 PROPERTIES WIN32_EXECUTABLE ON)
    target_link_options(doa2 PRIVATE -static-libgcc -Wl,--large-address-aware -Wl,--disable-dynamicbase
        -Wl,--major-os-version,6,--minor-os-version,0,--major-subsystem-version,6,--minor-subsystem-version,0
        -Wl,--nxcompat,--tsaware,--no-insert-timestamp)
    # not a DLL more beside the program
    target_link_libraries(doa2 PRIVATE -Wl,-Bstatic -lwinpthread -Wl,-Bdynamic)
endif()
set_property(TARGET doa2 APPEND PROPERTY LINK_DEPENDS ${OUT}/host_defsyms.rsp)

# ---- the MiSTer's Pinedra GPU SPEC VR2: the kit (or its stand-in, for a machine without the core), a bench ----
if(CVS2_MISTER)
    option(DOA2_VR2_DRY "no core: a frame's parameters gathered and saved (port/mister/vr2_dry.c)" OFF)
    add_library(vr2_kit OBJECT ${PORT}/mister/vr2_kit.c)
    if(DOA2_VR2_DRY)
        target_sources(vr2_kit PRIVATE ${PORT}/mister/vr2_dry.c)
    else()
        target_sources(vr2_kit PRIVATE ${PORT}/mister/vr2/dev.c ${PORT}/mister/vr2/pnd_vr2.c)
    endif()
    # a NAOMI has 16 MB of texture memory
    target_compile_definitions(vr2_kit PRIVATE PORT_NAOMI=1 PORT_VRAM_SIZE=0x01000000u)
    target_compile_options(vr2_kit PRIVATE -O2 -std=gnu17)
    add_executable(vr2_bench EXCLUDE_FROM_ALL ${PORT}/mister/vr2_bench.c ${PORT}/mister/vr2_vary.c ${PORT}/nl/nl_param.c ${PORT}/nl/nl_neon.c
                   ${PORT}/nl/nl_mip.c ${PORT}/nl/nl_late.c ${PORT}/sys/prof.c ${PORT}/sys/who_runs.c ${PORT}/mister/mister_reset.c)
    target_include_directories(vr2_bench PRIVATE ${PORT}/include ${PORT}/nl ${PORT}/render ${PORT}/sys ${PORT}/mister ${PORT}/net)
    target_compile_options(vr2_bench PRIVATE -O2 -std=gnu17 -fwrapv -fno-strict-aliasing -fsigned-char -Wall
                           -Wno-unused-function -frounding-math -fno-math-errno -ffunction-sections -fdata-sections)
    if(NOT DOA2_GL)
        target_link_libraries(doa2 PRIVATE vr2_kit)
        if(DOA2_VR2_DRY)
            target_compile_definitions(doa2 PRIVATE DOA2_VR2_DRY)
        endif()
    endif()
    target_link_options(vr2_bench PRIVATE -Wl,--gc-sections)
    target_link_libraries(vr2_bench PRIVATE vr2_kit m pthread)
endif()

# ---- the sound's bench (port/snd/snd_bench.c): a record of the game's sound made again and timed, on any host ----
add_executable(snd_bench EXCLUDE_FROM_ALL ${PORT}/snd/snd_bench.c ${PORT}/snd/arm7.c ${PORT}/snd/snd_drv.c ${PORT}/snd/aica_dsp_jit.c)
target_include_directories(snd_bench PRIVATE ${PORT}/include ${PORT}/snd ${PORT}/sys)
target_compile_definitions(snd_bench PRIVATE PROF_OFF)
target_compile_options(snd_bench PRIVATE -O2 -std=gnu17 -fwrapv -fno-strict-aliasing -fsigned-char -Wall ${HOST_FLOAT})
target_link_libraries(snd_bench PRIVATE m)
if(CVS2_MISTER)
    target_sources(snd_bench PRIVATE ${PORT}/snd/arm7_jit.c ${PORT}/snd/arm7_jit2.c)    # as the game
endif()

# ---- the FPU's test (tools/fpu_test.c): FIPR's and FTRV's quick sums against the plain ones, and the time of each ----
if(EXISTS ${CMAKE_SOURCE_DIR}/tools/fpu_test.c)
    add_executable(fpu_test EXCLUDE_FROM_ALL ${CMAKE_SOURCE_DIR}/tools/fpu_test.c)
    target_include_directories(fpu_test PRIVATE ${PORT}/ext/sh4fpu)
    target_compile_options(fpu_test PRIVATE -O2 -std=gnu17 -Wall ${HOST_FLOAT})
endif()

# ---- netplay (port/net): GekkoNet, C++20 ----
option(DOA2_NETPLAY "two players over UDP, with rollback or a delay" OFF)
# on Linux; the game's own C is without them
option(DOA2_NET_SAN "netplay's code (port/net, GekkoNet, the relay) with ASan and UBSan" OFF)
set(NET_SAN)
if(DOA2_NET_SAN)
    set(NET_SAN -fsanitize=address,undefined -fno-omit-frame-pointer)
endif()
if(DOA2_NETPLAY)
    enable_language(CXX)
    set(GEKKO ${PORT}/ext/gekkonet)
    file(GLOB GEKKO_SOURCES ${GEKKO}/src/*.cpp)
    # and again on a made-up clock, for port/net's tests of sessions, which are built when asked: test_net_delay, _window
    add_library(doa2_gekkonet STATIC ${GEKKO_SOURCES})
    add_library(test_net_gekkonet STATIC EXCLUDE_FROM_ALL ${GEKKO_SOURCES})
    foreach(lib doa2_gekkonet test_net_gekkonet)
        target_compile_features(${lib} PRIVATE cxx_std_20)
        target_include_directories(${lib} PUBLIC ${GEKKO}/include PRIVATE ${GEKKO}/include/private ${GEKKO}/thirdparty)
        # its packets go through port/net, not asio
        target_compile_definitions(${lib} PUBLIC GEKKONET_STATIC GEKKONET_NO_ASIO PRIVATE NDEBUG)
        target_compile_options(${lib} PRIVATE -O2 -w)
        if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU" AND CMAKE_CXX_COMPILER_VERSION VERSION_LESS 11)
            target_compile_options(${lib} PRIVATE -include ${PORT}/net/bit_cast.h)
        endif()
    endforeach()
    target_compile_options(doa2_gekkonet PRIVATE ${NET_SAN})
    target_compile_options(test_net_gekkonet PRIVATE -include ${PORT}/net/test_net_clock.h)
    foreach(test test_net_delay test_net_window)
        add_executable(${test} EXCLUDE_FROM_ALL ${PORT}/net/${test}.c)
        target_compile_options(${test} PRIVATE -O2 -Wall)
        target_link_libraries(${test} PRIVATE test_net_gekkonet)
    endforeach()
    # the game's id: the fight's code, and what under it could change a frame
    set(NET_ID_FILES)
    foreach(file ${ORIGINALS} ${HEADERS})
        string(APPEND NET_ID_FILES "${GAME}\t${file}\n")
    endforeach()
    file(GLOB NET_ID_PORT CONFIGURE_DEPENDS ${PORT}/data/*.tsv ${PORT}/data/*.h ${PORT}/naomi/*.c ${PORT}/nl/*.c ${PORT}/snd/*.c
         ${PORT}/net/state*.c ${PORT}/net/net_match_game.c ${PORT}/game/program.c)
    foreach(file ${NET_ID_PORT})
        string(APPEND NET_ID_FILES "${CMAKE_SOURCE_DIR}\t${file}\n")
    endforeach()
    file(WRITE ${GEN}/net_id.txt "${NET_ID_FILES}")
    add_custom_command(OUTPUT ${GEN}/net/game_id.h
        COMMAND ${CMAKE_COMMAND} -E make_directory ${GEN}/net
        COMMAND Python3::Interpreter ${PORT}/tools/net_id.py ${GEN}/net/game_id.h ${GEN}/net_id.txt FLOAT=${DOA2_FLOAT}
        DEPENDS ${ORIGINALS} ${HEADERS} ${NET_ID_PORT} ${PORT}/tools/net_id.py ${GEN}/net_id.txt)
    set(NET_SOURCES ${PORT}/net/net_play.c ${PORT}/net/net_list.c ${PORT}/net/net_sound.c ${PORT}/net/net_report.c ${PORT}/net/net_game.c ${PORT}/net/net_udp.c ${PORT}/net/net_code.c
        ${PORT}/net/net_relay.c ${PORT}/net/net_turn.c ${PORT}/net/lobby_relay.c ${PORT}/net/lobby_turn.c
        ${PORT}/ext/monocypher/monocypher.c)
    if(NOT CVS2_MISTER)
        list(APPEND NET_SOURCES ${PORT}/net/net_opts.c ${PORT}/net/net_stats.c ${PORT}/net/lobby.c ${PORT}/net/lobby_link.c
             ${PORT}/net/lobby_report.c ${PORT}/net/qr.c ${PORT}/sdl/lobby_view.c ${PORT}/sdl/netmenu_sdl.c ${PORT}/sdl/netplay.c ${PORT}/sdl/code_field.c)
    else()
        list(APPEND NET_SOURCES ${PORT}/mister/mister_net.c ${PORT}/mister/mister_pages.c ${PORT}/mister/mister_keys.c ${PORT}/mister/mister_osd.c ${PORT}/net/net_opts.c
             ${PORT}/net/net_stats.c ${PORT}/net/lobby.c ${PORT}/net/lobby_link.c ${PORT}/net/lobby_report.c ${PORT}/net/qr.c
             ${PORT}/sdl/lobby_view.c ${PORT}/sdl/menu_look.c ${PORT}/sdl/menu_words.c ${PORT}/sdl/front_art.c
             ${PORT}/sdl/page_look.c ${PORT}/sdl/code_field.c)
    endif()
    target_sources(doa2 PRIVATE ${GEN}/net/game_id.h ${NET_SOURCES})
    if(DOA2_NET_SAN)
        set_source_files_properties(${NET_SOURCES} PROPERTIES COMPILE_OPTIONS "${NET_SAN}")
        target_link_options(doa2 PRIVATE ${NET_SAN})
    endif()
    target_compile_definitions(doa2 PRIVATE DOA2_NETPLAY)
    target_include_directories(doa2 PRIVATE ${GEN}/net ${PORT}/ext/monocypher)
    target_link_libraries(doa2 PRIVATE doa2_gekkonet)
    if(WIN32)
        target_link_libraries(doa2 PRIVATE ws2_32 iphlpapi winhttp)
        # GekkoNet's C++ library in the program too, whole winpthread with it, as it comes after everything else and asks for
        # that: the program needs no DLL of MinGW's
        # but not its version details, which would stand in the place of doa2.rc's
        execute_process(COMMAND ${CMAKE_C_COMPILER} -print-file-name=libwinpthread.a OUTPUT_VARIABLE WINPTHREAD OUTPUT_STRIP_TRAILING_WHITESPACE)
        file(COPY ${WINPTHREAD} DESTINATION ${CMAKE_BINARY_DIR})
        execute_process(COMMAND ${CMAKE_AR} d ${CMAKE_BINARY_DIR}/libwinpthread.a version.o)
        target_link_options(doa2 PRIVATE -static-libstdc++
            "SHELL:-Wl,-Bstatic,--whole-archive ${CMAKE_BINARY_DIR}/libwinpthread.a -Wl,--no-whole-archive,-Bdynamic")
    endif()
    # the relay a host may go through, for a server of anyone's
    if(NOT CVS2_MISTER)
        add_executable(doa2-relay ${PORT}/relay/doa2_relay.c)
        target_include_directories(doa2-relay PRIVATE ${PORT}/net ${GEKKO}/include)
        target_compile_options(doa2-relay PRIVATE -O2 -Wall ${NET_SAN})
        target_link_options(doa2-relay PRIVATE ${NET_SAN})
        if(WIN32)
            target_link_libraries(doa2-relay PRIVATE ws2_32)
        endif()
    endif()
endif()

# ---- cmake --install BUILD --prefix FOLDER --strip: what a package has of the build. No doa2.cfg, which the game makes ----
if(NOT CVS2_MISTER)
    install(TARGETS doa2 RUNTIME DESTINATION .)
    get_target_property(SDL_REAL SDL3::SDL3 ALIASED_TARGET)
    if(NOT SDL_REAL)
        set(SDL_REAL SDL3::SDL3)
    endif()
    if(WIN32)
        install(FILES $<TARGET_FILE:${SDL_REAL}> DESTINATION .)
    else()
        install(FILES $<TARGET_FILE:${SDL_REAL}> DESTINATION . RENAME $<TARGET_SONAME_FILE_NAME:${SDL_REAL}>)
    endif()
    install(FILES ${PORT}/dist/PLAYING.md ${CMAKE_SOURCE_DIR}/NOTICE.md DESTINATION .)
endif()
