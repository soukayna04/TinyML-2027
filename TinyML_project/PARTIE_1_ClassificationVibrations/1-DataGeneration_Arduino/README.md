# 1. Collecte des données

Deux programmes travaillent ensemble.

| Fichier | Tourne sur | Rôle |
|---|---|---|
| `data_generation.ino` | la carte (Arduino C++) | lit l'accéléromètre et le gyroscope, envoie une ligne CSV par mesure sur le port série (115200 bauds) |
| `collect_data.py` | le PC (Python) | lit le port série, vérifie la qualité des mesures et écrit un fichier `classe_NN.csv` dans `../2-Training/dataset/` |

Format d'une ligne : `t_us,ax_g,ay_g,az_g,gx_dps,gy_dps,gz_dps` (temps en µs depuis le démarrage de la carte, accélération en g,
rotation en °/s). L'étiquette de classe n'est **pas** connue de la carte : elle vient du nom du fichier.

## Compiler et téléverser

Nano 33 BLE Sense originale ; pour la Rev2, décommenter `#define NANO_REV2` en tête du sketch.

```sh
# depuis la racine du dépôt du cours (là où se trouve le dossier scripts/)
./TinyML_project/tools/sketch.sh compile TinyML_project/PARTIE_1_ClassificationVibrations/1-DataGeneration_Arduino
./TinyML_project/tools/sketch.sh upload  TinyML_project/PARTIE_1_ClassificationVibrations/1-DataGeneration_Arduino
```

Avec l'IDE Arduino : ouvrir `data_generation.ino` (l'IDE propose de le ranger dans un dossier `data_generation`, accepter),
choisir la carte « Arduino Nano 33 BLE » et téléverser. Bibliothèque requise : `Arduino_LSM9DS1`.

## Enregistrer une séance

Fermer le moniteur série (un seul programme peut utiliser le port). Puis :

```sh
uv run python TinyML_project/PARTIE_1_ClassificationVibrations/1-DataGeneration_Arduino/collect_data.py <classe> <secondes> [--port COM7]
```

Le script affiche le nombre de mesures, la fréquence réelle, l'intervalle médian et le nombre de « trous ». Un trou est un
intervalle de plus de 1,8 fois l'intervalle médian : une vraie mesure perdue donne environ 2 fois l'intervalle (le seuil de 1,5
du premier essai comptait aussi la simple gigue de lecture, voir `../doc/figures/12_collecte_repos_10s_avertissement.png`).
Si le script affiche « ATTENTION », refaire l'enregistrement ou, à défaut, le garder : le notebook rejette de toute façon
les fenêtres qui contiennent un trou.

## Protocole des 15 séances

Carte à plat sur la table, câble USB branché, une séance = 20 s (10 s pour `repos_01`). Le notebook ignore la première seconde de chaque fichier.

| Classe | Ce qui se passe pendant l'enregistrement |
|---|---|
| `repos` | rien ne bouge ; ne pas toucher la table |
| `choc` | coups du bout du doigt sur la table, environ une fois par seconde, à 20 cm de la carte, sans la toucher ; l'endroit change un peu à chaque séance |
| `vibration_telephone` | un téléphone Android posé sur la table à environ 10 cm de la carte ; l'alarme vibre (son coupé) ; on déplace un peu le téléphone entre deux séances |

Fréquence réelle observée : 107 à 115 Hz selon la séance (la fréquence nominale de l'IMU est 119 Hz ; la lecture des deux
capteurs et l'affichage des 7 champs la réduisent un peu). Le calcul des descripteurs ne dépend pas de cette fréquence.
