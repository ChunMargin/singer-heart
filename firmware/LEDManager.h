#pragma once
#include <Arduino.h>

namespace LEDManager {
    // Inisialisasi pin LED dan PWM
    void init();
    
    // Update status LED
    // isIdle: true jika tidak ada tombol ditekan selama 5 detik
    // bassBuzzerOn: true jika buzzer bass berbunyi
    // sopranoBuzzerOn: true jika buzzer soprano berbunyi
    void update(bool isIdle, bool bassBuzzerOn, bool sopranoBuzzerOn);
}
