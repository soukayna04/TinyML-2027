"""Lit ce que la carte affiche sur le port série, l'écrit à l'écran et dans un fichier journal.

Utilité : le moniteur série de l'IDE ou de l'Arduino CLI se ferme quand la carte redémarre ; ce script
réessaie d'ouvrir le port et garde tout. Il envoie la commande R au début (rejeu des vecteurs de référence)
puis enregistre le direct pendant la durée demandée.

Exemple (depuis la racine du dépôt du cours) :
    uv run python TinyML_project/tools/serial_log.py repos 20
    uv run python TinyML_project/tools/serial_log.py choc 20
Le journal est écrit dans PARTIE_1_ClassificationVibrations/doc/logs/inference-<étiquette>-<date>.txt.
L'étiquette (repos, choc, vibration_telephone...) est seulement un nom de fichier : elle indique ce que
vous faites PENDANT l'enregistrement ; le script ne la compare pas à la décision de la carte.
"""
import argparse
import sys
import time
from datetime import datetime
from pathlib import Path

import serial
from serial.tools import list_ports

LOGS = Path(__file__).resolve().parent.parent / "PARTIE_1_ClassificationVibrations" / "doc" / "logs"


def trouver_port():
    ports = [p for p in list_ports.comports() if p.vid == 0x2341]       # 0x2341 = Arduino
    if len(ports) == 1:
        return ports[0].device
    sys.exit("Port introuvable ou plusieurs cartes : donnez le port avec --port COM7")


def ouvrir(port, delai=20.0):
    fin = time.time() + delai
    while True:
        try:
            return serial.Serial(port, 115200, timeout=0.5)
        except serial.SerialException as e:
            if time.time() > fin:
                sys.exit(f"Impossible d'ouvrir {port} : {e}")
            time.sleep(0.5)


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("etiquette", help="ce que vous faites pendant l'enregistrement (nom de fichier)")
    ap.add_argument("secondes", type=float, help="durée de l'enregistrement du direct")
    ap.add_argument("--port", help="port série, ex. COM7 (par défaut : détecté)")
    ap.add_argument("--sans-replay", action="store_true", help="ne pas envoyer la commande R au début")
    args = ap.parse_args()

    port = args.port or trouver_port()
    LOGS.mkdir(parents=True, exist_ok=True)
    nom = LOGS / f"inference-{args.etiquette}-{datetime.now():%Y%m%d-%H%M%S}.txt"
    ser = ouvrir(port)
    if not args.sans_replay:
        ser.write(b"R")                                     # rejoue les vecteurs de référence
    lignes = []
    debut = None
    ouverture = time.time()
    print(f"Lecture de {port} (journal : {nom.name})")
    try:
        while True:
            brut = ser.readline().decode("utf-8", "replace").rstrip()
            if brut:
                print(brut)
                lignes.append(brut)
                if debut is None and brut.startswith("LIVE"):
                    debut = time.time()                     # la durée compte à partir du premier LIVE
            if debut is not None and time.time() - debut >= args.secondes:
                break
            if debut is None and time.time() - ouverture > 60:
                print("Aucune ligne LIVE reçue en 60 s : arrêt.")
                break
    except serial.SerialException as e:
        print(f"Connexion perdue : {e}")
    finally:
        ser.close()
        nom.write_text("\n".join(lignes) + "\n", encoding="utf-8")
    live = [l for l in lignes if l.startswith("LIVE ") and "fenetre_invalide" not in l and "debut" not in l and "pause" not in l and "reprise" not in l]
    invalides = sum("fenetre_invalide" in l for l in lignes)
    print(f"\n{len(live)} décisions, {invalides} fenêtres invalides. Journal : {nom}")
    statut = [l for l in lignes if l.startswith("REPLAY STATUT")]
    print(statut[-1] if statut else "Pas de ligne « REPLAY STATUT » reçue.")


if __name__ == "__main__":
    main()
