#!/bin/bash
# Uso: criar-pkg.sh <pasta Release dos artefatos> <saida.pkg>
set -euo pipefail
AQUI="$(cd "$(dirname "$0")" && pwd)"
T="$(mktemp -d)"
P="$T/raiz/Library/Audio/Plug-Ins"
S="$T/raiz/Music/Ableton/User Library/Remote Scripts"
mkdir -p "$P/VST3" "$P/Components" "$S/Solar"
ditto "$1/VST3/Solar.vst3" "$P/VST3/Solar.vst3"
ditto "$1/AU/Solar.component" "$P/Components/Solar.component"
cp "$AQUI/../Live/Solar/__init__.py" "$S/Solar/"

# Sem isto o macOS pode instalar por cima de outra copia (em Downloads, por exemplo)
# ou pular a instalacao quando a versao for a mesma.
pkgbuild --analyze --root "$T/raiz" "$T/c.plist"
i=0
while /usr/libexec/PlistBuddy -c "Print :$i" "$T/c.plist" >/dev/null 2>&1; do
    plutil -replace "$i.BundleIsRelocatable" -bool NO "$T/c.plist"
    plutil -replace "$i.BundleIsVersionChecked" -bool NO "$T/c.plist"
    i=$((i + 1))
done
test "$i" -ge 2

pkgbuild --root "$T/raiz" --component-plist "$T/c.plist" --install-location / \
    --identifier com.georgefaria.solar.pkg --version "${VERSAO:-0.1.0}" "$T/componente.pkg"
productbuild --distribution "$AQUI/distribution.xml" --package-path "$T" "$2"
