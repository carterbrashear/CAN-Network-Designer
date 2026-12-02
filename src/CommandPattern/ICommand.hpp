#include <string_view>

//interface class of other command varieties stored as a stack
using namespace std;
class ICommand{
    public:
    virtual bool execute()= 0;
    virtual bool undo()= 0;
    virtual string_view getName()= 0;
    virtual ~ICommand()= default;
};