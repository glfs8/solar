#!/bin/bash
# Compila e instala o plugin e o script do Live
set -e
cd "$(dirname "$0")"
command -v cmake >/dev/null || { echo "Falta o CMake. Instale com: brew install cmake"; exit 1; }
xcode-select -p >/dev/null 2>&1 || { echo "Faltam as ferramentas da Apple. Rode: xcode-select --install"; exit 1; }
cmake -B build -DCMAKE_BUILD_TYPE=Release -DCOPIAR_PLUGIN=ON
cmake --build build --config Release --parallel
D="$HOME/Music/Ableton/User Library/Remote Scripts/Lunar"
mkdir -p "$D" && cp Live/Lunar/__init__.py "$D/"
echo "Pronto. Reabra o Ableton e escolha Lunar em Settings > Link, Tempo & MIDI > Control Surface."
