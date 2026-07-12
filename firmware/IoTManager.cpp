#include "IoTManager.h"
#include "Config.h"
#include <WiFi.h>
#include <PubSubClient.h>

namespace IoTManager {
    
    WiFiClient espClient;
    PubSubClient mqttClient(espClient);
    
    bool partnerButtonActive = false;
    bool lastLocalButtonState = false;
    
    // Variabel untuk menyimpan identitas alat ini dan target komunikasinya
    const char* myTopic;
    const char* partnerTopic;
    
    void setupWiFi() {
        delay(10);
        Serial.println();
        Serial.print("Menghubungkan ke WiFi: ");
        Serial.println(WIFI_SSID);
        
        WiFi.mode(WIFI_STA);
        WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
        
        while (WiFi.status() != WL_CONNECTED) {
            delay(500);
            Serial.print(".");
        }
        
        Serial.println("");
        Serial.println("WiFi Terhubung!");
        Serial.print("IP Address: ");
        Serial.println(WiFi.localIP());
    }
    
    // Callback saat kita menerima pesan dari MQTT
    void mqttCallback(char* topic, byte* payload, unsigned int length) {
        String message = "";
        for (unsigned int i = 0; i < length; i++) {
            message += (char)payload[i];
        }
        
        Serial.print("Pesan MQTT diterima dari [");
        Serial.print(topic);
        Serial.print("] : ");
        Serial.println(message);
        
        // Kita hanya subscribe ke partnerTopic, jadi semua pesan masuk adalah dari partner kita
        if (String(topic) == String(partnerTopic)) {
            if (message == "ON") {
                partnerButtonActive = true;
            } else if (message == "OFF") {
                partnerButtonActive = false;
            }
        }
    }
    
    void reconnectMQTT() {
        // Loop sampai tersambung kembali (non-blocking jika dibuat lebih advanced, tapi sementara pakai while dengan batas)
        if (!mqttClient.connected()) {
            Serial.print("Menghubungkan ke Broker MQTT...");
            
            // Buat Client ID unik berdasarkan MAC Address
            String clientId = "SingerHeart-";
            clientId += String(random(0xffff), HEX);
            
            // Mencoba terhubung
            if (mqttClient.connect(clientId.c_str())) {
                Serial.println("TERHUBUNG!");
                
                // Setelah terhubung, kita HARUS subscribe (mendengarkan) topik milik partner kita
                mqttClient.subscribe(partnerTopic);
                Serial.print("Subscribe ke topik: ");
                Serial.println(partnerTopic);
                
                // Paksa kirim status lokal saat ini agar partner tahu posisi awal kita
                sendLocalButtonState(lastLocalButtonState);
            } else {
                Serial.print("GAGAL, rc=");
                Serial.print(mqttClient.state());
                Serial.println(". Coba lagi nanti.");
            }
        }
    }

    void init() {
        // Tentukan identitas perangkat berdasarkan Config.h
        if (DEVICE_ROLE == ROLE_BASS) {
            Serial.println("Identitas Perangkat: BASS");
            myTopic = MQTT_TOPIC_BASS;
            partnerTopic = MQTT_TOPIC_SOPRANO; // Bass mendengarkan Soprano
        } else {
            Serial.println("Identitas Perangkat: SOPRANO");
            myTopic = MQTT_TOPIC_SOPRANO;
            partnerTopic = MQTT_TOPIC_BASS;    // Soprano mendengarkan Bass
        }
        
        setupWiFi();
        
        mqttClient.setServer(MQTT_BROKER, MQTT_PORT);
        mqttClient.setCallback(mqttCallback);
    }
    
    void update() {
        if (!mqttClient.connected()) {
            // Cek koneksi setiap 5 detik agar tidak memblokir loop jika gagal
            static unsigned long lastReconnectAttempt = 0;
            if (millis() - lastReconnectAttempt > 5000) {
                lastReconnectAttempt = millis();
                if (WiFi.status() == WL_CONNECTED) {
                    reconnectMQTT();
                } else {
                    Serial.println("WiFi terputus, mencoba konek ulang WiFi...");
                    WiFi.reconnect();
                }
            }
        } else {
            // Wajib dipanggil terus agar background process MQTT (ping, keep-alive, callback) berjalan
            mqttClient.loop();
        }
    }
    
    void sendLocalButtonState(bool isPressed) {
        lastLocalButtonState = isPressed;
        
        if (mqttClient.connected()) {
            if (isPressed) {
                mqttClient.publish(myTopic, "ON");
            } else {
                mqttClient.publish(myTopic, "OFF");
            }
            Serial.print("Mengirim sinyal lokal ke MQTT: ");
            Serial.println(isPressed ? "ON" : "OFF");
        }
    }
    
    bool isPartnerButtonActive() {
        return partnerButtonActive;
    }
    
    bool isConnected() {
        return (WiFi.status() == WL_CONNECTED) && mqttClient.connected();
    }
}
