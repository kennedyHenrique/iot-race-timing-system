#include <Arduino.h>
#include "EspNowManager.h"
#include "secrets.h"

EspNowManager espNowManager;

#if defined(ROLE_START_GATE)
#include "RaceController.h"
#include "FirebaseManager.h"

const StartGatePins START_PINS = {
    .startA = 0,    // Sensor HW-201 Largada Carro A
    .startB = 1,    // Sensor HW-201 Largada Carro B
    .btnStart = 3,  // Botao de inicio
    .ledRed = 4,    // LED Vermelho
    .ledYellow = 5, // LED Amarelo
    .ledGreen = 6   // LED Verde
};

RaceController raceManager(START_PINS, espNowManager);
FirebaseManager firebaseManager(WIFI_SSID, WIFI_PASSWORD, FIREBASE_API_KEY, FIREBASE_URL);

void onRaceComplete(const RaceData &result)
{
    firebaseManager.publishRaceResult(result);
}

void setup()
{
    Serial.begin(115200);
    delay(2000);

    firebaseManager.begin();
    espNowManager.beginAsReceiver();

    raceManager.setOnFinishedCallback(onRaceComplete);
    raceManager.begin();
}

void loop()
{
    raceManager.update();
}

#elif defined(ROLE_FINISH_GATE)
#include "FinishGateController.h"

// SUBSTITUA PELO MAC ADDRESS EXIBIDO NO MONITOR SERIAL DO ESP32 DA LARGADA
const uint8_t START_GATE_MAC[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

const FinishGatePins FINISH_PINS = {
    .finishA = 0, // Sensor HW-201 Chegada Carro A
    .finishB = 1  // Sensor HW-201 Chegada Carro B
};

FinishGateController finishGate(FINISH_PINS, espNowManager);

void setup()
{
    Serial.begin(115200);
    delay(2000);

    espNowManager.beginAsSender(START_GATE_MAC, WIFI_SSID);
    finishGate.begin();
}

void loop()
{
    finishGate.update();
    espNowManager.updateSender();
}
#endif