#include <vector>
#include <memory>
#include "../CommandPattern/ICommand.hpp"

using namespace std;
class CommandStack{
    vector<unique_ptr<ICommand>> undo_stack;
    vector<unique_ptr<ICommand>> redo_stack;

public:
    bool execute(unique_ptr<ICommand> command);
    bool undo();
    bool redo();
    bool canUndo();
    bool canRedo();
    void clear();
};