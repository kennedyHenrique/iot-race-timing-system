#ifndef RACE_CONTROLLER_H
#define RACE_CONTROLLER_H

#include <Arduino.h>
#include "RaceState.h"
#include "RaceData.h"
#include "EspNowManager.h"

typedef void (*RaceFinishedCallback)(const RaceData &data);

class RaceController {
private:
    StartGatePins pins;
    EspNowManager &espNow;
    RaceState currentState;
    RaceData data;
    RaceFinishedCallback onFinishedCallback = nullptr;

    unsigned long stateStartMs = 0;
    unsigned long greenTargetMs = 0;
    unsigned long raceFinishedMs = 0;

    bool lastBtnState = HIGH;
    bool lastStartA = HIGH;
    bool lastStartB = HIGH;

    bool carA_launched = false;
    bool carB_launched = false;
    bool carA_finished = false;
    bool carB_finished = false;

    void resetRaceMetrics();
    void checkFalseStart(unsigned long now, bool currentStartA, bool currentStartB);
    void printRaceSummary() const;

public:
    RaceController(const StartGatePins &gatePins, EspNowManager &espNowManager);

    void begin();
    void update();
    void setOnFinishedCallback(RaceFinishedCallback callback) {
        onFinishedCallback = callback;
    }
};

#endif // RACE_CONTROLLER_H