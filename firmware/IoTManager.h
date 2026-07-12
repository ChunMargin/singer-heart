#pragma once

#include <Arduino.h>

namespace IoTManager {
    // Inisialisasi koneksi WiFi dan MQTT
    void init();
    
    // Harus dipanggil secepat mungkin di dalam loop() untuk menjaga koneksi tetap hidup
    void update();
    
    // Kirim status tombol lokal kita (ON atau OFF) ke partner kita
    void sendLocalButtonState(bool isPressed);
    
    // Mengecek apakah partner (Bass/Soprano) sedang menahan tombolnya
    bool isPartnerButtonActive();
    
    // Mengecek apakah jaringan dalam kondisi terhubung dan siap
    bool isConnected();
}
