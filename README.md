# SYSTEM CONTEXT: IOT DUAL-BUZZER MUSIC & LED SYNC PROJECT

## 1. PROJECT OVERVIEW
Proyek ini bertujuan membuat sepasang perangkat IoT interaktif menggunakan ESP32 untuk dua orang (User Bass dan User Soprano). Masing-masing perangkat memiliki susunan pola HATI UTUH yang terdiri dari 26 LED (dibagi menjadi 2 kelompok setengah hati masing-masing 13 LED), 1 tombol fisik, dan 2 buzzer pasif (untuk track Bass dan track Soprano).

**Tujuan Interaksi & Sinkronisasi:**
* **Kondisi Standby:** Kedua perangkat dalam posisi STOP (Garis waktu/Playhead diam di 0 ms, tidak ada musik berjalan di latar belakang).
* **Pemicu Pertama (Lagu Mulai Dari 0 ms):** Saat salah satu user menekan (dan menahan) tombol untuk pertama kalinya, lagu akan mulai berputar dari detik 0 (0 ms) di perangkat tersebut, dan seketika mengirimkan sinyal sinkronisasi awal via MQTT agar perangkat pasangannya JUGA mulai menjalankan garis waktu (Playhead) dari 0 ms secara otomatis (dalam kondisi muted/bisu jika tombolnya belum ditekan).
* **Jika User Bass aktif (Tombol ditahan):** Setengah hati bagian KIRI akan menyala di KEDUA perangkat secara sinkron. Di saat yang sama, buzzer track BASS akan un-mute dan bernanyi di KEDUA perangkat mengikuti detik lagu yang sedang berjalan.
* **Jika User Soprano aktif (Tombol ditahan):** Setengah hati bagian KANAN akan menyala di KEDUA perangkat secara sinkron. Di saat yang sama, buzzer track SOPRANO akan un-mute dan bernyanyi di KEDUA perangkat mengikuti detik lagu yang sedang berjalan.
* **Sinkronisasi Offline (Drop-in):** Jika User A sudah menekan tombol (lagu jalan sampai detik 2.5), lalu User B baru menekan tombolnya kemudian, maka perangkat User B tidak mengulang lagu dari awal, melainkan langsung "lompat masuk" (*drop-in*) bernyanyi bersama di detik 2.5 mengikuti garis waktu yang sudah berjalan sejak pemicu pertama.
* **Jika Kedua Tombol Aktif Bersamaan:** Pola hati akan menyala PENUH (Kiri + Kanan) di kedua perangkat, dan kedua buzzer (Bass + Soprano) akan berduet menghasilkan harmoni musik polifonik yang sinkron.
* **Kondisi Reset (Hold to Keep Alive):** Selama minimal ada satu tombol yang ditahan (aktif), durasi lagu akan tetap lanjut. Namun, jika KEDUA tombol dilepas (OFF) di tengah lagu, maka pertunjukan otomatis berhenti dan durasi lagu langsung ter-reset kembali ke 0 ms (Kondisi Standby).

## 2. HARDWARE SPECIFICATIONS
* **Microcontroller:** ESP32 (3.3V Logic).
* **Audio per Perangkat:** 2x Buzzer Pasif (Tipe Elektromagnetik). Dihubungkan ke pin PWM ESP32 menggunakan resistor seri 100 Ohm (1/2 Watt) sebagai pembatas arus.
* **Lampu per Perangkat:** 26x LED (Membentuk pola hati utuh). 
  * 13 LED bagian Kiri dikontrol oleh **Transistor A (Bass)**.
  * 13 LED bagian Kanan dikontrol oleh **Transistor B (Soprano)**.
  * Setiap kelompok LED menggunakan konfigurasi pembatas arus resistor 100 Ohm yang dibagi per beberapa LED.
* **Input per Perangkat:** 1x Push button (dengan hardware/software debouncing).

## 3. CORE LOGIC: "GLOBAL PLAYHEAD" (OFFLINE TIMELINE SYNC)
Sistem menggunakan metode **Global Playhead** yang dipicu oleh interaksi pertama untuk menghindari ketimpangan tempo musik akibat delay internet.

**Aturan Kodingan:**
1. **DILARANG KERAS MENGGUNAKAN `delay()`**. Seluruh perhitungan durasi menggunakan fungsi `millis()`.
2. File lagu (MIDI) dikonversi menjadi Array 2D terstruktur di memori ESP32: `[absolute_timestamp_ms, frekuensi_nada]`.
3. **Mute/Unmute, LED & Reset Logic:**
   * Sebelum ada tombol ditekan, status variabel `laguDimulai = false` dan *playhead* diam di 0.
   * Siapa pun yang menekan tombol duluan akan mengubah `laguDimulai = true`, mencatat `waktuMulai = millis()`, dan mem-publish perintah start ke MQTT.
   * Perangkat penerima yang mendengar perintah start dari MQTT akan langsung mengubah `laguDimulai = true` dan mencatat `waktuMulai = millis()` di perangkat lokalnya sendiri agar kedua *playhead* berjalan beriringan dari 0 ms.
   * Jika `bassAktif == true`: Pin Transistor Kiri di-set HIGH (LED kiri menyala) dan PWM Buzzer Bass mengeluarkan frekuensi sesuai timestamp detik berjalan.
   * Jika `sopranoAktif == true`: Pin Transistor Kanan di-set HIGH (LED kanan menyala) dan PWM Buzzer Soprano mengeluarkan frekuensi sesuai timestamp detik berjalan.
   * **Logika Reset:** Jika `(bassAktif == false && sopranoAktif == false)`, maka sistem otomatis menghentikan lagu, mengatur `laguDimulai = false`, dan mereset waktu.
   * Setelah lagu selesai secara natural (mencapai timestamp terakhir di array), status juga di-reset kembali ke Kondisi Standby (`laguDimulai = false`).

## 4. NETWORK LOGIC (MQTT)
* Menggunakan koneksi WiFi dan pustaka `PubSubClient`.
* Berkomunikasi via MQTT Broker publik menggunakan sistem *Publish/Subscribe* pada topik yang sama.
* Data yang dikirim berupa instruksi event sederhana: `"START_TIMELINE"`, `"BASS_ON"`, `"BASS_OFF"`, `"SOPRANO_ON"`, `"SOPRANO_OFF"`.
