/*******************************************************
 * Sistem Klasifikasi Limbah Medis Berbahaya
 * Real-time Medical Waste Classification using Edge AI
 *
 * Hardware  : ESP32-S3 + OV2640 Camera
 * Display   : OLED SH1106 128x64 (I2C)
 * Aktuator  : Servo Motor
 * Framework : Arduino IDE
 * Model     : FOMO MobileNetV2 0.1 via Edge Impulse
 *
 * Kategori Pemilahan:
 *   Kategori 1 (Berbahaya Tajam/Cair) : Vial, Jarum Suntik, Ampul → Servo 0°
 *   Kategori 2 (Berbahaya Non-Tajam)  : Masker, Handscoon          → Servo 180°
 *
 * Author  : Fauzaan
 * Date    : November 2025
 *******************************************************/

#include <trash_inferencing.h>
#include <eloquent_esp32cam.h>
#include <eloquent_esp32cam/edgeimpulse/fomo.h>

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>
#include <ESP32Servo.h>

using eloq::camera;
using eloq::ei::fomo;

// ============================================================
//  PIN CONFIGURATION
// ============================================================
#define SERVO_PIN    48
#define OLED_SDA     38
#define OLED_SCL     39

// ============================================================
//  OLED CONFIGURATION
// ============================================================
#define SCREEN_WIDTH  128
#define SCREEN_HEIGHT  64
#define OLED_ADDR    0x3C

// ============================================================
//  TIMING CONFIGURATION
// ============================================================
const unsigned long DISPLAY_DURATION_MS          = 3000UL;  // Lama tampil hasil di OLED
const unsigned long SERVO_DURATION_MS            = 900UL;   // Lama servo bergerak
const unsigned long WAIT_FOR_SECOND_DETECT_MS    = 2500UL;  // Timeout tunggu deteksi ke-2

// ============================================================
//  DETECTION CONFIGURATION
// ============================================================
const int   STABLE_FRAMES_REQUIRED = 5;    // Jumlah frame konsisten sebelum dianggap valid
const float MIN_CONFIDENCE         = 0.60; // Minimum confidence (60%)

// ============================================================
//  OBJECT & DISPLAY INIT
// ============================================================
Adafruit_SH1106G display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);
Servo sorterServo;
bool oledReady = false;

// ============================================================
//  WASTE CATEGORIES
// ============================================================
// Kategori 1: Berbahaya tajam/cair → servo ke 0°
const String CAT1[] = {"vial", "jarum", "ampul"};
const int    CAT1_SIZE = 3;

// Kategori 2: Berbahaya non-tajam → servo ke 180°
const String CAT2[] = {"masker", "handscoon"};
const int    CAT2_SIZE = 2;

// ============================================================
//  STATE VARIABLES
// ============================================================
String stableLabel    = "";
int    stableCount    = 0;

String firstLabel     = "";
String secondLabel    = "";
unsigned long firstDetectedAt = 0;

bool waitingForSecond = false;
bool busyDisplaying   = false;

// ============================================================
//  HELPER FUNCTIONS
// ============================================================

/**
 * Cek apakah label ada di dalam array kategori
 */
bool isInCategory(const String &label, const String arr[], int size) {
  for (int i = 0; i < size; i++) {
    if (label.equalsIgnoreCase(arr[i])) return true;
  }
  return false;
}

/**
 * Tentukan kategori berdasarkan 2 deteksi
 * Return: 1, 2, atau 0 (tidak dikenali)
 */
int determineCategory(const String &a, const String &b) {
  bool a_cat1 = isInCategory(a, CAT1, CAT1_SIZE);
  bool a_cat2 = isInCategory(a, CAT2, CAT2_SIZE);
  bool b_cat1 = isInCategory(b, CAT1, CAT1_SIZE);
  bool b_cat2 = isInCategory(b, CAT2, CAT2_SIZE);

  if (a_cat1 && b_cat1) return 1;
  if (a_cat2 && b_cat2) return 2;
  if (a_cat1 || b_cat1) return 1; // fallback: salah satu kategori 1
  if (a_cat2 || b_cat2) return 2; // fallback: salah satu kategori 2
  return 0;
}

/**
 * Tampilkan satu baris teks di OLED (ukuran 2)
 */
void showOLED(const char *line1) {
  if (!oledReady) return;
  display.clearDisplay();
  display.setTextSize(2);
  display.setCursor(10, 20);
  display.println(line1);
  display.display();
}

/**
 * Tampilkan dua baris teks di OLED
 */
void showOLED2(const char *line1, const char *line2) {
  if (!oledReady) return;
  display.clearDisplay();
  display.setTextSize(2);
  display.setCursor(0, 5);
  display.println(line1);
  display.setTextSize(1);
  display.setCursor(0, 40);
  display.println(line2);
  display.display();
}

// ============================================================
//  PROCESS RESULT
// ============================================================
void processResult() {
  waitingForSecond = false;
  busyDisplaying   = true;

  int category   = determineCategory(firstLabel, secondLabel);
  int servoAngle = 90;
  const char *displayText    = "Default";
  const char *displaySubtext = "Tidak dikenal";

  if (category == 1) {
    servoAngle   = 0;
    displayText  = "Kategori 1";
    displaySubtext = (firstLabel + " + " + secondLabel).c_str();
  } else if (category == 2) {
    servoAngle   = 180;
    displayText  = "Kategori 2";
    displaySubtext = (firstLabel + " + " + secondLabel).c_str();
  }

  Serial.printf("[RESULT] %s | %s + %s | Servo: %d deg\n",
                displayText, firstLabel.c_str(), secondLabel.c_str(), servoAngle);

  // Tampilkan di OLED
  showOLED2(displayText, displaySubtext);

  // Gerakkan servo
  sorterServo.write(servoAngle);
  delay(SERVO_DURATION_MS);
  sorterServo.write(90); // Kembali ke posisi tengah

  // Tunggu sampai display selesai
  delay(DISPLAY_DURATION_MS - SERVO_DURATION_MS);

  // Reset
  showOLED("Menunggu...");
  firstLabel    = "";
  secondLabel   = "";
  stableLabel   = "";
  stableCount   = 0;
  busyDisplaying = false;
}

// ============================================================
//  SETUP
// ============================================================
void setup() {
  delay(2000);
  Serial.begin(115200);
  Serial.println("=== Sistem Klasifikasi Limbah Medis ===");

  // --- Servo Init ---
  sorterServo.setPeriodHertz(50);
  sorterServo.attach(SERVO_PIN, 500, 2400);
  sorterServo.write(90);
  Serial.println("[OK] Servo ready");

  // --- OLED Init ---
  Wire.begin(OLED_SDA, OLED_SCL);
  if (display.begin(OLED_ADDR, true)) {
    oledReady = true;
    display.setTextColor(SH110X_WHITE);
    showOLED("Menunggu...");
    Serial.println("[OK] OLED ready");
  } else {
    Serial.println("[WARN] OLED init failed — continuing without display");
  }

  // --- Camera Init ---
  camera.pinout.wroom_s3();
  camera.brownout.disable();
  camera.resolution.yolo();
  camera.pixformat.rgb565();

  while (!camera.begin().isOk()) {
    Serial.println("[ERR] Camera: " + String(camera.exception.toString()));
    delay(500);
  }
  Serial.println("[OK] Camera ready");
  Serial.println("=== Sistem Siap ===");
}

// ============================================================
//  MAIN LOOP
// ============================================================
void loop() {

  // Jangan proses saat sedang menampilkan hasil
  if (busyDisplaying) {
    delay(30);
    return;
  }

  // Capture frame
  if (!camera.capture().isOk()) return;

  // Jalankan inferensi
  if (!fomo.run().isOk()) return;

  // ---------- Tidak ada objek terdeteksi ----------
  if (!fomo.foundAnyObject()) {
    stableCount = 0;
    stableLabel = "";

    // Fallback: jika sudah menunggu deteksi ke-2 terlalu lama
    if (waitingForSecond && millis() - firstDetectedAt > WAIT_FOR_SECOND_DETECT_MS) {
      Serial.println("[FALLBACK] Timeout — gunakan deteksi tunggal");
      secondLabel = firstLabel;
      processResult();
    }
    return;
  }

  // ---------- Ambil label & confidence ----------
  String currentLabel = String(fomo.first.label);
  float  confidence   = fomo.first.proba;

  // Filter confidence rendah
  if (confidence < MIN_CONFIDENCE) {
    Serial.printf("[SKIP] Low confidence: %s (%.2f)\n", currentLabel.c_str(), confidence);
    return;
  }

  // ---------- Stabilizer: harus N frame konsisten ----------
  if (currentLabel == stableLabel) {
    stableCount++;
  } else {
    stableLabel = currentLabel;
    stableCount = 1;
  }

  if (stableCount < STABLE_FRAMES_REQUIRED) {
    Serial.printf("[STABILIZING] %s (%d/%d)\n",
                  currentLabel.c_str(), stableCount, STABLE_FRAMES_REQUIRED);
    return;
  }

  Serial.printf("[DETECTED] %s (%.2f)\n", currentLabel.c_str(), confidence);

  // ---------- Deteksi Pertama ----------
  if (!waitingForSecond) {
    firstLabel        = stableLabel;
    waitingForSecond  = true;
    firstDetectedAt   = millis();
    stableCount       = 0; // reset agar bisa deteksi objek kedua
    Serial.printf("[FIRST] %s — menunggu objek kedua...\n", firstLabel.c_str());
    return;
  }

  // ---------- Deteksi Kedua ----------
  secondLabel = stableLabel;
  Serial.printf("[SECOND] %s\n", secondLabel.c_str());
  processResult();
}
