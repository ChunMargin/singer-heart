#pragma once
#include <Arduino.h>

namespace AudioPlayer {
    
    // Inisialisasi pin PWM untuk buzzer
    void init();
    
    // Mulai timeline sinkronisasi (bisa dari 0 atau drop-in jika globalStartTime > 0)
    void start(unsigned long globalStartTime);
    
    // Hentikan lagu dan reset playhead
    void stop();
    
    // Fungsi ini wajib dipanggil di loop() secara terus-menerus
    // bassActive dan sopranoActive berasal dari status tombol lokal/MQTT
    void update(bool bassActive, bool sopranoActive);
    
    // Mengecek apakah timeline sedang berjalan
    bool isPlaying();
    
    // Mengecek apakah buzzer sedang berbunyi (frekuensi > 0)
    bool isBassBuzzerActive();
    bool isSopranoBuzzerActive();
}
