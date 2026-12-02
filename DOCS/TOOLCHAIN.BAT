@echo off
rem Shared host tool paths. Edit this file once, not individual project scripts.
rem Copy to C:\Retro\DosBox-X\CDrive\TOOLS\TOOLCHAIN.BAT if not already present.
rem No tools are installed, moved, copied or downloaded by this script.
if not defined LLTOOLS set "LLTOOLS=C:\Retro\DosBox-X\CDrive\TOOLS"
if not defined TOOLROOT set "TOOLROOT=%LLTOOLS%"
if not defined WATCOM set "WATCOM=%TOOLROOT%\Owatcom"
if not defined OWBIN if exist "%WATCOM%\BINNT64\WCC.EXE" set "OWBIN=%WATCOM%\BINNT64"
if not defined OWBIN if exist "%WATCOM%\BINNT\WCC.EXE" set "OWBIN=%WATCOM%\BINNT"
if not defined JWASM_EXE if defined JWASM set "JWASM_EXE=%JWASM%"
if not defined JWASM_EXE if exist "%TOOLROOT%\HOST\JWASM.EXE" set "JWASM_EXE=%TOOLROOT%\HOST\JWASM.EXE"
if not defined JWASM_EXE if exist "%TOOLROOT%\JWASM.EXE" set "JWASM_EXE=%TOOLROOT%\JWASM.EXE"
if not defined JWASM_EXE for /f "delims=" %%J in ('where JWASM.EXE 2^>nul') do if not defined JWASM_EXE set "JWASM_EXE=%%J"
rem Migrate the previous configuration without passing executable paths as options.
if not defined UPX_EXE if defined UPX if exist "%UPX%" set "UPX_EXE=%UPX%"
if not defined UPX_EXE if exist "%TOOLROOT%\UPX.EXE" set "UPX_EXE=%TOOLROOT%\UPX.EXE"
rem Never set JWASM or UPX to an executable path; those names are option variables.
exit /b 0
