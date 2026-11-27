#include "FinishGateController.h"

FinishGateController::FinishGateController(const FinishGatePins &gatePins, EspNowManager &espNowManager)
    : pins(gatePins), espNow(espNowManager)
{
}

void FinishGateController::begin()
{
    pinMode(pins.finishA, INPUT_PULLUP);
    pinMode(pins.finishB, INPUT_PULLUP);

    lastFinishA = digitalRead(pins.finishA);
    lastFinishB = digitalRead(pins.finishB);

    Serial.println("[CHEGADA] Sensores FINISH_A e FINISH_B ativos.");
}

void FinishGateController::update()
{
    unsigned long now = millis();
    bool currentFinishA = digitalRead(pins.finishA);
    bool currentFinishB = digitalRead(pins.finishB);

    // Detecta passagem do Carro A (HIGH -> LOW)
    if (lastFinishA == HIGH && currentFinishA == LOW && (now - lastTriggerAMs >= DEBOUNCE_MS))
    {
        lastTriggerAMs = now;
        espNow.sendFinishEvent(CarLane::CAR_A);
        Serial.println("[CHEGADA] Carro A detectado! Pacote ESP-NOW enviado.");
    }

    // Detecta passagem do Carro B (HIGH -> LOW)
    if (lastFinishB == HIGH && currentFinishB == LOW && (now - lastTriggerBMs >= DEBOUNCE_MS))
    {
        lastTriggerBMs = now;
        espNow.sendFinishEvent(CarLane::CAR_B);
        Serial.println("[CHEGADA] Carro B detectado! Pacote ESP-NOW enviado.");
    }

    lastFinishA = currentFinishA;
    lastFinishB = currentFinishB;
}