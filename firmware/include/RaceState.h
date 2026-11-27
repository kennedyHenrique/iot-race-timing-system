#ifndef RACE_STATE_H
#define RACE_STATE_H

enum class RaceState {
    IDLE,
    COUNTDOWN_RED,
    COUNTDOWN_YELLOW,
    RACING,
    FINISHED
};

#endif // RACE_STATE_H