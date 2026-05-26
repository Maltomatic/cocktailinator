
// #define ESP32S3
#define ESP32C3

#include "esp_system.h"
#include <Arduino.h>
#include <math.h>

#define EMPTY false
#if EMPTY
void setup() {
#ifdef ESP32S3
    rgbLedWrite(RGB_BUILTIN, 0, 0, 0);
#else
    digitalWrite(LED_BUILTIN, HIGH);
#endif
}
void loop() {}
#else

////////////////////////////////////////////////////////////////////////////////////

#include <LittleFS.h>
#include <stdint.h>

#include "chef.h"
#include "screen.h"
#include "utils.h"
#include "webpage_server.h"

// #ifndef millis
// void millis() {
//     return esp_timer_get_time() / 1000;
// }
// #endif

const char *WIFI_SSID = "2728haste";
const char *WIFI_PASSWORD = "internet";

#ifdef ESP32S3
#define P1 1
#define P2 2
#define P3 3
#define P4 4
#define P5 5
#define P6 6
#define P7 7
#define P8 11
#define MIX_PIN 12
#define AERATE_PIN 13
#else
#define P1 0
#define P2 1
#define P3 2
#define P4 3
#define P5 4
#define P6 7
#define P7 8
#define P8 9
#define MIX_PIN 10
// #define AERATE_PIN 9
#endif

#define EXCESS 0.1 // extra pour units for tube priming overhead

#define UNIT_TIME_MS 5000

typedef struct {
    uint8_t pin;
    const char *name;
} pourPin;

uint64_t mix_times[8];
uint64_t stir_time = 0;
bool active[8];
float current_recipe[8];
char currentDrinkName[96] = "";

const char* stateName(State currentState) {
    switch (currentState) {
        case IDLE: return "IDLE";
        case POURING: return "POURING";
        case MIXING: return "MIXING";
        case PURGE: return "PURGE";
        default: return "";
    }
}

void pour(int idx, float amount) {
    if (idx < 0 || idx >= CHEF_INGREDIENT_COUNT) return;

    amount += EXCESS;

    digitalWrite(P1 + idx, HIGH);
    uint32_t now = millis();
    uint32_t pour_time = uint32_t(amount * UNIT_TIME_MS); // 3 sec per unit liquid
    mix_times[idx] = now + pour_time;
    active[idx] = true;
    current_recipe[idx] = amount;
    Serial.printf("Pouring %s: %.2f units, will take %.2f seconds\n", IngredientMap[idx].name, amount, pour_time / 1000.0);
}

void stir() {
    digitalWrite(MIX_PIN, HIGH);
    stir_time = millis() + 5000; // mix for 5 sec
    state = MIXING;
}

bool finish_action() {
    uint32_t now = millis();
    bool done = true;
    if (state == MIXING) {
        // Serial.printf("Checking stir: now=%lu, stir_time=%lu\n", now, stir_time);
        if (now > stir_time) {
            digitalWrite(MIX_PIN, LOW);
            stir_time = 0;
            done = true;
        } else done = false;
    } else {
        for (int i = 0; i < CHEF_INGREDIENT_COUNT; i++) {
            if (mix_times[i] > now) {
                done = false;
            } else {
                if (active[i]) {
                    digitalWrite(P1 + i, LOW);
                    mix_times[i] = now;
                    Serial.printf("Done pouring %s\n", IngredientMap[i].name);
                    active[i] = false;
                }
            }
        }
    }
    return done;
}

void purge() {
    uint32_t now = millis();
    for (int i = 0; i < CHEF_INGREDIENT_COUNT; i++) {
        digitalWrite(P1 + i, HIGH);
        mix_times[i] = now + 5000; // purge tubes 3 sec
    }
    snprintf(currentDrinkName, sizeof(currentDrinkName), "PURGE");
    state = PURGE;
}

void forceStop() {
    for (int i = 0; i < CHEF_INGREDIENT_COUNT; i++) {
        digitalWrite(P1 + i, LOW);
        mix_times[i] = 0;
    }
    digitalWrite(MIX_PIN, LOW);
    stir_time = 0;
#ifdef AERATE_PIN
    digitalWrite(AERATE_PIN, LOW);
#endif
    state = IDLE;
}

void mix(int recipe_idx) {
    // dispatch pours for recipe
    if (recipe_idx < 0 || recipe_idx >= recipeCount) return;

    Serial.printf("Make: %s\n", recipes[recipe_idx].title);
    snprintf(currentDrinkName, sizeof(currentDrinkName), "%s", recipes[recipe_idx].title);
    Serial.println("Ingredients:");
    for (int i = 0; i < CHEF_INGREDIENT_COUNT; i++) {
        Serial.printf("  %s: %.2f\n", IngredientMap[i].name, recipes[recipe_idx].amounts[i]);
        if (recipes[recipe_idx].amounts[i] > 0) pour(i, recipes[recipe_idx].amounts[i]);
    }
    state = POURING;
}

bool initPins() {
    for (int i = 0; i < CHEF_INGREDIENT_COUNT; i++) {
        pinMode(P1 + i, OUTPUT);
        digitalWrite(P1 + i, LOW);
    }
    pinMode(MIX_PIN, OUTPUT);
    digitalWrite(MIX_PIN, LOW);
#ifdef ESP32S3
    pinMode(AERATE_PIN, OUTPUT);
    digitalWrite(AERATE_PIN, LOW);
#endif
    return true;
}

uint64_t last_LED_change = 0;
void setup() {
    Serial.begin(115200);
    while (!Serial);

    Serial.println("Cocktailinator starting up...");

    if (!initPins()) {
        Serial.println("Failed to initialize pins");
    }

#ifdef ESP32S3
    rgbLedWrite(RGB_BUILTIN, 64, 64, 64);
#else
    pinMode(LED_BUILTIN, OUTPUT);
    digitalWrite(LED_BUILTIN, LOW);
#endif
    Serial.println("Pins initialized.");

    initScreen();
    Serial.println("Screen initialized");

    for (int i = 0; i < CHEF_INGREDIENT_COUNT; i++) {
        mix_times[i] = 0;
        active[i] = false;
        current_recipe[i] = 0.0;
    }
    Serial.println("Times initialized");

    if (!LittleFS.begin()) {
        Serial.println("An Error has occurred while mounting LittleFS");
        return;
    }
    Serial.println("LittleFS mounted.");
    readRecipes("/recipes.txt");
    Serial.printf("Read %d recipes.\n", recipeCount);
    // // test print last recipe
    // if (recipeCount > 0) {
    //     Serial.printf("Last recipe title: %s\n", recipes[recipeCount - 1].title);
    //     Serial.print("Ingredients: ");
    //     for (int i = 0; i < CHEF_INGREDIENT_COUNT; i++) {
    //         Serial.printf("%s: %.2f ", IngredientMap[i].name, recipes[recipeCount - 1].amounts[i]);
    //     }
    //     Serial.println();
    // }
    webpageServerBegin(WIFI_SSID, WIFI_PASSWORD);

#ifdef ESP32S3
    rgbLedWrite(RGB_BUILTIN, 0, 64, 0);
#else
    digitalWrite(LED_BUILTIN, LOW);
#endif

    delay(500); // Delay for 1000 milliseconds

#ifdef ESP32S3
    rgbLedWrite(RGB_BUILTIN, 0, 0, 0);
#else
    digitalWrite(LED_BUILTIN, HIGH);
#endif

    last_LED_change = millis();
    Serial.println("Ready.");
}

bool led_high = false;
void loop() {
    webpageServerLoop();

    uint64_t now = millis();
    bool completion = finish_action();
    if (completion) {
        if (state == POURING) {
            Serial.println("Pouring done");
            state = MIXING;
            stir();
        } else if (state == MIXING) {
            Serial.println("Mixing done");
            state = IDLE;
            forceStop();
            currentDrinkName[0] = '\0';
// set LED
#ifdef ESP32S3
            rgbLedWrite(RGB_BUILTIN, 0, 64, 0);
#else
            digitalWrite(LED_BUILTIN, LOW);
#endif
            last_LED_change = now;
        } else if (state == PURGE) {
            Serial.println("Purge done");
            state = IDLE;
            forceStop();
            currentDrinkName[0] = '\0';
// set LED
#ifdef ESP32S3
            rgbLedWrite(RGB_BUILTIN, 0, 64, 0);
#else
            digitalWrite(LED_BUILTIN, LOW);
#endif
            last_LED_change = now;
        }
    } else {
        if (state == IDLE) {
            Serial.println("Active");
        }
    }

    drawStr1(state == IDLE ? "" : currentDrinkName);
    drawStr2(stateName(state));
    updateScreen();

    // LED control:
    // off when idle
    // white flash when pouring, white no flash while mixing after pour done
    // green for 0.5s after mix or purge done
    // blue on while purge
    if (now - last_LED_change > 500) {
        if (state == IDLE) {
#ifdef ESP32S3
            rgbLedWrite(RGB_BUILTIN, 0, 0, 0);
#else
            digitalWrite(LED_BUILTIN, HIGH);
#endif
            led_high = false;
        } else if (state == POURING) {
#ifdef ESP32S3
            digitalWrite(RGB_BUILTIN, led_high ? HIGH : LOW);
#else
            digitalWrite(LED_BUILTIN, led_high ? LOW : HIGH);
#endif
            led_high = !led_high;
        } else if (state == MIXING) {
#ifdef ESP32S3
            rgbLedWrite(RGB_BUILTIN, 64, 64, 64);
#else
            digitalWrite(LED_BUILTIN, LOW);
#endif
        } else if (state == PURGE) {
#ifdef ESP32S3
            rgbLedWrite(RGB_BUILTIN, 0, 0, 64);
#else
            digitalWrite(LED_BUILTIN, LOW);
#endif
        }
        last_LED_change = now;
    }
}

////////////////////////////////////////////////////////////////////////////////////
#endif