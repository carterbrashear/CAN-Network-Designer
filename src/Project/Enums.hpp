#pragma once

#include <cstdint>

enum class ByteOrder : int {
    INTEL_LITTLE_ENDIAN = 0,
    MOTOROLA_BIG_ENDIAN = 1
};

enum class MuxType : int {
    STANDARD = 0,
    MULTIPLEXER_SWITCH = 1,
    MULTIPLEXED = 2
};

enum class SignalDataType : int {
    CUSTOM = 0,
    BOOL = 1,
    UINT8 = 2,
    INT8 = 3,
    UINT16 = 4,
    INT16 = 5,
    UINT32 = 6,
    INT32 = 7,
    UINT64 = 8,
    INT64 = 9,
    FLOAT32 = 10,
    FLOAT64 = 11
};
