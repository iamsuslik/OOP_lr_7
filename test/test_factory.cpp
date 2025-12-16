#include "test_factory.h"
#include "../include/slaver.h"
#include "../include/knight.h"
#include "../include/squirrel.h"

namespace TestFactory {
    std::shared_ptr<NPC> CreateNPC(NpcType type, int x, int y, const std::string& name) {
        switch (type) {
            case SquirrelType: return std::make_shared<Squirrel>(x, y, name);
            case SlaverType:   return std::make_shared<Slaver>(x, y, name);
            case KnightType:   return std::make_shared<Knight>(x, y, name);
            default: return nullptr;
        }
    }

    std::shared_ptr<NPC> CreateNPC(std::istream &is) {
        int type{0};
        if (is >> type) {
            switch (type) {
                case SquirrelType: return std::make_shared<Squirrel>(is);
                case SlaverType:   return std::make_shared<Slaver>(is);
                case KnightType:   return std::make_shared<Knight>(is);
                default: return nullptr;
            }
        }
        return nullptr;
    }
}
