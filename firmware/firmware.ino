#include <Arduino.h>
#include "Config.h"
#include "AudioPlayer.h"

// Variabel dummy simulasi (sementara belum ada modul input & network)
bool bassAktif = false;
bool sopranoAktif = false;

void setup() {
    Serial.begin(115200);
    Serial.println("Memulai IOT Dual-Buzzer...");
    
    // Inisialisasi Audio
    AudioPlayer::init();
    
    // Simulasi: Mulai global timeline dari 0ms sekarang
    // Nanti akan diganti saat tombol ditekan atau mendapat instruksi MQTT
    AudioPlayer::start(millis());
}

void loop() {
    // --- SIMULASI SEMENTARA (Hanya untuk testing Task 2) ---
    // Di real-case, ini diganti berdasarkan status tombol lokal & sinyal MQTT
    unsigned long elapsed = millis();
    
    // Contoh hardcoded event (Nyalakan / matikan track pada detik tertentu)
    // - Detik 0 s/d 5   : Bass nyala (Soprano mati)
    // - Detik 5 s/d 10  : Keduanya nyala (Polifonik Duet)
    // - Detik 10 s/d 15 : Keduanya mati (Mute, timeline tetap berjalan di background)
    // - Detik 15++      : Keduanya nyala lagi (Masuk drop-in di tengah lagu)
    
    if (elapsed < 5000) {
        bassAktif = true;
        sopranoAktif = false;
    } else if (elapsed < 10000) {
        bassAktif = true;
        sopranoAktif = true;
    } else if (elapsed < 15000) {
        bassAktif = false;
        sopranoAktif = false;
    } else {
        bassAktif = true;
        sopranoAktif = true;
    }
    
    // Core engine pemutar lagu non-blocking (Wajib dipanggil secepat mungkin!)
    AudioPlayer::update(bassAktif, sopranoAktif);
}
