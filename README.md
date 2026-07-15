# Singer Heart: Dual-Buzzer IoT Music & LED Sync

<div align="center">
  <img src="./dokumentasi/1784102582216.jpg" width="330" alt="Logo">
</div>


Proyek ini berisi firmware untuk perangkat IoT interaktif berbasis ESP32. Dirancang untuk dua perangkat (Bass dan Sopran), setiap perangkat dilengkapi dengan susunan LED setengah hati (total 26 LED jika digabungkan), sebuah tombol tekan (push button), dan dua buzzer pasif.

Melalui interaksi pengguna, kedua perangkat akan tersinkronisasi melalui jaringan internet untuk menyalakan formasi lampu pola hati (beroperasi secara ON/OFF penuh) dan memutar musik polifonik. Efek fading (PWM) pada lampu hanya diaktifkan saat perangkat berada dalam mode idle.

## Fitur Utama

*   **Global Playhead (Offline Timeline Sync):** Sinkronisasi pemutaran musik menggunakan timestamp absolut yang dipicu oleh interaksi pertama. Metode ini dipilih untuk mengatasi desync tempo akibat latensi jaringan. Jika perangkat bergabung di tengah pemutaran, perangkat akan menyesuaikan dengan timestamp yang berjalan.
*   **Non-blocking Execution (No Delay):** Logika inti berjalan tanpa menggunakan fungsi delay(). Penggunaan millis() untuk manajemen waktu menjaga responsivitas ESP32 terhadap input tombol dan pesan jaringan.
*   **Polyphonic Audio:** Mendukung pemutaran dua track independen (Bass dan Sopran) secara bersamaan menggunakan hardware timer PWM pada ESP32.
*   **Real-time MQTT Synchronization:** Komunikasi menggunakan MQTT Broker publik untuk menjaga sinkronisasi perangkat.

## Spesifikasi Perangkat Keras

Setiap perangkat membutuhkan komponen berikut:
*   **1x ESP32-C3 Super Mini Pro** *recomended yang **pro** soalnya ada colokan antena* (Logika 3.3V)
*   **2x Buzzer Pasif** (Tipe Elektromagnetik) untuk track Bass dan Sopran, dihubungkan menggunakan resistor seri 100 Ohm (1/2 Watt).
*   **4x Transistor** untuk kontrol logika PWM buzzer dan led
*   **1x PCB Bolong**
*   **Kabel Enamel**  *disarankan agar saat merangkai rangkaian lebih mudah*
*   **26x LED** yang disusun membentuk pola hati:
    *   13 LED Kiri dikendalikan melalui Transistor A (Bass).
    *   13 LED Kanan dikendalikan melalui Transistor B (Sopran).
    *   Gunakan resistor pembatas arus (misal: 100 Ohm per kelompok LED).
*   **1x Push Button** (dilengkapi dengan hardware/software debouncing).
*     Recomended: Antena Wifi Dual Band Universal 2.4G 5G ESP32 ESP8266 Socket Ipex IPX



## Panduan Penggunaan & Instalasi (Flashing)

Ikuti langkah-langkah berikut sebelum melakukan flashing ke ESP32. Konfigurasi wajib dilakukan agar perangkat dapat terhubung ke jaringan.

1.  **Konfigurasi Kredensial:**
    Buka file `firmware/Config.h` dan isi kredensial WiFi serta informasi MQTT Broker.
    ```cpp
    #define WIFI_SSID "NAMA_WIFI"
    #define WIFI_PASS "PASSWORD_WIFI"
    #define MQTT_SERVER "broker.hivemq.com" // Atau gunakan broker pilihan 
    ```
2.  **Buka di IDE (Arduino IDE / PlatformIO):**
    Buka file `firmware.ino`. Pastikan board definitions untuk ESP32 telah terinstal (mendukung Arduino Core v3.x).
3.  **Kompilasi dan Upload:**
    Hubungkan ESP32, pilih port COM dan model board, lalu tekan Upload.

## Membuat Custom Musik (Konversi MIDI)

Lagu atau track seperti yang di demo tidak disertakan langsung dalam repositori ini. Jadi kamu perlu buat dan mengonversi file MIDI menjadi format array C++ menggunakan *script* yang ada di folder `tools`.

Langkah-langkah konversi:
1. Siapkan dua file MIDI dengan durasi yang hampir sama (toleransi selisih maksimal 1 detik) dan beri nama `bass.mid` serta `sopran.mid`.
2. Tempatkan kedua file tersebut di dalam folder `tools`.
3. Jalankan `AutoConvert.bat` (untuk Windows) atau eksekusi *script* Python secara manual: `python midi_parser.py`. (*Script* akan memeriksa dan menginstal dependensi `mido` secara otomatis).
4. Hasil konversi akan disimpan secara otomatis sebagai file header `song_data.h` di dalam folder `firmware`.
5. Proses konversi meliputi penyesuaian *redundancy*, konversi nada MIDI menjadi frekuensi Hz, pembersihan note yang tumpang tindih (karena *buzzer* bersifat monofonik), dan kalkulasi estimasi penggunaan memori.
6. Setelah file `song_data.h` berhasil dibuat, lakukan kompilasi dan *flashing* ke ESP32.

## Riwayat Troubleshooting (Hardware Quirks)

Terdapat batasan perangkat keras terkait **ESP32 Arduino Core v3.x LEDC (PWM) driver**:

*   **Masalah:** Saat mencoba memutar dua frekuensi yang identik secara bersamaan pada dua pin terpisah (Bass di 2000 Hz dan Sopran di 2000 Hz), fitur alokasi otomatis dari ESP32 menggabungkan kedua channel ke dalam satu hardware timer yang sama. Akibatnya, perubahan frekuensi pada satu track akan mengubah track lainnya, sehingga pemisahan nada gagal. Selain itu, pembaruan fungsi timer secara beruntun (hardware race condition) menyebabkan modul PWM mengabaikan perintah kedua, sehingga salah satu buzzer mati.
*   **Solusi:**
    1.  **Frequency Offset:** Inisialisasi awal diberikan selisih 1 Hz (Bass di 2000 Hz, Sopran di 2001 Hz). Perbedaan ini memaksa ESP32 untuk mengalokasikan dua hardware timer yang terpisah.
    2.  **Microsecond Delay:** Fungsi `delayMicroseconds(150)` ditambahkan setiap kali mengatur frekuensi nada. Jeda ini memberikan waktu bagi ESP32 untuk memproses konfigurasi PWM sebelum mengeksekusi track selanjutnya, sehingga masalah race condition dapat dihindari.

## Dokumentasi Pengembangan
Foto-foto dokumentasi

Tampilan depan dan belakang
---
<img src="./dokumentasi/IMG_20260715_131343.jpg" width="48%" alt="Tampilan Depan" /> <img src="./dokumentasi/IMG_20260715_131328.jpg" width="48%" alt="Tampilan Belakang" />
---

Gambran kasar wkwkwk (tidak sesuai ya..)
---

![gambar kasar](./dokumentasi/Unnamed-note9_1_20260715_134751.jpg)

Schematic mana? kaga ada (malas)

---

Video Demo
---

<video src="./dokumentasi/VID_20260715_142417.mp4" controls width="100%">
</video>
