@echo off
rem Build all DS2026 targets.
rem usage: tools\build.bat [exp1|exp2|exp3|exp4|selftest|all]
rem The script locates a C++17 compiler automatically: cl.exe on PATH, then
rem Visual Studio via vswhere, then common install paths, then g++ on PATH.
setlocal enabledelayedexpansion
set ROOT=%~dp0..
set TARGET=%~1
if "%TARGET%"=="" set TARGET=all

if not exist "%ROOT%\build" mkdir "%ROOT%\build"

call :detect_compiler
if errorlevel 1 exit /b 2

set FAILED=0
if /i "%TARGET%"=="all" (
    call :build selftest
    call :build exp1
    call :build exp2
    call :build exp3
    call :build exp4
    goto done
)
if /i "%TARGET%"=="selftest" (
    call :build selftest
    goto done
)
call :build %TARGET%

:done
if "%FAILED%"=="1" exit /b 1
echo [build] all requested targets succeeded
exit /b 0

:detect_compiler
set CXX=
where cl >nul 2>&1 && set CXX=cl
if defined CXX (
    echo [build] compiler: cl on PATH
    exit /b 0
)

set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if exist "!VSWHERE!" (
    for /f "usebackq delims=" %%I in (`"!VSWHERE!" -latest -products * -property installationPath`) do (
        if exist "%%I\Common7\Tools\VsDevCmd.bat" (
            call "%%I\Common7\Tools\VsDevCmd.bat" -arch=x64 -no_logo >nul 2>&1
            where cl >nul 2>&1 && set CXX=cl
        )
    )
)
if defined CXX (
    echo [build] compiler: cl via vswhere
    exit /b 0
)

for %%P in (
    "%ProgramFiles%\Microsoft Visual Studio\2022\Community"
    "%ProgramFiles%\Microsoft Visual Studio\2022\Professional"
    "%ProgramFiles%\Microsoft Visual Studio\2022\Enterprise"
    "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools"
) do (
    if exist "%%~P\Common7\Tools\VsDevCmd.bat" (
        call "%%~P\Common7\Tools\VsDevCmd.bat" -arch=x64 -no_logo >nul 2>&1
        where cl >nul 2>&1 && set CXX=cl
    )
)
if defined CXX (
    echo [build] compiler: cl at common install path
    exit /b 0
)

where g++ >nul 2>&1 && set CXX=g++
if defined CXX (
    echo [build] compiler: g++ on PATH
    exit /b 0
)

echo [build] No C++17 compiler found.
echo [build] Install Visual Studio 2022 with the "Desktop development with C++"
echo [build] workload, or put g++ on PATH, then run this script again.
exit /b 1

:build
set NAME=%~1
if /i "%NAME%"=="selftest" (
    set SRC=mystl\selftest.cpp
) else (
    set SRC=exp\%NAME%\main.cpp
)
if not exist "%ROOT%\%SRC%" (
    echo [build] %NAME% skipped, source missing: %SRC%
    exit /b 0
)
echo [build] %NAME%
if /i "%CXX%"=="g++" (
    g++ -std=c++17 -O2 -Wall -o "%ROOT%\build\%NAME%.exe" "%ROOT%\%SRC%"
) else (
    cl /nologo /EHsc /utf-8 /std:c++17 /O2 /W3 /D_CRT_SECURE_NO_WARNINGS /Fe:"%ROOT%\build\%NAME%.exe" /Fo:"%ROOT%\build\%NAME%.obj" "%ROOT%\%SRC%"
)
if errorlevel 1 (
    echo [build] %NAME% FAILED
    set FAILED=1
) else (
    echo [build] %NAME% OK
)
exit /b 0
