#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>
#include "Enums.hpp"

struct SignalValue {
    int64_t id = 0;
    int64_t signal_id = 0;
    int64_t raw_value = 0;
    std::string description;
};

class Signal {
public:
    int64_t id = 0;
    int64_t message_id = 0;
    std::string name;
    uint16_t start_bit = 0;
    uint16_t bit_length = 8;
    ByteOrder byte_order = ByteOrder::INTEL_LITTLE_ENDIAN;
    SignalDataType data_type = SignalDataType::CUSTOM;
    bool is_signed = false;
    double factor = 1.0;
    double offset = 0.0;
    double min_value = 0.0;
    double max_value = 100.0;
    std::string unit;
    MuxType mux_type = MuxType::STANDARD;
    std::optional<uint32_t> mux_value;
    std::string comment;

    std::vector<SignalValue> value_descriptions;
    std::vector<int64_t> receiver_device_ids;

    double rawToPhysical(uint64_t raw) const;
    uint64_t physicalToRaw(double physical) const;

    void applyDataType(SignalDataType dt);

    // Infers SignalDataType from bit_length and is_signed (for DBs without a data_type column).
    static SignalDataType inferDataType(uint16_t bit_length, bool is_signed);

    // Returns all bit indices [0..511] occupied by this signal in CAN payload.
    std::vector<uint16_t> getOccupiedBits() const;
};
