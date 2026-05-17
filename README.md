# 🏥 Sistem Klasifikasi Limbah Medis Berbahaya
### Real-time Medical Waste Classification using Edge AI on ESP32-S3

![Platform](https://img.shields.io/badge/Platform-ESP32--S3-blue)
![Framework](https://img.shields.io/badge/Framework-Arduino%20IDE-teal)
![ML](https://img.shields.io/badge/ML-Edge%20Impulse-purple)
![Model](https://img.shields.io/badge/Model-FOMO%20MobileNetV2%200.1-orange)
![F1 Score](https://img.shields.io/badge/F1%20Score-98.9%25-brightgreen)
![Dataset](https://img.shields.io/badge/Dataset-266%20images-yellow)

---

## 📌 Deskripsi

Sistem klasifikasi limbah medis berbahaya secara **real-time** menggunakan computer vision yang berjalan langsung di edge device ESP32-S3 — tanpa koneksi internet atau server eksternal. Model ditraining menggunakan **Edge Impulse** dengan dataset gambar nyata yang dikumpulkan secara mandiri di lingkungan FIKES.

Sistem mendeteksi 5 jenis limbah medis, mengkategorikannya menjadi 2 kelompok pemilahan, menggerakkan servo secara otomatis, dan menampilkan hasil di layar OLED secara real-time.

---

## 🎯 Latar Belakang

Pengelolaan limbah medis yang tidak tepat berisiko menyebabkan infeksi dan pencemaran lingkungan. Project ini bertujuan membantu proses pemilahan limbah medis di fasilitas kesehatan secara otomatis menggunakan teknologi **TinyML / Edge AI** yang efisien dan hemat biaya.

---

## ✨ Fitur

- ✅ Real-time object detection langsung di MCU (tanpa cloud)
- ✅ 5 kelas limbah medis spesifik
- ✅ Pemilahan otomatis via servo motor
- ✅ Hasil ditampilkan di OLED real-time
- ✅ Multi-frame stabilizer (5 frame konsisten) untuk mengurangi false detection
- ✅ Confidence threshold (≥60%) untuk filter deteksi lemah
- ✅ Model quantized int8 — dioptimasi untuk resource MCU terbatas
- ✅ Fallback detection jika objek kedua tidak terdeteksi

---

## 🗂️ Kategori Pemilahan

| Kategori | Jenis Limbah | Servo |
|----------|-------------|-------|
| **Kategori 1** — Berbahaya Tajam/Cair | Vial, Jarum Suntik, Ampul | 0° |
| **Kategori 2** — Berbahaya Non-Tajam | Masker, Handscoon | 180° |

---

## 📊 Model Performance

| Metrik | Nilai |
|--------|-------|
| **F1 Score (validation)** | **98.9%** |
| Precision (non-background) | 0.98 |
| Recall (non-background) | 1.00 |
| Inference time | 266 ms |
| Peak RAM usage | 52.2 KB |
| Flash usage | 69.0 KB |
| Quantization | int8 |
| Engine | EON™ Compiler (RAM optimized) |

### Confusion Matrix (Validation Set)

|  | BACKGR | AMPUL | HANDSCO | MASKER | SUNTIK | VIAL |
|--|:------:|:-----:|:-------:|:------:|:------:|:----:|
| **BACKGR** | **100%** | 0% | 0% | 0% | 0% | 0% |
| **AMPUL** | 0% | **100%** | 0% | 0% | 0% | 0% |
| **HANDSCO** | 0% | 0% | **100%** | 0% | 0% | 0% |
| **MASKER** | 0% | 0% | 0% | **100%** | 0% | 0% |
| **SUNTIK** | 0% | 0% | 0% | 0% | **95%** | 0% |
| **VIAL** | 0% | 0% | 0% | 0% | 0% | **100%** |

---

## 📁 Dataset

| Kelas | Jumlah Gambar |
|-------|:------------:|
| Ampul | 34 |
| Handscoon | 65 |
| Masker | 30 |
| Jarum Suntik | 50 |
| Vial | 35 |
| **Total** | **266 (214 train + 52 test)** |

**Split:** 80% Training / 20% Testing  
**Preprocessing:** RGB → Grayscale → Resize 48×48px (Squash)  
**Data Augmentation:** ✅ Aktif

---

## 🧠 Arsitektur Model

```
Input Layer — 2,304 features (48×48 grayscale)
        ↓
FOMO (Faster Objects, More Objects) MobileNetV2 0.1
        ↓
Output Layer — 5 classes
(ampul, handscoon, masker, suntik, vial)
```

**Training settings:**
- Cycles: 200
- Learning rate: 0.001
- Target: Espressif ESP-EYE / ESP32-S3

---

## 🔧 Hardware

| Komponen | Spesifikasi |
|----------|------------|
| Mikrokontroler | ESP32-S3 dengan kamera OV2640 |
| Display | OLED SH1106 128×64 (I2C) |
| Aktuator | Servo Motor |

### Wiring

| ESP32-S3 Pin | Komponen |
|:------------:|----------|
| GPIO38 (SDA) | OLED SDA |
| GPIO39 (SCL) | OLED SCL |
| GPIO48 | Servo Signal |
| 3.3V | OLED VCC |
| GND | OLED GND, Servo GND |

> 📷 Lihat foto hardware di [`docs/hardware.jpg`](docs/hardware.jpg)

---

## 📦 Dependencies

| Library | Cara Install |
|---------|-------------|
| `trash_inferencing` | Download dari Edge Impulse → Deploy → Arduino Library |
| `eloquent_esp32cam` | Arduino Library Manager |
| `Adafruit_GFX` | Arduino Library Manager |
| `Adafruit_SH110X` | Arduino Library Manager |
| `ESP32Servo` | Arduino Library Manager |

---

## 🚀 Cara Penggunaan

### 1. Clone repo ini
```bash
git clone https://github.com/YOUR_USERNAME/sampah-fikes-classification.git
cd sampah-fikes-classification
```

### 2. Download Edge Impulse Library
- Buka [Edge Impulse Studio](https://studio.edgeimpulse.com)
- Masuk ke project **Fauzaan / trash**
- Klik **Deployment → Arduino Library → Build**
- Extract hasil download, lalu import ke Arduino IDE:  
  `Sketch → Include Library → Add .ZIP Library`

### 3. Install dependencies
Di Arduino IDE, buka **Library Manager** dan install:
- `eloquent_esp32cam`
- `Adafruit GFX Library`
- `Adafruit SH110X`
- `ESP32Servo`

### 4. Upload kode
- Buka `src/esp32-s3-cam-wroom.ino`
- Pilih board: **ESP32S3 Dev Module**
- Upload ke ESP32-S3

### 5. Jalankan sistem
- Arahkan kamera ke objek limbah medis
- Sistem mendeteksi → OLED menampilkan kategori → servo bergerak otomatis

---

## ⚙️ Cara Kerja Sistem

```
Kamera capture frame
        ↓
FOMO inference (±266ms)
        ↓
Filter confidence (≥60%)
        ↓
Multi-frame stabilizer (5× frame konsisten)
        ↓
Deteksi objek pertama → catat label
        ↓
Tunggu deteksi objek kedua (max 2.5 detik)
        ↓
Tentukan kategori berdasarkan kombinasi
        ↓
Tampilkan di OLED + gerakkan servo
        ↓
Reset → siap deteksi berikutnya
```

---

## 📂 Struktur Repo

```
sampah-fikes-classification/
├── src/
│   └── esp32-s3-cam-wroom.ino   # Kode utama Arduino
├── docs/
│   ├── hardware.jpg              # Foto hardware asli
│   ├── confusion_matrix.png      # Screenshot Edge Impulse
│   ├── dataset_overview.png      # Screenshot dataset
│   └── model_performance.png     # Screenshot model metrics
├── .gitignore
└── README.md
```

---

## ⚠️ Limitasi & Pengembangan

**Limitasi saat ini:**
- Dataset relatif kecil (30–65 gambar/kelas) — performa bisa menurun pada kondisi pencahayaan ekstrem atau sudut yang sangat berbeda
- Jarum suntik (SUNTIK) memiliki F1 score 0.95 — paling rendah, perlu data tambahan

**Rencana pengembangan:**
- Tambah jumlah dataset per kelas
- Tambah variasi sudut dan pencahayaan saat pengambilan gambar
- Integrasi conveyor belt untuk sistem pemilahan yang lebih lengkap
- Tambah logging data via WiFi

---

## 👤 Author

**Fauzaan**  
Edge Impulse Project: `Fauzaan / trash`  
Target Device: Espressif ESP-EYE (ESP32-S3)
