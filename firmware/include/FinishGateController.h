#ifndef FINISH_GATE_CONTROLLER_H
#define FINISH_GATE_CONTROLLER_H

#include <Arduino.h>
#include "RaceData.h"
#include "EspNowManager.h"

class FinishGateController
{
private:
    FinishGatePins pins;
    EspNowManager &espNow;

    bool lastFinishA = HIGH;
    bool lastFinishB = HIGH;

    unsigned long lastTriggerAMs = 0;
    unsigned long lastTriggerBMs = 0;
    static constexpr unsigned long DEBOUNCE_MS = 1500;

public:
    FinishGateController(const FinishGatePins &gatePins, EspNowManager &espNowManager);

    void begin();
    void update();
};

#endif // FINISH_GATE_CONTROLLER_H