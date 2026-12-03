#pragma once

#include <stdio.h>

#include "vendor/integers.hpp"

using Prof  = int32;
using Class = int32;
using PPC   = int32;
using Sem   = int32;
using Day   = int32;
using Time  = int32;

#define MAX_PROF  1024
#define MAX_CLASS 1024
#define MAX_PPC   128
#define MAX_SEM   16
#define MAX_DAY   7
#define MAX_TIME  16

class Solver;
class Schedule;
class Params;

class Solver {
private:
    void *Internal;

public:
    Solver();
    ~Solver();

    int Solve(Schedule *G, const Params &P, const char *LogFile);
};

class Schedule {
    void *Internal;

public:
    Schedule() :Internal{ nullptr } {};
    ~Schedule();

    void Resize(int32 Classes, int32 Days, int32 Times);
    void Zero();

    void Set(Class, Day, Time);
    void Reset(Class, Day, Time);

    Class Classes() const;
    Day   Days() const;
    Time  Times() const;

    double SplitClasses;
    double ContiguousClasses;
    double IntervalsBetweenDays;
    double AtLeastTwoPerAlloc;
    double ProfPreference;
    double PPCPreference;

    bool At(Class, Day, Time) const;
};

class Params {
private:
    void *Internal;

public:
    Params() :Internal{ nullptr } {};
    ~Params();

    int Resize(int32 Profs, int32 Classes, int32 PPCs, int32 Sems, int32 Days, int32 Times, int32 MinTime);

    byte *Bytes() const;
    usize Size() const;

    Prof  Profs() const;
    Class Classes() const;
    PPC   PPCs() const;
    Sem   Sems() const;
    Day   Days() const;
    Time  Times() const;
    Time  MinTime() const;

    int  Workload(Class m) const;
    bool Split(Class m) const;
    bool PreAllocated(Class m, Day d, Time h) const;
    bool SlotAllowed(PPC c, Day d, Time h) const;
    bool InPPCSemester(PPC c, Sem s, Class m) const;
    bool ProfLectures(Prof p, Class m) const;
    bool ProfPreference(Prof p, Day d) const;
    bool SlotPreference(PPC c, Day d, Time h) const;
};

int ParamsFromFd(Params *P, int FD);
int ParamsFromFile(Params *P, FILE *File);
