#!/usr/bin/env bash
# Compile ou téléverse un sketch du dossier TinyML_project avec l'environnement Arduino du cours.
#
# L'Arduino CLI veut qu'un sketch soit dans un dossier du même nom que son fichier .ino.
# Dans TinyML_project, les .ino sont directement dans leur dossier numéroté (comme l'impose
# le sujet) : ce script en fait une copie temporaire bien nommée, puis appelle scripts/compile.sh
# ou scripts/upload.sh du dépôt du cours (dossier parent de TinyML_project).
#
#   ./TinyML_project/tools/sketch.sh compile TinyML_project/PARTIE_1_ClassificationVibrations/3-Inference_Arduino
#   ./TinyML_project/tools/sketch.sh upload  TinyML_project/PARTIE_1_ClassificationVibrations/3-Inference_Arduino
#   REV=rev2 ./TinyML_project/tools/sketch.sh compile <dossier>      # Nano 33 BLE Sense Rev2
#
# Avec l'IDE Arduino, ce script est inutile : ouvrez le .ino, acceptez de le placer dans un dossier.
set -euo pipefail
ACTION="${1:?usage: sketch.sh compile|upload <dossier_du_sketch> [port]}"
DIR="${2:?usage: sketch.sh compile|upload <dossier_du_sketch> [port]}"
shift 2
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"     # racine du dépôt du cours
[ -x "$ROOT/scripts/compile.sh" ] || { echo "ERREUR : $ROOT/scripts/compile.sh introuvable (dépôt du cours attendu au-dessus de TinyML_project)" >&2; exit 1; }
INO="$(ls "$DIR"/*.ino 2>/dev/null | head -n 1 || true)"
[ -n "$INO" ] || { echo "ERREUR : aucun fichier .ino dans $DIR" >&2; exit 1; }
NAME="$(basename "$INO" .ino)"
TMP="$ROOT/build/sketch_src/$NAME"
rm -rf "$TMP"; mkdir -p "$TMP"
cp "$DIR"/*.ino "$DIR"/*.h "$TMP"/ 2>/dev/null || cp "$DIR"/*.ino "$TMP"/
case "$ACTION" in
  compile) "$ROOT/scripts/compile.sh" "$TMP" "$@" ;;
  upload)  "$ROOT/scripts/upload.sh" "$TMP" "$@" ;;
  *) echo "Action inconnue : $ACTION (compile ou upload)" >&2; exit 2 ;;
esac
