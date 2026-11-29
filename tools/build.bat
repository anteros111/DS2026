@echo off
rem usage: tools\build.bat [exp1|exp2|exp3|exp4|selftest|all]
setlocal enabledelayedexpansion
set ROOT=%~dp0..
call "D:\vs2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 -no_logo >nul 2>&1

set TARGET=%1
if "%TARGET%"=="" set TARGET=all
if not exist "%ROOT%\build" mkdir "%ROOT%\build"

set FAILED=0
set FLAGS=/nologo /EHsc /utf-8 /std:c++17 /O2 /W3 /D_CRT_SECURE_NO_WARNINGS

if /i "%TARGET%"=="all" goto build_selftest
if /i "%TARGET%"=="selftest" goto build_selftest
goto build_exps

:build_selftest
echo [build] selftest
cl %FLAGS% /Fe:"%ROOT%\build\selftest.exe" /Fo:"%ROOT%\build\selftest.obj" "%ROOT%\mystl\selftest.cpp"
if errorlevel 1 (
    echo [build] selftest FAILED
    set FAILED=1
) else (
    echo [build] selftest OK
)
if /i "%TARGET%"=="selftest" goto done

:build_exps
for %%E in (exp1 exp2 exp3 exp4) do (
    set BUILD_THIS=0
    if "%TARGET%"=="all" set BUILD_THIS=1
    if "%TARGET%"=="%%E" set BUILD_THIS=1
    if "!BUILD_THIS!"=="1" (
        if exist "%ROOT%\exp\%%E\main.cpp" (
            echo [build] %%E
            cl %FLAGS% /Fe:"%ROOT%\build\%%E.exe" /Fo:"%ROOT%\build\%%E.obj" "%ROOT%\exp\%%E\main.cpp"
            if errorlevel 1 (
                echo [build] %%E FAILED
                set FAILED=1
            ) else (
                echo [build] %%E OK
            )
        )
    )
)

:done
if %FAILED%==1 exit /b 1
exit /b 0
