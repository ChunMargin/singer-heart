#include "AudioPlayer.h"
#include "Config.h"
#include "song_data.h"

namespace AudioPlayer {
    
    bool laguDimulai = false;
    unsigned long waktuMulai = 0;
    
    // Menyimpan indeks posisi pencarian array agar tidak perlu diloop dari awal setiap saat
    int bassIndex = 0;
    int sopranoIndex = 0;
    
    // Menyimpan state frekuensi hardware saat ini (untuk meminimalkan update hardware berlebih)
    uint32_t currentBassFreq = 0;
    uint32_t currentSopranoFreq = 0;

    // Fungsi internal untuk mengatur frekuensi pin dengan dukungan lintas-versi Core
    void setBuzzerFreq(int pin, int channel, uint32_t freq) {
        if (freq == 0) {
            #if ESP_ARDUINO_VERSION_MAJOR >= 3
                // Di Core 3.x, ledcWrite memakai pin, bukan channel
                ledcWrite(pin, 0); 
            #else
                ledcWrite(channel, 0); // Duty cycle 0 untuk mematikan PWM
            #endif
        } else {
            #if ESP_ARDUINO_VERSION_MAJOR >= 3
                ledcWriteTone(pin, freq); // Core 3.x menggunakan argumen pin
            #else
                ledcWriteTone(channel, freq); // Core 2.x menggunakan argumen channel
            #endif
        }
        // Mencegah hardware timer ESP32 hang/drop (race condition) jika 2 channel PWM 
        // di-update pada microsecond yang persis bersamaan.
        delayMicroseconds(150);
    }

    void init() {
        pinMode(PIN_BUZZER_BASS, OUTPUT);
        pinMode(PIN_BUZZER_SOPRANO, OUTPUT);
        
        #if ESP_ARDUINO_VERSION_MAJOR >= 3
            // Inisialisasi LEDC untuk Core 3.x secara EKSPLISIT menggunakan channel dari Config.h
            // Trik: Gunakan frekuensi awal yang BERBEDA (2000 vs 2001) agar driver Core 3.x 
            // dipaksa mengalokasikan Timer Hardware yang BERBEDA untuk kedua instrumen ini!
            ledcAttachChannel(PIN_BUZZER_BASS, 2000, 8, LEDC_CHANNEL_BASS);
            ledcAttachChannel(PIN_BUZZER_SOPRANO, 2001, 8, LEDC_CHANNEL_SOPRANO);
        #else
            // Inisialisasi manual ledc untuk Core 2.x
            ledcSetup(LEDC_CHANNEL_BASS, 2000, 8);
            ledcAttachPin(PIN_BUZZER_BASS, LEDC_CHANNEL_BASS);
            
            // Trik yang sama untuk memastikan hardware timer terpisah
            ledcSetup(LEDC_CHANNEL_SOPRANO, 2001, 8);
            ledcAttachPin(PIN_BUZZER_SOPRANO, LEDC_CHANNEL_SOPRANO);
        #endif
        
        stop(); // Pastikan semuanya mati di awal
    }

    void start(unsigned long globalStartTime) {
        laguDimulai = true;
        waktuMulai = globalStartTime;
        
        // Cepat mencari (seek) index yang sesuai dengan elapsed time (jika drop-in masuk di tengah lagu)
        unsigned long elapsed = millis() - waktuMulai;
        
        bassIndex = 0;
        while (bassIndex < BASS_TRACK_LEN - 1 && BASS_TRACK[bassIndex+1][0] <= elapsed) {
            bassIndex++;
        }
        
        sopranoIndex = 0;
        while (sopranoIndex < SOPRANO_TRACK_LEN - 1 && SOPRANO_TRACK[sopranoIndex+1][0] <= elapsed) {
            sopranoIndex++;
        }
    }

    void stop() {
        laguDimulai = false;
        bassIndex = 0;
        sopranoIndex = 0;
        
        setBuzzerFreq(PIN_BUZZER_BASS, LEDC_CHANNEL_BASS, 0);
        setBuzzerFreq(PIN_BUZZER_SOPRANO, LEDC_CHANNEL_SOPRANO, 0);
        
        currentBassFreq = 0;
        currentSopranoFreq = 0;
    }

    void update(bool bassActive, bool sopranoActive) {
        if (!laguDimulai) return;

        // Logika Reset: Jika kedua track dilepas/mati, matikan lagu dan reset ke 0 ms
        if (!bassActive && !sopranoActive) {
            stop();
            return;
        }

        unsigned long elapsed = millis() - waktuMulai;

        // Cek apakah lagu sudah selesai secara natural
        if (elapsed > SONG_DURATION_MS) {
            stop();
            return;
        }

        // --- Update Cursor Bass Track ---
        // Majukan indeks dengan 'while' untuk mencegah rentetan update hardware bila elapsed melompat jauh
        while (bassIndex < BASS_TRACK_LEN - 1 && elapsed >= BASS_TRACK[bassIndex + 1][0]) {
            bassIndex++;
        }
        uint32_t targetBassFreq = BASS_TRACK[bassIndex][1];
        
        // --- Update Cursor Soprano Track ---
        while (sopranoIndex < SOPRANO_TRACK_LEN - 1 && elapsed >= SOPRANO_TRACK[sopranoIndex + 1][0]) {
            sopranoIndex++;
        }
        uint32_t targetSopranoFreq = SOPRANO_TRACK[sopranoIndex][1];

        // --- Terapkan frekuensi ke hardware sesuai state user (bassActive / sopranoActive) ---
        if (bassActive) {
            if (targetBassFreq != currentBassFreq) {
                setBuzzerFreq(PIN_BUZZER_BASS, LEDC_CHANNEL_BASS, targetBassFreq);
                currentBassFreq = targetBassFreq;
            }
        } else {
            // Jika tombol Bass tidak aktif, paksa muting
            if (currentBassFreq != 0) {
                setBuzzerFreq(PIN_BUZZER_BASS, LEDC_CHANNEL_BASS, 0);
                currentBassFreq = 0;
            }
        }

        if (sopranoActive) {
            if (targetSopranoFreq != currentSopranoFreq) {
                setBuzzerFreq(PIN_BUZZER_SOPRANO, LEDC_CHANNEL_SOPRANO, targetSopranoFreq);
                currentSopranoFreq = targetSopranoFreq;
            }
        } else {
            // Jika tombol Soprano tidak aktif, paksa muting
            if (currentSopranoFreq != 0) {
                setBuzzerFreq(PIN_BUZZER_SOPRANO, LEDC_CHANNEL_SOPRANO, 0);
                currentSopranoFreq = 0;
            }
        }
    }

    bool isPlaying() {
        return laguDimulai;
    }
    
    bool isBassBuzzerActive() {
        return currentBassFreq > 0;
    }
    
    bool isSopranoBuzzerActive() {
        return currentSopranoFreq > 0;
    }
}
