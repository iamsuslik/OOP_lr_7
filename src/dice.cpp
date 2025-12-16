#include "../include/dice.h"

Dice::Dice() : gen(rd()) {}

int Dice::roll() {
    return dist(gen);
}
