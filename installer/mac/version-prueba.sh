#!/bin/bash
# Pasa los instaladores a "FLIPPER V2 PRUEBA": otro plugin, otros paquetes. Asi instalar o
# desinstalar la prueba nunca toca el FLIPPER de siempre. Solo se corre dentro de la compilacion.
set -e
cd "$(dirname "$0")"
for f in distribution.xml distribution-uninstall.xml scripts-*/* resources*/welcome.html; do
  perl -pi -e 's/FLIPPER\.(vst3|component)/FLIPPER V2 PRUEBA.$1/g; s/com\.viszeversza\.flipper\./com.viszeversza.flipperv2prueba./g' "$f"
done
perl -pi -e 's/FLIPPER(?=( VST3| Audio Unit|<\/b>|<\/h2>| —| \(VST3))/FLIPPER V2 PRUEBA/g' distribution.xml distribution-uninstall.xml resources*/welcome.html
perl -pi -e 's/Desinstalar FLIPPER(?! V2)/Desinstalar FLIPPER V2 PRUEBA/g' distribution-uninstall.xml resources-uninstall/welcome.html
if grep -rnE 'FLIPPER\.(vst3|component)|viszeversza\.flipper\.' . --include='*' --exclude=version-prueba.sh; then echo "quedo algo del FLIPPER original"; exit 1; fi
