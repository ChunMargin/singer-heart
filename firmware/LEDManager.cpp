#include "LEDManager.h"
#include "Config.h"

namespace LEDManager {
    
    float fadeValue = 0;
    bool fadingUp = true;
    unsigned long lastFadeUpdate = 0;

    void setLedPWM(int pin, int channel, int duty) {
        #if ESP_ARDUINO_VERSION_MAJOR >= 3
            ledcWrite(pin, duty); 
        #else
            ledcWrite(channel, duty);
        #endif
    }

    void init() {
        pinMode(PIN_LED_BASS, OUTPUT);
        pinMode(PIN_LED_SOPRANO, OUTPUT);
        
        #if ESP_ARDUINO_VERSION_MAJOR >= 3
            // Core 3.x
            ledcAttachChannel(PIN_LED_BASS, 5000, 8, LEDC_CHANNEL_LED_BASS);
            ledcAttachChannel(PIN_LED_SOPRANO, 5000, 8, LEDC_CHANNEL_LED_SOPRANO);
        #else
            // Core 2.x
            ledcSetup(LEDC_CHANNEL_LED_BASS, 5000, 8);
            ledcAttachPin(PIN_LED_BASS, LEDC_CHANNEL_LED_BASS);
            
            ledcSetup(LEDC_CHANNEL_LED_SOPRANO, 5000, 8);
            ledcAttachPin(PIN_LED_SOPRANO, LEDC_CHANNEL_LED_SOPRANO);
        #endif
        
        setLedPWM(PIN_LED_BASS, LEDC_CHANNEL_LED_BASS, 0);
        setLedPWM(PIN_LED_SOPRANO, LEDC_CHANNEL_LED_SOPRANO, 0);
    }

    void update(bool isIdle, bool bassBuzzerOn, bool sopranoBuzzerOn) {
        if (isIdle) {
            // Screensaver mode: fade in and fade out
            if (millis() - lastFadeUpdate > 20) {
                lastFadeUpdate = millis();
                if (fadingUp) {
                    fadeValue += 2.0;
                    if (fadeValue >= 255.0) {
                        fadeValue = 255.0;
                        fadingUp = false;
                    }
                } else {
                    fadeValue -= 2.0;
                    if (fadeValue <= 0.0) {
                        fadeValue = 0.0;
                        fadingUp = true;
                    }
                }
                int duty = (int)fadeValue;
                setLedPWM(PIN_LED_BASS, LEDC_CHANNEL_LED_BASS, duty);
                setLedPWM(PIN_LED_SOPRANO, LEDC_CHANNEL_LED_SOPRANO, duty);
            }
        } else {
            // Normal mode
            fadeValue = 0;
            fadingUp = true;
            
            setLedPWM(PIN_LED_BASS, LEDC_CHANNEL_LED_BASS, bassBuzzerOn ? 255 : 0);
            setLedPWM(PIN_LED_SOPRANO, LEDC_CHANNEL_LED_SOPRANO, sopranoBuzzerOn ? 255 : 0);
        }
    }
}
