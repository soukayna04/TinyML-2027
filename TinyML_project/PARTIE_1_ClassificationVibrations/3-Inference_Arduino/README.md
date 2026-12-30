# 3. Inférence sur la carte

`inference_vibrations.ino` charge le modèle TensorFlow Lite, vérifie son prétraitement contre Python, puis classe en continu
les vibrations mesurées par l'IMU et affiche le résultat sur le port série.

## Fichiers

| Fichier | Rôle | Écrit par |
|---|---|---|
| `inference_vibrations.ino` | sketch principal : initialisation, replay, direct, commandes série | à la main |
| `vib_features.h` | calcul des 3 descripteurs et règle de validité d'une fenêtre (C++ standard, sans Arduino) | à la main |
| `model_data.h` | le modèle `.tflite` sous forme de tableau d'octets, avec son SHA-256 | le notebook |
| `model_params.h` | moyenne, écart-type, noms de classes | le notebook |
| `golden.h` | 6 fenêtres de référence et valeurs attendues | le notebook |
| `tests/test_features.cpp` | test sur PC : `vib_features.h` doit redonner les valeurs de Python | à la main |

## Compiler et téléverser

Bibliothèques : `Arduino_TensorFlowLite`, `Arduino_LSM9DS1` (Rev2 : `Arduino_BMI270_BMM150`, avec `#define NANO_REV2`).

```sh
# depuis la racine du dépôt du cours (là où se trouve le dossier scripts/)
./TinyML_project/tools/sketch.sh compile TinyML_project/PARTIE_1_ClassificationVibrations/3-Inference_Arduino
./TinyML_project/tools/sketch.sh upload  TinyML_project/PARTIE_1_ClassificationVibrations/3-Inference_Arduino
```

Avec l'IDE Arduino : ouvrir `inference_vibrations.ino` (accepter de le ranger dans un dossier du même nom), carte « Arduino Nano 33 BLE ».

## Tester le calcul sur PC (sans carte)

```sh
cd TinyML_project/PARTIE_1_ClassificationVibrations/3-Inference_Arduino
g++ -std=c++17 -O2 -ffp-contract=off -I. tests/test_features.cpp -o /tmp/test_features && /tmp/test_features
```

Sortie attendue : 6 lignes `OK`, « écart relatif maximal C++ / Python » de l'ordre de 1e-6 (le calcul est fait en `float`), « règle de validité : 6 cas vérifiés »
et « TOUS LES TESTS OK ». Ce test a été exécuté avec g++ 13 sous Linux pour cette livraison.

## Utiliser

Ouvrir un moniteur série à 115200 bauds (ou le script Python décrit dans `../doc/documentation.md`). Au démarrage la carte affiche :

```
# firmware=inference_vibrations 1.0 board_revision=original imu=LSM9DS1
# model_sha256=<empreinte du modèle>
# model_bytes=1992 arena_size=4096 arena_used=768
REPLAY debut
...
REPLAY STATUT OK
LIVE debut (premiere classification apres 128 mesures, environ 1,2 s)
LIVE repos repos=1.00 choc=0.00 vibration_telephone=0.00 | rms=0.0008 crest=1.97 kurt=2.44 fs=<Hz> feat_us=... invoke_us=...
```

* `REPLAY STATUT OK` : les descripteurs et les sorties du réseau calculés par la carte sur les 6 fenêtres de référence
  sont ceux de Python. Si ce n'est pas le cas (`ECHEC`), ne pas se fier au direct.
* `LIVE <classe>` : classe la plus probable, suivie des trois probabilités et des descripteurs. `(incertain)` apparaît si la
  probabilité maximale est sous 0,6.
* `LIVE fenetre_invalide` : une mesure a été perdue dans la fenêtre ; elle n'est pas classée.
* Commandes envoyées à la carte : `R` rejoue les vecteurs de référence, `L` met le direct en pause ou le relance.

## Limites

* Le modèle ne connaît que trois classes. Toute autre vibration (voiture qui passe, marche, perceuse) sera rangée dans l'une
  d'elles, souvent avec une probabilité élevée : il n'y a pas de classe « inconnu ».
* À l'inférence, le sketch ne lit pas le gyroscope et affiche moins de champs : la cadence peut être un peu plus rapide qu'à la
  collecte (107 à 115 Hz ; la valeur `fs=` du direct donne la cadence réelle). Les descripteurs ne dépendent pas de la cadence ;
  seule la durée d'une fenêtre de 128 mesures change.
