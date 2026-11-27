#ifndef FIREBASE_MANAGER_H
#define FIREBASE_MANAGER_H

#include <Arduino.h>
#include <WiFi.h>
#include <Firebase_ESP_Client.h>
#include "RaceData.h"

class FirebaseManager
{
private:
    const char *ssid;
    const char *password;
    const char *api_key;
    const char *database_url;

    QueueHandle_t dataQueue;

    FirebaseData fbdo;
    FirebaseAuth auth;
    FirebaseConfig config;
    bool firebaseReady = false;

    static void networkTask(void *parameter);

public:
    FirebaseManager(const char *ssid, const char *password, const char *api_key, const char *database_url);
    void begin();
    void publishRaceResult(const RaceData &data);
};

#endif // FIREBASE_MANAGER_H