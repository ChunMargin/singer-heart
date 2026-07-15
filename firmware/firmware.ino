#include <Arduino.h>
#include "Config.h"
#include "AudioPlayer.h"
#include "IoTManager.h"
#include "LEDManager.h"

// Variabel status state
bool localButtonActive = false;
bool lastButtonReading = false;
unsigned long lastDebounceTime = 0;
unsigned long lastAnyButtonTime = 0;
const unsigned long debounceDelay = 50; // 50 milidetik debounce

void setup() {
    Serial.begin(115200);
    Serial.println("Memulai IOT Dual-Buzzer...");
    
    // Inisialisasi Tombol (INPUT_PULLUP berarti pin akan bernilai LOW saat ditekan)
    pinMode(PIN_BUTTON, INPUT_PULLUP);
    
    // Inisialisasi Jaringan (WiFi & MQTT)
    IoTManager::init();
    
    // Inisialisasi Audio
    AudioPlayer::init();
    
    // Inisialisasi LED
    LEDManager::init();
    
    Serial.println("Sistem siap. Menunggu input tombol...");
}

void loop() {
    // 1. Update status Jaringan (Terima pesan dari partner)
    IoTManager::update();
    
    // 2. Baca tombol fisik dengan teknik Debounce
    bool currentReading = (digitalRead(PIN_BUTTON) == LOW); // LOW jika ditekan karena PULLUP
    if (currentReading != lastButtonReading) {
        lastDebounceTime = millis();
    }
    
    if ((millis() - lastDebounceTime) > debounceDelay) {
        if (currentReading != localButtonActive) {
            localButtonActive = currentReading;
            
            // Jika status tombol berubah (ditekan atau dilepas), kirim ke MQTT
            IoTManager::sendLocalButtonState(localButtonActive);
        }
    }
    lastButtonReading = currentReading;
    
    // 3. Ambil status partner dari Network Manager
    bool partnerButtonActive = IoTManager::isPartnerButtonActive();
    
    // 4. Proses Logika Sinkronisasi Duet
    // Kita cek berdasarkan Role alat ini
    bool bassAktif = false;
    bool sopranoAktif = false;
    
    if (DEVICE_ROLE == ROLE_BASS) {
        bassAktif = localButtonActive;
        sopranoAktif = partnerButtonActive;
    } else {
        bassAktif = partnerButtonActive;
        sopranoAktif = localButtonActive;
    }
    
    // Jika salah satu menekan, pastikan mesin lagu "Berjalan" dari 0
    if (bassAktif || sopranoAktif) {
        lastAnyButtonTime = millis();
        if (!AudioPlayer::isPlaying()) {
            AudioPlayer::start(millis());
        }
    }
    
    // Core engine pemutar lagu non-blocking (Wajib dipanggil secepat mungkin!)
    AudioPlayer::update(bassAktif, sopranoAktif);
    
    // Update status LED
    bool isIdle = (millis() - lastAnyButtonTime) > 5000;
    LEDManager::update(isIdle, AudioPlayer::isBassBuzzerActive(), AudioPlayer::isSopranoBuzzerActive());
}
