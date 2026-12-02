#pragma once
#include <cstdint>
#include <string>
#include "../Project/NetworkProject.hpp"
#include "../CommandPattern/CommandStack.hpp"

using namespace std;
class MessageTablePanel{
    private:
        uint64_t selectedMessageID;
        string filterQuery;
    public:
        void mRender(NetworkProject& project, CommandStack& commands);
};