#pragma once
#include <optional>
#include <vector>
#include <string>
#include <cstdint>
#include "../Project/Signal.hpp"

using namespace std;
class Message{
public:
    int64_t id;
    int64_t bus_id;
    optional<int64_t> transmitter_id;
    uint32_t can_id;
    bool is_extended;
    bool is_fd;
    uint8_t dlc;
    string name;
    uint32_t cycle_time_ms;
    string comment;
    vector<Signal> signals;
    uint8_t getPayloadBytes();
    bool validateSignalFit(const Signal& new_sig);
    bool validateNoCollision(const Signal& new_sig);
};