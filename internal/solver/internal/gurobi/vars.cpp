#pragma once

#include <map>

#include <gurobi_c++.h>

#include "internal/solver/solver.hpp"

typedef struct {
    std::map<std::tuple<Class, Day, Time>, GRBVar> Schedule;
    std::map<std::tuple<Class, Day>, GRBVar>       DaySchedule;
} Vars;