# Self-Balancing Robot Dua Roda Differential (Kelompok 13)
 
Laporan Final Project Praktikum Sistem Mikroprosesor dan Sistem Tertanam 2026/2027, Laboratorium B401, Departemen Teknik Komputer, Institut Teknologi Sepuluh Nopember (ITS).
 
> **Status Dokumen:** Draft laporan berdasarkan progres perakitan mekanik, elektronika, dan firmware sejauh ini. Bagian bertanda `[ISI ...]` disiapkan untuk dilengkapi segera setelah kalibrasi akhir, pengujian keseimbangan, dan pengambilan foto/video selesai.
 
---
 
## 1. Identitas Kelompok 13
 
| No | Nama Lengkap | NRP |
| :---: | :--- | :---: |
| 1 | Nicholas Benaya | 5024241050 |
| 2 | Jeff Rehobot Hasian Lumban Gaol | 5024241073 |
 
---
 
## 2. Latar Belakang dan Tujuan
 
Robot beroda dua sejajar secara alami bersifat tidak stabil karena bekerja seperti bandul terbalik (*inverted pendulum*). Pusat massa bodi dan baterai berada di atas poros putar kedua roda, sehingga begitu dilepas tanpa kendali aktif, bodi akan langsung condong dan jatuh ke depan atau ke belakang akibat gravitasi. Agar robot tetap berdiri, mikrokontroler harus membaca kemiringan bodi secara rutin lalu menggerakkan kedua roda searah kemiringan jatuh supaya titik tumpu selalu kembali ke bawah pusat massa.
 
Tujuan perancangan dan pembuatan robot ini adalah:
1. Membuat robot dua roda yang mampu berdiri tegak secara mandiri di titik start (titik biru) tanpa penyangga luar.
2. Mengendalikan robot untuk maju lurus melewati Checkpoint 1 serta bermanuver pada lintasan berkelok menuju Checkpoint 2 hingga Checkpoint 3 (Finish) menggunakan kendali jarak jauh berbasis Wi-Fi dari browser HP (`http://192.168.4.1`).
3. Menjaga respon kendali sudut dan roda tetap stabil pada frekuensi loop 200 Hz (interval 5 ms) sambil mematuhi batas ukuran maksimum praktikum (lebar <= 20 cm dan tinggi <= 30 cm).
 
---
 
## 3. Spesifikasi Hardware dan Bill of Materials (BOM)
 
Sasis robot dibangun dengan model menara tiga tingkat (*sandwich deck*) hasil cetak 3D PLA (`3d_print/*.stl`) yang disambung menggunakan tiang spacer M3 panjang 50 mm pada tiap tingkat.
 
- **Dimensi rancangan & rakitan aktual:**
  - Ukuran pelat deck 3D print (`base_deck`, `middle_pcb_deck`, `top_battery_deck`): `126 x 80 mm` (tebal `4.0 mm` pada lantai bawah, `3.6 mm` pada lantai tengah dan atas).
  - Tinggi total (lantai sampai puncak baterai 3x 18650 dengan 2 tingkat spacer `50 mm`): sekitar **`18,4 cm`** (memenuhi batas maks `30 cm`).
  - Lebar total (ujung luar roda kiri ke kanan dengan roda 65 mm + coupling 4 mm standar `18 mm`): sekitar **`17,7 - 18,8 cm`** (memenuhi batas maks `20 cm`).
 
### Tabel Komponen Aktual (BOM)
 
| No | Komponen Aktual | Spesifikasi Singkat | Sumber | Jumlah |
| :---: | :--- | :--- | :--- | :---: |
| 1 | Mikrokontroler | `ESP32-S3-DevKitC-1` *(dipakai pada rakitan aktual; alternatif yang juga didukung firmware: `ESP32 DevKit V1`)* | Milik pribadi / Pinjaman Lab B401 | 1 unit |
| 2 | Sensor IMU | Modul `MPU6500` (6-axis Accelerometer & Gyroscope, I2C `0x68`, `WHO_AM_I 0x70`), dipasang di lantai 2 (`middle_pcb_deck`) | Pinjaman Lab B401 | 1 unit |
| 3 | Motor DC | `JGA25-370` 12V Metal Gearbox `1000 RPM` *(kabel motor M1/M2 saja yang dipakai; encoder 6-pin tidak disambung)* | Pinjaman Lab B401 | 2 unit |
| 4 | Motor Driver | `L298N` Dual H-Bridge modul merah *(firmware juga mendukung `TB6612FNG` bila diganti)* | Pinjaman Lab B401 | 1 unit |
| 5 | Roda & Coupling | Roda kuning ban karet `65 mm` + Hex Brass Coupling lubang as `4 mm` | Beli Mandiri | 2 set |
| 6 | Baterai & Charger | `3x Baterai 18650` dirangkai seri (`11.1V` nominal / `12.6V` penuh) + Holder + Charger 18650 | Beli Mandiri | 1 set |
| 7 | Regulator Daya Logika | Step-Down Buck Converter `LM2596` (dikalibrasi output `5.00V`) | Beli Mandiri | 2 pcs *(1 pakai, 1 cadangan)* |
| 8 | Sasis 3D Print | 3 Deck (`base_deck`, `middle_pcb_deck`, `top_battery_deck`) + `2x jga25_motor_bracket` (PLA) | 3D Printer Bunker | 1 set |
| 9 | Spacer & Baut M3 | Spacer kuningan M3 `50 mm` (12 pcs; 8 dipakai) + Baut `M3 x 10 mm` + Mur M3 | Beli Mandiri | 1 set |
| 10 | PCB, Proteksi, & Kabel | Perfboard `7x9 cm` (2 pcs), Pin Female Header 1x40 (4 strip), Elko `1000uF/25V` (2 pcs), Saklar `I/O` 2-pin (2 pcs), Kabel Jumper M-F & F-F, Kabel daya 1 m, Double Tape, Cable Ties | Beli Mandiri | 1 paket |
 
### Rincian Biaya Pembelian Mandiri (Nota Berkat Elektronik, 10 Desember 2026)
 
| Jumlah | Nama Barang | Harga Satuan (Rp) | Subtotal (Rp) |
| :---: | :--- | ---: | ---: |
| 2 | Roda kuning | 8.500 | 17.000 |
| 2 | Step down LM2596 | 12.500 | 25.000 |
| 2 | Kapasitor 1000uF 25V | 1.500 | 3.000 |
| 2 | Saklar mini 2P | 1.000 | 2.000 |
| 2 | PCB bolong 7x9 | 17.500 | 35.000 |
| 4 | Header female 1x40 | 2.000 | 8.000 |
| 2 set | Jumper 20 cm | 15.000 | 30.000 |
| 1 m | Kabel tunggal 0,5 mm | 2.000 | 2.000 |
| 1 m | Kabel 3 mm | 3.000 | 3.000 |
| 12 | Spacer 5 cm | 3.500 | 42.000 |
| 30 set | Baut 3x10 + mur | 200 | 6.000 |
| 1 | Double tape | 10.500 | 10.500 |
| 3 | Baterai 18650 | 13.500 | 40.500 |
| 1 | Charger 3,7V 2P | 20.000 | 20.000 |
| 1 | Holder 3,7V 2P | 5.000 | 5.000 |
| 1 | Kabel ties 15 cm | 5.000 | 5.000 |
| | **Total** | | **254.000** |
 
Komponen pinjaman Lab B401 (motor, driver, IMU) tidak termasuk dalam biaya di atas. Hex coupling tidak tercantum pada nota ini. *(Isi harga hex coupling dan biaya cetak 3D bila ada: `[ISI]`)*
 
![Nota pembelian komponen](assets/nota.png)
 
### Dokumentasi Fisik Robot
 
| Tampak Atas | Tampak Depan |
| :---: | :---: |
| ![Tampak atas](assets/atas.png) | ![Tampak depan](assets/depan.png) |
 
| Tampak Samping | Tampak Belakang |
| :---: | :---: |
| ![Tampak samping](assets/samping.png) | ![Tampak belakang](assets/belakang.png) |
 
### Proses Pencetakan 3D Sasis
 
Seluruh komponen sasis (3 deck dan 2 bracket motor) disusun dalam satu plate dan dicetak dengan filamen Generic PLA (nozzle 0,4 mm, profil 0.20 mm Standard, infill 20% pola Gyroid; profil slicer Bambu Lab A1). Estimasi dari slicer: filamen 31,28 m (93,28 g) dengan waktu cetak total 3 jam 21 menit.
 
![Hasil slicing sasis](assets/slicing.png)
 
---
 
## 4. Arsitektur Sistem dan Wiring Diagram
 
### 4.a. Blok Diagram Sistem
 
Rakitan aktual berjalan **tanpa encoder** (mode tanpa encoder di firmware). Peredam gerak meluncur (*anti-drift*) memakai estimasi `filteredPwm` di firmware sebagai pengganti umpan balik kecepatan roda.
 
```mermaid
flowchart LR
    HP["Browser HP (Wi-Fi AP 192.168.4.1)"] <-->|"Perintah Kemudi, Tuning PID, Plotter (Core 0)"| ESP["ESP32-S3-DevKitC-1 (Dual-Core)"]
    IMU["Sensor IMU MPU6500"] -->|"Raw Accel & Gyro (I2C 400 kHz)"| ESP
    ESP -->|"Sinyal PWM 2 kHz & Pin Arah (Core 1, 200 Hz)"| DRV["Motor Driver L298N"]
    DRV -->|"Arus Daya Motor 12V"| MOT["2x Motor DC JGA25-370 (1000 RPM)"]
    MOT -->|"Perubahan Sudut Bodi"| IMU
```
 
### 4.b. Manajemen Daya (Pemisah Jalur Motor & Logika)
 
Saat kedua motor DC menarik arus awal atau mendadak membalik arah untuk menahan robot agar tidak jatuh, tegangan baterai dapat turun sesaat (*voltage dip*). Jika ESP32 dan sensor IMU mengambil daya tanpa isolasi yang baik, ESP32 mudah mengalami *brownout/reset* dan pembacaan I2C IMU terganggu. Karena itu, jalur catu daya dipecah menjadi dua cabang tepat setelah saklar utama `I/O` (saklar hanya memutus jalur positif `+12V`, sedangkan jalur `GND` langsung tersambung ke seluruh modul sebagai *Common Ground*):
 
1. **Cabang Daya Motor (`11.1V - 12.6V`):** Mengalir dari keluaran saklar utama langsung menuju terminal `+12V` (pada `L298N`) atau `VM` (pada `TB6612FNG`). Satu kapasitor elektrolit `1000uF / 25V` (Elko 1) dipasang antara jalur `+12V` motor dan `GND` (kaki polos `+` ke `+12V`, kaki bergaris putih `-` ke `GND`) untuk meredam lonjakan dan penurunan tegangan sesaat.
2. **Cabang Daya Logika (`5.00V` & `3.3V`):** Mengalir dari keluaran saklar utama ke `IN+` modul step-down `LM2596` (`IN-` ke `GND`). Sebelum dihubungkan ke ESP32, baut trimpot `LM2596` disetel memakai multimeter hingga `OUT+` terbaca tepat **`5.00V`**, lalu disambungkan ke pin `5V/VIN` ESP32-S3 dan `OUT-` ke `GND` ESP32. Kapasitor elektrolit kedua (Elko 2, `1000uF / 25V`) dipasang pada jalur `+5.00V` ke `GND` untuk menstabilkan tegangan logika. Tegangan `3.3V` bersih untuk `MPU6500` diambil dari pin `3V3 OUT` ESP32.
3. **Catatan Khusus `L298N`:** Kedua jumper plastik pada `ENA` dan `ENB` wajib dicabut agar kecepatan motor dapat dikendalikan lewat sinyal PWM dari ESP32. Terminal `+5V` pada modul `L298N` dibiarkan **kosong** (tidak dihubungkan ke `5.00V` keluaran `LM2596`) supaya regulator internal L298N tidak beradu tegangan dengan `LM2596`.
 
```mermaid
flowchart TD
    BATT["Baterai 3x 18650 Seri (11.1V - 12.6V)"] --> SW["Saklar Rocker I/O 2-Pin (Hanya Jalur +12V)"]
    SW -->|"Cabang Motor (+12V)"| ELKO1["Elko 1: 1000uF/25V (+12V ke GND)"]
    ELKO1 --> DRV_VM["Driver Motor L298N (+12V Motor)"]
    SW -->|"Cabang Logika (IN+)"| LM["Step-Down LM2596 (Kalibrasi OUT+ = 5.00V)"]
    LM -->|"5.00V (OUT+ ke VIN, OUT- ke GND)"| ELKO2["Elko 2: 1000uF/25V (+5.00V ke GND)"]
    ELKO2 --> ESP["ESP32-S3-DevKitC-1"]
    ESP -->|"Pin 3V3 OUT"| IMU_VCC["MPU6500 (VCC 3.3V)"]
```
 
#### Skematik Rangkaian Aktual
 
![Skematik rangkaian aktual](assets/skematik.png)
 
Foto rakitan wiring dapat dilihat pada dokumentasi fisik di bagian 3 (`assets/depan.png` dan `assets/belakang.png`).
 
### 4.c. Tabel Pinout (Sesuai `src/config.h`)
 
Firmware mendukung kompilasi untuk dua board (`esp32-s3` untuk rakitan aktual dan `esp32dev` sebagai alternatif) melalui satu berkas konfigurasi [src/config.h](src/config.h). Pin encoder tidak dipakai pada rakitan aktual (GPIO 10-13 pada ESP32-S3 dibiarkan kosong).
 
| Modul & Pin | Fungsi | Pin `ESP32-S3-DevKitC-1` (Aktual) | Pin `ESP32 DevKit V1` (Alternatif) |
| :--- | :--- | :---: | :---: |
| `MPU6500 SDA` | Data I2C Fast-Mode (400 kHz) | `GPIO 8` | `GPIO 21` |
| `MPU6500 SCL` | Clock I2C Fast-Mode (400 kHz) | `GPIO 9` | `GPIO 22` |
| `L298N ENA` / `TB6612 PWMA` | PWM 2 kHz Motor Kiri | `GPIO 4` | `GPIO 25` |
| `L298N IN1` / `TB6612 AIN1` | Arah 1 Motor Kiri | `GPIO 5` | `GPIO 26` |
| `L298N IN2` / `TB6612 AIN2` | Arah 2 Motor Kiri | `GPIO 6` | `GPIO 27` |
| `TB6612 STBY` *(kosong di L298N)* | Pengaktif Driver | `GPIO 7` | `GPIO 14` |
| `L298N IN3` / `TB6612 BIN1` | Arah 1 Motor Kanan | `GPIO 15` | `GPIO 16` |
| `L298N IN4` / `TB6612 BIN2` | Arah 2 Motor Kanan | `GPIO 16` | `GPIO 17` |
| `L298N ENB` / `TB6612 PWMB` | PWM 2 kHz Motor Kanan | `GPIO 17` | `GPIO 13` |
| `Encoder Kiri Ch. A / Ch. B` *(tidak dipasang)* | Pulsa roda kiri | `GPIO 10 / 11` | `GPIO 32 / 33` |
| `Encoder Kanan Ch. A / Ch. B` *(tidak dipasang)* | Pulsa roda kanan | `GPIO 12 / 13` | `GPIO 18 / 19` |
 
---
 
## 5. Implementasi Metode
 
### 5.a. Akuisisi Data & Filtering Sensor IMU (`MPU6500`)
 
Pengukuran sudut kemiringan (*pitch*) dari *accelerometer* akurat terhadap gravitasi dalam jangka panjang, tetapi sangat berisik akibat getaran gearbox dan percepatan maju-mundur robot. Sebaliknya, integrasi *gyroscope* halus dalam waktu singkat tetapi mudah bergeser (*drift*) akibat bias titik nol.
 
Pada [src/imu_filter.h](src/imu_filter.h), diterapkan dua lapis penyaringan:
1. **Hardware Digital Low-Pass Filter internal `MPU6500`:** Register `CONFIG` (`0x1A = 0x03`, DLPF gyroscope ~41 Hz) dan register khusus akselerometer `MPU6500` yaitu `ACCEL_CONFIG_2` (`0x1D = 0x03`, DLPF akselerometer ~44.8 Hz) diaktifkan agar getaran frekuensi tinggi dari gearbox langsung teredam di dalam chip sebelum dikirim lewat I2C 400 kHz.
2. **1D Kalman Filter (dengan Complementary Filter sebagai pembanding di `test/test_imu_offset`):** Menggabungkan sudut *accelerometer* dan laju sudut *gyroscope* secara real-time untuk mengestimasi sudut pitch sekaligus bias gyroscope, sehingga menghasilkan sudut halus tanpa drift dan laju sudut bebas-bias (`unbiasedGyroRate`) untuk suku turunan PID.
 
### 5.b. Kontrol PID & Arsitektur Dual-Core FreeRTOS
 
Agar layanan Wi-Fi remote tidak mengganggu ketepatan waktu kendali keseimbangan, tugas dibagi ke dua inti ESP32 di [src/main.cpp](src/main.cpp):
- **Core 1 (`balanceControlTask`, 200 Hz tetap setiap 5 ms memakai `vTaskDelayUntil`):** Membaca IMU, memperbarui Kalman Filter, mengecek pengaman jatuh (otomatis memutus PWM motor bila kemiringan melewati `40°`), menghitung peredam gerak meluncur dari `filteredPwm` (mode tanpa encoder), serta menghitung sinyal PID. Frekuensi PWM motor disetel `2 kHz` agar torsi `L298N` optimal.
- **Core 0 (`webServerTask`):** Menjalankan Wi-Fi Access Point (`Kelompok13-SBR`) dan halaman kendali remote + live tuning PID di `http://192.168.4.1` ([src/web_remote.h](src/web_remote.h)), lengkap dengan penyimpanan permanen parameter ke memori flash NVS (`Preferences`) dan pengaman *failsafe timeout* `600 ms` jika koneksi HP terputus saat tombol kemudi ditahan. Halaman yang sama juga menampilkan Serial Plotter dan log monitor lewat Wi-Fi (dengan tombol unduh CSV), sehingga sudut dan PWM tetap dapat dipantau saat robot dilepas dari kabel USB.
 
Persamaan kendali yang dipakai:
 
$$u(t) = K_p \cdot e(t) + K_i \int e(t)\,dt + K_d \cdot \omega_{\text{gyro}}(t)$$
 
Suku turunan menggunakan laju sudut gyroscope bebas-bias ($\omega_{\text{gyro}}$) langsung, bukan selisih error diskrit, untuk menghindari lonjakan mendadak (*derivative kick*) saat target sudut berubah ketika robot diperintah maju atau berhenti. Kemudi maju-mundur dilakukan dengan memiringkan target sudut secara halus (maksimum `±2.4°`), sedangkan belok kiri-kanan diberikan lewat selisih PWM antara roda kiri dan roda kanan.
 
#### Antarmuka Kendali Web (Wi-Fi)
 
![Antarmuka web remote dan penyetelan PID](assets/kontrol.png)
 
#### Parameter Tuning Akhir
*(Nilai pada antarmuka web saat tangkapan layar di atas; perbarui bila ada penyetelan lanjutan dan telah disimpan ke flash ESP32)*:
- **Offset IMU (`test_imu_offset`):** `Accel [ISI X, Y, Z]`, `Gyro [ISI X, Y, Z]`
- **Kompensasi `DEFAULT_PWM_DEADZONE`:** `24`
- **Setpoint Sudut Alami (`baseSetpointDeg`):** `0,58°`
- **`Kp`:** `65,0`
- **`Ki`:** `0,00`
- **`Kd`:** `3,40`
- **Rem Anti-Meluncur (drift, pengganti `Kp Encoder` / `velKp`):** `0,018`
- **Batas Maksimum PWM:** `185`
- **Kecepatan Maju / Mundur (PWM):** `40`
 
---
 
## 6. Hasil Pengujian dan Data Eksperimen
 
Pengujian di lintasan resmi (CP1-CP3) dilakukan saat sesi presentasi, sehingga data di bawah adalah hasil uji keseimbangan dasar dan ujicoba mandiri di meja/lantai.
 
### Grafik Serial Plotter (Wi-Fi)
 
![Serial Plotter dan log monitor via Wi-Fi](assets/serial.png)
 
Grafik direkam dari halaman Serial Plotter pada web remote. Sudut Kalman (biru) berosilasi di sekitar setpoint `0,58°` selama beberapa saat dengan koreksi PWM yang aktif (merah, skala PWM/10), kemudian sudut melampaui batas tampilan `±15°` dan pengaman jatuh (`>40°`) memutus PWM motor menjadi `0/0` seperti terlihat pada log di sebelah kanan (sudut Kalman ±84°, PWM 0/0). `[ISI: tambahkan analisis penyebab dan perbaikan setelah tuning berikutnya]`
 
### Tabel Hasil Uji Keseimbangan Dasar
 
| Percobaan | Skenario Uji | Hasil | Catatan |
| :---: | :--- | :--- | :--- |
| 1 | Berdiri seimbang diam tanpa penyangga | [ISI: berhasil / belum, berapa detik] | [ISI] |
| 2 | Bergerak maju/mundur lewat remote Wi-Fi | [ISI: stabil / belum] | [ISI] |
| 3 | Belok kiri/kanan | [ISI] | [ISI] |
| 4 | Respon terhadap dorongan ringan | [ISI] | [ISI] |
 
**Kesimpulan uji:** [ISI: robot sudah / belum mampu berdiri dan bergerak dengan stabil, beserta kondisi yang masih bermasalah].
 
---
 
## 7. Analisis Kendala dan Evaluasi
 
Berikut kendala nyata yang ditemui selama proses perancangan, pencetakan 3D, dan perakitan sejauh ini beserta penanganan yang dilakukan:
 
1. **Kecocokan Roda dengan Poros Motor `JGA25-370`:** Poros besi D-shaft `4 mm` milik `JGA25-370` tidak langsung cocok dengan hub roda standar, sehingga roda `65 mm` dipasang menggunakan *hex brass coupling* lubang `4 mm` (panjang standar `18 mm` agar lebar total tetap di bawah batas 20 cm).
2. **Toleransi Ketebalan Cetak 3D PLA & Panjang Baut M3:**
   - Pelat `base_deck.stl` (`4.0 mm`) yang digabung dengan alas `jga25_motor_bracket.stl` (`4.5 mm`) menghasilkan ketebalan `8.5 mm` sehingga baut `M3 x 10 mm` menyisakan ulir terlalu pendek untuk mengunci mur; diatasi dengan membuat cekungan tipis (*countersink*) pada lubang atau memakai baut lebih panjang (`M3 x 14/16 mm`).
   - Sebaliknya, pada sisi muka motor `JGA25-370` (tebal dinding bracket `4.5 mm`), baut `M3 x 10 mm` terlalu panjang dan berisiko mengganjal roda gigi dalam gearbox; diatasi dengan menyelipkan 1-2 buah Mur M3 di bawah kepala baut sebagai ring ganjal agar ulir yang masuk ke bodi motor hanya ~`3 mm`.
   - Ulir *male* pada spacer M3 `50 mm` (`6 mm`) menyisakan sedikit ulir saat menembus deck `3.6-4.0 mm`, serta lubang hasil cetak 3D sedikit menyusut; diatasi dengan membersihkan lubang mekanis dan menyusun urutan baut `M3 x 10 mm` dari bawah `base_deck` langsung masuk ke sisi *female* spacer.
3. **Ketersediaan Holder 3S & Pemisahan Jalur Daya 18650:** Karena daya menggunakan `3x 18650` seri (`11.1-12.6V`) dan bukan baterai LiPo pabrikan, konfigurasi holder dirakit menjadi 3S seri (dengan pengecekan tegangan akhir via multimeter), kabel daya 12V dirangkap 2 helai untuk mengurangi rugi tegangan, serta ditambah kapasitor `1000uF/25V` pada jalur motor (`+12V`) dan satu lagi pada jalur logika (`+5.00V`) untuk menjaga tegangan dari `LM2596` tetap tenang.
4. **Deadzone & Torsi Motor `1000 RPM` dengan `L298N`:** Motor pinjaman lab bertipe `1000 RPM` memiliki torsi lebih rendah dibanding versi `300 RPM`, ditambah `L298N` memiliki *voltage drop* sekitar `2V`. Evaluasi dan penanganannya dilakukan dengan menjaga bobot sasis tetap ringan, menyetel kompensasi `DEFAULT_PWM_DEADZONE` melalui program uji [test/test_motor_pwm/main.cpp](test/test_motor_pwm/main.cpp) (nilai akhir `24`), menurunkan frekuensi PWM menjadi `2 kHz` agar torsi `L298N` lebih optimal, serta menempatkan modul `MPU6500` di lantai 2 (`middle_pcb_deck`).
5. **Rakitan Tanpa Encoder:** Encoder 6-pin pada motor tidak dipasang, sehingga umpan balik kecepatan roda tidak tersedia. Sebagai gantinya, peredam gerak meluncur memakai estimasi `filteredPwm` di firmware dengan gain rem anti-meluncur `0,018`.
6. **Kendala Tambahan Saat Tuning & Uji Keseimbangan:** `[ISI TEMUAN TAMBAHAN SETELAH TUNING & UJI KESEIMBANGAN SELESAI]`
 
---
 
## 8. Kesimpulan dan Video Demonstrasi
 
- **Kesimpulan Sementara (Progres Saat Ini):** Struktur mekanik tiga tingkat berbasis 3D print (`base_deck`, `middle_pcb_deck`, `top_battery_deck`, dan `2x jga25_motor_bracket`), arsitektur pemisah daya 12V/5V/3.3V, serta seluruh kode uji (`test_imu_offset`, `test_motor_pwm`) dan firmware dual-core (`src/main.cpp` dengan Kalman Filter 200 Hz + Wi-Fi Web Remote) telah selesai dibangun dan lolos kompilasi pada PlatformIO. `[ISI RINGKASAN PENCAPAIAN AKHIR SETELAH UJI COBA BERDIRI & BERGERAK]`
- **Tautan Video Demonstrasi:** `[ISI LINK YOUTUBE / GOOGLE DRIVE VIDEO DEMO ROBOT BERJALAN]`
 
---
 
## Struktur Repositori & Cara Kompilasi (PlatformIO CLI)
 
```text
FP-Embed-SelfBalancingRobot-Kelompok13/
├── src/            # Firmware utama dual-core (main.cpp, config.h, imu_filter.h, motor_control.h, web_remote.h)
├── test/           # Program uji terpisah (test_imu_offset & test_motor_pwm)
├── 3d_print/       # File STL watertight sasis 3 tingkat & bracket motor 25 mm + generator Python
├── assets/         # Dokumentasi gambar (foto robot, slicing, skematik, nota, web remote, serial plotter)
├── platformio.ini  # Konfigurasi build dual-board (esp32-s3 & esp32dev)
└── README.md       # Laporan lengkap proyek
```
 
```powershell
# 1. Uji & cari nilai offset sensor IMU MPU6500 (ESP32-S3; gunakan -e test_imu_esp32 untuk ESP32 DevKit V1)
pio run -e test_imu_s3 -t upload -t monitor
 
# 2. Uji arah putar motor & auto-sweep deadzone PWM (gunakan -e test_motor_esp32 untuk ESP32 DevKit V1)
pio run -e test_motor_s3 -t upload -t monitor
 
# 3. Upload firmware utama Self-Balancing Robot + Wi-Fi Web Remote (192.168.4.1)
pio run -e esp32-s3 -t upload
```
 
