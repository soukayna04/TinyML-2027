/*
  inference_vibrations.ino : Partie 1, reconnaissance de vibrations en direct
  Carte : Arduino Nano 33 BLE Sense (originale : IMU LSM9DS1 ; Rev2 : IMU BMI270)

  Ce que fait le sketch
    1. Au démarrage, il charge le modèle TensorFlow Lite (model_data.h) et REJOUE 6 fenêtres de
       référence (golden.h) : il recalcule les descripteurs et la sortie du réseau et les compare
       aux valeurs calculées par Python. Si l'un des écarts est trop grand, il affiche
       « REPLAY STATUT ECHEC » : le prétraitement de la carte n'est alors pas celui de
       l'entraînement et il ne faut pas se fier au résultat « live ».
    2. Ensuite, il lit l'accéléromètre en continu. Toutes les 64 nouvelles mesures, il classe les
       128 dernières (environ 1,1 s) en : repos / choc / vibration_telephone.
    3. Chaque classification est affichée sur le port série (115200 bauds).

  Commandes (à taper dans le moniteur série ou à envoyer par pyserial) :
    R  rejoue les vecteurs de référence       L  met le direct en pause / le relance

  Fichiers :
    vib_features.h   calcul des 3 descripteurs (identique au notebook, testé sur PC)
    model_data.h     modèle .tflite sous forme de tableau d'octets   (généré par le notebook)
    model_params.h   moyenne, écart-type, noms de classes             (généré par le notebook)
    golden.h         fenêtres de référence et valeurs attendues       (généré par le notebook)

  Bibliothèques : Arduino_TensorFlowLite, Arduino_LSM9DS1 (ou Arduino_BMI270_BMM150 pour la Rev2).
*/

#include <TensorFlowLite.h>

#include "vib_features.h"
#include "model_data.h"
#include "model_params.h"
#include "golden.h"
#include "tensorflow/lite/micro/micro_interpreter.h"
#include "tensorflow/lite/micro/micro_mutable_op_resolver.h"
#include "tensorflow/lite/schema/schema_generated.h"

// ---- Choix de l'IMU selon la révision de la carte -----------------------------------
// Nano 33 BLE Sense originale : rien à changer (LSM9DS1).
// Nano 33 BLE Sense Rev2      : décommentez la ligne suivante (BMI270),
//                               ou compilez avec REV=rev2 ./TinyML_project/tools/sketch.sh ...
// #define NANO_REV2
#if defined(NANO_REV2)
#include <Arduino_BMI270_BMM150.h>
static const char kImuName[] = "BMI270";
static const char kBoardRevision[] = "rev2";
#else
#include <Arduino_LSM9DS1.h>
static const char kImuName[] = "LSM9DS1";
static const char kBoardRevision[] = "original";
#endif

// ---- Réglages -----------------------------------------------------------------------
static const char kFirmware[] = "inference_vibrations 1.0";
static const int kArenaSize = 4096;            // mémoire de travail du réseau, en octets
static const float kMinConfidence = 0.6f;      // en dessous : la décision est marquée « incertain »
static const float kTolFeature = 1e-4f;        // écart relatif toléré sur les descripteurs (replay)
static const float kTolProba = 1e-3f;          // écart absolu toléré sur les probabilités (replay)

alignas(16) static uint8_t tensor_arena[kArenaSize];
static tflite::MicroInterpreter* interpreter = nullptr;
static TfLiteTensor* input = nullptr;
static TfLiteTensor* output = nullptr;
static const char* init_error = nullptr;

// Tampon circulaire des dernières mesures (mode direct)
static float ring[vib::kN][3];
static uint32_t ring_t[vib::kN];
static uint32_t n_samples = 0;     // mesures reçues depuis le début du direct
static uint32_t since_last = 0;    // mesures reçues depuis la dernière classification
static bool live = true;
static bool imu_ok = false;
static float win[vib::kN][3];      // copie de la fenêtre en ordre chronologique
static uint32_t win_t[vib::kN];

// ---------- modèle ----------

static const char* init_model() {
  const tflite::Model* model = tflite::GetModel(g_model);
  if (model->version() != TFLITE_SCHEMA_VERSION) return "schema_incompatible";
  static tflite::MicroMutableOpResolver<2> resolver;   // exactement les opérateurs du modèle
  if (resolver.AddFullyConnected() != kTfLiteOk) return "resolver_fully_connected";
  if (resolver.AddSoftmax() != kTfLiteOk) return "resolver_softmax";
  static tflite::MicroInterpreter static_interpreter(model, resolver, tensor_arena, kArenaSize);
  interpreter = &static_interpreter;
  if (interpreter->AllocateTensors() != kTfLiteOk) return "AllocateTensors (arena trop petite ?)";
  input = interpreter->input(0);
  output = interpreter->output(0);
  if (input->type != kTfLiteFloat32 || output->type != kTfLiteFloat32) return "type_tenseur (float32 attendu)";
  if (input->dims->data[input->dims->size - 1] != vib::kNumFeatures) return "dimension_entree";
  if (output->dims->data[output->dims->size - 1] != kNumClasses) return "dimension_sortie";
  return nullptr;
}

// Fenêtre brute -> descripteurs -> standardisation -> réseau -> probabilités.
// f[3] reçoit rms, crest, kurtosis ; p[kNumClasses] reçoit les probabilités.
// Retourne la classe de probabilité maximale, ou -1 si l'inférence échoue.
static int classify(const float (*w)[3], double* f, float* p, uint32_t* feat_us, uint32_t* invoke_us) {
  uint32_t t0 = micros();
  const vib::Features ft = vib::compute(w);
  f[0] = ft.rms_g; f[1] = ft.crest; f[2] = ft.kurtosis;
  float raw[vib::kNumFeatures];
  vib::raw_inputs(ft, raw);
  for (int i = 0; i < vib::kNumFeatures; ++i) input->data.f[i] = (raw[i] - kMean[i]) / kStd[i];
  *feat_us = micros() - t0;

  t0 = micros();
  const bool ok = interpreter->Invoke() == kTfLiteOk;
  *invoke_us = micros() - t0;
  if (!ok) return -1;
  int best = 0;
  for (int c = 0; c < kNumClasses; ++c) {
    p[c] = output->data.f[c];
    if (p[c] > p[best]) best = c;
  }
  return best;
}

// ---------- REPLAY : prétraitement de la carte = prétraitement de Python ----------

static bool rel_ok(double got, double expected) {
  return fabs(got - expected) <= kTolFeature * fabs(expected) + 1e-12;
}

static void replay() {
  Serial.println("REPLAY debut");
  Serial.println("nom,rms_g,crest,kurtosis,features,ecart_proba_max,classe,attendu,feat_us,invoke_us,statut");
  int n_ok = 0;
  uint32_t feat_max = 0, inv_max = 0;
  for (int g = 0; g < kNumGolden; ++g) {
    double f[3];
    float p[kNumClasses];
    uint32_t feat_us, invoke_us;
    const int label = classify(kGoldenWin[g], f, p, &feat_us, &invoke_us);
    int expected = 0;
    for (int c = 1; c < kNumClasses; ++c) if (kGoldenP[g][c] > kGoldenP[g][expected]) expected = c;
    const bool feat_ok = rel_ok(f[0], kGoldenFeat[g][0]) && rel_ok(f[1], kGoldenFeat[g][1]) && rel_ok(f[2], kGoldenFeat[g][2]);
    float dp = 0.0f;
    for (int c = 0; c < kNumClasses; ++c) dp = max(dp, fabsf(p[c] - kGoldenP[g][c]));
    const bool ok = label >= 0 && feat_ok && dp <= kTolProba && label == expected;
    n_ok += ok;
    feat_max = max(feat_max, feat_us);
    inv_max = max(inv_max, invoke_us);

    Serial.print(kGoldenName[g]);  Serial.print(',');
    Serial.print(f[0], 6);         Serial.print(',');
    Serial.print(f[1], 4);         Serial.print(',');
    Serial.print(f[2], 4);         Serial.print(',');
    Serial.print(feat_ok ? "OK" : "ECART"); Serial.print(',');
    Serial.print(dp, 6);           Serial.print(',');
    Serial.print(label >= 0 ? kLabels[label] : "erreur"); Serial.print(',');
    Serial.print(kLabels[expected]); Serial.print(',');
    Serial.print(feat_us);         Serial.print(',');
    Serial.print(invoke_us);       Serial.print(',');
    Serial.println(ok ? "OK" : "ECART");
  }
  Serial.print("REPLAY RESUME n="); Serial.print(kNumGolden);
  Serial.print(" ok=");             Serial.print(n_ok);
  Serial.print(" feat_us_max=");    Serial.print(feat_max);
  Serial.print(" invoke_us_max=");  Serial.println(inv_max);
  Serial.println(n_ok == kNumGolden ? "REPLAY STATUT OK" : "REPLAY STATUT ECHEC");
}

// ---------- DIRECT ----------

// Copie les 128 dernières mesures dans l'ordre chronologique (la plus ancienne d'abord).
static void snapshot_window() {
  const uint32_t start = n_samples % vib::kN;
  for (int i = 0; i < vib::kN; ++i) {
    const uint32_t j = (start + i) % vib::kN;
    win[i][0] = ring[j][0]; win[i][1] = ring[j][1]; win[i][2] = ring[j][2];
    win_t[i] = ring_t[j];
  }
}

static void live_step() {
  float ax, ay, az;
  if (!IMU.accelerationAvailable()) return;
  if (IMU.readAcceleration(ax, ay, az) != 1) return;
  const uint32_t j = n_samples % vib::kN;
  ring[j][0] = ax; ring[j][1] = ay; ring[j][2] = az;
  ring_t[j] = micros();
  ++n_samples;
  ++since_last;
  if (n_samples < static_cast<uint32_t>(vib::kN) || since_last < static_cast<uint32_t>(vib::kHop)) return;
  since_last = 0;

  snapshot_window();
  if (!vib::window_valid(win_t)) {     // mesure perdue ou temps non croissant : on ne classe pas
    Serial.println("LIVE fenetre_invalide (mesure perdue) : ignoree");
    return;
  }
  double f[3];
  float p[kNumClasses];
  uint32_t feat_us, invoke_us;
  const int label = classify(win, f, p, &feat_us, &invoke_us);
  if (label < 0) {
    Serial.println("ERREUR invoke");
    return;
  }
  const float span_s = (win_t[vib::kN - 1] - win_t[0]) / 1e6f;
  Serial.print("LIVE ");
  Serial.print(kLabels[label]);
  Serial.print(p[label] < kMinConfidence ? " (incertain)" : "");
  for (int c = 0; c < kNumClasses; ++c) {
    Serial.print(' '); Serial.print(kLabels[c]); Serial.print('='); Serial.print(p[c], 2);
  }
  Serial.print(" | rms="); Serial.print(f[0], 4);
  Serial.print(" crest="); Serial.print(f[1], 2);
  Serial.print(" kurt=");  Serial.print(f[2], 2);
  Serial.print(" fs=");    Serial.print((vib::kN - 1) / span_s, 1);
  Serial.print(" feat_us="); Serial.print(feat_us);
  Serial.print(" invoke_us="); Serial.println(invoke_us);
}

// ---------- démarrage et commandes ----------

static void print_header() {
  Serial.print("# firmware="); Serial.print(kFirmware);
  Serial.print(" board_revision="); Serial.print(kBoardRevision);
  Serial.print(" imu="); Serial.println(kImuName);
  Serial.print("# model_sha256="); Serial.println(g_model_sha256);
  Serial.print("# model_bytes="); Serial.print(g_model_len);
  Serial.print(" arena_size="); Serial.print(kArenaSize);
  if (init_error == nullptr) {
    Serial.print(" arena_used="); Serial.println(static_cast<unsigned long>(interpreter->arena_used_bytes()));
  } else {
    Serial.println();
    Serial.print("ERREUR init="); Serial.println(init_error);
  }
  if (!imu_ok) Serial.println("ERREUR imu_begin : IMU introuvable (carte Rev2 ? voir #define NANO_REV2)");
  Serial.println("# commandes : R = replay des vecteurs de reference, L = direct pause/reprise");
}

void setup() {
  Serial.begin(115200);
  const uint32_t t0 = millis();
  while (!Serial && millis() - t0 < 3000) {
  }
  imu_ok = IMU.begin();
  init_error = init_model();
  print_header();
  if (init_error == nullptr) replay();
  if (init_error == nullptr && imu_ok) Serial.println("LIVE debut (premiere classification apres 128 mesures, environ 1,2 s)");
}

void loop() {
  while (Serial.available() > 0) {
    const char c = Serial.read();
    if (c == 'R' || c == 'r') {
      print_header();
      if (init_error == nullptr) replay();
      n_samples = since_last = 0;      // le replay a pris du temps : on repart d'une fenêtre neuve
    } else if (c == 'L' || c == 'l') {
      live = !live;
      n_samples = since_last = 0;
      Serial.println(live ? "LIVE reprise" : "LIVE pause");
    }
  }
  if (live && init_error == nullptr && imu_ok) live_step();
}
