#include "RaceController.h"

RaceController::RaceController(const StartGatePins &gatePins, EspNowManager &espNowManager)
    : pins(gatePins), espNow(espNowManager), currentState(RaceState::IDLE)
{
}

void RaceController::begin()
{
    pinMode(pins.startA, INPUT_PULLUP);
    pinMode(pins.startB, INPUT_PULLUP);
    pinMode(pins.btnStart, INPUT_PULLUP);

    pinMode(pins.ledRed, OUTPUT);
    pinMode(pins.ledYellow, OUTPUT);
    pinMode(pins.ledGreen, OUTPUT);

    digitalWrite(pins.ledRed, LOW);
    digitalWrite(pins.ledYellow, LOW);
    digitalWrite(pins.ledGreen, LOW);

    randomSeed(esp_random());

    lastBtnState = digitalRead(pins.btnStart);
    lastStartA = digitalRead(pins.startA);
    lastStartB = digitalRead(pins.startB);

    Serial.println("[LARGADA] Sistema pronto. Alinhe os dois carros e pressione START...");
}

void RaceController::resetRaceMetrics()
{
    data = RaceData{};
    carA_launched = false;
    carB_launched = false;
    carA_finished = false;
    carB_finished = false;
    raceFinishedMs = 0;
    espNow.clearPendingEvents();
}

void RaceController::update()
{
    unsigned long now = millis();
    bool currentBtn = digitalRead(pins.btnStart);
    bool currentStartA = digitalRead(pins.startA);
    bool currentStartB = digitalRead(pins.startB);

    switch (currentState)
    {
    case RaceState::IDLE:
        if (lastBtnState == HIGH && currentBtn == LOW && currentStartA == LOW && currentStartB == LOW)
        {
            resetRaceMetrics();
            digitalWrite(pins.ledRed, HIGH);
            digitalWrite(pins.ledYellow, LOW);
            digitalWrite(pins.ledGreen, LOW);
            stateStartMs = now;
            currentState = RaceState::COUNTDOWN_RED;
            Serial.println("[SEMAFORO] LUZ VERMELHA...");
        }
        break;

    case RaceState::COUNTDOWN_RED:
        checkFalseStart(now, currentStartA, currentStartB);
        if (now - stateStartMs >= 1000)
        {
            digitalWrite(pins.ledRed, LOW);
            digitalWrite(pins.ledYellow, HIGH);
            unsigned long yellowDuration = random(1000, 2500);
            greenTargetMs = now + yellowDuration;
            currentState = RaceState::COUNTDOWN_YELLOW;
            Serial.println("[SEMAFORO] LUZ AMARELA (Atencao)...");
        }
        break;

    case RaceState::COUNTDOWN_YELLOW:
        checkFalseStart(now, currentStartA, currentStartB);
        if (now >= greenTargetMs)
        {
            digitalWrite(pins.ledYellow, LOW);
            digitalWrite(pins.ledGreen, HIGH);
            espNow.clearPendingEvents();
            currentState = RaceState::RACING;
            Serial.println("[SEMAFORO] LUZ VERDE! LARGADA!");
        }
        break;

    case RaceState::RACING:
    {
        if (!carA_launched && lastStartA == LOW && currentStartA == HIGH)
        {
            data.carA_reaction_ms = static_cast<long>(now) - static_cast<long>(greenTargetMs);
            carA_launched = true;
        }
        if (!carB_launched && lastStartB == LOW && currentStartB == HIGH)
        {
            data.carB_reaction_ms = static_cast<long>(now) - static_cast<long>(greenTargetMs);
            carB_launched = true;
        }

        unsigned long finishTimestamp = 0;
        if (!carA_finished && espNow.consumeFinishA(finishTimestamp))
        {
            data.carA_total_ms = (finishTimestamp >= greenTargetMs) ? (finishTimestamp - greenTargetMs) : 0;
            carA_finished = true;
            Serial.printf("Carro A cruzou a chegada: %lu ms (Reacao: %ld ms)%s\n",
                          data.carA_total_ms,
                          data.carA_reaction_ms,
                          data.carA_false_start ? " [QUEIMA]" : "");
        }
        if (!carB_finished && espNow.consumeFinishB(finishTimestamp))
        {
            data.carB_total_ms = (finishTimestamp >= greenTargetMs) ? (finishTimestamp - greenTargetMs) : 0;
            carB_finished = true;
            Serial.printf("Carro B cruzou a chegada: %lu ms (Reacao: %ld ms)%s\n",
                          data.carB_total_ms,
                          data.carB_reaction_ms,
                          data.carB_false_start ? " [QUEIMA]" : "");
        }

        if (carA_finished && carB_finished)
        {
            digitalWrite(pins.ledGreen, LOW);
            raceFinishedMs = now;
            currentState = RaceState::FINISHED;
            printRaceSummary();

            if (onFinishedCallback != nullptr)
            {
                onFinishedCallback(data);
            }
        }
        break;
    }

    case RaceState::FINISHED:
        if (now - raceFinishedMs >= 5000)
        {
            currentState = RaceState::IDLE;
            Serial.println("\n==================================");
            Serial.println("[LARGADA] Sistema pronto. Aguardando nova bateria...");
        }
        break;
    }

    lastBtnState = currentBtn;
    lastStartA = currentStartA;
    lastStartB = currentStartB;
}

void RaceController::checkFalseStart(unsigned long now, bool currentStartA, bool currentStartB)
{
    if (!carA_launched && lastStartA == LOW && currentStartA == HIGH)
    {
        data.carA_false_start = true;
        data.carA_reaction_ms = static_cast<long>(now) - static_cast<long>(greenTargetMs);
        carA_launched = true;
        Serial.println("[ALERTA] Carro A queimou a largada!");
    }
    if (!carB_launched && lastStartB == LOW && currentStartB == HIGH)
    {
        data.carB_false_start = true;
        data.carB_reaction_ms = static_cast<long>(now) - static_cast<long>(greenTargetMs);
        carB_launched = true;
        Serial.println("[ALERTA] Carro B queimou a largada!");
    }
}

void RaceController::printRaceSummary() const
{
    Serial.println("\n--- RESULTADO DA BATERIA ---");
    Serial.printf("Carro A -> Total: %.3fs | Reacao: %ld ms | False Start: %s\n",
                  data.carA_total_ms / 1000.0f,
                  data.carA_reaction_ms,
                  data.carA_false_start ? "SIM" : "NAO");
    Serial.printf("Carro B -> Total: %.3fs | Reacao: %ld ms | False Start: %s\n",
                  data.carB_total_ms / 1000.0f,
                  data.carB_reaction_ms,
                  data.carB_false_start ? "SIM" : "NAO");
}