#!/usr/bin/env bash
# Экспорт Ghidra-листингов для aux-DLL Skazki (SDL/SDL_ttf/ZLib/fmod/python15).
set -e
KIT=/e/Projects/recomp-kit-main
GH="C:\Users\Leon510\Desktop\Soft\ghidra_12.1.3_PUBLIC"
GAME=/e/Projects/Skazki-recomp
mkdir -p "$GAME/analysis/decompiled"
export PATH="/c/Program Files (x86)/Common Files/Oracle/Java/javapath:$PATH"
for dll in SDL SDL_ttf ZLib fmod python15; do
  echo "=== $dll ==="
  "$GH/support/analyzeHeadless.bat" "$GAME/analysis/ghidra" "${dll}" \
    -import "$GAME/original/${dll}.dll" -deleteProject \
    -scriptPath "$KIT/tools" -postScript ExportProgram.java "$GAME/analysis/decompiled" 2>&1 | grep -E "Export complete|ERROR|Analysis succeeded" | tail -3
done
echo ALL DONE
