#pragma once

#include <random>

class Dice {
private:
    std::random_device rd;
    std::mt19937 gen;
    std::uniform_int_distribution<> dist{1, 6};
    
public:
    Dice();
    int roll();
};
