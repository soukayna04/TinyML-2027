# Partie 1 : documentation détaillée

Ce document explique comment refaire l'expérience de zéro. Chaque étape donne la commande, le résultat attendu et
ce qu'il faut vérifier. Les commandes sont écrites pour Git Bash (Windows) ; sous macOS ou Linux, ce sont les mêmes dans un terminal.

## 1. Matériel et logiciels

| Élément | Version utilisée |
|---|---|
| Carte | Arduino Nano 33 BLE Sense **originale** (IMU LSM9DS1), câble USB-micro de données |
| Port série | COM7 (Windows) ; le script `collect_data.py` détecte la carte tout seul s'il n'y en a qu'une |
| Arduino CLI | 1.5.1 (installé par `./scripts/setup.sh` du dépôt du cours) |
| Cœur Arduino | `arduino:mbed_nano` 4.6.0 |
| Bibliothèques Arduino | `Arduino_LSM9DS1` 1.1.1 ; `Arduino_TensorFlowLite` 2.4.0-ALPHA ; (Rev2 : `Arduino_BMI270_BMM150` 1.2.4, non testée) |
| Python du cours | 3.12.16, TensorFlow 2.21.0 (environnement `uv` du dépôt du cours) |
| Exécution du notebook livré | exécuté sur le PC de l'étudiante avec l'environnement du cours (TensorFlow 2.21.0) ; voir `models/model_params.json` |
| Autre | un téléphone Android avec une alarme qui vibre (son coupé) |

Le modèle commis a été entraîné avec TensorFlow 2.21.0 (1992 octets, SHA-256 `db2aad25…c502`). Avec une autre version de TensorFlow, le notebook donne un modèle un peu différent (autre SHA-256) : c'est normal. Les fichiers
`model_data.h`, `model_params.h` et `golden.h` sont alors régénérés ensemble ; il faut recompiler le sketch.

Le dépôt du cours (dossier contenant `scripts/`, `src/`, `.arduino/`) doit avoir été préparé avec `./scripts/setup.sh`. Le dossier
`TinyML_project/` se place **à l'intérieur** de ce dépôt ou à côté de `scripts/`, car `tools/sketch.sh` appelle `scripts/compile.sh`.

## 2. Collecte des données (dossier `1-DataGeneration_Arduino`)

### 2.1 Compiler et téléverser `data_generation.ino`

```sh
./TinyML_project/tools/sketch.sh compile TinyML_project/PARTIE_1_ClassificationVibrations/1-DataGeneration_Arduino
./TinyML_project/tools/sketch.sh upload  TinyML_project/PARTIE_1_ClassificationVibrations/1-DataGeneration_Arduino
```

Résultat attendu à la compilation : une ligne « Le croquis utilise … octets » et une ligne « Les variables globales utilisent … octets »,
sans erreur. Mesuré : 94 592 octets de programme (9 %), 45 944 octets de mémoire dynamique (17 %).

![Compilation de data_generation](figures/10_compilation_data_generation.png)

Résultat attendu au téléversement : la barre de progression arrive à 100 %. Mesuré : 94 600 octets écrits, `COM7`.

![Téléversement de data_generation](figures/11_televersement_data_generation.png)

### 2.2 Enregistrer les 15 séances

Fermer tout moniteur série, carte à plat sur la table. Protocole complet : [`../1-DataGeneration_Arduino/README.md`](../1-DataGeneration_Arduino/README.md).

```sh
uv run python TinyML_project/PARTIE_1_ClassificationVibrations/1-DataGeneration_Arduino/collect_data.py repos 20
for i in 1 2 3 4 5; do uv run python .../collect_data.py choc 20; done            # en tapant sur la table
for i in 1 2 3 4 5; do uv run python .../collect_data.py vibration_telephone 20; done   # alarme du téléphone qui vibre
```

Contrôle : chaque enregistrement affiche environ 2000 à 2200 mesures, une fréquence de 107 à 115 Hz, `trous : 0` et « temps croissant : True ».

![Premier enregistrement : un avertissement](figures/12_collecte_repos_10s_avertissement.png)

*Premier essai : avertissement avec le seuil de 1,5 fois l'intervalle médian. L'analyse du fichier (6 intervalles de 13 à 14,5 ms, aucune
mesure perdue) a montré que le seuil comptait de la simple gigue ; il a été porté à 1,8 fois, valeur sous laquelle une vraie perte (2 fois) est
encore détectée.*

![Enregistrement de repos](figures/13_collecte_repos_20s.png)

![Enregistrements choc](figures/14_collecte_choc.png)

*Séances `choc` : 4 enregistrements sur 5 ont affiché « ATTENTION » (quelques intervalles de 15 à 35 ms). Les fichiers ont été gardés ; le notebook
rejette les fenêtres concernées et les compte (31 fenêtres rejetées sur 446).*

![Enregistrements vibration_telephone](figures/15_collecte_vibration_telephone.png)

## 3. Entraînement (dossier `2-Training`)

Ouvrir `2-Training/notebooks/training_vibrations.ipynb` avec Jupyter, puis *Run All*. Le notebook : charge les 15 fichiers, contrôle la
qualité, découpe en fenêtres de 128 mesures (pas de 64), calcule 3 descripteurs, sépare **par séance**, standardise sur l'entraînement,
compare à deux baselines, entraîne un réseau 3-8-3, l'évalue sur la séance 05, exporte le `.tflite`, vérifie le `.tflite` contre Keras et
écrit les fichiers pour la carte.

![Signaux par classe](figures/01_signaux_par_classe.png)

*La norme de l'accélération dynamique : `repos` est plat, `choc` donne des pics isolés, `vibration_telephone` alterne des bouffées d'environ 0,5 s et des pauses
(c'est le motif de l'alarme d'un téléphone Android).*

![Descripteurs](figures/02_descripteurs.png)

*Dans le plan (intensité, facteur de crête), `repos` est en bas à gauche, `choc` en haut, `vibration_telephone` en bas à droite. Les croix sont les fenêtres de test.
Les fenêtres de test de la vibration sont parmi les plus intenses : la séance 05 était un peu plus forte que les autres.*

![Courbes d'apprentissage](figures/03_apprentissage.png)

![Matrice de confusion](figures/04_matrice_confusion.png)

Résultats : voir [`../2-Training/README.md`](../2-Training/README.md). Le réseau classe correctement les 87 fenêtres de la séance de test, mais une règle
« centroïde le plus proche » fait presque aussi bien et la validation croisée par séance donne des moyennes très proches ; il ne faut donc pas présenter
le réseau comme meilleur qu'une règle simple.

## 4. Inférence sur la carte (dossier `3-Inference_Arduino`)

Voir [`../3-Inference_Arduino/README.md`](../3-Inference_Arduino/README.md) pour la compilation, le téléversement, la lecture de la sortie et les commandes `R` / `L`.

Principe : la carte lit l'accéléromètre, garde les 128 dernières mesures, vérifie qu'aucune n'a été perdue, calcule les mêmes 3 descripteurs que le notebook
(`vib_features.h`), les standardise avec la moyenne et l'écart-type de l'entraînement (`model_params.h`), exécute le réseau avec TensorFlow Lite for
Microcontrollers et affiche la classe. Avant de lire le capteur, elle rejoue 6 fenêtres de référence (`golden.h`) et compare ses résultats à ceux de Python.

Test du calcul sur PC, sans carte : voir le README du dossier (6 fenêtres : écart relatif maximal C++ / Python de 7e-7).

### 4.1 Premier essai : la carte perdait des mesures à cause de son propre calcul

Le rejeu des 6 vecteurs de référence a donné `REPLAY STATUT OK` du premier coup : mêmes descripteurs que Python, mêmes probabilités
(écart 0,000000), mêmes classes. En revanche, le direct (journal `logs/inference-repos-20261230-030605.txt`, carte immobile) a produit
**17 fenêtres invalides pour 20 classées**, et la colonne `feat_us` montrait environ **7000 µs** par calcul de descripteurs.

Cause : la première version de `vib_features.h` calculait en double précision ; le processeur de la carte n'a pas d'unité de calcul
en double, donc le calcul prenait 7 ms, presque une période d'échantillonnage (8,4 ms). Pendant ce temps, une mesure était manquée,
et la règle de validité (intervalle > 1,8 x médiane) rejetait à juste titre les deux fenêtres suivantes qui contenaient ce trou.
Ce n'est pas un défaut de la règle : elle a détecté un vrai défaut du sketch.

Correction : calcul en `float` (avec décalage par la première mesure pour garder la précision). Le test sur PC donne un écart relatif
maximal de 7e-7 avec Python, largement sous la tolérance de 1e-4 que la carte applique dans son rejeu.

### 4.2 Résultats en direct sur la carte (modèle 1992 octets, sketch corrigé)

Quatre journaux sont dans [`logs/`](logs/). Tous ont été faits avec `tools/serial_log.py` ; le script rejoue d'abord les vecteurs de référence puis
enregistre le direct. Dans chaque journal : `REPLAY STATUT OK` (6/6), `model_sha256` identique à celui du notebook, `arena_used=768` sur 4096 octets.

| Journal | Situation pendant le test | Décisions | Résultat | Fenêtres invalides |
|---|---|---|---|---|
| `inference-repos-20261230-030605.txt` | carte immobile, **avant correctif** | 20 | `repos` pour les 20 | **17** (calcul en double, 7 ms) |
| `inference-repos-20261230-034221.txt` | carte immobile | 37 | `repos` pour les 37 (la première à 0,97) | 0 |
| `inference-choc-20261230-034838.txt` | 3 décisions avant les coups, puis coups sur la table | 37 | pendant les coups : 33 `choc` sur 34, 1 `vibration_telephone` (0,66) | 0 |
| `inference-vibration_telephone-20261230-125706.txt` | téléphone qui vibre à 10 cm | 37 | `vibration_telephone` pour les 37 (0,98 à 1,00) | 0 |

Temps mesurés sur la carte : descripteurs environ 450 µs (maximum 528 µs), réseau environ 125 µs (maximum 154 µs) par fenêtre.

À lire avec prudence :
* Ces tests ont été faits par la même personne, sur la même table et avec le même téléphone que l'entraînement. Chaque journal ne dure que 20 s (37 décisions) ;
  c'est une démonstration, pas une mesure de précision.
* Pour `choc`, le décompte part de l'instant où le signal change (3 premières décisions : `repos`, avant les coups) ; c'est une lecture des journaux, la carte ne sait pas ce que
  fait l'utilisateur.
* Le test du téléphone a été fait avec la même alarme, le même réglage et la même position (10 cm de la carte) que les séances d'entraînement. L'intensité mesurée (rms entre 0,015 et 0,022 g)
  est dans la plage des fenêtres d'entraînement de cette classe. Comme une fenêtre (1,1 s) couvre environ un cycle vibration-pause de l'alarme, ce test ne permet pas de dire si le téléphone
  a fait des pauses ou non.
* Aucun test avec une vibration d'une 4ᵉ nature (marche, perceuse, main qui tient la carte) n'a été fait : le modèle n'a pas de classe « inconnu » et rangerait ces cas dans l'une des trois classes.

## 5. Limites à connaître

* Trois classes seulement et pas de classe « inconnu » : une autre vibration sera rangée dans l'une des trois.
* Un seul téléphone, une seule table, une seule personne, une seule nuit d'enregistrement.
* Les fréquences au-delà de 55 Hz ne sont pas observables (échantillonnage à environ 110 Hz) : la fréquence dominante n'est donc pas utilisée.
* Rev2 (BMI270) : prévue dans le code (`#define NANO_REV2`), non testée faute de carte.
