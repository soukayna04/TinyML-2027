# TP2 — Entraînement et évaluation du modèle

Reconnaissance des trois gestes du TP1 (`stationary`, `periodic`, `impact`) à partir de quatre caractéristiques par fenêtre, et mesure des performances sur une session réservée au test.

## 1. Données et partition

- Table utilisée : `results/tp01/features.csv` du TP1 (255 fenêtres, 240 valides).
- Session de test : **`s05`**, choisie avant l'entraînement et jamais modifiée ensuite. Entraînement : `s01`, `s02`, `s03`, `s04`.
- Environnement : Python 3.12.16, TensorFlow 2.21.0, NumPy 2.5.5, graine aléatoire 2027 (`results/training_config.json`).

**Vérification de l'environnement** (Git Bash, à la racine du dépôt du cours) :

```
$ cd /c/TinyML2027-main
$ uv run python -c "import tinyml2027, tensorflow as tf; print('TensorFlow', tf.__version__)"
WARNING: All log messages before absl::InitializeLog() is called are written to STDERR
I0000 00:00:1798418101.359610   28804 port.cc:153] oneDNN custom operations are on. You may see slightly different numerical results due to floating-point round-off errors from different computation orders. To turn them off, set the environment variable `TF_ENABLE_ONEDNN_OPTS=0`.
WARNING: All log messages before absl::InitializeLog() is called are written to STDERR
I0000 00:00:1798418108.887054   28804 port.cc:153] oneDNN custom operations are on. You may see slightly different numerical results due to floating-point round-off errors from different computation orders. To turn them off, set the environment variable `TF_ENABLE_ONEDNN_OPTS=0`.
TensorFlow 2.21.0

```

![Vérification de TensorFlow](captures/tp2_01_verification_tensorflow.png)

**Lancement de l'entraînement :**

```
$ uv run python -m tinyml2027.train_motion --test-session s05
train : sessions ['s01', 's02', 's03', 's04'], 190 fenêtres ; test : s05, 50 fenêtres
```

Les fenêtres invalides sont ignorées, ce qui explique 190 fenêtres d'entraînement (49 + 47 + 45 + 49) et 50 de test. La session est gardée entière dans un seul ensemble, car deux fenêtres voisines partagent 50 % de leurs mesures.

## 2. Prétraitement

`results/preprocessing.json` donne l'ordre des quatre entrées, puis une standardisation (moyenne et écart-type calculés sur l'entraînement seul) :

| Entrée | Transformation | Moyenne | Écart-type |
|---|---|---|---|
| 1 | `log10(rms_g + 1e-6)` | -2,1752 | 0,6804 |
| 2 | `crest_factor` | 5,7253 | 2,8560 |
| 3 | `dominant_hz` | 5,1033 | 3,1526 |
| 4 | `log10(band_power_g2 + 1e-12)` | -5,2246 | 1,5422 |

`fitted_on_sessions` contient bien uniquement `s01` à `s04`.

## 3. Validation croisée par session

Un pli = une session d'entraînement mise de côté pour la validation. Les lignes `CV` affichées par la commande de la partie 1 sont :

```
  CV dummy    : macro-F1 par pli [0.156, 0.144, 0.149, 0.172], moyenne 0.155
  CV logistic : macro-F1 par pli [1.0, 0.876, 0.958, 1.0], moyenne 0.959
  CV dense    : macro-F1 par pli [1.0, 0.833, 0.911, 0.979], moyenne 0.931
```

Macro-F1 par pli (ordre `s01`, `s02`, `s03`, `s04`) :

| Modèle | s01 | s02 | s03 | s04 | Moyenne |
|---|---|---|---|---|---|
| Classe majoritaire | 0,156 | 0,144 | 0,149 | 0,172 | 0,155 |
| Régression logistique | 1,000 | 0,876 | 0,958 | 1,000 | 0,959 |
| Réseau dense (4-8-3, 67 paramètres) | 1,000 | 0,833 | 0,911 | 0,979 | 0,931 |

**Pli le moins bien classé : `s02`** (macro-F1 0,833 pour le réseau, 0,876 pour la régression logistique). Cette session est celle où j'avais tapoté plus doucement : la RMS médiane des tapotements y est de 0,0034 g (maximum 0,0043 g), contre 0,009 à 0,023 g dans les autres sessions. Elle se rapproche donc des fenêtres `stationary` de `s03` et `s04`, dont la RMS monte jusqu'à 0,003 g. C'est l'explication que je retiens, mais je n'ai pas examiné les prédictions pli par pli pour la confirmer.

Je m'attendais à `s03`, à cause de mes glissements très puissants (RMS médiane de 0,117 g). Ce n'est pas le cas : ces fenêtres restent faciles à reconnaître, car elles sont très éloignées des deux autres gestes.

## 4. Test sur `s05`

Les lignes `TEST` et la matrice de confusion s'affichent à la fin de la même commande. Je l'ai relancée avec `TINYML_VERBOSE=1`, qui affiche les messages de TensorFlow, et avec `echo` pour voir le code de sortie :

```
$ TINYML_VERBOSE=1 uv run python -m tinyml2027.train_motion --test-session s05; echo "code de sortie : $?"
  TEST dummy    : accuracy 0.320, macro-F1 0.162
  TEST logistic : accuracy 1.000, macro-F1 1.000
  TEST dense    : accuracy 1.000, macro-F1 1.000
matrice de confusion du réseau sur le test (lignes = vrai, colonnes = prédit, ordre ['stationary', 'periodic', 'impact']) :
  stationary [16, 0, 0]
  periodic   [0, 17, 0]
  impact     [0, 0, 17]
artefacts : artifacts\motion
code de sortie : 0
```

(Les messages de TensorFlow et de la conversion TensorFlow Lite sont omis dans ce texte et visibles sur la capture.)

![Entraînement complet avec TINYML_VERBOSE=1, matrice de confusion et code de sortie 0](captures/tp2_03_entrainement_complet.png)

| Modèle | Accuracy | Macro-F1 |
|---|---|---|
| Classe majoritaire | 0,320 | 0,162 |
| Régression logistique | 1,000 | 1,000 |
| Réseau dense | 1,000 | 1,000 |

Matrice de confusion du réseau (lignes = classe réelle, colonnes = classe prédite) :

| | stationary | periodic | impact |
|---|---|---|---|
| **stationary** | 16 | 0 | 0 |
| **periodic** | 0 | 17 | 0 |
| **impact** | 0 | 0 | 17 |

Les 50 fenêtres sont bien classées. Ce score décrit une seule session et ne prouve pas que le modèle fonctionnerait aussi bien ailleurs (voir la question 3). Je n'ai pas modifié le modèle après avoir vu ce score.

## 5. Fichiers produits

Les fichiers sont dans `artifacts/motion/` sur mon poste, à conserver pour le TP3. Les fichiers remis ici sont dans `results/` : `metrics.json`, `test_predictions.csv` (50 lignes, avec les probabilités de chaque classe), `preprocessing.json` et `training_config.json`. Les fichiers du modèle (`model.keras`, `model_fp32.tflite`, `calibration_train.npy`, `labels.json`) restent sur mon poste.

Remarque : la première exécution s'est terminée sans message après l'écriture de `model.keras`, et les autres fichiers n'avaient pas été créés. Relancée avec `TINYML_VERBOSE=1`, la même commande est allée jusqu'au bout (code de sortie 0) et a donné exactement les mêmes scores. Je n'ai pas identifié la cause du premier arrêt.

La capture ci-dessous montre la première exécution : après `TEST dense`, la commande rend la main sans afficher la matrice de confusion ni la ligne `artefacts`.

![Première exécution, arrêtée après la ligne TEST dense](captures/tp2_02_premiere_execution.png)

## 6. Réponses aux questions

**1. Quelle information du test pourrait se retrouver dans l'entraînement si l'on répartissait les fenêtres au hasard ?**

Deux fenêtres voisines se recouvrent sur 128 mesures sur 256. Une fenêtre de test pourrait donc contenir des mesures déjà vues à l'entraînement par une fenêtre voisine. De plus, des fenêtres éloignées d'une même session partagent le montage (position de la carte, table) et ma façon de faire le geste ce jour-là. Le score serait trop optimiste. Garder chaque session entière dans un seul ensemble limite ces deux fuites.

**2. La régression logistique obtient un meilleur score que le réseau sur `s05`. Quels arguments justifient le choix du réseau pour le TP3 ? Que comparerait-on pour choisir un modèle à déployer ?**

Dans mes résultats, les deux modèles obtiennent la même accuracy sur `s05` (1,000). La régression logistique est un peu meilleure en validation croisée (0,959 contre 0,931). Le choix du réseau pour le TP3 ne vient donc pas de son score. Il permet d'étudier la conversion de FP32 vers INT8, le prétraitement embarqué et le rejeu avec TensorFlow Lite Micro. Le réseau est petit (67 paramètres, 2 040 octets en `model_fp32.tflite`).

Pour choisir un modèle à déployer, je comparerais les erreurs par classe, la stabilité sur plusieurs sessions indépendantes (et pas une seule), puis la mémoire Flash, la RAM et la latence sur la carte.

**3. Que permettent de conclure les 50 fenêtres d'une seule session sur les performances avec une autre personne, une autre table ou une Rev2 ?**

Elles décrivent les performances sur `s05`, dans les conditions de cette collecte (ma carte, ma table, ma façon de faire les gestes). Comme elles se recouvrent et viennent d'une seule session, elles ne représentent pas 50 essais indépendants. Une accuracy de 1,000 ne permet donc pas de conclure que le modèle marchera avec une autre personne, une autre table ou une Rev2. Pour la Rev2, la cadence nominale est différente (100 Hz au lieu de 119 Hz) : une fenêtre de 256 mesures durerait environ 2,6 s et la fréquence dominante serait calculée sur une autre résolution. Pour mesurer ces effets, il faut de nouvelles sessions dans ces conditions.

**4. Effet d'une moyenne erronée sur `crest_factor`**

Dans `preprocessing.json`, la moyenne de `crest_factor` est **5,7253** et l'écart-type **2,8560**. Je prends la première ligne de `test_predictions.csv` (`s05_stationary_t01`, `start=0`), où `crest_factor` vaut 2,95237 :

- avec la moyenne apprise : (2,95237 − 5,72528) / 2,85599 ≈ **−0,971** ;
- avec une moyenne supposée nulle : 2,95237 / 2,85599 ≈ **+1,034**.

L'erreur décale cette entrée de 5,72528 / 2,85599 ≈ **+2,005** écarts-types, pour toutes les fenêtres. Le réseau voit alors des facteurs de crête bien plus élevés que la réalité. Cela peut modifier les scores et parfois la classe prédite, par exemple en rapprochant des fenêtres immobiles de la classe `impact`, qui a les facteurs de crête les plus élevés dans mes données (6,4 à 12,6). C'est pour cette raison que le TP3 réutilise exactement les paramètres de `preprocessing.json`.
