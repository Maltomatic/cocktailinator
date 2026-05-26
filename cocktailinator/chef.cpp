#include <Arduino.h>
#include <LittleFS.h>

#include <ctype.h>
#include <stdio.h>
#include <string.h>

#include "chef.h"

const IngredientType IngredientMap[] = {
    {"whiskey", 0},
    {"gin", 1},
    {"rum", 2},
    {"tequila", 3},
    {"lemon", 4},
    {"berry", 5},
    {"herb", 6},
    {"jaegermeister", 7},
};

Recipe recipes[MaxRecipes];
int recipeCount = 0;

bool isIngredientLine(const String& line) {
    if (line.isEmpty()) {
        return false;
    }

    const char first = line.charAt(0);
    return isdigit(static_cast<unsigned char>(first)) != 0 || first == '.';
}

bool readRecipes(const char* path){
    File file = LittleFS.open(path, "r");
    if (!file) {
        Serial.println("Failed to open recipe file");
        return false;
    }

    int idx = -1; // index of current recipe, -1 == none yet
    while (file.available()) {
        String line = file.readStringUntil('\n');
        line.trim();

        if (line.isEmpty()) {
            // blank line separates recipes
            continue;
        }

        if (!isIngredientLine(line)) {
            // start a new recipe
            if (idx + 1 >= MaxRecipes) {
                Serial.println("MaxRecipes exceeded, stopping parse");
                break;
            }
            idx++;
            // zero amounts
            for (int i = 0; i < CHEF_INGREDIENT_COUNT; i++) recipes[idx].amounts[i] = 0.0;
            strncpy(recipes[idx].title, line.c_str(), MaxTitleLength - 1);
            recipes[idx].title[MaxTitleLength - 1] = '\0';
            Serial.printf("Starting to build recipe: %s\n", recipes[idx].title);
            continue;
        }

        if (idx < 0) {
            continue;
        }

        // parse a single amount and ingredient name
        float amount = 0.0;
        char ingredient[32] = {0};
        int scanned = sscanf(line.c_str(), "%f %31s", &amount, ingredient);
        if (scanned != 2) {
            Serial.printf("Invalid ingredient line in recipe %s: %s\n", recipes[idx].title, line.c_str());
            continue;
        }
        // Serial.printf("Parsed amount for recipe %s: %f, ingredient: %s\n", recipes[idx].title, amount, ingredient);

        bool mapped = false;
        for (int i = 0; i < CHEF_INGREDIENT_COUNT; i++) {
            if (strcmp(ingredient, IngredientMap[i].name) == 0) {
                recipes[idx].amounts[IngredientMap[i].slot] = amount;
                // Serial.printf("Mapped ingredient %s to slot %d\n", IngredientMap[i].name, IngredientMap[i].slot);
                mapped = true;
                break;
            }
        }
        if (!mapped) {
            Serial.printf("Unknown ingredient '%s' in recipe %s\n", ingredient, recipes[idx].title);
        }
    }
    recipeCount = (idx < 0) ? 0 : (idx + 1);

    file.close();
    if (idx >= 0) return true;
    else return false;
}