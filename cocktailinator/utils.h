#ifndef UTILS_H
#define UTILS_H

enum State {
    IDLE = 0,
    POURING = 1,
    MIXING = 2,
    PURGE = 3
};
extern State state;

#endif  // UTILS_H