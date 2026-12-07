#pragma once
#include <cstdint>
#include <string>
#include "../../Project/NetworkProject.hpp"
#include "../../CommandPattern/CommandStack.hpp"
#include "../../Database/DatabaseManager.hpp"

using namespace std;
class MessageTablePanel{
    private:
        uint64_t selectedMessageID;
        string filterQuery;
    public:
        void render(NetworkProject& project, CommandStack& commands);
};