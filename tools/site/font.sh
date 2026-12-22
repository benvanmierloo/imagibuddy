#!/bin/sh
# site/fonts/fredoka.woff2: the variable Fredoka (OFL, licence next to it), weights 400-700, only the characters
# Dutch and English need. Needs network and uv; the result is committed, so this rarely has to run.
set -e
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
TMP="$(mktemp -d)"
trap 'rm -r "$TMP"' EXIT
curl -fsSL -o "$TMP/in.ttf" "https://raw.githubusercontent.com/google/fonts/main/ofl/fredoka/Fredoka%5Bwdth%2Cwght%5D.ttf"
F="uvx --from fonttools[woff]"
$F fonttools varLib.instancer "$TMP/in.ttf" wdth=100 wght=400:700 -o "$TMP/cut.ttf" -q
$F pyftsubset "$TMP/cut.ttf" --flavor=woff2 --layout-features='*' --output-file="$ROOT/site/fonts/fredoka.woff2" \
  --unicodes="U+0020-007E,U+00A0-00FF,U+0152-0153,U+2013-2014,U+2018-201D,U+2026,U+20AC,U+2190-2193"
cp "$ROOT/assets/fonts/OFL.txt" "$ROOT/site/fonts/OFL.txt"
echo "wrote site/fonts/fredoka.woff2"
