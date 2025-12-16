#include "../include/game.h"
#include "../include/factory.h"
#include "../include/visitor.h"
#include <iostream>
#include <chrono>
#include <iomanip>
#include <algorithm>
#include <cmath>
#include <sstream>

using namespace std::chrono_literals;

Game::Game() 
    : gen(rd())
    , x_dist(0, MAP_WIDTH - 1)
    , y_dist(0, MAP_HEIGHT - 1) 
{
    initialize_distances();
    initialize_names();
    initialize_npcs();
}

Game::~Game() {
    stop();
}

void Game::initialize_distances() {
    move_distances[SquirrelType] = 5;
    move_distances[SlaverType] = 10;
    move_distances[KnightType] = 30;
    
    kill_distances[SquirrelType] = 5;
    kill_distances[SlaverType] = 10;
    kill_distances[KnightType] = 10;
}

void Game::initialize_names() {
    npc_names = {
        "Aragorn", "Legolas", "Gimli", "Gandalf", "Frodo",
        "Sam", "Merry", "Pippin", "Boromir", "Saruman",
        "Sauron", "Gollum", "Arwen", "Galadriel", "Elrond",
        "Bilbo", "Thorin", "Balin", "Dwalin", "Bifur",
        "Bofur", "Bombur", "Fili", "Kili", "Oin",
        "Gloin", "Dori", "Nori", "Ori", "Thranduil",
        "Bard", "Smaug", "Beorn", "Radagast", "Tom",
        "Goldberry", "WitchKing", "Eowyn", "Theoden", "Eomer",
        "Faramir", "Denethor", "Shelob", "Treebeard", "Quickbeam",
        "Hama", "Gamling", "Haldir", "Celeborn", "Cirdan"
    };
}

void Game::initialize_npcs() {
    std::lock_guard<std::shared_mutex> lock(npcs_mutex);

    std::uniform_int_distribution<> type_dist(1, 3);
    
    for (int i = 0; i < TOTAL_NPCS; ++i) {
        NpcType type = static_cast<NpcType>(type_dist(gen));
        int x = random_x();
        int y = random_y();
        std::string name = npc_names[i % npc_names.size()];
        
        auto npc = Factory::CreateNPC(type, x, y, name);
        if (npc) {
            npcs.push_back(npc);
        }
    }
    
    std::cout << "Initialized " << npcs.size() << " NPCs" << std::endl;
}

bool Game::is_npc_dead(const std::shared_ptr<NPC>& npc) {
    std::lock_guard<std::mutex> lock(dead_npcs_mutex);
    return dead_npcs.find(npc) != dead_npcs.end();
}

void Game::mark_npc_dead(const std::shared_ptr<NPC>& npc) {
    std::lock_guard<std::mutex> lock(dead_npcs_mutex);
    dead_npcs.insert(npc);
}

void Game::move_npc(std::shared_ptr<NPC> npc) {
    if (is_npc_dead(npc)) {
        return;
    }

    int move_distance = 10;
    auto it = move_distances.find(npc->get_type());
    if (it != move_distances.end()) {
        move_distance = it->second;
    }

    std::uniform_int_distribution<> dir_dist(-move_distance, move_distance);
    int dx = dir_dist(gen);
    int dy = dir_dist(gen);
    {
        std::lock_guard<std::mutex> lock(print_mutex);
        std::cout << "MOVEMENT: " << npc->get_name() 
                  << " (" << get_npc_type_name(npc->get_type()) << ")"
                  << " moved by (" << dx << ", " << dy << ")" << std::endl;
    }
}

void Game::movement_worker() {
    while (game_running && !stop_requested) {
        std::vector<std::shared_ptr<NPC>> npcs_copy;
        {
            std::shared_lock<std::shared_mutex> lock(npcs_mutex);
            npcs_copy = npcs;
        }

        for (const auto& npc : npcs_copy) {
            if (is_npc_dead(npc)) continue;

            move_npc(npc);

            int kill_distance = 10;
            auto it = kill_distances.find(npc->get_type());
            if (it != kill_distances.end()) {
                kill_distance = it->second;
            }
            
            for (const auto& other : npcs_copy) {
                if (other == npc || is_npc_dead(other)) continue;
                
                if (npc->is_close(other, kill_distance)) {
                    FightTask task{npc, other};
                    {
                        std::lock_guard<std::mutex> lock(fight_queue_mutex);
                        fight_queue.push(task);

                        std::lock_guard<std::mutex> print_lock(print_mutex);
                        std::cout << "COMBAT DETECTED: " 
                                  << npc->get_name() << " vs " << other->get_name()
                                  << " at distance " 
                                  << sqrt(pow(npc->get_x() - other->get_x(), 2) + 
                                          pow(npc->get_y() - other->get_y(), 2))
                                  << std::endl;
                    }
                    fight_cv.notify_one();
                }
            }
        }

        std::this_thread::sleep_for(100ms);
    }
}

bool Game::process_fight(const FightTask& task) {
    auto attacker = task.attacker;
    auto defender = task.defender;

    if (is_npc_dead(attacker) || is_npc_dead(defender)) {
        return false;
    }

    int attack_power = roll_dice();
    int defense_power = roll_dice();

    auto visitor = std::make_shared<BattleVisitor>(attacker);
    bool can_kill = defender->accept(visitor);

    if (can_kill && attack_power > defense_power) {
        mark_npc_dead(defender);

        {
            std::lock_guard<std::mutex> lock(print_mutex);
            std::cout << "FIGHT: " << attacker->get_name() 
                      << " [" << get_npc_type_name(attacker->get_type()) << "]"
                      << " attacked " << defender->get_name()
                      << " [" << get_npc_type_name(defender->get_type()) << "]"
                      << " (attack: " << attack_power 
                      << " vs defense: " << defense_power << ") -> KILLED!" 
                      << std::endl;
        }
        return true;
    } else {
        {
            std::lock_guard<std::mutex> lock(print_mutex);
            std::cout << "FIGHT: " << attacker->get_name() 
                      << " [" << get_npc_type_name(attacker->get_type()) << "]"
                      << " attacked " << defender->get_name()
                      << " [" << get_npc_type_name(defender->get_type()) << "]"
                      << " (attack: " << attack_power 
                      << " vs defense: " << defense_power << ") -> FAILED" 
                      << std::endl;
        }
        return false;
    }
}

void Game::fight_worker() {
    while (game_running && !stop_requested) {
        FightTask task;
        bool has_task = false;
        
        {
            std::unique_lock<std::mutex> lock(fight_queue_mutex);
            if (fight_cv.wait_for(lock, 100ms, [this]() { 
                return !fight_queue.empty() || stop_requested; 
            })) {
                if (!fight_queue.empty()) {
                    task = fight_queue.front();
                    fight_queue.pop();
                    has_task = true;
                }
            }
        }
        
        if (has_task) {
            process_fight(task);
        }
    }
}

char Game::get_npc_symbol(NpcType type) const {
    switch (type) {
        case SquirrelType: return 'S';
        case SlaverType:   return 'R';
        case KnightType:   return 'K';
        default:           return '?';
    }
}

std::string Game::get_npc_type_name(NpcType type) const {
    switch (type) {
        case SquirrelType: return "Squirrel";
        case SlaverType:   return "Slaver";
        case KnightType:   return "Knight";
        default:           return "Unknown";
    }
}

void Game::print_map() {
    std::lock_guard<std::mutex> lock(print_mutex);

    constexpr int DISPLAY_WIDTH = 50;
    constexpr int DISPLAY_HEIGHT = 20;
    constexpr int MAP_BORDER = 2;

    float scale_x = static_cast<float>(DISPLAY_WIDTH - 2 * MAP_BORDER) / MAP_WIDTH;
    float scale_y = static_cast<float>(DISPLAY_HEIGHT - 2 * MAP_BORDER) / MAP_HEIGHT;
    
    std::vector<std::vector<char>> display(DISPLAY_HEIGHT, 
                                          std::vector<char>(DISPLAY_WIDTH, '.'));

    for (int i = 0; i < DISPLAY_WIDTH; ++i) {
        display[0][i] = '-';
        display[DISPLAY_HEIGHT-1][i] = '-';
    }
    for (int i = 0; i < DISPLAY_HEIGHT; ++i) {
        display[i][0] = '|';
        display[i][DISPLAY_WIDTH-1] = '|';
    }

    std::vector<std::shared_ptr<NPC>> npcs_copy;
    {
        std::shared_lock<std::shared_mutex> lock(npcs_mutex);
        npcs_copy = npcs;
    }

    for (const auto& npc : npcs_copy) {
        if (is_npc_dead(npc)) continue;

        int display_x = MAP_BORDER + static_cast<int>(npc->get_x() * scale_x);
        int display_y = MAP_BORDER + static_cast<int>(npc->get_y() * scale_y);

        display_x = std::max(MAP_BORDER, std::min(DISPLAY_WIDTH - 1 - MAP_BORDER, display_x));
        display_y = std::max(MAP_BORDER, std::min(DISPLAY_HEIGHT - 1 - MAP_BORDER, display_y));

        char symbol = get_npc_symbol(npc->get_type());
        display[display_y][display_x] = symbol;
    }

    std::cout << "\n=== GAME MAP (" << MAP_WIDTH << "x" << MAP_HEIGHT << ") ===" << std::endl;
    std::cout << "Legend: S=Squirrel, R=Slaver, K=Knight, .=empty, |=border\n" << std::endl;
    
    for (const auto& row : display) {
        for (char c : row) {
            std::cout << c;
        }
        std::cout << std::endl;
    }

    int alive_count = 0;
    {
        std::shared_lock<std::shared_mutex> lock(npcs_mutex);
        std::lock_guard<std::mutex> dead_lock(dead_npcs_mutex);
        alive_count = npcs.size() - dead_npcs.size();
    }
    
    std::cout << "\nSTATS: Alive: " << alive_count 
              << " | Dead: " << dead_npcs.size() 
              << " | Total: " << npcs.size() << std::endl;
    std::cout << "Queued fights: " << fight_queue.size() << std::endl;
    std::cout << "==============================" << std::endl;
}

void Game::print_worker() {
    int tick = 0;
    while (game_running && !stop_requested) {
        print_map();
        tick++;

        if (tick % 5 == 0) {
            std::lock_guard<std::mutex> lock(print_mutex);
            std::cout << "\n=== GAME TICK " << tick << " ===" << std::endl;

            std::shared_lock<std::shared_mutex> npc_lock(npcs_mutex);
            std::cout << "Living NPCs:" << std::endl;
            for (const auto& npc : npcs) {
                if (!is_npc_dead(npc)) {
                    std::cout << "  - " << npc->get_name() 
                              << " (" << get_npc_type_name(npc->get_type()) << ")"
                              << " at (" << npc->get_x() << ", " << npc->get_y() << ")"
                              << std::endl;
                }
            }
        }
        
        std::this_thread::sleep_for(1s);
    }
}

void Game::run() {
    game_running = true;
    stop_requested = false;
    
    std::cout << "\n=== STARTING GAME ===" << std::endl;
    std::cout << "Duration: " << GAME_DURATION_SECONDS << " seconds" << std::endl;
    std::cout << "Map size: " << MAP_WIDTH << "x" << MAP_HEIGHT << std::endl;
    std::cout << "Total NPCs: " << npcs.size() << std::endl;
    std::cout << "Threads: Movement, Fight, Display" << std::endl;

    movement_thread = std::thread(&Game::movement_worker, this);
    fight_thread = std::thread(&Game::fight_worker, this);
    print_thread = std::thread(&Game::print_worker, this);

    auto start_time = std::chrono::steady_clock::now();
    auto end_time = start_time + std::chrono::seconds(GAME_DURATION_SECONDS);
    
    while (std::chrono::steady_clock::now() < end_time && !stop_requested) {
        std::this_thread::sleep_for(500ms);
    }

    stop();

    {
        std::lock_guard<std::mutex> lock(print_mutex);
        std::cout << "\n=== GAME OVER ===" << std::endl;
        std::cout << "Game ran for " << GAME_DURATION_SECONDS << " seconds" << std::endl;
        std::cout << "Survivors (" << (npcs.size() - dead_npcs.size()) << "):" << std::endl;
        
        std::shared_lock<std::shared_mutex> npc_lock(npcs_mutex);
        int survivor_num = 1;
        for (const auto& npc : npcs) {
            if (!is_npc_dead(npc)) {
                std::cout << "  " << survivor_num++ << ". ";
                std::cout << npc->get_name() 
                          << " (" << get_npc_type_name(npc->get_type()) << ")"
                          << " at (" << npc->get_x() << ", " << npc->get_y() << ")"
                          << std::endl;
            }
        }
        
        if (survivor_num == 1) {
            std::cout << "  No survivors! All NPCs are dead." << std::endl;
        }
        
        std::cout << "\nDead NPCs (" << dead_npcs.size() << "):" << std::endl;
        for (const auto& npc : dead_npcs) {
            std::cout << "  - " << npc->get_name() 
                      << " (" << get_npc_type_name(npc->get_type()) << ")"
                      << std::endl;
        }
    }
}

void Game::stop() {
    stop_requested = true;
    game_running = false;

    fight_cv.notify_all();

    if (movement_thread.joinable()) {
        movement_thread.join();
        std::cout << "Movement thread stopped" << std::endl;
    }
    
    if (fight_thread.joinable()) {
        fight_thread.join();
        std::cout << "Fight thread stopped" << std::endl;
    }
    
    if (print_thread.joinable()) {
        print_thread.join();
        std::cout << "Print thread stopped" << std::endl;
    }
}
