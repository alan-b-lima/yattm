#pragma once

#include "vendor/integers.hpp"

static bool testbit(const byte *bitset, uint64 offset) {
    byte   bit  = byte(1) << (offset & 7);
    uint64 byte = offset / 8;
    return (bitset[byte] & bit) != 0;
}

static void setbit(byte *bitset, uint64 offset) {
    byte   bit  = byte(1) << (offset & 7);
    uint64 byte = offset / 8;
    bitset[byte] |= bit;
}

static void resetbit(byte *bitset, uint64 offset) {
    byte   bit  = byte(1) << (offset & 7);
    uint64 byte = offset / 8;
    bitset[byte] &= ~bit;
}