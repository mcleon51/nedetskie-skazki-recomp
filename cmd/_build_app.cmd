@echo off
call "C:\Program Files (x86)\Microsoft Visual Studio\2019\BuildTools\Common7\Tools\VsDevCmd.bat" -arch=x64 >/dev/null
set "INCLUDE=C:\Program Files (x86)\Microsoft Visual Studio\2019\BuildTools\VC\Tools\MSVC\14.29.30133\include;C:\Program Files (x86)\Windows Kits\10\Include\10.0.26100.0\ucrt;C:\Program Files (x86)\Windows Kits\10\Include\10.0.26100.0\um;C:\Program Files (x86)\Windows Kits\10\Include\10.0.26100.0\shared;%INCLUDE%"
set "LIB=C:\Program Files (x86)\Microsoft Visual Studio\2019\BuildTools\VC\Tools\MSVC\14.29.30133\lib\x64;C:\Program Files (x86)\Windows Kits\10\Lib\10.0.26100.0\ucrt\x64;C:\Program Files (x86)\Windows Kits\10\Lib\10.0.26100.0\um\x64;%LIB%"
set "PATH=E:\Projects\recomp-kit-main\.venv\Scripts;C:\Program Files\LLVM\bin;C:\msys64\usr\bin;%PATH%"
pushd E:\Projects\recomp-kit-main
"E:\Projects\recomp-kit-main\.venv\Scripts\python.exe" tools\build.py --game-dir E:\Projects\Skazki-recomp --target app --jobs 3
set "RC=%errorlevel%"
popd
exit /b %RC%
