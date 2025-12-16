#include <gtest/gtest.h>
#include "../include/npc.h"
#include "../include/slaver.h" 
#include "../include/knight.h" 
#include "../include/squirrel.h"
#include "../include/factory.h"
#include "../include/visitor.h"
#include "../include/observer.h"
#include "../test/test_factory.h"
#include <sstream>
#include <stdexcept>
#include <memory>


#define FactoryCreateNPC TestFactoryWrapper::CreateNPC

class MockObserver : public IFightObserver {
public:
    bool fight_observed = false;
    std::shared_ptr<NPC> last_attacker;
    std::shared_ptr<NPC> last_defender;
    bool last_win = false;

    void on_fight(const std::shared_ptr<NPC> attacker, const std::shared_ptr<NPC> defender, bool win) override {
        fight_observed = true;
        last_attacker = attacker;
        last_defender = defender;
        last_win = win;
    }
};

class NPCTest : public ::testing::Test {
protected:
    void SetUp() override {
        observer = std::make_shared<MockObserver>();
    }

    std::shared_ptr<MockObserver> observer;
};


TEST_F(NPCTest, FactoryNPCCreation) {
    auto slaver = TestFactoryWrapper::CreateNPC(SlaverType, 10, 10, "TestSlaver");
    auto knight = TestFactoryWrapper::CreateNPC(KnightType, 20, 20, "TestKnight");
    auto squirrel = TestFactoryWrapper::CreateNPC(SquirrelType, 30, 30, "TestSquirrel");
    
    EXPECT_NE(slaver, nullptr);
    EXPECT_NE(knight, nullptr);
    EXPECT_NE(squirrel, nullptr);
    
    EXPECT_EQ(slaver->get_type(), SlaverType);
    EXPECT_EQ(knight->get_type(), KnightType);
    EXPECT_EQ(squirrel->get_type(), SquirrelType);
}


TEST_F(NPCTest, DirectNPCCreation) {
    auto slaver = std::make_shared<Slaver>(10, 10, "TestSlaver");
    EXPECT_EQ(slaver->get_type(), SlaverType);
    EXPECT_EQ(slaver->get_x(), 10);
    EXPECT_EQ(slaver->get_y(), 10);
    EXPECT_EQ(slaver->get_name(), "TestSlaver");
}


TEST_F(NPCTest, DistanceCalculation) {
    auto npc1 = std::make_shared<Slaver>(50, 50, "Slaver1");
    auto npc2 = std::make_shared<Knight>(53, 54, "Knight1");

    EXPECT_TRUE(npc1->is_close(npc2, 6));
    EXPECT_FALSE(npc1->is_close(npc2, 4));
}

TEST_F(NPCTest, SlaverFightLogicWithVisitor) {
    auto slaver = std::make_shared<Slaver>(10, 10, "Slaver1");
    auto knight = std::make_shared<Knight>(10, 10, "Knight1");
    auto squirrel = std::make_shared<Squirrel>(10, 10, "Squirrel1");
    auto slaver2 = std::make_shared<Slaver>(10, 10, "Slaver2");
    
    slaver->subscribe(observer);

    auto knight_visitor = std::make_shared<BattleVisitor>(knight);
    EXPECT_TRUE(slaver->accept(knight_visitor)); 
    EXPECT_TRUE(observer->fight_observed);
    EXPECT_TRUE(observer->last_win); 
    EXPECT_EQ(observer->last_attacker->get_type(), KnightType);
    EXPECT_EQ(observer->last_defender->get_type(), SlaverType);
    observer->fight_observed = false;

    auto squirrel_visitor = std::make_shared<BattleVisitor>(squirrel);
    EXPECT_FALSE(slaver->accept(squirrel_visitor));
    EXPECT_TRUE(observer->fight_observed);
    EXPECT_FALSE(observer->last_win);
    observer->fight_observed = false;

    auto slaver_visitor = std::make_shared<BattleVisitor>(slaver2);
    EXPECT_FALSE(slaver->accept(slaver_visitor));
    EXPECT_TRUE(observer->fight_observed);
    EXPECT_FALSE(observer->last_win);
}


TEST_F(NPCTest, KnightFightLogicWithVisitor) {
    auto knight = std::make_shared<Knight>(10, 10, "Knight1");
    auto squirrel = std::make_shared<Squirrel>(10, 10, "Squirrel1");
    auto slaver = std::make_shared<Slaver>(10, 10, "Slaver1");
    auto knight2 = std::make_shared<Knight>(10, 10, "Knight2");
    
    knight->subscribe(observer);

    auto squirrel_visitor = std::make_shared<BattleVisitor>(squirrel);
    EXPECT_FALSE(knight->accept(squirrel_visitor));
    EXPECT_TRUE(observer->fight_observed);
    EXPECT_FALSE(observer->last_win);
    observer->fight_observed = false;

    auto slaver_visitor = std::make_shared<BattleVisitor>(slaver);
    EXPECT_FALSE(knight->accept(slaver_visitor));
    EXPECT_TRUE(observer->fight_observed);
    EXPECT_FALSE(observer->last_win);
    observer->fight_observed = false;

    auto knight_visitor = std::make_shared<BattleVisitor>(knight2);
    EXPECT_FALSE(knight->accept(knight_visitor));
    EXPECT_TRUE(observer->fight_observed);
    EXPECT_FALSE(observer->last_win);
}

TEST_F(NPCTest, SquirrelFightLogicWithVisitor) {
    auto squirrel = std::make_shared<Squirrel>(10, 10, "Squirrel1");
    auto slaver = std::make_shared<Slaver>(10, 10, "Slaver1");
    auto knight = std::make_shared<Knight>(10, 10, "Knight1");
    auto squirrel2 = std::make_shared<Squirrel>(10, 10, "Squirrel2");
    
    squirrel->subscribe(observer);

    auto slaver_visitor = std::make_shared<BattleVisitor>(slaver);

    bool result = squirrel->accept(slaver_visitor); 

    observer->fight_observed = false; 

    auto knight_visitor = std::make_shared<BattleVisitor>(knight);
    EXPECT_FALSE(squirrel->accept(knight_visitor));
    observer->fight_observed = false;

    auto squirrel_attacker_visitor = std::make_shared<BattleVisitor>(squirrel2);
    EXPECT_TRUE(squirrel->accept(squirrel_attacker_visitor));
    EXPECT_TRUE(observer->fight_observed);
    EXPECT_TRUE(observer->last_win);
}

TEST_F(NPCTest, SaveAndLoadWithFactory) {
    auto original_slaver = TestFactoryWrapper::CreateNPC(SlaverType, 12, 45, "TestSlaver");
    auto original_knight = TestFactoryWrapper::CreateNPC(KnightType, 32, 25, "TestKnight");
    auto original_squirrel = TestFactoryWrapper::CreateNPC(SquirrelType, 11, 22, "TestSquirrel");

    std::stringstream ss;
    original_slaver->save(ss);
    original_knight->save(ss);
    original_squirrel->save(ss);

    ss.seekg(0);

    auto loaded_slaver = TestFactoryWrapper::CreateNPC(ss);
    auto loaded_knight = TestFactoryWrapper::CreateNPC(ss);
    auto loaded_squirrel = TestFactoryWrapper::CreateNPC(ss);
    
    EXPECT_NE(loaded_slaver, nullptr);
    EXPECT_NE(loaded_knight, nullptr);
    EXPECT_NE(loaded_squirrel, nullptr);
    
    EXPECT_EQ(loaded_slaver->get_type(), SlaverType);
    EXPECT_EQ(loaded_slaver->get_x(), 12);
    EXPECT_EQ(loaded_slaver->get_y(), 45);
    EXPECT_EQ(loaded_slaver->get_name(), "TestSlaver");
    
    EXPECT_EQ(loaded_knight->get_type(), KnightType);
    EXPECT_EQ(loaded_knight->get_x(), 32);
    EXPECT_EQ(loaded_knight->get_y(), 25);
    EXPECT_EQ(loaded_knight->get_name(), "TestKnight");
    
    EXPECT_EQ(loaded_squirrel->get_type(), SquirrelType);
    EXPECT_EQ(loaded_squirrel->get_x(), 11);
    EXPECT_EQ(loaded_squirrel->get_y(), 22);
    EXPECT_EQ(loaded_squirrel->get_name(), "TestSquirrel");
}

TEST_F(NPCTest, FactoryObservers) {
    auto npc = TestFactoryWrapper::CreateNPC(SlaverType, 50, 50, "TestNPC");

    npc->subscribe(observer);

    auto knight = std::make_shared<Knight>(50, 50, "Attacker");

    auto visitor = std::make_shared<BattleVisitor>(knight);
    npc->accept(visitor);

    EXPECT_TRUE(observer->fight_observed);
}

TEST_F(NPCTest, InvalidTypeLoad) {
    std::stringstream ss;
    ss << "999 50 50 InvalidNPC" << std::endl;
    
    auto npc = TestFactoryWrapper::CreateNPC(ss);
    EXPECT_EQ(npc, nullptr);
}

TEST_F(NPCTest, OutputOperator) {
    auto slaver = std::make_shared<Slaver>(10, 20, "TestOutput");
    std::stringstream ss;
    ss << *slaver;
    
    std::string output = ss.str();
    EXPECT_TRUE(output.find("Slaver:") != std::string::npos);
    EXPECT_TRUE(output.find("\"TestOutput\"") != std::string::npos);
    EXPECT_TRUE(output.find("x:10") != std::string::npos);
    EXPECT_TRUE(output.find("y:20") != std::string::npos);
}

TEST_F(NPCTest, VisitorDifferentAttackers) {
    auto defender = std::make_shared<Squirrel>(10, 10, "Defender");
    defender->subscribe(observer);

    auto slaver = std::make_shared<Slaver>(10, 10, "SlaverAttacker");
    auto squirrel = std::make_shared<Squirrel>(10, 10, "SquirrelAttacker");
    auto knight = std::make_shared<Knight>(10, 10, "KnightAttacker");

    auto squirrel_visitor = std::make_shared<BattleVisitor>(squirrel);
    EXPECT_TRUE(defender->accept(squirrel_visitor));
    EXPECT_TRUE(observer->last_win);
    observer->fight_observed = false;

    auto knight_visitor = std::make_shared<BattleVisitor>(knight);
    EXPECT_FALSE(defender->accept(knight_visitor));
    EXPECT_FALSE(observer->last_win);
}

TEST_F(NPCTest, PrintMethod) {
    auto knight = std::make_shared<Knight>(15, 25, "PrintTest");

    std::stringstream output;
    auto old_buf = std::cout.rdbuf(output.rdbuf());
    
    knight->print();
    
    std::cout.rdbuf(old_buf);
    
    std::string result = output.str();
    EXPECT_TRUE(result.find("Knight:") != std::string::npos);
    EXPECT_TRUE(result.find("\"PrintTest\"") != std::string::npos);
    EXPECT_TRUE(result.find("x:15") != std::string::npos);
    EXPECT_TRUE(result.find("y:25") != std::string::npos);
}

int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
