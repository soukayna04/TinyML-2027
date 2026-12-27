# Rapport qualité TP01

Généré par `python -m tinyml2027.build_features`. Fenêtres de 256 échantillons, pas de 128, axe ax_g.

## Enregistrements

| recording_id | session_id | condition | source | echantillons | fs_mesuree_hz | lacunes | fenetres | fenetres_valides | retenu |
|---|---|---|---|---|---|---|---|---|---|
| s01_stationary_t01 | s01 | stationary | hardware | 2357 | 118.8 | 0 | 17 | 17 | oui |
| s01_periodic_t01 | s01 | periodic | hardware | 2355 | 118.8 | 0 | 17 | 17 | oui |
| s01_impact_t01 | s01 | impact | hardware | 2353 | 118.7 | 2 | 17 | 15 | oui |
| s02_stationary_t01 | s02 | stationary | hardware | 2347 | 118.4 | 9 | 17 | 13 | oui |
| s02_periodic_t01 | s02 | periodic | hardware | 2355 | 118.8 | 0 | 17 | 17 | oui |
| s02_impact_t01 | s02 | impact | hardware | 2357 | 118.8 | 0 | 17 | 17 | oui |
| s03_stationary_t01 | s03 | stationary | hardware | 2356 | 118.9 | 0 | 17 | 17 | oui |
| s03_periodic_t01 | s03 | periodic | hardware | 2354 | 118.8 | 3 | 17 | 13 | oui |
| s03_impact_t01 | s03 | impact | hardware | 2355 | 118.8 | 1 | 17 | 15 | oui |
| s04_stationary_t01 | s04 | stationary | hardware | 2355 | 118.8 | 0 | 17 | 17 | oui |
| s04_impact_t01 | s04 | impact | hardware | 2356 | 118.8 | 0 | 17 | 17 | oui |
| s04_periodic_t01 | s04 | periodic | hardware | 2354 | 118.9 | 1 | 17 | 15 | oui |
| s05_stationary_t01 | s05 | stationary | hardware | 2353 | 118.7 | 2 | 17 | 16 | oui |
| s05_periodic_t01 | s05 | periodic | hardware | 2356 | 118.8 | 0 | 17 | 17 | oui |
| s05_impact_t01 | s05 | impact | hardware | 2356 | 118.9 | 0 | 17 | 17 | oui |

## Fenêtres valides par session et condition

| session_id | impact | periodic | stationary |
|---|---|---|---|
| s01 | 15 | 17 | 17 |
| s02 | 17 | 17 | 13 |
| s03 | 15 | 13 | 17 |
| s04 | 17 | 15 | 17 |
| s05 | 17 | 17 | 16 |

## Médianes des caractéristiques par condition (fenêtres valides)

| condition | rms_g | crest_factor | dominant_hz | band_power_g2 |
|---|---|---|---|---|
| impact | 0.01268 | 9.255 | 6.501 | 7.583e-06 |
| periodic | 0.03834 | 3.712 | 2.783 | 0.0002295 |
| stationary | 0.0006612 | 3.646 | 7.425 | 1.182e-07 |

Fenêtres invalides écartées : 15. Fenêtres à pic spectral ambigu : 0. Fenêtres à RMS nulle : 0.

