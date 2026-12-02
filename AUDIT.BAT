@echo off
setlocal EnableExtensions DisableDelayedExpansion
cd /d "%~dp0"
set "LL_AUDIT_ZIP=%CD%\OUTPUT.ZIP"
set "LL_AUDIT_DIR=%TEMP%\LL_AUDIT_%RANDOM%_%RANDOM%"
if exist "%LL_AUDIT_DIR%\." goto archivefail
md "%LL_AUDIT_DIR%" || goto archivefail
rem Never leave an earlier archive looking like this run's evidence.
if exist "%LL_AUDIT_ZIP%" del /q "%LL_AUDIT_ZIP%"
if exist "%LL_AUDIT_ZIP%" goto archivefail
>"%LL_AUDIT_DIR%\AUDIT.TXT" echo Lite Link 0.0.30 consolidated release candidate audit
>>"%LL_AUDIT_DIR%\AUDIT.TXT" echo Started: %DATE% %TIME%
>>"%LL_AUDIT_DIR%\AUDIT.TXT" echo Workspace: %CD%
>>"%LL_AUDIT_DIR%\AUDIT.TXT" echo LLWEB_VBE=%LLWEB_VBE%
if exist SOURCE\SHARED\LLVER.H copy /y SOURCE\SHARED\LLVER.H "%LL_AUDIT_DIR%\LLVER.TXT" >nul
rem Clear only generated diagnostic files so collected evidence is fresh.
for %%F in (LLD.MAP LLDNET.MAP LLDTEL.MAP LLDCHAT.MAP LLDWEB.MAP LLDWEBG.MAP LLW.MAP LL32.MAP LLSH32.MAP LLFS.MAP LLDBOOTE.MAP LLDBOOTW.LST LLDTERM.LST) do if exist "OUT\%%F" (
 del /q "OUT\%%F"
 if exist "OUT\%%F" goto archivefail
)
echo Building Lite Link; recording compiler output...
call "%~dp0MAKE.BAT" >"%LL_AUDIT_DIR%\BUILD.LOG" 2>&1
set "LL_AUDIT_RC=%ERRORLEVEL%"
rem Independent guard against the JWasm multiple-source false-success case.
findstr /i /r /c:"Error A[0-9]" "%LL_AUDIT_DIR%\BUILD.LOG" >nul
if not errorlevel 1 if "%LL_AUDIT_RC%"=="0" set "LL_AUDIT_RC=1"
type "%LL_AUDIT_DIR%\BUILD.LOG"
>>"%LL_AUDIT_DIR%\AUDIT.TXT" echo MAKE exit code: %LL_AUDIT_RC%
>>"%LL_AUDIT_DIR%\AUDIT.TXT" echo Finished: %DATE% %TIME%
rem SIZES only on success; maps/listings were cleared before this build.
if "%LL_AUDIT_RC%"=="0" if exist DIST\SIZES.TXT copy /y DIST\SIZES.TXT "%LL_AUDIT_DIR%\SIZES.TXT" >nul
for %%F in (LLD.MAP LLDNET.MAP LLDTEL.MAP LLDCHAT.MAP LLDWEB.MAP LLDWEBG.MAP LLW.MAP LL32.MAP LLSH32.MAP LLFS.MAP LLDBOOTE.MAP LLDBOOTW.LST LLDTERM.LST) do if exist "OUT\%%F" copy /y "OUT\%%F" "%LL_AUDIT_DIR%\%%F" >nul
:pack
powershell.exe -NoProfile -NonInteractive -Command "$ErrorActionPreference='Stop'; Compress-Archive -Path (Join-Path $env:LL_AUDIT_DIR '*') -DestinationPath $env:LL_AUDIT_ZIP -Force; if (-not (Test-Path -LiteralPath $env:LL_AUDIT_ZIP -PathType Leaf)) { exit 1 }" || goto archivefail
if not exist "%LL_AUDIT_ZIP%" goto archivefail
rd /s /q "%LL_AUDIT_DIR%"
echo Evidence: %LL_AUDIT_ZIP%
exit /b %LL_AUDIT_RC%
:archivefail
echo AUDIT: Could not create a fresh OUTPUT.ZIP.
echo Evidence staging directory: %LL_AUDIT_DIR%
exit /b 90
