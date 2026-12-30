# Partie 1 : classification de vibrations avec la Nano 33 BLE Sense

Une carte Arduino Nano 33 BLE Sense posée sur une table reconnaît, en temps réel, trois situations à partir de son
accéléromètre : `repos`, `choc` (coups de doigt sur la table) et `vibration_telephone` (vibreur d'un téléphone Android posé
à côté). Le modèle est un réseau de neurones de 59 paramètres, entraîné sur PC puis exécuté sur la carte avec TensorFlow Lite
for Microcontrollers.

## Chaîne de traitement

```
carte (IMU) --USB--> collect_data.py --> fichiers CSV --> notebook --> modèle .tflite + fichiers .h
                                                                              |
carte (IMU) -----> fenêtre de 128 mesures -----> 3 descripteurs -----> réseau 3-8-3 -----> classe (port série)
                         (le même calcul dans le notebook et sur la carte)
```

| Dossier | Contenu |
|---|---|
| [`1-DataGeneration_Arduino/`](1-DataGeneration_Arduino/README.md) | sketch de collecte (`data_generation.ino`) et script PC d'enregistrement (`collect_data.py`) |
| [`2-Training/`](2-Training/README.md) | 15 enregistrements, notebook d'entraînement, modèle `.tflite` |
| [`3-Inference_Arduino/`](3-Inference_Arduino/README.md) | sketch d'inférence (`inference_vibrations.ino`), calcul des descripteurs, test sur PC |
| [`doc/`](doc/documentation.md) | documentation détaillée : reproduction pas à pas, bibliothèques, captures d'écran |

## Les trois descripteurs

Pour chaque fenêtre de 128 mesures (environ 1,1 s), on calcule sur la norme de l'accélération dynamique (gravité retirée) :

* `rms` : valeur efficace en g, donnée au réseau sous la forme `log10(rms + 1e-6)` ;
* `crest` : facteur de crête, `max / rms` ;
* `kurtosis` : aplatissement du signal.

Pas de fréquence dominante : l'IMU est lu à environ 110 Hz (on ne voit que jusqu'à 55 Hz) alors que le vibreur d'un
téléphone tourne à plusieurs centaines de hertz ; sa fréquence serait repliée (aliasing) et ne voudrait rien dire.

## Résultats et limites

* 15 séances de 20 s (5 par classe), 415 fenêtres valides, 31 fenêtres rejetées parce qu'une mesure avait été perdue.
* Séparation **par séance** : entraînement = séances 01 à 03, validation = 04, test = 05.
* Séance de test (87 fenêtres) : accuracy 1,000, macro-F1 1,000 pour le réseau ; 0,989 pour un simple « centroïde le plus proche ».
* Validation croisée en laissant une séance dehors : macro-F1 moyen 0,963 (réseau) et 0,969 (centroïde).
  **Le réseau ne fait pas mieux que la baseline simple** : le problème est facile avec ces descripteurs.
* Un score de 1,000 sur une séance de 87 fenêtres n'est pas une garantie : même personne, même table, même téléphone,
  même nuit. Le système n'a pas été testé avec d'autres téléphones, d'autres tables ou d'autres types de vibrations.
* Les trois classes ont été enregistrées avec un seul exemplaire de carte (Nano 33 BLE Sense **originale**, IMU LSM9DS1).
  Le code prévoit la Rev2 (BMI270) mais elle n'a pas été testée.

## Reproduire

Voir [`doc/documentation.md`](doc/documentation.md). En résumé : compiler et téléverser `data_generation.ino`, enregistrer avec
`collect_data.py`, exécuter le notebook, compiler et téléverser `inference_vibrations.ino`, ouvrir le moniteur série à 115200 bauds.

## Outils utilisés

Une partie du code et de la documentation a été écrite avec l'aide de l'assistant Claude (Anthropic). Les enregistrements,
les téléversements et les essais sur la carte ont été faits par l'étudiante ; les captures d'écran de `doc/figures/` sont réelles.
