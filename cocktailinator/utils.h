#ifndef UTILS_H
#define UTILS_H

// #define ESP32S3
#define ESP32C3

#ifdef ESP32S3
#define P1 1
#define P2 2
#define P3 3
#define P4 4
#define P5 5
#define P6 6
// #define P7 7
// #define P8 11
#define MIX_PIN 12
#define AERATE_PIN 13
#else
#define P1 0
#define P2 1
#define P3 2
#define P4 3
#define P5 4
#define P6 7
#define MIX_PIN 10
// #define AERATE_PIN 9
#endif

#define EXCESS 0.1 // extra pour units for tube priming overhead

#define UNIT_TIME_MS 8300 // 5000 ms is 0.6 oz, 8300ms ~ 1oz

enum State {
    IDLE = 0,
    POURING = 1,
    MIXING = 2,
    PURGE = 3
};
extern State state;

// typedef struct {
//     uint8_t pin;
//     const char *name;
// } pourPin;

#endif  // UTILS_H