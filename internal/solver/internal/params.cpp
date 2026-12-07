#pragma once

#include "internal/solver/solver.hpp"

#include <new>
#include <stdlib.h>
#include <string.h>

#include "internal/solver/internal/bits.cpp"
#include "internal/solver/solver.hpp"

typedef struct {
    int32 NumProf;
    int32 NumClass;
    int32 NumPPC;
    int32 NumSem;
    int32 NumDay;
    int32 NumTime;
    int32 MinTime;

    int32 MatWorkload;
    int32 MatSplit;
    int32 MatPreAllocated;
    int32 MatSlotAllowed;
    int32 MatInPPCSemester;
    int32 MatProfLectures;
    int32 MatProfPreference;
    int32 MatSlotPreference;

    usize InUse;
    usize Size;
    byte *Buffer;
} pInternal;

Params::~Params() {
    if (this->Internal != nullptr) {
        free(this->Internal);
    }
}

int Params::Resize(int32 P, int32 M, int32 C, int32 S, int32 D, int32 H, int32 t) {
    bool WithinRange = true &&
        P <= MAX_PROF  &&
        M <= MAX_CLASS &&
        C <= MAX_PPC   &&
        S <= MAX_SEM   &&
        D <= MAX_DAY   &&
        H <= MAX_TIME  &&
        t <= MAX_TIME;

    if (!WithinRange) {
        return -1;
    }

    int32 SzWorkload       = 8 * M;
    int32 SzSplit          = M;
    int32 SzPreAllocated   = M * D * H;
    int32 SzSlotAllowed    = C * D * H;
    int32 SzInPPCSemester  = C * S * M;
    int32 SzProfLectures   = P * M;
    int32 SzProfPreference = P * D;
    int32 SzSlotPreference = C * D * H;

    int32 Bits =
        SzWorkload + SzSplit + SzPreAllocated + SzSlotAllowed +
        SzInPPCSemester + SzProfLectures + SzProfPreference + SzSlotPreference;

    pInternal *I    = static_cast<pInternal*>(this->Internal);
    usize      Size = usize(Bits - 1)/8 + 1;

    if (I == nullptr || Size > I->Size) {
        if (I != nullptr) {
            free(I);
        }

        void *M = malloc(sizeof(pInternal) + Size);
        if (M == nullptr) {
            throw std::bad_alloc{};
        }

        I              = static_cast<pInternal*>(M);
        I->Size        = Size;
        I->Buffer      = (byte*)(I + 1);
        this->Internal = I;
    }

    I->NumProf  = P;
    I->NumClass = M;
    I->NumPPC   = C;
    I->NumSem   = S;
    I->NumDay   = D;
    I->NumTime  = H;
    I->MinTime  = t;

    I->MatWorkload       = 0;
    I->MatSplit          = I->MatWorkload       + SzWorkload;
    I->MatPreAllocated   = I->MatSplit          + SzSplit;
    I->MatSlotAllowed    = I->MatPreAllocated   + SzPreAllocated;
    I->MatInPPCSemester  = I->MatSlotAllowed    + SzSlotAllowed;
    I->MatProfLectures   = I->MatInPPCSemester  + SzInPPCSemester;
    I->MatProfPreference = I->MatProfLectures   + SzProfLectures;
    I->MatSlotPreference = I->MatProfPreference + SzProfPreference;

    I->InUse = Size;
    memset(I->Buffer, 0, Size);

    return 0;
}

byte *Params::Bytes() const { return static_cast<pInternal*>(this->Internal)->Buffer; }
usize Params::Size()  const { return static_cast<pInternal*>(this->Internal)->InUse; }

Prof  Params::Profs()   const { return static_cast<pInternal*>(this->Internal)->NumProf; }
Class Params::Classes() const { return static_cast<pInternal*>(this->Internal)->NumClass; }
Sem   Params::Sems()    const { return static_cast<pInternal*>(this->Internal)->NumSem; }
PPC   Params::PPCs()    const { return static_cast<pInternal*>(this->Internal)->NumPPC; }
Day   Params::Days()    const { return static_cast<pInternal*>(this->Internal)->NumDay; }
Time  Params::Times()   const { return static_cast<pInternal*>(this->Internal)->NumTime; }
Time  Params::MinTime() const { return static_cast<pInternal*>(this->Internal)->MinTime; }

int Params::Workload(Class m) const {
    pInternal *I = static_cast<pInternal*>(this->Internal);
    return int(I->Buffer[m]);
}

bool Params::Split(Class m) const {
    pInternal *I = static_cast<pInternal*>(this->Internal);
    return testbit(I->Buffer, uint64(
        I->MatSplit +
        m
    ));
}

bool Params::PreAllocated(Class m, Day d, Time h) const {
    pInternal *I = static_cast<pInternal*>(this->Internal);
    return testbit(I->Buffer, uint64(
        I->MatPreAllocated
        + m*I->NumDay*I->NumTime
        + d*I->NumTime
        + h
    ));
}

bool Params::SlotAllowed(PPC c, Day d, Time h) const {
    pInternal *I = static_cast<pInternal*>(this->Internal);
    return testbit(I->Buffer, uint64(
        I->MatSlotAllowed +
        c*I->NumDay*I->NumTime +
        d*I->NumTime +
        h
    ));
}

bool Params::InPPCSemester(PPC c, Sem s, Class m) const {
    pInternal *I = static_cast<pInternal*>(this->Internal);
    return testbit(I->Buffer, uint64(
        I->MatInPPCSemester +
        c*I->NumSem*I->NumClass +
        s*I->NumClass +
        m
    ));
}

bool Params::ProfLectures(Prof p, Class m) const {
    pInternal *I = static_cast<pInternal*>(this->Internal);
    return testbit(I->Buffer, uint64(
        I->MatProfLectures +
        p*I->NumClass +
        m
    ));
}

bool Params::ProfPreference(Prof p, Day d) const {
    pInternal *I = static_cast<pInternal*>(this->Internal);
    return testbit(I->Buffer, uint64(
        I->MatProfPreference +
        p*I->NumDay +
        d
    ));
}

bool Params::SlotPreference(PPC c, Day d, Time h) const {
    pInternal *I = static_cast<pInternal*>(this->Internal);
    return testbit(I->Buffer, uint64(
        I->MatSlotPreference +
        c*I->NumDay*I->NumTime +
        d*I->NumTime +
        h
    ));
}
