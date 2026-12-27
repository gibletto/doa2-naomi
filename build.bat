@echo off
setlocal
pushd "%~dp0"
rem Dead or Alive 2 (NAOMI, doa2m) - the program as the cart's loader lays it out at 0C020000,
rem build\doa2.bin (same steps as the Makefile). Set SHC to the bin folder of Hitachi SHC 5.1
rem Release 08, SHC_5_1R04 to Release 04's (Kamui2), SHC_5_0R31 to SHC 5.0 Release 31's (libnaomi, libam...), SHC_5_0R28 to Release 28's (libline, nllight)
rem and SDK_LIBS to the SDK's library folders (README.md), and run tools\setup.sh once (it
rem decrypts the program from roms\doa2m.7z).
if "%SHC%"=="" echo set SHC to the folder of SHC 5.1 Release 08& goto fail
if "%SDK_LIBS%"=="" echo set SDK_LIBS to the SDK library folders, separated by ;& goto fail
if not exist build\orig\main_m.bin echo build\orig\main_m.bin is missing: run tools\setup.sh& goto fail
if "%PYTHON%"=="" set PYTHON=python
set SHC_LIB=%SHC%
set SHC_TMP=build\tmp
rem Tecmo's compiler options
set COPTS=-cpu=sh4 -endian=little -fpu=single -round=zero -macsave=0 -pic=0 -optimize=1 -speed -string=const -goptimize -nestinline=2 -extra=a=400
set AOPTS=-cpu=sh4 -endian=little
set OBJ=build\obj
set SHA1=d40d11baf5f7bfcce6a02898612065b06faaee93
for %%d in (%OBJ% build\lib build\tmp) do if not exist %%d mkdir %%d

rem the modules of data that a tool writes from the program: the camera's clips, the storyboards, the lights, the pictures and the parts' meshes, in build\gen
%PYTHON% tools\camgen.py || goto fail
%PYTHON% tools\contegen.py || goto fail
%PYTHON% tools\hitgen.py || goto fail
%PYTHON% tools\yeargen.py || goto fail
%PYTHON% tools\partgen.py || goto fail

echo compiling
rem the objects doa2.sub links, from src or build\gen (Tecmo's), and those of the libraries, from
rem src\lib\LIBRARY (Sega's)
for /f "tokens=2" %%i in ('findstr /b /c:"input build\obj" doa2.sub') do call :obj %%~ni || goto fail
for /r src\lib %%s in (*.sub) do for /f "tokens=2" %%i in ('findstr /b /c:"add build\obj" "%%s"') do call :obj %%~ni || goto fail
del %OBJ%\shc.log %OBJ%\asm.log 2>nul

echo making the libraries
rem build\sdk\N has those of the Nth folder of SDK_LIBS that a library takes modules from; LBR makes each
rem library from src\lib\LIBRARY\LIBRARY.sub
set N=0
for %%d in ("%SDK_LIBS:;=" "%") do call :sdk "%%~d" || goto fail
for /d %%d in (src\lib\*) do for %%s in (%%d\*.sub) do call :lib %%s || goto fail

echo linking
"%SHC%\lnk.exe" -subcommand=doa2.sub >build\lnk.log || (findstr /b /c:"**" build\lnk.log & goto fail)
for %%f in (doa2 doa2_lnk tail) do if exist build\%%f.bin del build\%%f.bin
rem the program from 0C020000 to the end of its data
pushd build
"%SHC%\elf2bin.exe" -s 0C020000 doa2.abs doa2_lnk.bin >doa2.log 2>&1
popd

rem after its last section the cart's program has 0x78 bytes more, up to the loader's 16 blocks. No tool of
rem the SDK makes that fill, so whoever made the ROMs did: here it is tail.src's, which the link has at 0
"%SHC%\elf2bin.exe" -s 0 -e 78 build\doa2.abs build\tail.bin >build\tail.log 2>&1
copy /b build\doa2_lnk.bin+build\tail.bin build\doa2.bin >nul
call :check build\doa2.bin %SHA1% "the arcade's program, doa2m" || goto fail
popd
exit /b 0

:check
rem %1 is %3 if its SHA-1 is %2
certutil -hashfile %1 SHA1 | findstr /i /c:"%2" >nul || (echo %1 is not %~3& exit /b 1)
echo %1 is %~3: SHA-1 %2
exit /b 0

:obj
rem compile build\obj\%1.obj from src (Tecmo's C, or assembler) or src\lib\LIBRARY (Sega's)
if exist src\%1.c (call :tecmo src\%1.c & exit /b)
if exist build\gen\%1.c (call :tecmo build\gen\%1.c & exit /b)
if exist src\%1.src (
	"%SHC%\asmsh.exe" src\%1.src -object=%OBJ%\%1.obj %AOPTS% >%OBJ%\asm.log || (type %OBJ%\asm.log & exit /b 1)
	exit /b 0
)
for /d %%d in (src\lib\*) do (
	if exist %%d\%1.c (call :libc %%d %%d\%1.c & exit /b)
	if exist %%d\%1.src (
		"%SHC%\asmsh.exe" %%d\%1.src -object=%OBJ%\%1.obj %AOPTS% >%OBJ%\asm.log || (type %OBJ%\asm.log & exit /b 1)
		exit /b 0
	)
)
echo no source for %OBJ%\%1.obj
exit /b 1

:tecmo
rem compile %1, one of Tecmo's modules, with its own release (MODULE.shc) and options
rem (MODULE.options, SHC's subcommand file) if it has them, as tools/shc.py does; one with inline
rem assembler (plsway.c) is compiled to assembler source and assembled, as Sega's are below
set OPTS=%COPTS%
set MOD=%1
if exist %MOD:~0,-2%.options set OPTS=-subcommand=%MOD:~0,-2%.options
call :release src %1 || exit /b 1
findstr /c:"#pragma inline_asm" %1 >nul && goto tecmoasm
"%CC%\shc.exe" %1 %OPTS% -include=include,build\gen -object=%OBJ%\%~n1.obj >%OBJ%\shc.log 2>&1 || (type %OBJ%\shc.log & exit /b 1)
findstr /c:") : " %OBJ%\shc.log
set SHC_LIB=%SHC%
exit /b 0
:tecmoasm
"%CC%\shc.exe" %1 %OPTS% -code=asmcode -include=include,build\gen -object=build\tmp\%~n1.src >%OBJ%\shc.log 2>&1 || (type %OBJ%\shc.log & exit /b 1)
%PYTHON% tools\shortlines.py build\tmp\%~n1.src || exit /b 1
"%CC%\asmsh.exe" build\tmp\%~n1.src -object=%OBJ%\%~n1.obj %AOPTS% >%OBJ%\asm.log || (type %OBJ%\asm.log & exit /b 1)
del build\tmp\%~n1.src
set SHC_LIB=%SHC%
exit /b 0

:libc
rem compile %2, a module of the library in %1 (its options in %1\options, or the module's own in
rem MODULE.options); one with inline assembler, or whose options say -code=asmcode, is compiled to
rem assembler source and assembled, as Sega's makefiles did; the options file is SHC's subcommand
rem file, as SHC 5.0's command line is too short for them
set OPTS=%1\options
if exist %~dpn2.options set OPTS=%~dpn2.options
set ASMOPT=-code=asmcode
findstr /c:"-code=asmcode" %OPTS% >nul && set ASMOPT=
call :release %1 %2 || exit /b 1
if not defined ASMOPT goto libasm
findstr /c:"#pragma inline_asm" %2 >nul && goto libasm
"%CC%\shc.exe" %2 -subcommand=%OPTS% -include=%1,include,build\orig -object=%OBJ%\%~n2.obj >%OBJ%\shc.log 2>&1 || (type %OBJ%\shc.log & exit /b 1)
findstr /c:") : " %OBJ%\shc.log
set SHC_LIB=%SHC%
exit /b 0
:libasm
"%CC%\shc.exe" %2 -subcommand=%OPTS% %ASMOPT% -include=%1,include,build\orig -object=build\tmp\%~n2.src >%OBJ%\shc.log 2>&1 || (type %OBJ%\shc.log & exit /b 1)
%PYTHON% tools\shortlines.py build\tmp\%~n2.src || exit /b 1
"%CC%\asmsh.exe" build\tmp\%~n2.src -object=%OBJ%\%~n2.obj %AOPTS% >%OBJ%\asm.log || (type %OBJ%\asm.log & exit /b 1)
del build\tmp\%~n2.src
set SHC_LIB=%SHC%
exit /b 0

:release
rem the compiler for module %2 in folder %1 (a library's, or src): SHC unless its own file MODULE.shc or
rem the folder's file shc names the release that built it (5.1r04: the one in SHC_5_1R04), as
rem tools/shc.py does
set CC=%SHC%
set RELFILE=%1\shc
if exist %~dpn2.shc set RELFILE=%~dpn2.shc
if not exist %RELFILE% exit /b 0
set /p REL=<%RELFILE%
if not defined SHC_%REL:.=_% echo set SHC_%REL:.=_% to the folder of SHC %REL%& exit /b 1
call set CC=%%SHC_%REL:.=_%%%
set SHC_LIB=%CC%
exit /b 0

:sdk
rem copy the libraries that ours take modules from out of %1, the next folder of SDK_LIBS
set /a N+=1
if not exist build\sdk\%N% mkdir build\sdk\%N%
for /d %%d in (src\lib\*) do for %%s in (%%d\*.sub) do for /f "tokens=4,5 delims=\( " %%a in ('findstr /c:"add build\sdk" %%s') do (
	if "%%a"=="%N%" if not exist build\sdk\%N%\%%b copy /y "%~1\%%b" build\sdk\%N% >nul || exit /b 1
)
exit /b 0

:lib
rem make build\lib\%~n1.lib from LBR's subcommand file %1
if exist build\lib\%~n1.lib del build\lib\%~n1.lib
"%SHC%\lbr.exe" -subcommand=%1 >build\lib\%~n1.log 2>&1
findstr /b /c:"**" build\lib\%~n1.log && exit /b 1
if not exist build\lib\%~n1.lib exit /b 1
del build\lib\%~n1.log
exit /b 0

:fail
popd
exit /b 1
