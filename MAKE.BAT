@echo off
setlocal
cd /d "%~dp0"
rem Normal builds always collect evidence. Only AUDIT calls the internal build.
if /i not "%~1"=="/INTERNAL" goto check
rem Use the permanent machine-local tool configuration first, then portable defaults.
if not defined LLTOOLS set "LLTOOLS=C:\Retro\DosBox-X\CDrive\TOOLS"
if exist "%LLTOOLS%\TOOLCHAIN.BAT" (
 echo Toolchain: %LLTOOLS%\TOOLCHAIN.BAT
 call "%LLTOOLS%\TOOLCHAIN.BAT" || goto tools
)
call "%~dp0DOCS\TOOLCHAIN.BAT" || goto tools
rem JWasm and UPX interpret their namesake environment variables as options.
set "JWASM="
set "UPX="
if not defined WATCOM (
 echo WATCOM is not configured.
 goto tools
)
if not defined OWBIN (
 echo Cannot find BINNT64 or BINNT beneath "%WATCOM%".
 goto tools
)
for %%T in (WCC WCC386 WASM WLINK WRC) do if not exist "%OWBIN%\%%T.EXE" (
 echo Missing "%OWBIN%\%%T.EXE".
 goto tools
)
if not defined JWASM_EXE (
 echo JWASM.EXE not found in "%LLTOOLS%\HOST", "%LLTOOLS%" or PATH.
 goto tools
)
if not exist "%JWASM_EXE%" (
 echo Missing "%JWASM_EXE%".
 goto tools
)
if not exist "%WATCOM%\H\." (
 echo Missing Watcom headers under "%WATCOM%\H".
 goto tools
)
echo WATCOM=%WATCOM%
echo OWBIN=%OWBIN%
echo JWASM_EXE=%JWASM_EXE%
set "PATH=%OWBIN%;%PATH%"
if not exist OUT\. md OUT
for %%F in (LLD.EXE LLDNET.EXE LLDTEL.EXE LLDCHAT.EXE LLDWEB.EXE LLDWEBG.EXE LLDCFG.EXE LLDTERM.COM LLFS.EXE LLW.EXE LL32.EXE LLDBOOTW.COM LLDBOOTE.EXE LLDBOOTW.LST LLDTERM.LST LLDBOOTW.LOG LLDTERM.LOG) do (
 if exist "OUT\%%F" del /q "OUT\%%F"
 if exist "OUT\%%F" goto fail
)
for %%F in (LLDWEB LLDWEBG LLWEB LLHTTP WEBNET WEBASM) do (
 if exist "OUT\%%F.OBJ" del /q "OUT\%%F.OBJ"
 if exist "OUT\%%F.OBJ" goto fail
)
set "INCLUDE=%WATCOM%\H"
echo Building DOS client...
"%OWBIN%\WASM.EXE" -q -0 -i=SOURCE\DOS -i=SOURCE\DOS\LL -i=SOURCE\DOS\DIAG -fo=OUT\LLDSHELL.OBJ SOURCE\DOS\LLDSHELL.ASM || goto fail
"%OWBIN%\WASM.EXE" -q -0 -fo=OUT\SYSTEM.OBJ SOURCE\DOS\SYSTEM.ASM || goto fail
"%OWBIN%\WASM.EXE" -q -0 -fo=OUT\OWNOTICE.OBJ SOURCE\DOS\OWNOTICE.ASM || goto fail
"%OWBIN%\WCC.EXE" -q -bt=dos -0 -ms -s -zl -os -dLITELINK -dLL_UI -dLLD_SHARED_RS -i=SOURCE\SHARED -fo=OUT\AGENT.OBJ SOURCE\DOS\AGENT.C || goto fail
"%OWBIN%\WCC.EXE" -q -bt=dos -0 -ms -s -zl -os -fo=OUT\LLD.OBJ SOURCE\DOS\LLD.C || goto fail
"%OWBIN%\WLINK.EXE" @SOURCE\BUILD\LLD.LNK || goto fail
echo Building standalone DOS network utilities...
"%OWBIN%\WASM.EXE" -q -0 -i=SOURCE\DOS -i=SOURCE\DOS\LL -i=SOURCE\DOS\DIAG -fo=OUT\LLDNET.OBJ SOURCE\DOS\LLDNET.ASM || goto fail
"%OWBIN%\WCC.EXE" -q -bt=dos -0 -ms -s -zl -os -fo=OUT\LLNETCLI.OBJ SOURCE\DOS\LLNETCLI.C || goto fail
"%OWBIN%\WLINK.EXE" @SOURCE\BUILD\LLDNET.LNK || goto fail
echo Building DOS Telnet and Gopher...
"%OWBIN%\WASM.EXE" -q -0 -i=SOURCE\DOS -i=SOURCE\DOS\LL -fo=OUT\LLDTEL.OBJ SOURCE\DOS\LLDTEL.ASM || goto fail
"%OWBIN%\WCC.EXE" -q -bt=dos -0 -ms -s -zl -os -fo=OUT\LLTELCLI.OBJ SOURCE\DOS\LLTELCLI.C || goto fail
"%OWBIN%\WLINK.EXE" @SOURCE\BUILD\LLDTEL.LNK || goto fail
echo Building DOS IRC chat client...
"%OWBIN%\WASM.EXE" -q -0 -i=SOURCE\DOS -i=SOURCE\DOS\LL -fo=OUT\LLDCHAT.OBJ SOURCE\DOS\LLDCHAT.ASM || goto fail
"%OWBIN%\WCC.EXE" -q -bt=dos -0 -ms -s -zl -os -fo=OUT\LLCHATCLI.OBJ SOURCE\DOS\LLCHATCLI.C || goto fail
"%OWBIN%\WLINK.EXE" @SOURCE\BUILD\LLDCHAT.LNK || goto fail
echo Building DOS text and graphical web browsers...
"%OWBIN%\WCC.EXE" -q -bt=dos -0 -ms -os -fo=OUT\LLDWEB.OBJ SOURCE\DOS\LLDWEB.C || goto fail
set "WEBVBE="
if "%LLWEB_VBE%"=="1" set "WEBVBE=-dLW_VBE"
echo LLDWEBG optional VBE: %WEBVBE%
"%OWBIN%\WCC.EXE" -q -bt=dos -0 -ms -os -dLW_GUI %WEBVBE% -fo=OUT\LLDWEBG.OBJ SOURCE\DOS\LLDWEB.C || goto fail
for %%F in (LLWEB LLHTTP) do "%OWBIN%\WCC.EXE" -q -bt=dos -0 -ms -os -fo=OUT\%%F.OBJ SOURCE\SHARED\%%F.C || goto fail
if not exist SOURCE\DOS\LL\COMMON.C goto fail
if not exist SOURCE\DOS\NNETNE.INC goto fail
"%OWBIN%\WCC.EXE" -q -bt=dos -0 -ms -os -i=SOURCE\DOS -fo=OUT\WEBNET.OBJ SOURCE\DOS\WEBNET.C || goto fail
"%OWBIN%\WASM.EXE" -q -0 -i=SOURCE\DOS -i=SOURCE\DOS\LL -fo=OUT\WEBASM.OBJ SOURCE\DOS\WEBNET.ASM || goto fail
"%OWBIN%\WLINK.EXE" system dos option quiet option stack=8192 option map=OUT\LLDWEB.MAP libpath "%WATCOM%\lib286\dos" libpath "%WATCOM%\lib286" name OUT\LLDWEB.EXE file OUT\LLDWEB.OBJ,OUT\LLWEB.OBJ,OUT\LLHTTP.OBJ,OUT\WEBNET.OBJ,OUT\WEBASM.OBJ || goto fail
"%OWBIN%\WLINK.EXE" system dos option quiet option stack=8192 option map=OUT\LLDWEBG.MAP libpath "%WATCOM%\lib286\dos" libpath "%WATCOM%\lib286" name OUT\LLDWEBG.EXE file OUT\LLDWEBG.OBJ,OUT\LLWEB.OBJ,OUT\LLHTTP.OBJ,OUT\WEBNET.OBJ,OUT\WEBASM.OBJ || goto fail
echo Building DOS filesystem and configuration editor...
"%OWBIN%\WASM.EXE" -q -0 -i=SOURCE\DOS -i=SOURCE\DOS\LL -fo=OUT\FSSTART.OBJ SOURCE\DOS\FSSTART.ASM || goto fail
"%OWBIN%\WASM.EXE" -q -0 -fo=OUT\FSHOOK.OBJ SOURCE\DOS\FSHOOK.ASM || goto fail
"%OWBIN%\WASM.EXE" -q -0 -fo=OUT\FSEND.OBJ SOURCE\DOS\FSEND.ASM || goto fail
"%OWBIN%\WCC.EXE" -q -bt=dos -0 -ms -s -zl -os -i=SOURCE\SHARED -fo=OUT\LLFS.OBJ SOURCE\DOS\LLFS.C || goto fail
"%OWBIN%\WLINK.EXE" @SOURCE\BUILD\LLFS.LNK || goto fail
"%OWBIN%\WCC.EXE" -q -bt=dos -0 -ms -os -fo=OUT\LLDCFG.OBJ SOURCE\DOS\LLDCFG.C || goto fail
"%OWBIN%\WLINK.EXE" system dos option quiet libpath "%WATCOM%\lib286\dos" libpath "%WATCOM%\lib286" option stack=4096 name OUT\LLDCFG.EXE file OUT\LLDCFG.OBJ || goto fail
echo Building emergency loaders and terminal...
call :buildcom LLDBOOTW SOURCE\DOS\BOOT\LLDBOOTW.ASM 4096 || goto fail
call :buildcom LLDTERM SOURCE\DOS\LLDTERM.ASM 2048 || goto fail
"%OWBIN%\WASM.EXE" -q -0 -i=SOURCE\DOS -fo=OUT\BOOTNET.OBJ SOURCE\DOS\BOOT\BOOTNET.ASM || goto fail
"%OWBIN%\WCC.EXE" -q -bt=dos -0 -ms -s -zl -os -fo=OUT\LLDBOOTE.OBJ SOURCE\DOS\BOOT\LLDBOOTE.C || goto fail
"%OWBIN%\WLINK.EXE" @SOURCE\BUILD\LLDBOOTE.LNK || goto fail
if not defined UPX_EXE set "UPX_EXE=upx.exe"
"%UPX_EXE%" --version >nul 2>&1
if errorlevel 1 goto win16
if exist OUT\BOOTPACK.EXE del OUT\BOOTPACK.EXE
"%UPX_EXE%" --8086 --best --no-lzma -o OUT\BOOTPACK.EXE OUT\LLDBOOTE.EXE
if errorlevel 1 goto win16
"%UPX_EXE%" -t OUT\BOOTPACK.EXE || goto win16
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
for %%F in (LLD.EXE LLDNET.EXE LLDTEL.EXE LLDCHAT.EXE LLDWEB.EXE LLDWEBG.EXE LLDCFG.EXE LLDTERM.COM LLFS.EXE LLW.EXE LL32.EXE LLDBOOTW.COM LLDBOOTE.EXE) do if not exist OUT\%%F goto fail
for %%D in (LLD LLW LL32 LL32\FILES LLFS BOOT\WIFI BOOT\ETH CONFIG) do if not exist DIST\%%D\. md DIST\%%D
for %%F in (LLD.EXE LLDNET.EXE LLDTEL.EXE LLDCHAT.EXE LLDWEB.EXE LLDWEBG.EXE LLDCFG.EXE LLDTERM.COM) do copy /y OUT\%%F DIST\LLD\%%F >nul || goto fail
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
copy /y DOCS\DOS_COMMANDS.TXT DIST\DOS_COMMANDS.TXT >nul || goto fail
copy /y DOCS\USER_RELEASE_NOTES.TXT DIST\RELEASE_NOTES.TXT >nul || goto fail
copy /y LLINI.TXT DIST\LLINI.TXT >nul || goto fail
for %%F in (QUALIFICATION.TXT BUILD_AUDIT.TXT) do if exist DIST\%%F del /q DIST\%%F
copy /y LICENSE DIST\LICENSE >nul || goto fail
if exist LICENSES\. (
 xcopy /e /i /y LICENSES DIST\LICENSES >nul || goto fail
)
> DIST\SIZES.TXT echo Executable sizes in bytes (local build)
for %%F in (LLD\LLD.EXE LLD\LLDNET.EXE LLD\LLDTEL.EXE LLD\LLDCHAT.EXE LLD\LLDWEB.EXE LLD\LLDWEBG.EXE LLD\LLDCFG.EXE LLD\LLDTERM.COM LLFS\LLFS.EXE LLW\LLW.EXE LL32\LL32.EXE BOOT\WIFI\LLDBOOTW.COM BOOT\ETH\LLDBOOTE.EXE) do for %%A in (DIST\%%F) do echo %%~nxA %%~zA>> DIST\SIZES.TXT
echo Build complete: DIST
exit /b 0
:check
call "%~dp0AUDIT.BAT"
exit /b %ERRORLEVEL%
:tools
echo Build tools unavailable. Check the specific path reported above.
echo Use the existing static Watcom and JWasm tools; see BUILD.TXT.
exit /b 2
:fail
echo Build failed. Review the command output.
exit /b 1

:buildcom
rem Check the status, actual log and freshly written listing and binary.
"%JWASM_EXE%" -q -0 -bin -Fo=OUT\%1.COM -Fl=OUT\%1.LST "%2" >"OUT\%1.LOG" 2>&1
set "LL_ASM_RC=%ERRORLEVEL%"
type "OUT\%1.LOG"
if not "%LL_ASM_RC%"=="0" exit /b 1
findstr /i /r /c:"Error A[0-9]" "OUT\%1.LOG" >nul
if not errorlevel 1 exit /b 1
if not exist "OUT\%1.LST" exit /b 1
findstr /i /l /c:", 0 errors" "OUT\%1.LST" >nul || exit /b 1
if not exist "OUT\%1.COM" exit /b 1
for %%A in ("OUT\%1.COM") do (
 if %%~zA LEQ 0 exit /b 1
 if %%~zA GTR %3 (
  echo %1.COM exceeds the %3 byte size guard: %%~zA bytes.
  exit /b 1
 )
 echo %1.COM assembled: %%~zA bytes.
)
exit /b 0
