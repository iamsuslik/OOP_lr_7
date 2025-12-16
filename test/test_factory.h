#ifndef TEST_FACTORY_H
#define TEST_FACTORY_H

#include <memory>
#include <string>
#include <iostream>
#include "../include/npc.h"

namespace TestFactory {
    std::shared_ptr<NPC> CreateNPC(NpcType type, int x, int y, const std::string& name);
    std::shared_ptr<NPC> CreateNPC(std::istream &is);
}


class TestFactoryWrapper {
public:
    static std::shared_ptr<NPC> CreateNPC(NpcType type, int x, int y, const std::string& name) {
        return TestFactory::CreateNPC(type, x, y, name);
    }
    
    static std::shared_ptr<NPC> CreateNPC(std::istream &is) {
        return TestFactory::CreateNPC(is);
    }
};

#endif // TEST_FACTORY_H
