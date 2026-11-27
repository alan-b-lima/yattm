#pragma once

#include <stdint.h>

typedef   signed char int8;
typedef unsigned char uint8;
typedef unsigned char byte;

typedef   signed short int16;
typedef unsigned short uint16;

typedef   signed int int32;
typedef unsigned int uint32;

#if UINTPTR_MAX == 0xffff'ffff'ffff'ffff
    typedef   signed long int64;
    typedef unsigned long uint64;
    
    typedef int64  size;
    typedef uint64 usize;
#elif UINTPTR_MAX == 0xffff'ffff
    typedef   signed long long int64;
    typedef unsigned long long uint64;
    
    typedef int32  size;
    typedef uint32 usize;
#else
    #error "unsupported word size"
#endif

static_assert(sizeof(int8)   == 1);
static_assert(sizeof(uint8)  == 1);
static_assert(sizeof(int16)  == 2);
static_assert(sizeof(uint16) == 2);
static_assert(sizeof(int32)  == 4);
static_assert(sizeof(uint32) == 4);
static_assert(sizeof(int64)  == 8);
static_assert(sizeof(uint64) == 8);