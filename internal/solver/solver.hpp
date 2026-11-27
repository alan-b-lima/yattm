#pragma once

#include <stdio.h>

#include "vendor/integers.hpp"

using Prof  = uint32;
using Class = uint32;
using PPC   = uint32;
using Sem   = uint32;
using Day   = uint32;
using Time  = uint32;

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
    Schedule() {};
    ~Schedule();

    void Resize(uint32 Classes, uint32 Days, uint32 Times);
    void Zero();

    void Set(Class, Day, Time);
    void Reset(Class, Day, Time);

    Class Classes() const;
    Day   Days() const;
    Time  Times() const;

    double SplitClasses;
    double ProfPreference;
    double IntervalsBetweenDays;
    double PPCPreference;

    bool At(Class, Day, Time) const;
};

class Params {
private:
    void *Internal;

public:
    Params() {};
    ~Params();

    int Resize(uint32 Profs, uint32 Classes, uint32 PPCs, uint32 Sems, uint32 Days, uint32 Times);

    byte *Bytes() const;
    usize Size() const;

    Prof  Profs() const;
    Class Classes() const;
    PPC   PPCs() const;
    Sem   Sems() const;
    Day   Days() const;
    Time  Times() const;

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
