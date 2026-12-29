"""Direct sur la carte : python tp3_live.py GESTE [SECONDES] [PORT]"""
import sys, time, pathlib, collections, serial

GESTES = ("stationary", "periodic", "impact")
if len(sys.argv) < 2 or sys.argv[1] not in GESTES:
    sys.exit("Usage : python tp3_live.py stationary|periodic|impact [secondes] [port]")
geste = sys.argv[1]
duree = float(sys.argv[2]) if len(sys.argv) > 2 else 20.0
port = sys.argv[3] if len(sys.argv) > 3 else "COM7"

dossier = pathlib.Path("results/tp03"); dossier.mkdir(parents=True, exist_ok=True)
fichier = dossier / ("live-" + geste + "-" + time.strftime("%Y%m%d-%H%M%S") + ".txt")

ser = None
for _ in range(20):
    try:
        ser = serial.Serial(port, 115200, timeout=0.5)
        break
    except serial.SerialException:
        time.sleep(0.5)
if ser is None:
    sys.exit("Port " + port + " introuvable ou occupé (ferme le moniteur série).")

time.sleep(2)
ser.reset_input_buffer()
ser.write(b"L\n")
lignes = []
debut = None
while True:
    brut = ser.readline()
    ligne = brut.decode("utf-8", "replace").rstrip() if brut else ""
    if ligne:
        print(ligne)
        lignes.append(ligne)
    if debut is None:
        if "LIVE debut" in ligne:
            debut = time.time()
            print(">>> FAIT LE GESTE '" + geste + "' MAINTENANT (" + str(int(duree)) + " s) <<<")
        elif "LIVE fin" in ligne:      # le direct tournait déjà : on le relance
            ser.write(b"L\n")
        continue
    if time.time() - debut >= duree:
        break
ser.write(b"L\n")
time.sleep(0.5)
ser.close()

preds = []
feat, inv = [], []
for l in lignes:
    if l.startswith("LIVE ") and "=" in l:
        mots = l.split()
        preds.append(mots[1])
        for m in mots:
            if m.startswith("feat_us="): feat.append(int(m[8:]))
            if m.startswith("invoke_us="): inv.append(int(m[10:]))
bilan = ["# geste=" + geste + " secondes=" + str(duree) + " port=" + port]
if preds:
    bons = sum(p == geste for p in preds)
    bilan.append("décisions : " + str(len(preds)) + ", correctes : " + str(bons) +
                 " (" + format(bons / len(preds), ".2f") + ")")
    bilan.append("classes prédites : " + str(dict(collections.Counter(preds))))
    if feat:
        bilan.append("feat_us max " + str(max(feat)) + ", invoke_us max " + str(max(inv)))
else:
    bilan.append("aucune décision reçue")
print("\n" + "\n".join(bilan))
fichier.write_text("\n".join(lignes + bilan) + "\n", encoding="utf-8")
print("Journal enregistré :", fichier)
