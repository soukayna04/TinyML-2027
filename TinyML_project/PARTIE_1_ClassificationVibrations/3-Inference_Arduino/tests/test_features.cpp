// Test sur PC : vib_features.h (le code de la carte) doit retrouver les descripteurs calculés
// par Python sur les 6 fenêtres de référence de golden.h, et appliquer la règle de validité.
//
//   g++ -std=c++17 -O2 -ffp-contract=off -I.. tests/test_features.cpp -o /tmp/test_features && /tmp/test_features
// (à lancer depuis 3-Inference_Arduino/)
#include <cstdio>
#include <cmath>
#include <cstdint>

#include "vib_features.h"
#include "model_params.h"
#include "golden.h"

static int echecs = 0;
#define VERIFIER(cond, ...) do { if (!(cond)) { ++echecs; std::printf("ECHEC : "); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)

static bool proche(double a, double b, double rel) { return std::fabs(a - b) <= rel * std::fabs(b) + 1e-12; }

int main() {
  double ecart_max = 0.0;
  for (int g = 0; g < kNumGolden; ++g) {
    const vib::Features f = vib::compute(kGoldenWin[g]);
    const double got[3] = {f.rms_g, f.crest, f.kurtosis};
    for (int i = 0; i < 3; ++i) {
      const double e = std::fabs(got[i] - kGoldenFeat[g][i]) / (std::fabs(kGoldenFeat[g][i]) + 1e-12);
      if (e > ecart_max) ecart_max = e;
      VERIFIER(proche(got[i], kGoldenFeat[g][i], 1e-4), "%s descripteur %d : C++ %.12g, Python %.12g", kGoldenName[g], i, got[i], kGoldenFeat[g][i]);
    }
    std::printf("%-24s rms=%.6f crest=%.4f kurt=%.4f  OK\n", kGoldenName[g], f.rms_g, f.crest, f.kurtosis);
  }
  std::printf("écart relatif maximal C++ / Python : %.3g\n", ecart_max);

  // Règle de validité. Intervalle nominal : 9 ms (9000 us).
  uint32_t t[vib::kN];
  auto cadence_reguliere = [&](uint32_t debut) { for (int i = 0; i < vib::kN; ++i) t[i] = debut + 9000u * i; };
  auto decaler_apres = [&](int i0, uint32_t extra) { for (int i = i0; i < vib::kN; ++i) t[i] += extra; };

  cadence_reguliere(1000u);
  VERIFIER(vib::window_valid(t), "cadence régulière rejetée");
  cadence_reguliere(1000u); decaler_apres(60, 6000u);    // un intervalle de 15 ms = 1,67 x : gigue acceptée
  VERIFIER(vib::window_valid(t), "gigue de 1,67 x rejetée");
  cadence_reguliere(1000u); decaler_apres(60, 9000u);    // un intervalle de 18 ms = 2 x : mesure perdue
  VERIFIER(!vib::window_valid(t), "mesure perdue non détectée");
  cadence_reguliere(1000u); t[50] = t[49];               // le temps n'avance pas
  VERIFIER(!vib::window_valid(t), "temps constant accepté");
  cadence_reguliere(1000u); t[50] = t[49] - 5u;          // le temps recule
  VERIFIER(!vib::window_valid(t), "temps qui recule accepté");
  cadence_reguliere(4294967295u - 300000u);              // micros() déborde au milieu de la fenêtre
  VERIFIER(vib::window_valid(t), "débordement de micros() rejeté");
  std::printf("règle de validité : 6 cas vérifiés\n");

  std::printf(echecs == 0 ? "TOUS LES TESTS OK\n" : "%d ECHEC(S)\n", echecs);
  return echecs == 0 ? 0 : 1;
}
