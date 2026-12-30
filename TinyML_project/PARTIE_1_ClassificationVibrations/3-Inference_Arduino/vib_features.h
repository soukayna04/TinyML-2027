// vib_features.h : calcul des 3 descripteurs d'une fenêtre de vibration (partie 1).
//
// Ce fichier est écrit en C++ standard (pas de bibliothèque Arduino) : il est compilé
// aussi bien par la carte que par un test sur PC (tests/test_features.cpp). Il doit donner
// les mêmes valeurs que la fonction `features()` du notebook training_vibrations.ipynb.
//
// Entrée : une fenêtre de kN mesures d'accélération (ax, ay, az) en g.
// Sortie : trois valeurs, calculées sur la norme de l'accélération « dynamique ».
//   1. rms_g    : valeur efficace, en g (intensité de la vibration)
//   2. crest    : facteur de crête = max / rms, sans unité (grand pour un choc isolé)
//   3. kurtosis : aplatissement = moyenne((m - moy)^4) / variance^2, sans unité
// Étapes :
//   a_k[i] = w[i][k] - moyenne_k          (on retire la gravité et l'inclinaison de la carte)
//   m[i]   = sqrt(a_x² + a_y² + a_z²)     (norme, en g : ne dépend pas de l'orientation)
//   rms    = sqrt(moyenne(m²))
// Calcul en simple précision (float, avec l'unité de calcul flottant de la carte). Une première version
// en double précision prenait 7 ms par fenêtre sur la carte, plus qu'une période d'échantillonnage (8,4 ms) :
// des mesures étaient perdues pendant le calcul. Pour garder la précision, les mesures sont d'abord décalées
// de la première mesure de la fenêtre (la gravité, proche de 1 g, masquerait sinon les petites variations).
#pragma once
#include <math.h>
#include <stdint.h>

namespace vib {

constexpr int kN = 128;              // mesures par fenêtre (environ 1,1 s à 115 Hz)
constexpr int kHop = 64;             // une classification toutes les 64 nouvelles mesures
constexpr int kNumFeatures = 3;
constexpr double kEpsRms = 1e-9;     // sous ce rms, le facteur de crête vaut 0
constexpr double kEpsVar = 1e-18;    // sous cette variance, le kurtosis vaut 0
constexpr double kLogEpsRms = 1e-6;  // log10(rms + 1e-6) : évite log10(0)
constexpr float kGapFactor = 1.8f;   // intervalle > 1,8 x médiane = mesure perdue

struct Features {
  double rms_g;
  double crest;
  double kurtosis;
};

// w[i][0..2] = ax, ay, az de la i-ème mesure de la fenêtre.
inline Features compute(const float (*w)[3]) {
  const float off[3] = {w[0][0], w[0][1], w[0][2]};   // décalage : améliore la précision en float
  float mean[3] = {0.0f, 0.0f, 0.0f};                 // moyenne des mesures décalées
  for (int i = 0; i < kN; ++i)
    for (int k = 0; k < 3; ++k) mean[k] += w[i][k] - off[k];
  for (int k = 0; k < 3; ++k) mean[k] /= kN;

  float m[kN];
  float sum_m = 0.0f, sum_m2 = 0.0f, max_m = 0.0f;
  for (int i = 0; i < kN; ++i) {
    float s = 0.0f;
    for (int k = 0; k < 3; ++k) {
      const float d = (w[i][k] - off[k]) - mean[k];
      s += d * d;
    }
    m[i] = sqrtf(s);
    sum_m += m[i];
    sum_m2 += s;
    if (m[i] > max_m) max_m = m[i];
  }
  Features f;
  const float rms = sqrtf(sum_m2 / kN);
  f.rms_g = rms;
  f.crest = rms > static_cast<float>(kEpsRms) ? max_m / rms : 0.0f;

  const float mm = sum_m / kN;
  float v2 = 0.0f, v4 = 0.0f;
  for (int i = 0; i < kN; ++i) {
    const float d = m[i] - mm, d2 = d * d;
    v2 += d2;
    v4 += d2 * d2;
  }
  v2 /= kN;
  v4 /= kN;
  f.kurtosis = v2 > static_cast<float>(kEpsVar) ? v4 / (v2 * v2) : 0.0f;
  return f;
}

// Entrées brutes du réseau, avant standardisation : {log10(rms + eps), crest, kurtosis}.
inline void raw_inputs(const Features& f, float out[kNumFeatures]) {
  out[0] = static_cast<float>(log10(f.rms_g + kLogEpsRms));
  out[1] = static_cast<float>(f.crest);
  out[2] = static_cast<float>(f.kurtosis);
}

// Une fenêtre est valide si le temps croît strictement et si aucun intervalle ne dépasse
// kGapFactor x la médiane des intervalles (sinon une mesure a été perdue).
// t_us : instants des mesures en microsecondes (micros()), du plus ancien au plus récent.
inline bool window_valid(const uint32_t* t_us) {
  uint32_t dt[kN - 1];
  for (int i = 0; i < kN - 1; ++i) {
    dt[i] = t_us[i + 1] - t_us[i];                      // soustraction non signée : sûre au débordement de micros()
    if (dt[i] == 0 || dt[i] > 0x7FFFFFFFu) return false;  // temps qui n'avance pas ou qui recule
  }
  // médiane par dichotomie : plus petite valeur v telle qu'au moins la moitié des dt sont <= v
  uint32_t lo = 0xFFFFFFFFu, hi = 0;
  for (int i = 0; i < kN - 1; ++i) {
    if (dt[i] < lo) lo = dt[i];
    if (dt[i] > hi) hi = dt[i];
  }
  while (lo < hi) {
    const uint32_t mid = lo + (hi - lo) / 2;
    int count = 0;
    for (int i = 0; i < kN - 1; ++i) count += dt[i] <= mid;
    if (count >= (kN - 1 + 1) / 2) hi = mid; else lo = mid + 1;
  }
  for (int i = 0; i < kN - 1; ++i)
    if (dt[i] > kGapFactor * static_cast<float>(lo)) return false;
  return true;
}

}  // namespace vib
