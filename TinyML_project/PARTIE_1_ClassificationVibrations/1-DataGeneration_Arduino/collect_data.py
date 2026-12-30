"""Collecte une vibration depuis la carte et l'enregistre dans un fichier CSV.

Exemple (depuis la racine du dépôt) :
    uv run python TinyML_project/PARTIE_1_ClassificationVibrations/1-DataGeneration_Arduino/collect_data.py repos 20

Le premier argument est le nom de la classe (l'étiquette), le second la durée en secondes.
Le fichier est écrit dans ../2-Training/dataset/ sous le nom <classe>_<NN>.csv.
Le script affiche un contrôle de qualité : nombre de mesures, fréquence, trous dans les données.
"""
import argparse
import statistics
import sys
import time
from pathlib import Path

import serial
from serial.tools import list_ports

DATASET = Path(__file__).resolve().parent.parent / "2-Training" / "dataset"
ENTETE = "t_us,ax_g,ay_g,az_g,gx_dps,gy_dps,gz_dps"


def trouver_port():
    """Retourne le port de la carte Arduino, s'il n'y en a qu'une."""
    ports = [p for p in list_ports.comports() if p.vid == 0x2341]   # 0x2341 = Arduino
    if len(ports) == 1:
        return ports[0].device
    sys.exit("Port introuvable ou plusieurs cartes : donnez le port avec --port COM7")


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("classe", help="nom de la classe, ex. repos")
    ap.add_argument("secondes", type=float, help="durée de l'enregistrement")
    ap.add_argument("--port", help="port série, ex. COM7 (par défaut : détecté)")
    args = ap.parse_args()

    port = args.port or trouver_port()
    DATASET.mkdir(parents=True, exist_ok=True)
    numero = 1
    while (DATASET / f"{args.classe}_{numero:02d}.csv").exists():
        numero += 1
    fichier = DATASET / f"{args.classe}_{numero:02d}.csv"

    try:
        ser = serial.Serial(port, 115200, timeout=1)
    except serial.SerialException as e:
        sys.exit(f"Impossible d'ouvrir {port} (moniteur série ouvert ?) : {e}")

    lignes, debut = [], None
    print(f"Enregistrement de '{args.classe}' pendant {args.secondes:.0f} s sur {port}...")
    try:
        while True:
            brut = ser.readline().decode("utf-8", "replace").strip()
            if not brut:
                if debut is not None and time.time() - debut > args.secondes + 3:
                    sys.exit("Plus de données reçues : la carte est-elle toujours branchée ?")
                continue
            if brut.startswith("#") or brut == ENTETE:
                if brut.startswith("# ERREUR"):
                    sys.exit(brut)
                continue
            champs = brut.split(",")
            if len(champs) != 7:
                continue                      # ligne coupée au démarrage : ignorée
            if debut is None:
                debut = time.time()
            lignes.append(champs)
            if time.time() - debut >= args.secondes:
                break
    finally:
        ser.close()

    fichier.write_text(ENTETE + "\n" + "\n".join(",".join(c) for c in lignes) + "\n", encoding="utf-8")

    # Contrôle de qualité
    t = [int(c[0]) for c in lignes]
    dt = [b - a for a, b in zip(t, t[1:])]
    med = statistics.median(dt)
    # Un échantillon perdu donne un intervalle d'environ 2 x médiane. Un intervalle de 1,3 à 1,7 x
    # médiane est une simple gigue de lecture (la carte lit l'IMU un peu en retard) : on ne le
    # compte pas comme un trou. Seuil retenu : 1,8 x médiane.
    trous = sum(d > 1.8 * med for d in dt)
    croissant = all(d > 0 for d in dt)
    print(f"{len(lignes)} mesures, fréquence moyenne {1e6 * len(dt) / (t[-1] - t[0]):.1f} Hz")
    print(f"intervalle médian {med / 1000:.2f} ms ; trous (> 1,8 x médiane) : {trous} ; temps croissant : {croissant}")
    print(f"enregistré : {fichier}")
    if trous or not croissant:
        print("ATTENTION : données irrégulières, refaites cet enregistrement.")


if __name__ == "__main__":
    main()
