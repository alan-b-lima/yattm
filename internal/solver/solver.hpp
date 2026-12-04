#pragma once

#include <stdio.h>

#include "vendor/integers.hpp"

#define YATTM_MAJOR 0
#define YATTM_MINOR 0
#define YATTM_PATCH 0

using Prof  = int32;
using Class = int32;
using PPC   = int32;
using Sem   = int32;
using Day   = int32;
using Time  = int32;

#define MAX_PROF  1023
#define MAX_CLASS 1023
#define MAX_PPC   127
#define MAX_SEM   15
#define MAX_DAY   6
#define MAX_TIME  15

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

enum class Exit : int {
    Ok,

    ErrIO_ExtIOError,
    ErrIO_BadMagic,
    ErrIO_UnsupportedVersion,
    ErrIO_NotInput,
    ErrIO_DimsTooLarge,
};

Exit ParamsFromFd(Params *P, int FD);
Exit ParamsFromFile(Params *P, FILE *File);

Exit ScheduleToFd(const Schedule &G, int FD);
Exit ScheduleToFile(const Schedule &G, FILE *File);
