@echo off
setlocal
cd /d "%~dp0"
if not defined WATCOM goto tools
if not defined OWBIN if exist "%WATCOM%\BINNT64\WCC.EXE" set "OWBIN=%WATCOM%\BINNT64"
if not defined OWBIN set "OWBIN=%WATCOM%\BINNT"
if not defined GAS set "GAS=as.exe"
if not defined GLD set "GLD=ld.exe"
for %%T in (WCC WCC386 WASM WLINK WRC) do if not exist "%OWBIN%\%%T.EXE" goto tools
"%GAS%" --version >nul 2>&1 || goto tools
"%GLD%" --version >nul 2>&1 || goto tools
set "PATH=%OWBIN%;%PATH%"
if not exist OUT\. md OUT
for %%F in (LLD.EXE LLDCFG.EXE LLDTERM.COM LLFS.EXE LLW.EXE LL32.EXE LLDBOOTW.COM LLDBOOTE.EXE) do if exist OUT\%%F del /q OUT\%%F
set "INCLUDE=%WATCOM%\H"
echo Building DOS client...
"%OWBIN%\WASM.EXE" -q -0 -i=SOURCE\DOS -i=SOURCE\DOS\LL -i=SOURCE\DOS\DIAG -fo=OUT\LLDNET.OBJ SOURCE\DOS\LLDNET.ASM || goto fail
"%OWBIN%\WASM.EXE" -q -0 -fo=OUT\SYSTEM.OBJ SOURCE\DOS\SYSTEM.ASM || goto fail
"%OWBIN%\WASM.EXE" -q -0 -fo=OUT\OWNOTICE.OBJ SOURCE\DOS\OWNOTICE.ASM || goto fail
"%OWBIN%\WCC.EXE" -q -bt=dos -0 -ms -s -zl -os -dLITELINK -dLL_UI -dLLD_SHARED_RS -i=SOURCE\SHARED -fo=OUT\AGENT.OBJ SOURCE\DOS\AGENT.C || goto fail
"%OWBIN%\WCC.EXE" -q -bt=dos -0 -ms -s -zl -os -fo=OUT\LLD.OBJ SOURCE\DOS\LLD.C || goto fail
"%OWBIN%\WLINK.EXE" @SOURCE\BUILD\LLD.LNK || goto fail
echo Building DOS filesystem and configuration editor...
"%OWBIN%\WASM.EXE" -q -0 -i=SOURCE\DOS -i=SOURCE\DOS\LL -fo=OUT\FSSTART.OBJ SOURCE\DOS\FSSTART.ASM || goto fail
"%OWBIN%\WASM.EXE" -q -0 -fo=OUT\FSHOOK.OBJ SOURCE\DOS\FSHOOK.ASM || goto fail
"%OWBIN%\WASM.EXE" -q -0 -fo=OUT\FSEND.OBJ SOURCE\DOS\FSEND.ASM || goto fail
"%OWBIN%\WCC.EXE" -q -bt=dos -0 -ms -s -zl -os -i=SOURCE\SHARED -fo=OUT\LLFS.OBJ SOURCE\DOS\LLFS.C || goto fail
"%OWBIN%\WLINK.EXE" @SOURCE\BUILD\LLFS.LNK || goto fail
"%OWBIN%\WCC.EXE" -q -bt=dos -0 -ms -os -fo=OUT\LLDCFG.OBJ SOURCE\DOS\LLDCFG.C || goto fail
"%OWBIN%\WLINK.EXE" system dos option quiet libpath "%WATCOM%\lib286\dos" libpath "%WATCOM%\lib286" option stack=4096 name OUT\LLDCFG.EXE file OUT\LLDCFG.OBJ || goto fail
echo Building emergency loaders and terminal...
"%GAS%" --32 -o OUT\BOOTW.O SOURCE\DOS\BOOT\LLDBOOTW.S || goto fail
"%GLD%" -m elf_i386 -Ttext 0x100 --oformat binary -o OUT\LLDBOOTW.COM OUT\BOOTW.O || goto fail
"%GAS%" --32 -o OUT\TERM.O SOURCE\DOS\LLDTERM.S || goto fail
"%GLD%" -m elf_i386 -Ttext 0x100 --oformat binary -o OUT\LLDTERM.COM OUT\TERM.O || goto fail
"%OWBIN%\WASM.EXE" -q -0 -i=SOURCE\DOS -fo=OUT\BOOTNET.OBJ SOURCE\DOS\BOOT\BOOTNET.ASM || goto fail
"%OWBIN%\WCC.EXE" -q -bt=dos -0 -ms -s -zl -os -fo=OUT\LLDBOOTE.OBJ SOURCE\DOS\BOOT\LLDBOOTE.C || goto fail
"%OWBIN%\WLINK.EXE" @SOURCE\BUILD\LLDBOOTE.LNK || goto fail
if not defined UPX set "UPX=upx.exe"
"%UPX%" --version >nul 2>&1
if errorlevel 1 goto win16
if exist OUT\BOOTPACK.EXE del OUT\BOOTPACK.EXE
"%UPX%" --8086 --best --no-lzma -o OUT\BOOTPACK.EXE OUT\LLDBOOTE.EXE
if errorlevel 1 goto win16
"%UPX%" -t OUT\BOOTPACK.EXE || goto win16
for %%A in (OUT\BOOTPACK.EXE) do for %%B in (OUT\LLDBOOTE.EXE) do if %%~zA LSS %%~zB copy /y OUT\BOOTPACK.EXE OUT\LLDBOOTE.EXE >nul
:win16
echo Building Win16 client...
set "INCLUDE=%WATCOM%\H;%WATCOM%\H\WIN"
"%OWBIN%\WCC.EXE" -zq -0 -ms -bt=windows -s -os -zl -i=SOURCE\WIN16 -fo=OUT\CORE.OBJ SOURCE\WIN16\UTILCORE.C || goto fail
"%OWBIN%\WASM.EXE" -q -0 -fo=OUT\START.OBJ SOURCE\WIN16\START.ASM || goto fail
"%OWBIN%\WASM.EXE" -q -0 -i=SOURCE\DOS -fo=OUT\NET.OBJ SOURCE\WIN16\NET.ASM || goto fail
"%OWBIN%\WCC.EXE" -zq -0 -ms -bt=windows -s -os -zl -i=SOURCE\WIN16 -fo=OUT\LLW.OBJ SOURCE\WIN16\LLW.C || goto fail
"%OWBIN%\WLINK.EXE" @SOURCE\BUILD\LLW.LNK || goto fail
echo Building Win32 host...
set "INCLUDE=%WATCOM%\H;%WATCOM%\H\NT"
"%OWBIN%\WRC.EXE" -q -r -bt=nt -i=SOURCE\WIN32 -fo=OUT\LLSH32.RES SOURCE\WIN32\LLSH32.RC || goto fail
"%OWBIN%\WCC386.EXE" -q -bt=nt -3r -s -zl -dGUI -dLITELINK -dLEGACY_WIN32S -i=SOURCE\SHARED -i=SOURCE\WIN32 -fo=OUT\HOST.OBJ SOURCE\WIN32\HOST.C || goto fail
"%OWBIN%\WLINK.EXE" @SOURCE\BUILD\LL32.LNK || goto fail
for %%F in (LLD.EXE LLDCFG.EXE LLDTERM.COM LLFS.EXE LLW.EXE LL32.EXE LLDBOOTW.COM LLDBOOTE.EXE) do if not exist OUT\%%F goto fail
for %%D in (LLD LLW LL32 LL32\FILES LLFS BOOT\WIFI BOOT\ETH CONFIG) do if not exist DIST\%%D\. md DIST\%%D
for %%F in (LLD.EXE LLDCFG.EXE LLDTERM.COM) do copy /y OUT\%%F DIST\LLD\%%F >nul || goto fail
copy /y OUT\LLW.EXE DIST\LLW\LLW.EXE >nul || goto fail
copy /y OUT\LL32.EXE DIST\LL32\LL32.EXE >nul || goto fail
copy /y OUT\LLFS.EXE DIST\LLFS\LLFS.EXE >nul || goto fail
copy /y OUT\LLDBOOTW.COM DIST\BOOT\WIFI\LLDBOOTW.COM >nul || goto fail
copy /y OUT\LLDBOOTE.EXE DIST\BOOT\ETH\LLDBOOTE.EXE >nul || goto fail
if not exist DIST\LL32\LL.INI (
 copy CONFIG\HOST.INI DIST\LL32\LL.INI >nul || goto fail
)
for %%F in (RS2WIFI PICOMEM NE2000 3C509) do copy /y CONFIG\%%F.INI DIST\CONFIG\%%F.INI >nul || goto fail
copy /y README.TXT DIST\README.TXT >nul || goto fail
copy /y LICENSE DIST\LICENSE >nul || goto fail
if exist LICENSES\. (
 xcopy /e /i /y LICENSES DIST\LICENSES >nul || goto fail
)
> DIST\SIZES.TXT echo Executable sizes in bytes (local build)
for %%F in (LLD\LLD.EXE LLD\LLDCFG.EXE LLD\LLDTERM.COM LLFS\LLFS.EXE LLW\LLW.EXE LL32\LL32.EXE BOOT\WIFI\LLDBOOTW.COM BOOT\ETH\LLDBOOTE.EXE) do for %%A in (DIST\%%F) do echo %%~nxA %%~zA>> DIST\SIZES.TXT
echo Build complete: DIST
exit /b 0
:tools
echo Install Open Watcom and GNU binutils, then set WATCOM (see BUILD.TXT).
exit /b 2
:fail
echo Build failed. Review the command output.
exit /b 1
