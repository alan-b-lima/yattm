#pragma once

#include "internal/solver/solver.hpp"

#include <new>
#include <stdlib.h>
#include <string.h>

#include "internal/solver/internal/bits.cpp"
#include "internal/solver/solver.hpp"

struct pInternal {
    uint32 NumProf;
    uint32 NumClass;
    uint32 NumPPC;
    uint32 NumSem;
    uint32 NumDay;
    uint32 NumTime;

    uint32 MatWorkload;
    uint32 MatSplit;
    uint32 MatPreAllocated;
    uint32 MatSlotAllowed;
    uint32 MatInPPCSemester;
    uint32 MatProfLectures;
    uint32 MatProfPreference;
    uint32 MatSlotPreference;

    usize InUse;
    usize Size;
    byte *Buffer;
};

Params::~Params() {
    free(this->Internal);
}

int Params::Resize(uint32 P, uint32 M, uint32 C, uint32 S, uint32 D, uint32 H) {
    bool WithinRange = true &&
        P < MAX_PROF  &&
        M < MAX_CLASS &&
        C < MAX_PPC   &&
        S < MAX_SEM   &&
        D < MAX_DAY   &&
        H < MAX_TIME;

    if (!WithinRange) {
        return -1;
    }

    uint32 SzWorkload       = 8 * M;
    uint32 SzSplit          = M;
    uint32 SzPreAllocated   = M * D * H;
    uint32 SzSlotAllowed    = C * D * H;
    uint32 SzInPPCSemester  = C * S * M;
    uint32 SzProfLectures   = P * M;
    uint32 SzProfPreference = P * D;
    uint32 SzSlotPreference = C * D * H;

    uint32 Bits =
        SzWorkload + SzSplit + SzPreAllocated + SzSlotAllowed +
        SzInPPCSemester + SzProfLectures + SzProfPreference + SzSlotPreference;

    pInternal *I    = static_cast<pInternal*>(this->Internal);
    usize      Size = (Bits + 1)/8 + 1;

    if (I == nullptr || Size > I->Size) {
        if (I != nullptr) {
            free(I);
        }

        void *M = malloc(sizeof(pInternal) + Size);
        if (M == nullptr) {
            throw std::bad_alloc{};
        }

        I              = (pInternal*)(M);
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

int Params::Workload(Class m) const {
    pInternal *I = static_cast<pInternal*>(this->Internal);
    return int(I->Buffer[m]);
}

bool Params::Split(Class m) const {
    pInternal *I = static_cast<pInternal*>(this->Internal);
    return testbit(I->Buffer,
        I->MatSplit +
        m
    );
}

bool Params::PreAllocated(Class m, Day d, Time h) const {
    pInternal *I = static_cast<pInternal*>(this->Internal);
    return testbit(I->Buffer,
        I->MatPreAllocated
        + m*I->NumDay*I->NumTime
        + d*I->NumTime
        + h
    );
}

bool Params::SlotAllowed(PPC c, Day d, Time h) const {
    pInternal *I = static_cast<pInternal*>(this->Internal);
    return testbit(I->Buffer,
        I->MatSlotAllowed +
        c*I->NumDay*I->NumTime +
        d*I->NumTime +
        h
    );
}

bool Params::InPPCSemester(PPC c, Sem s, Class m) const {
    pInternal *I = static_cast<pInternal*>(this->Internal);
    return testbit(I->Buffer,
        I->MatInPPCSemester +
        c*I->NumSem*I->NumClass +
        s*I->NumClass +
        m
    );
}

bool Params::ProfLectures(Prof p, Class m) const {
    pInternal *I = static_cast<pInternal*>(this->Internal);
    return testbit(I->Buffer,
        I->MatProfLectures +
        p*I->NumClass +
        m
    );
}

bool Params::ProfPreference(Prof p, Day d) const {
    pInternal *I = static_cast<pInternal*>(this->Internal);
    return testbit(I->Buffer,
        I->MatProfPreference +
        p*I->NumDay +
        d
    );
}

bool Params::SlotPreference(PPC c, Day d, Time h) const {
    pInternal *I = static_cast<pInternal*>(this->Internal);
    return testbit(I->Buffer,
        I->MatSlotPreference +
        c*I->NumDay*I->NumTime +
        d*I->NumTime +
        h
    );
}
