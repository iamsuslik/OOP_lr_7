#pragma once

#include "npc.h"
#include <memory>
#include <vector>
#include <set>
#include <random>
#include <atomic>
#include <mutex>
#include <shared_mutex>
#include <thread>
#include <queue>
#include <condition_variable>
#include <unordered_map>
#include <iostream>

struct FightTask {
    std::shared_ptr<NPC> attacker;
    std::shared_ptr<NPC> defender;
};

class Game {
private:
    static constexpr int MAP_WIDTH = 100;
    static constexpr int MAP_HEIGHT = 100;
    static constexpr int TOTAL_NPCS = 50;
    static constexpr int GAME_DURATION_SECONDS = 30;

    std::vector<std::shared_ptr<NPC>> npcs;
    std::set<std::shared_ptr<NPC>> dead_npcs;

    std::thread movement_thread;
    std::thread fight_thread;
    std::thread print_thread;

    std::queue<FightTask> fight_queue;

    std::shared_mutex npcs_mutex;
    std::mutex fight_queue_mutex;
    std::mutex print_mutex;
    std::mutex dead_npcs_mutex;
    std::condition_variable fight_cv;

    std::atomic<bool> game_running{false};
    std::atomic<bool> stop_requested{false};

    std::random_device rd;
    std::mt19937 gen;
    std::uniform_int_distribution<> x_dist;
    std::uniform_int_distribution<> y_dist;

    std::unordered_map<int, int> move_distances;
    std::unordered_map<int, int> kill_distances;

    std::vector<std::string> npc_names;
    
public:
    Game();
    ~Game();
    
    void run();
    void stop();
    
private:
    void initialize_npcs();
    void initialize_distances();
    void initialize_names();

    void movement_worker();
    void fight_worker();
    void print_worker();

    void move_npc(std::shared_ptr<NPC> npc);
    bool process_fight(const FightTask& task);
    void print_map();
    bool is_npc_dead(const std::shared_ptr<NPC>& npc);
    void mark_npc_dead(const std::shared_ptr<NPC>& npc);

    int random_x() { return x_dist(gen); }
    int random_y() { return y_dist(gen); }

    char get_npc_symbol(NpcType type) const;
    std::string get_npc_type_name(NpcType type) const;

    int roll_dice() {
        static std::uniform_int_distribution<> dice_dist(1, 6);
        return dice_dist(gen);
    }
};
