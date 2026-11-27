#pragma once

#include "internal/solver/solver.hpp"

#include <malloc.h>
#include <new>
#include <string.h>

#include "internal/solver/internal/bits.cpp"

struct gInternal {
    uint32 NumClass;
    uint32 NumDay;
    uint32 NumTime;

    usize Size;
    byte *Buffer;
};

Schedule::~Schedule() {
    if (this->Internal != nullptr) {
        free(this->Internal);
    }
}

void Schedule::Resize(uint32 Classes, uint32 Days, uint32 Times) {
    gInternal *I    = static_cast<gInternal*>(this->Internal);
    usize      Size = (Classes * Days * Times - 1)/8 + 1;

    if (I == nullptr || Size > I->Size) {
        if (I != nullptr) {
            free(I);
        }

        void *M = malloc(sizeof(gInternal) + Size);
        if (M == nullptr) {
            throw std::bad_alloc{};
        }

        I              = (gInternal*)(M);
        I->Size        = Size;
        I->Buffer      = (byte*)(I + 1);
        this->Internal = I;
    }

    I->NumClass = Classes;
    I->NumDay   = Days;
    I->NumTime  = Times;
}

void Schedule::Zero() {
    gInternal *I = static_cast<gInternal*>(this->Internal);
    usize Size   = (I->NumClass * I->NumDay * I->NumTime - 1)/8 + 1;

    memset(I->Buffer, 0, Size);
}

bool Schedule::At(Class m, Day d, Time h) const {
    gInternal *I = static_cast<gInternal*>(this->Internal);
    return testbit(I->Buffer,
        m*I->NumDay*I->NumTime +
        d*I->NumTime +
        h
    );
}

void Schedule::Set(Class m, Day d, Time h) {
    gInternal *I = static_cast<gInternal*>(this->Internal);
    setbit(I->Buffer,
        m*I->NumDay*I->NumTime +
        d*I->NumTime +
        h
    );
}

void Schedule::Reset(Class m, Day d, Time h) {
    gInternal *I = static_cast<gInternal*>(this->Internal);
    resetbit(I->Buffer,
        m*I->NumDay*I->NumTime +
        d*I->NumTime +
        h
    );
}

Class Schedule::Classes() const { return static_cast<gInternal*>(this->Internal)->NumClass; }
Day   Schedule::Days()    const { return static_cast<gInternal*>(this->Internal)->NumDay; }
Time  Schedule::Times()   const { return static_cast<gInternal*>(this->Internal)->NumTime; }
