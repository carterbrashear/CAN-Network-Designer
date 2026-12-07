#include "Message.hpp"

uint8_t Message::getPayloadBytes(){
    return 0;
}

bool Message::validateSignalFit(const Signal& new_sig){
    return true;
}

bool Message::validateNoCollision(const Signal& new_sig){
    return true;
}