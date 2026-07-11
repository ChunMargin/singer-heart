#pragma once

// ==========================================
// PENGATURAN PIN HARDWARE
// ==========================================

// Pin Audio (Buzzer Pasif)
#define PIN_BUZZER_BASS    7
#define PIN_BUZZER_SOPRANO 5

// Pengaturan PWM Audio (untuk ESP32 Core versi 2.x ke bawah)
#define LEDC_CHANNEL_BASS    0
#define LEDC_CHANNEL_SOPRANO 1
#define LEDC_RESOLUTION      8
