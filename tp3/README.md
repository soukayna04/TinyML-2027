# TP3 — Quantification INT8 et déploiement sur la Nano

Ce TP transforme le réseau 4-8-3 du TP2 en modèle INT8, vérifie que ses décisions restent les mêmes, puis le fait tourner sur la carte. Tout a été fait le 29 décembre 2026, sur Windows avec Git Bash, depuis `C:\TinyML2027-main`.

## Matériel et versions

| Élément | Valeur |
|---|---|
| Carte | Arduino Nano 33 BLE Sense **originale** (IMU LSM9DS1), port COM7 |
| Firmware | `infer_nano 0.1.0` |
| Modèle | `motion-v1`, 2 176 octets, SHA-256 `e52cc45ea6b82f2c5a16a7d89eb3c4e554bffcccb86daa75c0c9062ebe0e6c93` |
| Python / TensorFlow / NumPy | 3.12.16 / 2.21.0 / 2.5.5 |
| Arduino CLI / cœur | 1.5.1 / `arduino:mbed_nano` 4.6.0 |
| Bibliothèques Arduino | `Arduino_TensorFlowLite` 2.4.0-ALPHA (commit `7948b85e`), `Arduino_LSM9DS1` 1.1.1 |
| Compilateur C++ du test hôte | `g++` de TDM-GCC-64 (version non relevée) |
| Données | mes sessions s01 à s05 du TP1 ; entraînement sur s01 à s04, test sur s05 |

## Écarts par rapport à l'énoncé

Ma copie du dépôt est plus ancienne que celle du prof. Il lui manquait `quant_study.py` et `board.py` (commandes `quant_study`, `board replay` et `board live`) ainsi que le notebook du TP3. J'ai fait ceci :

- **`quant_study`** : j'ai copié le code à jour du prof (commit `31dc3b5`, 4 décembre 2026) dans un dossier à côté, `src/tinyml2027_new/`, sans toucher à mon code. Je l'ai lancé avec `PYTHONPATH=src` (étape 2). Ce dossier n'est pas dans mon dépôt GitHub.
- **Rejeu et direct** : j'ai utilisé deux petits scripts Python, `scripts_tp3/tp3_replay.py` et `scripts_tp3/tp3_live.py`, qui envoient `R` ou `L` à la carte par le port série et enregistrent ce qu'elle répond. Ils remplacent `board replay` et `board live`. Ils ne comparent pas l'empreinte du modèle à `release_manifest.json` : je l'ai comparée à la main (partie 5). Ils ne mettent pas à jour le manifeste, qui indique toujours `"acceptance_status": "non testé sur carte"` alors que le rejeu a bien été fait.
- **Test C++ hôte** : j'ai dû ajouter une option au test (partie 3).
- **Notebook** : ma copie n'avait pas le notebook. J'ai téléchargé le dossier à jour du prof, j'en ai fait une copie de travail séparée (`C:\TP3nb`, avec mes données du TP1 et mon modèle du TP2) et j'ai exécuté le notebook de bout en bout (partie 7 bis). Le notebook exécuté est dans `notebook/`. J'ai aussi répondu à ses questions de compréhension dans la partie 8.

## 1. Quantifier le modèle

```sh
cd /c/TinyML2027-main
TINYML_VERBOSE=1 uv run python -m tinyml2027.quantize_motion ; echo "code de sortie : $?"
```

Le premier lancement, sans `TINYML_VERBOSE=1`, n'a affiché que des avertissements TensorFlow (le script cache les messages de TensorFlow, erreurs comprises). Je l'ai relancé en mode détaillé.

![Premier lancement : seulement des avertissements](captures/tp3_01a_quantification_premier_lancement.png)

![Lancement détaillé : code de sortie 0](captures/tp3_01b_quantification_detaillee.png)

Résultats affichés (voir aussi `artifacts_motion/comparison.json`) :

| Mesure | Valeur |
|---|---|
| Taille du fichier | FP32 2 040 octets, INT8 2 176 octets |
| Opérateurs | `FULLY_CONNECTED` (×2), `SOFTMAX` |
| Entrée INT8 | échelle 0,0157515, zéro −23 |
| Sortie INT8 | échelle 0,00390625 (= 1/256), zéro −128 |
| Test s05 (50 fenêtres) | accuracy FP32 1,000 et INT8 1,000, accord des classes 1,000 |
| Écart max entre les scores | 0,0039 (un cran de sortie) |
| Entrées au bord de la plage INT8 | 7 |
| Fenêtres témoins (*golden vectors*) | 8, en-têtes du firmware écrits |

Le fichier INT8 est un peu **plus gros** que le FP32 (+6,7 %). Pour ce réseau de 67 paramètres, les autres éléments du fichier pèsent plus que l'économie faite sur les poids. Je n'ai pas mesuré le détail par poste.

## 2. Étude de la quantification sur sept réseaux

```sh
TINYML_VERBOSE=1 PYTHONPATH=src uv run python -m tinyml2027_new.quant_study ; echo "code de sortie : $?"
```

Le calcul a duré 561 s (environ 9 min) et s'est terminé avec le code 0. La session de test s05 est exclue avant la construction des plis. Chaque pli laisse une session s01 à s04 de côté. Il y a 190 fenêtres de validation par réseau. Fichiers : `results/tp03/quant_study_summary.csv`, `quant_study.csv` et `figures/quant_study.png`.

![Sept réseaux : taille et accuracy FP32 contre INT8](results/tp03/figures/quant_study.png)

| Réseau | Paramètres | FP32 (octets) | INT8 (octets) | INT8 / FP32 | Accuracy FP32 | Accuracy INT8 | Accord des classes |
| :-- | --: | --: | --: | --: | --: | --: | --: |
| 4-3 (logistique) | 15 | 1 360 | 1 520 | +11,8 % | 0,935 | 0,935 | 1,000 |
| 4-4-3 | 35 | 1 904 | 2 120 | +11,3 % | 0,929 | 0,929 | 1,000 |
| **4-8-3 (TP2)** | 67 | 2 040 | 2 176 | +6,7 % | 0,930 | 0,919 | 0,989 |
| 4-16-3 | 131 | 2 316 | 2 272 | −1,9 % | 0,925 | 0,920 | 0,995 |
| 4-32-3 | 259 | 2 832 | 2 456 | −13,3 % | 0,924 | 0,924 | 1,000 |
| 4-64-3 | 515 | 3 856 | 2 808 | −27,2 % | 0,929 | 0,929 | 1,000 |
| 4-16-16-3 | 403 | 3 868 | 3 160 | −18,3 % | 0,914 | 0,914 | 1,000 |

Les tailles sont celles du premier pli (s01 laissée de côté). Les accuracy et les accords sont des moyennes sur les quatre plis.

Ce que je lis dans ces résultats :

- Les tailles sont **identiques** à celles de l'énoncé. Les accuracy sont un peu plus hautes (0,91 à 0,94 contre 0,89 à 0,90), mais mes données et mon nombre de fenêtres (190) ne sont pas ceux de l'énoncé (204).
- La simulation NumPy donne exactement les mêmes codes de sortie que LiteRT, **0 LSB d'écart** pour les sept réseaux et les quatre plis.
- Sur 7 × 190 = 1 330 décisions, environ 3 changent de classe entre FP32 et INT8 : une dans le pli s02 et une dans le pli s03 pour le 4-8-3, une dans le pli s02 pour le 4-16-3 (déduit des accords de `quant_study.csv`). L'accord minimal est 0,989.
- Le fichier INT8 devient plus petit que le FP32 entre 8 et 16 neurones cachés. Avec 4 ou 8 neurones, il est plus gros.

## 3. Vérifier les caractéristiques en C++ sur l'ordinateur

```sh
uv run pytest tests/test_features_cpp.py -v
```

Premier essai : le test est **ignoré** car `Arduino_TensorFlowLite` n'était pas installée. Un test ignoré ne prouve rien.

![Test ignoré (1 skipped)](captures/tp3_02_test_cpp_ignore.png)

J'ai lancé `./scripts/setup.sh` (installation des bibliothèques Arduino, Python vérifié : TensorFlow 2.21.0).

```sh
./scripts/setup.sh
```

![Résultat de setup.sh](captures/tp3_03_setup.png)

Deuxième essai : le test a échoué à la compilation avec l'erreur `'M_PI' was not declared in this scope` (fichier `features.h`). Mon `g++` est celui de TDM-GCC. Avec l'option `-std=c++14` du test, il ne définit pas la constante π. J'ai ajouté `-D_USE_MATH_DEFINES` à la commande de compilation du test :

```sh
sed -i 's/"-ffp-contract=off",/"-ffp-contract=off", "-D_USE_MATH_DEFINES",/' tests/test_features_cpp.py
grep -n "D_USE_MATH_DEFINES" tests/test_features_cpp.py
uv run pytest tests/test_features_cpp.py -v
```

Résultat : **`1 passed`**. Seule cette ligne du test a changé, ni le firmware ni le calcul.

![Test C++ réussi](captures/tp3_04_test_cpp_reussi.png)

## 4. Compiler et téléverser

Carte débranchée pour la compilation, puis branchée pour le téléversement.

```sh
./scripts/compile.sh labs/03-embedded-inference/firmware/infer_nano
./scripts/upload.sh  labs/03-embedded-inference/firmware/infer_nano
```

![Compilation](captures/tp3_05_compilation.png)

- **Flash** (le programme) : 183 864 octets, soit 18 % des 983 040 octets disponibles.
- **RAM statique** : 61 792 octets, soit 23 % des 262 144 octets. Cela comprend l'*arena* de 4 096 octets.
- Les lignes `Precompiled library … not found` sont des avertissements : Arduino compile alors la bibliothèque.

![Téléversement sur COM7](captures/tp3_06_televersement.png)

Le téléversement a réussi du premier coup : 184 460 octets écrits, 100 %.

## 5. Rejeu des huit fenêtres témoins

Avec le moniteur série d'`arduino.sh`, la fenêtre s'est fermée dès que j'ai appuyé sur RESET (la carte se déconnecte du port USB quand elle redémarre). J'ai donc utilisé un petit script, `tp3_replay.py` (copie dans `scripts_tp3/`), créé à la racine du dépôt :

```sh
uv run python tp3_replay.py COM7
```

Il attend la carte, envoie `R` et enregistre les lignes reçues dans `results/tp03/`.

![Rejeu sur la carte](captures/tp3_07_rejeu.png)

Résultat (journal complet : `results/tp03/replay-manuel-20261229-125531.txt`) :

- `REPLAY RESUME n=8 ok=8` et `REPLAY STATUT OK`.
- Les huit fenêtres sont `OK`, avec **0 lsb** d'écart sur l'entrée comme sur la sortie, et la classe attendue.
- **Empreinte** : la carte annonce `model_sha256=e52cc45ea6b82f2c…`, et `artifacts_motion/release_manifest.json` contient `model_int8_sha256` = `e52cc45ea6b82f2c…` (je l'ai comparée à la main). Même modèle.
- **Mémoire de l'*arena*** : 788 octets utilisés sur 4 096.
- **Temps** : calcul des caractéristiques 667 µs au maximum, inférence 119 µs au maximum.

## 6. Classer les gestes en direct

Un essai de 20 s par geste, avec le script `tp3_live.py` (copie dans `scripts_tp3/`, créé à la racine du dépôt), carte branchée, moniteur fermé. Il envoie `L`, attend `LIVE debut`, affiche les décisions pendant 20 s, puis arrête le direct et compte les bonnes réponses. Les premières décisions arrivent après environ 2,2 s.

```sh
uv run python tp3_live.py stationary 20
uv run python tp3_live.py periodic 20
uv run python tp3_live.py impact 20
```

| Essai | Décisions | Correctes | Classes prédites | RMS observées (g) |
|---|--:|--:|---|---|
| stationary, essai 1 | 17 | 3 (0,18) | periodic 14, stationary 3 | 0,0012 à 0,0264 |
| stationary, essai 2 | 16 | 16 (1,00) | stationary 16 | 0,0005 |
| periodic | 15 | 14 (0,93) | periodic 14, impact 1 | 0,0018 à 0,0469 |
| impact | 15 | 15 (1,00) | impact 15 | 0,0082 à 0,0175 |
| geste absent de l'entraînement (mouvement lent de la carte à la main) | 17 | sans objet | periodic 17 | 0,04 à 0,30 |

Journaux : `results/tp03/live-*.txt`. Le journal du geste absent s'appelle `live-geste-absent-20261229-140007.txt` (le script y écrit « geste=stationary » car il demande un geste attendu, mais ce n'est pas ce geste). Les fenêtres refusées par le firmware (`fenetre_invalide`) ne comptent pas dans les décisions : 1 pour stationary (essai 2), 2 pour periodic, 2 pour impact.

![stationary, essai 1](captures/tp3_08_direct_stationary_essai1.png)

![stationary, essai 2](captures/tp3_09_direct_stationary_essai2.png)

![periodic](captures/tp3_10_direct_periodic.png)

![impact](captures/tp3_11_direct_impact.png)

![geste absent de l'entraînement](captures/tp3_12_direct_geste_absent.png)

**stationary, essai 1.** Presque tout a été classé `periodic`. Les RMS (0,004 à 0,026 g en général) sont 10 à 40 fois plus fortes que la médiane de repos du TP1 (0,00066 g). Pendant cet essai, j'ai bougé la table : la carte, posée dessus, a donc bougé aussi. Le modèle a répondu à un vrai mouvement et non à une erreur de calcul. Pour l'essai 2, je n'ai plus bougé la table ni la carte : la RMS est restée à 0,0005 g et les 16 décisions sont correctes. Je garde les deux essais, car la RMS permet de voir pourquoi le premier a échoué.

**periodic.** La seule erreur est la **première** décision (`impact`, crest 11,24, RMS 0,0018) : cette fenêtre contient le moment où j'ai lancé le glissement, soit une secousse brève. Les 14 autres sont `periodic`.

**impact.** 15 sur 15, avec des crest élevés (6,5 à 10,5) et des RMS de 0,008 à 0,018 g.

Ces essais sont courts (15 à 17 décisions par geste, une seule personne, une seule carte). Ils ne mesurent pas une accuracy fiable.

## 7. Ressources et version

| Mesure | Valeur |
|---|---|
| Flash | 183 864 octets (18 %) |
| RAM statique | 61 792 octets (23 %) |
| *Arena* utilisée | 788 / 4 096 octets |
| Calcul des caractéristiques | ≤ 667 µs (rejeu), ≤ 662 µs (direct) |
| Inférence | ≤ 119 µs (rejeu), ≤ 135 µs (direct) |
| Intervalle entre deux décisions | 128 mesures ≈ 1,08 s à 118,8 Hz |

Le calcul d'une fenêtre (environ 0,8 ms en tout) représente moins de 0,1 % de l'intervalle entre deux décisions. L'identité du modèle est confirmée par l'empreinte SHA-256 (partie 5).

## 7 bis. Notebook exécuté

```sh
mkdir /c/TP3nb
cp -r "/c/Users/ing/Downloads/TinyML2027-main (1)/TinyML2027-main/." /c/TP3nb/
cp -r /c/TinyML2027-main/data /c/TP3nb/data
mkdir -p /c/TP3nb/artifacts /c/TP3nb/results
cp -r /c/TinyML2027-main/artifacts/motion /c/TP3nb/artifacts/motion
cp -r /c/TinyML2027-main/results/tp01 /c/TP3nb/results/tp01
cp -r /c/TinyML2027-main/.arduino /c/TP3nb/.arduino
cd /c/TP3nb
./scripts/setup.sh
uv run jupyter lab labs/03-embedded-inference/notebooks/tp03-quantification-deploiement.ipynb
```

La première installation de `setup.sh` est restée bloquée plus de 20 minutes à « Configuration de la plateforme » (installation du cœur Arduino). Je l'ai arrêtée et j'ai copié le dossier `.arduino` de mon premier dossier, où le cœur était déjà installé. L'installation a alors fini en quelques minutes. `setup.sh` a aussi installé le compilateur `w64devkit` (GCC 16.2.0), que le test C++ du dossier à jour utilise à la place de TDM-GCC.

Dans le notebook, j'ai gardé `CARTE = False` (mes essais sur la carte étaient déjà faits) et j'ai utilisé **Run → Restart Kernel and Run All Cells**. Résultat : les 38 cellules de code ont été exécutées, **sans aucune erreur**. Les cellules qui demandent la carte affichent « étape ignorée : pas de carte » : elles ne produisent aucun résultat sur carte, et mes résultats sur carte sont ceux des parties 5 et 6.

Comparaison avec mes résultats précédents :

| Contrôle | Notebook | Mes résultats précédents |
|---|---|---|
| `quant_study_summary.csv` | identique octet pour octet | partie 2 |
| `comparison.json` | identique | partie 1 |
| Empreinte du modèle INT8 | `e52cc45ea6b82f2c…` | `e52cc45ea6b82f2c…` (carte et manifeste) |
| Accuracy FP32 / INT8 sur s05 | 1,000 / 1,000, accord 100 % sur 50 fenêtres | idem |
| Entrées au bord de la plage INT8 | 7 | 7 |
| Simulation entière à la main contre LiteRT | 0 LSB sur les 50 fenêtres | |
| Erreur relative C++ / Python | 5,3e-07 (tolérance 1e-4) | |
| Test C++ | `1 passed` | `1 passed` |

Une seule différence : le nom du modèle écrit dans les fichiers générés. Le notebook (code à jour) écrit `model_version = "motion-local"`, alors que mon premier lancement (ancien code) avait écrit `motion-v1`, nom que la carte annonce. L'empreinte est la même : c'est le même modèle avec un autre nom, ce que l'énoncé rappelle (le nom ne suffit pas à identifier un modèle).

## 8. Réponses aux questions de compréhension du notebook

J'ai relevé les questions de compréhension du notebook et j'y réponds avec mes résultats. Je les ai numérotées dans l'ordre, par partie (A à G).

**A1. Où sont stockés le modèle et les activations pendant l'inférence ?** Le modèle (`model_data.h`, 2 176 octets) est une constante compilée dans le programme : il est en Flash. Les activations (résultats intermédiaires) sont dans l'*arena*, un tampon de 4 096 octets en RAM statique, dont 788 octets sont utilisés.

**A2. Quantifier et déquantifier 0,0093 (échelle 0,0187, zéro −57). Y a-t-il saturation ?** 0,0093 / 0,0187 − 57 = −56,503, qui s'arrondit à −57. Le code vaut −57 et se décode en 0, soit une erreur de −0,0093 (presque un demi-cran, 0,00935). Il n'y a **pas** de saturation : −57 est dans [−128 ; 127].

**A3. Échelle et zéro pour la plage [−0,5 ; 2,05].** Échelle = (2,05 − (−0,5)) / 255 = 0,01. Zéro = −128 − (−0,5 / 0,01) = −78.

**A4. Pourquoi la bibliothèque et la configuration du convertisseur doivent-elles correspondre ?** Le convertisseur fabrique un modèle avec certains opérateurs et un certain codage INT8 (ici par tenseur). Le firmware doit utiliser une bibliothèque TensorFlow Lite Micro qui comprend ces opérateurs et ce codage, sinon le chargement ou le calcul échoue ou donne autre chose. `setup.sh` installe une version précise de la bibliothèque (commit `7948b85e`).

**A5. Combien de paramètres et de multiplications-accumulations ?** Paramètres : 4×8 + 8 pour la première couche, 8×3 + 3 pour la seconde, soit 40 + 27 = **67**. Multiplications-accumulations par fenêtre : 4×8 + 8×3 = **56** (les biais ne sont pas des multiplications).

**B1. Même neurone avec un biais de −0,75 (FP32).** 0,625 − 0,75 = −0,125. ReLU donne max(0 ; −0,125) = **0**.

**B2. Même neurone en INT8 avec un biais de −0,75.** Le code du biais est −0,75 / 0,0625 = −12. L'accumulateur vaut 2 + 8 − 12 = −2. Après remise à l'échelle (facteur 0,5) : −1, puis +5 : 4. ReLU borne par le bas au zéro de sortie, 5. Le code est **5**, qui se décode en 0, comme en FP32.

**B3. Quatre codes d'entrée identiques mais des sorties qui divergent : quel tableau comparer d'abord ?** Les **accumulateurs de la couche cachée** (`acc1`), le premier résultat calculé après les entrées. Si eux concordent, on regarde ensuite les codes cachés après ReLU, puis les logits.

**C1. Combien de fenêtres les deux modèles classent-ils mal ensemble ?** Aucune. Sur les 50 fenêtres de s05, FP32 et INT8 ont une accuracy de 1,000 et un accord de 1,000.

**C2. De combien le fichier FP32 dépasse-t-il le budget de ses paramètres ?** Les 67 paramètres en FP32 occupent 67 × 4 = 268 octets. Le fichier fait 2 040 octets, soit **1 772 octets** de plus (structure du fichier, noms, métadonnées ; je n'ai pas mesuré le détail).

**C3. Pourquoi le nombre de codes extrêmes ne suffit-il pas à compter les écrêtages ?** Un code −128 ou 127 peut venir d'un arrondi valide (la valeur tombe sur le dernier cran) ou d'un vrai écrêtage (la valeur est au-delà et son amplitude est perdue). Pour mon test s05, j'ai recalculé les 200 entrées (50 fenêtres × 4 caractéristiques) avec ma standardisation et l'échelle 0,0157515 / zéro −23. La plage représentable est [−1,654 ; 2,363]. Il y a **7 codes extrêmes**, dont **4 vrais écrêtages** :

- 3 valeurs de `log10(rms)` de fenêtres stationary (−1,667, −1,668 et −1,675 : en dessous de −1,654) ;
- 1 valeur de `crest_factor` d'une fenêtre impact (+2,398 : au-dessus de 2,363) ;
- 3 autres valeurs de `log10(rms)` (stationary, entre −1,648 et −1,655) tombent exactement sur −128 par arrondi, sans être écrêtées.

Les fenêtres stationary de s05 sont donc un peu plus silencieuses que celles de l'entraînement. Les classes sont restées correctes.

**C4. Pourquoi exclure s05 des plis, même pour étudier une différence de taille ?** Pour que s05 reste un test indépendant. Si elle servait à comparer ou choisir des réseaux, elle ne serait plus indépendante du choix, et l'accuracy du test serait trop optimiste.

**D1. Le rejeu peut-il réussir pour une fenêtre témoin que LiteRT a mal classée ?** Oui. La classe attendue du rejeu est celle calculée par LiteRT, pas l'étiquette du geste. Le rejeu vérifie que la carte calcule comme LiteRT, pas que la décision est juste. Dans mon cas les huit fenêtres sont aussi correctes.

**D2. Pourquoi compléter la vérification de l'empreinte par un rejeu ?** L'empreinte prouve que le **fichier du modèle** est le bon. Elle ne vérifie pas la moyenne et l'écart-type de la standardisation, l'échelle d'entrée ni le calcul des caractéristiques du firmware. Le rejeu teste toute la chaîne sur huit entrées.

**D3. Pourquoi la fenêtre constante demande-t-elle un traitement distinct ?** Son RMS vaut 0. L'erreur relative divise par la valeur de référence, qui est nulle : elle n'a pas de sens. On vérifie à la place que Python et C++ renvoient 0 tous les deux.

**E1. Où le firmware refuse-t-il des intervalles irréguliers en direct ?** Dans `snapshot_window` (`infer_nano.ino`). Il refuse la fenêtre si deux temps ne sont pas croissants ou si un intervalle dépasse 1,5 fois la médiane (`kGapFactor`). Il écrit alors `LIVE fenetre_invalide`, ce que j'ai vu dans mes essais.

**E2. Que risque une arena de 512 octets alors que le build en utilise 788 ?** Je ne l'ai pas testé. Je pense que l'allocation des tenseurs échouerait et que la carte afficherait une erreur à l'initialisation, sans faire d'inférence.

**E3. Quelle bibliothèque vérifier si l'en-tête annonce BMI270 sur une carte V1 ?** Vérifier que le firmware a été compilé pour la bonne révision (sans `REV=rev2` ni `NANO_REV2`) et qu'il utilise `Arduino_LSM9DS1`, la bibliothèque de la carte originale. Mon en-tête annonce bien `imu=LSM9DS1`.

**E4. Que vérifier si tous les écarts sont nuls mais que le SHA-256 diffère ?** Que la carte exécute bien le modèle de `quantize_motion` : un autre modèle peut donner les mêmes résultats sur huit fenêtres. Il faut recompiler et téléverser, puis comparer à nouveau l'empreinte. Chez moi, elle est identique.

**F1. Avec un pas de 64, quel recouvrement et quel intervalle entre décisions ?** Fenêtre de 256 mesures, pas de 64 : recouvrement de 192 mesures, soit 75 %. Intervalle de 64 / 118,8 ≈ 0,54 s (contre 1,08 s avec le pas de 128).

**F2. Essayer un geste absent de l'entraînement : quelle classe et quel score ? Pourquoi le seuil de 0,6 ne suffit-il pas ?** J'ai pris la carte à la main et je l'ai bougée lentement pendant 20 s, un geste que le modèle n'a jamais vu. Les 17 décisions sont toutes `periodic` avec un score de **1,00**, et aucune n'est marquée `(incertain)`. Les RMS vont de 0,04 à 0,30 g, et la fréquence dominante est de 0,93 Hz à chaque fois. Dans mes enregistrements du TP1, la RMS maximale d'une fenêtre est de 0,138 g : 10 des 17 décisions dépassent cette valeur. Le modèle n'a pas de classe « inconnu » : il choisit parmi les trois celle qui convient le mieux, ici `periodic`, le geste le plus énergétique des trois. Le seuil de 0,6 ne suffit pas parce que le score est la sortie du softmax. Il compare les trois classes entre elles, il ne dit pas si la fenêtre ressemble aux données d'entraînement. Loin des données connues, le réseau peut quand même donner 1,00. Un score élevé ne garantit donc pas que la réponse est juste.

**F3. Quel pourcentage de 1,1 s représente 130 µs ?** 0,00013 / 1,1 ≈ 0,012 %.

**G1. Quels fichiers permettent de reproduire et vérifier le résultat ?** `artifacts_motion/comparison.json` et `release_manifest.json` (tailles, scores, empreintes), `results/tp03/quant_study_summary.csv` et `quant_study.csv`, le journal de rejeu `replay-manuel-20261229-125531.txt`, les quatre journaux `live-*.txt`, les captures `captures/`, et les scripts `scripts_tp3/`. Le modèle lui-même est `artifacts/motion/model_int8.tflite` sur mon ordinateur (non versionné ici).

## 9. Contenu du dossier

```text
tp3/
├── README.md
├── artifacts_motion/        comparison.json, release_manifest.json
├── captures/                captures d'écran (tp3_01 à tp3_12)
├── results/tp03/            quant_study*.csv, figures/, replay-manuel-*.txt, live-*.txt
├── notebook/                tp03-quantification-deploiement.ipynb (exécuté, CARTE = False)
└── scripts_tp3/             tp3_replay.py, tp3_live.py
```

## 10. Limites

- Une seule carte (originale), une seule personne, des essais en direct courts : 15 à 17 décisions par geste.
- La Rev2 (BMI270) n'a pas été testée, je n'ai pas cette carte.
- Le rejeu couvre huit entrées. Je n'ai pas mesuré de vitesse FP32 contre INT8 sur la carte.
- Le manifeste dit toujours « non testé sur carte » (voir « Écarts par rapport à l'énoncé »).
- Les données du TP1 sont courtes et enregistrées par moi seule, dans une seule pièce.
