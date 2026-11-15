@echo off
setlocal
call "%~dp0_common.cmd"
title 01 - game setup (link + Ghidra export)
echo ============================================================================
echo  01. Validate Skazki.exe, link the installation, export Ghidra listings
echo      install:   %GAME_INSTALL%
echo      Ghidra:    %GHIDRA_HOME%
echo ============================================================================
echo.
if not exist "%PY%" (echo [ERROR] Run 00-setup-venv.cmd first. & pause & exit /b 1)
if not exist "%GAME_DIR%\game.toml" (echo [ERROR] Missing %GAME_DIR%\game.toml & pause & exit /b 1)
if not exist "%GAME_INSTALL%\Skazki.exe" (echo [ERROR] Skazki.exe not under %GAME_INSTALL% & pause & exit /b 1)

set "JAVA_ARG="
if defined JAVA_HOME ( set "JAVA_ARG=--java-home "%JAVA_HOME%"" ) else (
    for /f "usebackq delims=" %%j in (`where java 2^>nul`) do (
        set "JAVACMD=%%j"
        call set "JAVAHOME=%%JAVACMD:\bin\java.exe=%%"
    )
    if defined JAVAHOME if not "%JAVAHOME%"=="%JAVACMD%" set "JAVA_ARG=--java-home "%JAVAHOME%""
)
pushd "%KIT%"
"%PY%" tools\setup.py --game-dir "%GAME_DIR%" --install "%GAME_INSTALL%" --ghidra-home "%GHIDRA_HOME%" %JAVA_ARG% || (popd & goto :fail)
popd
echo.
echo Listings exported to %GAME_DIR%\analysis
pause
exit /b 0
:fail
echo [FAILED] See the messages above.
pause
exit /b 1
