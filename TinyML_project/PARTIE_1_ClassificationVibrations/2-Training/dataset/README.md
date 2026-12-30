# Jeu de données

15 fichiers CSV enregistrés avec `1-DataGeneration_Arduino/collect_data.py`, sur une Nano 33 BLE Sense originale (LSM9DS1),
le 30 décembre 2026 (nuit). **Un fichier = une séance** ; le numéro `NN` du nom sert à séparer entraînement, validation et test.

Colonnes : `t_us` (µs depuis le démarrage de la carte), `ax_g, ay_g, az_g` (g), `gx_dps, gy_dps, gz_dps` (°/s).
Le gyroscope n'est pas utilisé dans la partie 1.

| Fichier | Durée | Remarque |
|---|---|---|
| `repos_01.csv` | 10 s | les deux premières mesures sont aberrantes (démarrage) ; ignorées par le notebook |
| `repos_02.csv` … `repos_05.csv` | 20 s | `repos_02` et `repos_04` ont été refaits parce que le premier enregistrement contenait des trous |
| `choc_01.csv` … `choc_05.csv` | 20 s | `choc_01`, `03`, `04`, `05` contiennent quelques intervalles anormaux (15 à 35 ms) ; les fenêtres concernées sont rejetées |
| `vibration_telephone_01.csv` … `05` | 20 s | `03` contient 2 intervalles anormaux |

Limites : une seule personne, une seule table, un seul téléphone Android (vibration d'alarme, qui alterne environ 0,5 s de
vibration et 0,5 s de pause), même carte, même nuit. Les fréquences d'échantillonnage réelles vont de 107 à 115 Hz.
