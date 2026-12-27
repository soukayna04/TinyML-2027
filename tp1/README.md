# TP1 — Du capteur au jeu de données

Enregistrement de trois gestes avec l'accéléromètre d'une Arduino Nano 33 BLE Sense, contrôle de la qualité des mesures, découpage en fenêtres et calcul de quatre caractéristiques par fenêtre. Ce jeu de données servira à entraîner le modèle du TP2.

## 1. Matériel et firmware

| Élément | Valeur |
|---|---|
| Carte | Arduino Nano 33 BLE Sense originale |
| Capteur | LSM9DS1 |
| Port série | COM7 |
| Firmware | `imu_capture` 0.1.0 |
| Cadence nominale | 119 Hz |
| Cadence mesurée | environ 118,8 Hz (de 118,4 à 118,9 Hz selon les essais) |

Vérification faite avec `uv run python -m tinyml2027.capture info` :

```
COM7 : INFO firmware=imu_capture 0.1.0 board_revision=original imu=LSM9DS1 odr_nominal_hz=119.00
```

## 2. Acquisition

Cinq sessions de trois gestes, 20 s par geste, enregistrées avec `uv run python -m tinyml2027.capture guided --session sXX`.

| Geste | Consigne |
|---|---|
| `stationary` | Carte à plat, immobile |
| `periodic` | Glissement de la carte dans le sens du câble, environ un aller-retour par seconde |
| `impact` | Tapotement de la table à environ 10 cm de la carte (jamais sur la carte) |

Entre les sessions, j'ai changé la carte de place et je l'ai tournée à plat (composants vers le haut), en variant un peu les gestes :

| Session | Place | Orientation | Glissement | Tapotements |
|---|---|---|---|---|
| s01 | position initiale | 0° | normal | normaux |
| s02 | table déplacée un peu | environ 45° | un peu plus lent | un peu plus doux |
| s03 | table déplacée un peu | environ 90° | un peu plus rapide | un peu plus forts |
| s04 | table déplacée un peu | 180° | normal | normaux |
| s05 | table déplacée un peu | 270° | environ 1 aller-retour par seconde | plus forts |

La session s05 est réservée au test dans le TP2.

L'essai `periodic` de s04 a été refait (le premier glissement était trop lent). J'ai supprimé l'ancien fichier de `data/raw/s04/` et sa ligne de `data/manifest.csv`.

## 3. Qualité des données

Les 15 essais ont reçu le verdict **VALIDE**, avec 0 rupture de séquence, 0 horodatage non croissant, 0 valeur non numérique et 0 saturation (limite de ±4 g).

| Session | Geste | Cadence (Hz) | Lacunes | Fenêtres valides |
|---|---|---|---|---|
| s01 | stationary | 118,8 | 0 | 17 |
| s01 | periodic | 118,8 | 0 | 17 |
| s01 | impact | 118,7 | 2 | 15 |
| s02 | stationary | 118,4 | 9 | 13 |
| s02 | periodic | 118,8 | 0 | 17 |
| s02 | impact | 118,8 | 0 | 17 |
| s03 | stationary | 118,9 | 0 | 17 |
| s03 | periodic | 118,8 | 3 | 13 |
| s03 | impact | 118,8 | 1 | 15 |
| s04 | stationary | 118,8 | 0 | 17 |
| s04 | periodic | 118,9 | 1 | 15 |
| s04 | impact | 118,8 | 0 | 17 |
| s05 | stationary | 118,7 | 2 | 16 |
| s05 | periodic | 118,8 | 0 | 17 |
| s05 | impact | 118,9 | 0 | 17 |

Il y a 255 fenêtres au total, dont **240 valides** et 15 écartées à cause des lacunes d'horodatage (intervalle supérieur à 1,5 fois la médiane de la fenêtre). Les trois gestes sont présents dans chaque session. Aucune fenêtre n'a un pic spectral ambigu ou une RMS nulle.

| Geste | Fenêtres valides |
|---|---|
| impact | 81 |
| periodic | 79 |
| stationary | 80 |

## 4. Lecture des signaux

Les colonnes d'un CSV sont `seq`, `t_us` (microsecondes) et `ax_g`, `ay_g`, `az_g` (accélération en g).

**stationary** (fichier : `s01_stationary_t01.csv`). `az_g` vaut environ 0,978 g (la pesanteur), `ax_g` et `ay_g` sont proches de 0 (environ 0,03 g et −0,05 g : légère inclinaison ou biais du capteur). Les fluctuations sont de l'ordre de ±0,001 g, sans pic. `ax_g` dérive lentement de 0,034 g à 0,028 g en 20 s, sans doute à cause de l'échauffement du capteur.

**periodic** (fichier : `s01_periodic_t01.csv`). `ax_g`, l'axe du glissement, oscille entre environ −0,20 g et +0,23 g, le plus souvent entre ±0,05 et ±0,10 g, avec des variations irrégulières dues au frottement. `az_g` fluctue autour de 0,98 g (le plus souvent entre 0,9 g et 1,1 g) et `ay_g` autour de −0,03 g (environ ±0,05 g). Sur la figure, des phases plus agitées alternent avec des phases plus calmes, environ une par seconde. Le signal n'est pas une sinusoïde propre.

**impact** (fichier : `s01_impact_t01.csv`). Entre deux tapotements, `az_g` vaut environ 0,98 g. Pendant un tapotement, `az_g` varie entre environ 0,63 g et 1,36 g (soit ±0,35 g autour du repos) alors que `ax_g` et `ay_g` varient au plus d'environ ±0,1 g. J'ai compté 14 tapotements en 19,8 s, soit un toutes les 1,35 s environ, un peu moins vite que la consigne (1 à 2 par seconde).

![Signaux de la session s01 : stationary, periodic, impact](captures/signaux_s01.png)

*Figure : accélération sur les trois axes pour les trois gestes de la session s01 (`s01_stationary_t01.csv`, `s01_periodic_t01.csv`, `s01_impact_t01.csv`). On voit `az_g` plat à environ 1 g pour `stationary`, un signal bruité et irrégulier pour `periodic`, et 14 pics réguliers sur `az_g` pour `impact`.*

## 5. Fenêtres

- Fenêtres de 256 mesures, décalées de 128 mesures (50 % de recouvrement).
- Durée d'une fenêtre : 256 ÷ 118,8 ≈ **2,15 s**.
- Environ 17 fenêtres par enregistrement de 20 s.
- Fréquence de Nyquist : 118,8 ÷ 2 ≈ **59 Hz**. Mes gestes sont bien plus lents, donc il n'y a pas de repliement spectral à craindre.
- Résolution fréquentielle d'une fenêtre : 118,8 ÷ 256 ≈ 0,46 Hz.
- Une fenêtre est invalide en cas de rupture de séquence, d'horodatage non strictement croissant ou d'intervalle supérieur à 1,5 fois la médiane des intervalles de la fenêtre.

## 6. Caractéristiques (axe x, signal centré)

| Caractéristique | Rôle |
|---|---|
| `rms_g` | Valeur efficace : amplitude des variations |
| `crest_factor` | Maximum de abs(signal centré) divisé par la RMS : importance des pics |
| `dominant_hz` | Fréquence du pic spectral entre 0,5 et 10 Hz |
| `band_power_g2` | Puissance intégrée entre 0,5 et 10 Hz |

Le tableau a été construit avec `uv run python -m tinyml2027.build_features`. Il est dans `results/tp01/features.csv`.

## 7. Résultats : médianes par geste

| Geste | rms_g | crest_factor | dominant_hz | band_power_g2 |
|---|---|---|---|---|
| impact | 0,01268 | 9,255 | 6,501 | 7,583e-06 |
| periodic | 0,03834 | 3,712 | 2,783 | 2,295e-04 |
| stationary | 0,0006612 | 3,646 | 7,425 | 1,182e-07 |

## 8. Analyse

![Nuages de points des 240 fenêtres valides](captures/features_nuages.png)

*Figure : à gauche, `crest_factor` en fonction de `rms_g` (échelle logarithmique) ; à droite, `band_power_g2` (échelle logarithmique) en fonction de `dominant_hz`. La couleur indique le geste et la forme du marqueur la session (rond : s01, carré : s02, triangle : s03, losange : s04, croix : s05).*

Sur la figure de gauche, les trois gestes forment trois groupes assez distincts : `stationary` en bas à gauche (RMS faible), `impact` en haut (facteur de crête élevé) et `periodic` à droite (RMS élevée, facteur de crête faible). À droite, `periodic` se détache en haut vers 1 Hz et `stationary` en bas, mais `impact` s'étale sur toute la plage et recouvre les deux autres.

Deux effets dépendent de la session :

- Les fenêtres `periodic` de s03 forment un groupe isolé en bas à droite (RMS d'environ 0,12 g, facteur de crête proche de 2, puissance de bande proche de 10⁻² g²). Les médianes de `rms_g` du glissement par session sont de 0,041 g (s01), 0,016 g (s02), 0,117 g (s03), 0,020 g (s04) et 0,052 g (s05). Pour s03, j'avais glissé la carte plus rapidement ; je n'ai pas vérifié que c'est la seule cause.
- Les fenêtres `stationary` de s03 et s04 ont une RMS plus élevée (médiane d'environ 0,0017 g) que celles des autres sessions (environ 0,0005 à 0,0007 g). Ce n'est pas un mouvement de la carte, mais je n'ai pas identifié la cause (hypothèse : vibrations de la table ou câble moins bien posé).


- **`rms_g`** sépare bien les trois gestes : `periodic` est environ 58 fois plus grand que `stationary` et 3 fois plus grand que `impact`, qui est lui-même environ 19 fois plus grand que `stationary`.
- **`crest_factor`** isole `impact` (9,3 contre environ 3,7 pour les deux autres), ce qui est cohérent avec des chocs brefs qui produisent de grands pics. Il ne distingue pas `stationary` de `periodic` (3,65 et 3,71).
- **`band_power_g2`** classe les gestes comme `rms_g` : `periodic` est environ 30 fois plus grand que `impact`, qui est environ 60 fois plus grand que `stationary`.
- **`dominant_hz`** n'est utile que pour `periodic` (2,8 Hz). Pour `stationary` (7,4 Hz), le signal n'est que du bruit de capteur d'environ 0,0007 g, donc le pic n'a pas de signification physique. Pour `impact` (6,5 Hz), la valeur est proche de celle de `stationary` et ne permet pas de les distinguer seule.
- La médiane de `dominant_hz` de `periodic` (2,8 Hz) est plus élevée que le rythme du va-et-vient d'environ un aller-retour par seconde. Mon hypothèse est que les changements de direction et le frottement de la carte sur la table ajoutent des composantes plus rapides.

En résumé, `rms_g` et `band_power_g2` séparent le repos du mouvement, `crest_factor` repère les chocs, et `dominant_hz` n'aide que pour le glissement.

## 9. Contenu du dossier

| Élément | Contenu |
|---|---|
| `results/tp01/features.csv` | Une ligne par fenêtre (255 lignes, 240 valides) |
| `results/tp01/quality_report.md` | Rapport de qualité généré |
| `captures/` | Captures d'écran des commandes `ports` et `info` |

Comme demandé dans le sujet, le dossier `data/` (les 15 enregistrements de `data/raw/` et `data/manifest.csv`) reste sur mon poste et n'est pas dans Git.

## 10. Reproduire

Depuis la racine du dépôt du cours, dans Git Bash :

```
uv run python -m tinyml2027.capture ports
./scripts/compile.sh labs/01-sensor-data/firmware/imu_capture
./scripts/upload.sh  labs/01-sensor-data/firmware/imu_capture
uv run python -m tinyml2027.capture info
uv run python -m tinyml2027.capture guided --session s01
uv run python -m tinyml2027.build_features
```

## 11. Questions de compréhension

**1. Pourquoi faire glisser la carte dans le sens du câble ?**

Les caractéristiques sont calculées sur l'axe x (`ax_g`). Sur la carte originale, l'axe x est dans la longueur de la carte, dans le sens du câble. Un glissement dans ce sens fait osciller `ax_g`, donc la RMS et la puissance de bande de l'axe x sont grandes. Un glissement de côté serait vu surtout par `ay_g` et resterait presque invisible pour les caractéristiques de l'axe x. Le câble tourne avec la carte : en le suivant, le geste reste aligné sur l'axe x quelle que soit l'orientation de la carte (0°, 90°, 180° ou 270° selon les sessions). Mes médianes le confirment : `rms_g` vaut 0,038 g pour `periodic`, contre 0,00066 g pour `stationary`.

**2. Quelles caractéristiques distinguent le mieux les gestes ?**

*Glissement contre les autres gestes.* `rms_g` (0,038 g, soit 3 fois la valeur de `impact` et 58 fois celle de `stationary`) et `band_power_g2` (2,3e-4 g², soit 30 fois `impact` et environ 2000 fois `stationary`) sont les plus nets. `dominant_hz` (2,8 Hz) distingue aussi `periodic` de `impact` (6,5 Hz) et de `stationary` (7,4 Hz).

*Tapotements contre immobilité.* `rms_g` est environ 19 fois plus grand et `band_power_g2` environ 64 fois plus grand pour `impact`. Le `crest_factor` (9,3 contre 3,6) est la caractéristique qui repère la forme du signal : de grands pics brefs par rapport au niveau moyen. Il sépare aussi `impact` de `periodic` (3,7), mais il ne sépare pas `periodic` de `stationary`, et `dominant_hz` ne sépare pas `impact` de `stationary` (6,5 et 7,4 Hz, le second étant du bruit de capteur).

Limite : les médianes cachent le recouvrement entre les gestes. En regardant les valeurs minimales et maximales des 240 fenêtres valides de `features.csv` :

- `rms_g` sépare complètement `stationary` (au plus 0,0030 g) de `periodic` (au moins 0,0112 g). En revanche, `periodic` (0,011 à 0,138 g) et `impact` (0,002 à 0,034 g) se recouvrent : 32 fenêtres `periodic` et 44 fenêtres `impact` ont une RMS comprise entre 0,0112 g et 0,034 g.
- `band_power_g2` sépare aussi `stationary` de `periodic`, mais `impact` recouvre les deux autres : 23 fenêtres `impact` ont une puissance comprise dans la plage de `periodic`, et 22 fenêtres `impact` dans celle de `stationary`.
- `crest_factor` isole bien `impact` (6,4 à 12,6) de `periodic` (au plus 7,1, une seule fenêtre `periodic` dans la zone commune), mais 7 fenêtres `stationary` ont un facteur de crête supérieur à 6,4 et se confondent avec des fenêtres `impact`.
- `dominant_hz` ne sépare rien à lui seul : pour les trois gestes, les valeurs vont d'environ 0,9 Hz à 9,7 Hz.

Aucune caractéristique ne suffit donc seule. Il faut les combiner, par exemple `rms_g` pour séparer le repos du mouvement et `crest_factor` pour distinguer les chocs du glissement. Les fenêtres `impact` de faible amplitude restent les plus difficiles à séparer de `stationary`.

**3. Quels défauts le contrôle qualité repère-t-il, difficiles à voir sur une courbe ?**

- **Les échantillons perdus** (ruptures de séquence) et **les lacunes** : un intervalle anormalement long. Dans mes essais, `s02_stationary_t01` avait 9 lacunes, dont une de 21 ms contre un intervalle médian de 8,4 ms. Le signal est presque plat à 0,98 g et la lacune n'apparaît pas sur la courbe, mais elle déforme l'axe du temps.
- **Les horodatages non croissants**, qui ne se voient pas sur la courbe de l'accélération.
- **Les valeurs non numériques** (NaN).
- **Les saturations** à la limite de ±4 g, qui écrasent les pics des chocs.
- **La cadence réelle** (118,4 à 118,9 Hz mesurés pour 119 Hz annoncés), qui sert à calculer la fréquence de chaque fenêtre.

Ces défauts comptent parce que la FFT suppose un échantillonnage régulier : une lacune fausse `dominant_hz` et `band_power_g2`. Le programme écarte donc ces fenêtres (15 sur 255).

### Tests des erreurs d'acquisition

Commande : `uv run pytest tests/test_recording.py tests/test_capture_protocol.py`

Résultat : 15 tests réussis (7 dans `test_recording.py`, 8 dans `test_capture_protocol.py`), 0 échec, en 1,81 s.

Test avec la carte : moniteur série d'Arduino IDE ouvert sur COM7, la commande `uv run python -m tinyml2027.capture info` échoue, car le port est occupé :

```
ERREUR : impossible d'ouvrir COM7 : could not open port 'COM7': PermissionError(13, 'Accès refusé.', None, 5)
Le port est-il déjà ouvert (moniteur série, IDE, notebook) ?
```

Après fermeture du moniteur série, la même commande répond de nouveau :

```
COM7 : INFO firmware=imu_capture 0.1.0 board_revision=original imu=LSM9DS1 odr_nominal_hz=119.00
```

Un port série ne peut être utilisé que par un seul programme à la fois. L'outil signale l'erreur au lieu de la masquer, et il suffit de fermer le moniteur pour retrouver la carte.
