/*
  data_generation.ino : Partie 1, collecte de vibrations
  Carte : Arduino Nano 33 BLE Sense (originale : IMU LSM9DS1)

  Ce sketch lit l'accéléromètre et le gyroscope de la carte et envoie chaque mesure
  au PC par le port série, une ligne par mesure, au format CSV :

      t_us,ax_g,ay_g,az_g,gx_dps,gy_dps,gz_dps

  - t_us   : temps en microsecondes depuis le démarrage de la carte (micros())
  - ax..az : accélération en g (1 g = 9,81 m/s²)
  - gx..gz : vitesse de rotation en degrés par seconde

  L'étiquette (la classe de vibration) n'est PAS connue de la carte : c'est le script
  Python collect_data.py qui l'ajoute dans le nom du fichier (ex. repos_01.csv).

  Pour une Nano 33 BLE Sense Rev2 (IMU BMI270 + BMM150) : décommentez la ligne
  #define NANO_REV2 ci-dessous.
*/

// #define NANO_REV2

#ifdef NANO_REV2
#include <Arduino_BMI270_BMM150.h>   // IMU de la Rev2
#else
#include <Arduino_LSM9DS1.h>         // IMU de la carte originale
#endif

void setup() {
  Serial.begin(115200);
  while (!Serial) {}                 // attend que le PC ouvre le port série

  if (!IMU.begin()) {                // démarre l'IMU : arrêt si elle ne répond pas
    Serial.println("# ERREUR : IMU introuvable");
    while (true) {}
  }

  // Ligne d'en-tête : le PC l'utilise pour reconnaître le début des données.
  Serial.println("# data_generation 1.0");
  Serial.print("# frequence_acc_hz=");
  Serial.println(IMU.accelerationSampleRate());
  Serial.println("t_us,ax_g,ay_g,az_g,gx_dps,gy_dps,gz_dps");
}

void loop() {
  static float gx = 0, gy = 0, gz = 0;   // dernière valeur du gyroscope

  // On cadence la boucle sur l'accéléromètre : une ligne par nouvelle mesure.
  if (IMU.accelerationAvailable()) {
    float ax, ay, az;
    IMU.readAcceleration(ax, ay, az);
    if (IMU.gyroscopeAvailable()) {      // le gyroscope est lu quand il a une nouvelle valeur
      IMU.readGyroscope(gx, gy, gz);
    }

    Serial.print(micros());       Serial.print(',');
    Serial.print(ax, 5);          Serial.print(',');
    Serial.print(ay, 5);          Serial.print(',');
    Serial.print(az, 5);          Serial.print(',');
    Serial.print(gx, 3);          Serial.print(',');
    Serial.print(gy, 3);          Serial.print(',');
    Serial.println(gz, 3);
  }
}
