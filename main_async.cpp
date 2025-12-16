#include "include/game.h"
#include <iostream>
#include <thread>

int main() {
    try {
        std::cout << "========================================" << std::endl;
        std::cout << "   ASYNC NPC BATTLE SIMULATION" << std::endl;
        std::cout << "   Laboratory Work #7" << std::endl;
        std::cout << "   Multithreading with 3 threads" << std::endl;
        std::cout << "========================================" << std::endl;
        
        std::cout << "\nCreating game with 50 NPCs..." << std::endl;
        
        Game game;
        
        std::cout << "\nControls:" << std::endl;
        std::cout << "1. Press Enter to start the game" << std::endl;
        std::cout << "2. Game will run for 30 seconds" << std::endl;
        std::cout << "3. Map updates every second" << std::endl;
        std::cout << "4. Results will be displayed automatically" << std::endl;
        
        std::cout << "\nPress Enter to start...";
        std::cin.ignore();
        
        game.run();
        
        std::cout << "\n========================================" << std::endl;
        std::cout << "   SIMULATION COMPLETE" << std::endl;
        std::cout << "========================================" << std::endl;
        
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}
