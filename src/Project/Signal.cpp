#include "Signal.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>

SignalDataType Signal::inferDataType(uint16_t bit_length, bool is_signed) {
    if (bit_length == 1 && !is_signed) return SignalDataType::BOOL;
    if (bit_length == 8) return is_signed ? SignalDataType::INT8 : SignalDataType::UINT8;
    if (bit_length == 16) return is_signed ? SignalDataType::INT16 : SignalDataType::UINT16;
    if (bit_length == 32) return is_signed ? SignalDataType::INT32 : SignalDataType::UINT32;
    if (bit_length == 64) return is_signed ? SignalDataType::INT64 : SignalDataType::UINT64;
    return SignalDataType::CUSTOM;
}

void Signal::applyDataType(SignalDataType dt) {
    data_type = dt;
    switch (dt) {
        case SignalDataType::BOOL:
            bit_length = 1;
            is_signed = false;
            factor = 1.0;
            offset = 0.0;
            min_value = 0.0;
            max_value = 1.0;
            break;
        case SignalDataType::UINT8:
            bit_length = 8;
            is_signed = false;
            min_value = 0.0;
            max_value = 255.0;
            break;
        case SignalDataType::INT8:
            bit_length = 8;
            is_signed = true;
            min_value = -128.0;
            max_value = 127.0;
            break;
        case SignalDataType::UINT16:
            bit_length = 16;
            is_signed = false;
            min_value = 0.0;
            max_value = 65535.0;
            break;
        case SignalDataType::INT16:
            bit_length = 16;
            is_signed = true;
            min_value = -32768.0;
            max_value = 32767.0;
            break;
        case SignalDataType::UINT32:
            bit_length = 32;
            is_signed = false;
            min_value = 0.0;
            max_value = 4294967295.0;
            break;
        case SignalDataType::INT32:
            bit_length = 32;
            is_signed = true;
            min_value = -2147483648.0;
            max_value = 2147483647.0;
            break;
        case SignalDataType::UINT64:
            bit_length = 64;
            is_signed = false;
            break;
        case SignalDataType::INT64:
            bit_length = 64;
            is_signed = true;
            break;
        case SignalDataType::FLOAT32:
            bit_length = 32;
            is_signed = true;
            factor = 1.0;
            offset = 0.0;
            min_value = -1e38;
            max_value = 1e38;
            break;
        case SignalDataType::FLOAT64:
            bit_length = 64;
            is_signed = true;
            factor = 1.0;
            offset = 0.0;
            min_value = -1e308;
            max_value = 1e308;
            break;
        case SignalDataType::CUSTOM:
        default:
            break;
    }
}

double Signal::rawToPhysical(uint64_t raw) const {
    if (data_type == SignalDataType::FLOAT32 && bit_length == 32) {
        uint32_t raw32 = static_cast<uint32_t>(raw & 0xFFFFFFFF);
        float fval = 0.0f;
        std::memcpy(&fval, &raw32, sizeof(float));
        return static_cast<double>(fval) * factor + offset;
    } else if (data_type == SignalDataType::FLOAT64 && bit_length == 64) {
        double dval = 0.0;
        std::memcpy(&dval, &raw, sizeof(double));
        return dval * factor + offset;
    }

    if (is_signed && bit_length > 0 && bit_length < 64) {
        uint64_t sign_mask = 1ULL << (bit_length - 1);
        if (raw & sign_mask) {
            uint64_t mask = (~0ULL) << bit_length;
            int64_t sraw = static_cast<int64_t>(raw | mask);
            return static_cast<double>(sraw) * factor + offset;
        }
    }
    return static_cast<double>(raw) * factor + offset;
}

uint64_t Signal::physicalToRaw(double physical) const {
    if (data_type == SignalDataType::FLOAT32 && bit_length == 32) {
        double unscaled = (factor != 0.0) ? ((physical - offset) / factor) : physical;
        float fval = static_cast<float>(unscaled);
        uint32_t raw32 = 0;
        std::memcpy(&raw32, &fval, sizeof(float));
        return static_cast<uint64_t>(raw32);
    } else if (data_type == SignalDataType::FLOAT64 && bit_length == 64) {
        double unscaled = (factor != 0.0) ? ((physical - offset) / factor) : physical;
        uint64_t raw64 = 0;
        std::memcpy(&raw64, &unscaled, sizeof(double));
        return raw64;
    }

    if (factor == 0.0) return 0;
    double raw_f = (physical - offset) / factor;
    if (is_signed) {
        auto sraw = static_cast<int64_t>(std::round(raw_f));
        uint64_t mask = (bit_length >= 64) ? ~0ULL : ((1ULL << bit_length) - 1);
        return static_cast<uint64_t>(sraw) & mask;
    } else {
        if (raw_f < 0.0) raw_f = 0.0;
        auto uraw = static_cast<uint64_t>(std::round(raw_f));
        uint64_t mask = (bit_length >= 64) ? ~0ULL : ((1ULL << bit_length) - 1);
        return uraw & mask;
    }
}

std::vector<uint16_t> Signal::getOccupiedBits() const {
    std::vector<uint16_t> bits;
    if (bit_length == 0) return bits;
    bits.reserve(bit_length);

    if (byte_order == ByteOrder::INTEL_LITTLE_ENDIAN) {
        for (uint16_t i = 0; i < bit_length; ++i) {
            bits.push_back(start_bit + i);
        }
    } else {
        int current_byte = start_bit / 8;
        int current_bit_in_byte = start_bit % 8;

        for (uint16_t i = 0; i < bit_length; ++i) {
            bits.push_back(static_cast<uint16_t>(current_byte * 8 + current_bit_in_byte));
            if (current_bit_in_byte == 0) {
                current_byte += 1;
                current_bit_in_byte = 7;
            } else {
                current_bit_in_byte -= 1;
            }
        }
    }

    return bits;
}
