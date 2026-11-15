@echo off
call "C:\Program Files (x86)\Microsoft Visual Studio\2019\BuildTools\Common7\Tools\VsDevCmd.bat" -arch=x64 >nul
set "PATH=E:\Projects\recomp-kit-main\.venv\Scripts;C:\Program Files\LLVM\bin;C:\msys64\usr\bin;%PATH%"
pushd E:\Projects\recomp-kit-main
"E:\Projects\recomp-kit-main\.venv\Scripts\python.exe" tools\build.py --game-dir E:\Projects\Skazki-recomp --target app --jobs 3 --regenerate --allow-table-gaps "skazki bring-up" --allow-unmodelled "skazki bring-up"
set "RC=%errorlevel%"
popd
exit /b %RC%
