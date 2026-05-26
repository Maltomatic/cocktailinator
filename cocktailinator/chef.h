#ifndef CHEF_H
#define CHEF_H
#include <Arduino.h>
#include <math.h>

#define CHEF_INGREDIENT_COUNT 8
#define MaxTitleLength 64
#define MaxRecipes 32

typedef struct {
    const char* name;
    size_t slot;
} IngredientType;

struct Recipe {
    char title[64];
    float amounts[CHEF_INGREDIENT_COUNT];
};

extern Recipe recipes[MaxRecipes];
extern int recipeCount;
extern const IngredientType IngredientMap[CHEF_INGREDIENT_COUNT];

bool isIngredientLine(const String& line);
bool readRecipes(const char* path);

#endif  // CHEF_H