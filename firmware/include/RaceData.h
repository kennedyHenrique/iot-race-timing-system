#ifndef RACE_DATA_H
#define RACE_DATA_H

#include <Arduino.h>

struct StartGatePins {
    uint8_t startA;
    uint8_t startB;
    uint8_t btnStart;
    uint8_t ledRed;
    uint8_t ledYellow;
    uint8_t ledGreen;
};

struct FinishGatePins {
    uint8_t finishA;
    uint8_t finishB;
};

struct RaceData {
    unsigned long carA_total_ms = 0;
    unsigned long carB_total_ms = 0;
    long carA_reaction_ms = 0;
    long carB_reaction_ms = 0;
    bool carA_false_start = false;
    bool carB_false_start = false;
};

#endif // RACE_DATA_H