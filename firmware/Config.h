#pragma once

// ==========================================
// IDENTITAS PERANGKAT (DEVICE ROLE)
// ==========================================
// PENTING: Ubah nilai di bawah ini sebelum mem-flash masing-masing ESP32!
#define ROLE_BASS    0
#define ROLE_SOPRANO 1

// SETTING UTAMA: Pilih apakah ESP32 yang sedang di-flash ini adalah Bass atau Soprano
#define DEVICE_ROLE ROLE_BASS  // <--- GANTI JADI ROLE_SOPRANO SAAT FLASH ESP32 KEDUA

// PENGATURAN KONEKSI & JARINGAN
// Kredensial WiFi Rumah Anda
#define WIFI_SSID       "  "
#define WIFI_PASSWORD   "  "

// Broker MQTT (Publik)
#define MQTT_BROKER     "(//taruh broker disini)"
#define MQTT_PORT      //taruh port disini

// Topik MQTT (Harus unik agar tidak bertabrakan dengan orang lain)
// Topik ini akan digunakan untuk saling memberi sinyal "ON" atau "OFF"
#define MQTT_TOPIC_BASS    "  "
#define MQTT_TOPIC_SOPRANO "  "

// ==========================================
// PENGATURAN PIN HARDWARE
// ==========================================

// Pin Tombol (Input Pullup)
#define PIN_BUTTON         4

// Pin Audio (Buzzer Pasif)
#define PIN_BUZZER_BASS    7
#define PIN_BUZZER_SOPRANO 5

// Pengaturan PWM Audio (untuk ESP32 Core versi 2.x ke bawah)
#define LEDC_CHANNEL_BASS    0
#define LEDC_CHANNEL_SOPRANO 2
#define LEDC_RESOLUTION      8
