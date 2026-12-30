# 2. Entraînement

| Dossier / fichier | Contenu |
|---|---|
| `dataset/` | 15 fichiers CSV (5 séances de 20 s par classe) et leur description : [`dataset/README.md`](dataset/README.md) |
| `notebooks/training_vibrations.ipynb` | notebook complet : contrôle qualité, fenêtres, descripteurs, séparation par séance, baselines, réseau, évaluation, export |
| `models/vibrations_fp32.tflite` | modèle exporté (float32, 1992 octets, opérateurs `FULLY_CONNECTED` et `SOFTMAX`) |
| `models/model_params.json` | moyenne et écart-type de la standardisation, fenêtre, séances utilisées, SHA-256 du modèle |
| `models/golden_vectors.json` | 6 fenêtres de test : descripteurs et probabilités attendus |

## Exécuter le notebook

Le notebook se trouve dans `2-Training/notebooks/` et lit `../dataset/`. Il n'utilise que `numpy`, `matplotlib` et `tensorflow`.
Avec l'environnement du cours, par exemple : `uv run jupyter lab`, ouvrir le notebook, puis *Run → Run All Cells*.

Chaque exécution réécrit :

* `models/vibrations_fp32.tflite`, `models/model_params.json`, `models/golden_vectors.json` ;
* `../3-Inference_Arduino/model_data.h`, `model_params.h`, `golden.h` (le modèle, la standardisation et les vecteurs de référence
  que la carte utilise) ;
* les figures de `../doc/figures/`.

**Si le notebook est réexécuté, il faut recompiler et retéléverser `inference_vibrations.ino`** : le modèle, la standardisation et
les vecteurs de référence changent ensemble.

Modèle commis dans le dépôt : entraîné par l'étudiante avec Python 3.12.16 et TensorFlow 2.21.0 (environnement `uv` du cours),
1992 octets, SHA-256 `db2aad25e32149fc9746bc56b60f6ab2379725719fe91e686a996408a869c502` (le même que celui affiché par la carte).
Le notebook avait d'abord été exécuté une fois par l'assistant avec TensorFlow 2.22.1 (modèle de 1960 octets, résultats identiques) ;
ce modèle n'a pas été gardé. Voir aussi `models/model_params.json`.

## Choix de méthode

* **Séparation par séance.** Deux fenêtres voisines se recouvrent à moitié : les mélanger au hasard gonflerait le test.
  Entraînement = séances 01 à 03, validation = 04, test = 05, jamais utilisée pour régler quoi que ce soit.
* **Standardisation** ajustée sur les séances d'entraînement uniquement.
* **Fenêtres invalides** (mesure perdue, temps qui ne croît pas) rejetées et comptées, jamais corrigées en silence.
* **Début ignoré** : la première seconde de chaque fichier est retirée (le démarrage de la liaison série produit parfois une ou
  deux mesures aberrantes, observées dans `repos_01.csv`).
* **Pas de quantification int8** : avec 59 paramètres, int8 ne réduit pas le fichier de façon utile (voir TP03). Le modèle est float32.
* **Baselines** : classe majoritaire et centroïde le plus proche, pour savoir ce que le réseau apporte.

## Résultats (exécution livrée)

| Mesure | Valeur |
|---|---|
| fenêtres valides / rejetées | 415 / 31 |
| entraînement / validation / test | 240 / 88 / 87 fenêtres |
| test, réseau 3-8-3 | accuracy 1,000 ; macro-F1 1,000 |
| test, centroïde le plus proche | accuracy 0,989 ; macro-F1 0,988 |
| test, classe majoritaire | accuracy 0,356 ; macro-F1 0,175 |
| validation croisée par séance, macro-F1 moyen | 0,963 (réseau) ; 0,969 (centroïde) |
| écart maximal Keras / TFLite sur le test | 1,2e-7 |

Le réseau ne fait pas mieux que le centroïde : les trois classes se séparent facilement avec ces descripteurs. Les résultats sont
indicatifs : une seule personne, une seule table, un seul téléphone.
