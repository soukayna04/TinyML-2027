import sys, time, pathlib, serial

PORT = sys.argv[1] if len(sys.argv) > 1 else "COM7"
sortie = pathlib.Path("results/tp03"); sortie.mkdir(parents=True, exist_ok=True)
fichier = sortie / ("replay-manuel-" + time.strftime("%Y%m%d-%H%M%S") + ".txt")

ser = None
for _ in range(20):
    try:
        ser = serial.Serial(PORT, 115200, timeout=0.5)
        break
    except serial.SerialException:
        time.sleep(0.5)
if ser is None:
    sys.exit("Port " + PORT + " introuvable ou occupé (ferme le moniteur série).")

time.sleep(2)
ser.reset_input_buffer()
ser.write(b"R\n")
lignes = []
fin = time.time() + 30
while time.time() < fin:
    brut = ser.readline()
    if not brut:
        continue
    ligne = brut.decode("utf-8", "replace").rstrip()
    print(ligne)
    lignes.append(ligne)
    if "REPLAY STATUT" in ligne:
        break
ser.close()
fichier.write_text("\n".join(lignes) + "\n", encoding="utf-8")
print("\nJournal enregistré :", fichier)
