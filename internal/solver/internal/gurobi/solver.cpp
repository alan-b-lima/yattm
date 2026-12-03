#pragma once

#include <gurobi_c++.h>

#include "internal/solver/internal/gurobi/constraints.cpp"
#include "internal/solver/solver.hpp"

Solver::Solver() {
    GRBEnv *Env = new GRBEnv{ true };

    Env->set(GRB_IntParam_LogToConsole, 0);
    Env->start();

    this->Internal = Env;
}

Solver::~Solver() {
    delete (GRBEnv*)(this->Internal);
}

int Solver::Solve(Schedule *G, const Params &P, const char *LogFile) {
    GRBModel M{ (GRBEnv*)(this->Internal) };

    if (LogFile != nullptr) {
        M.set(GRB_IntParam_LogToConsole, 0);
        M.set(GRB_StringParam_LogFile, LogFile);
    } else {
        M.set(GRB_IntParam_LogToConsole, 1);
    }

    const char Days[][4] = { "seg", "ter", "qua", "qui", "sex", "sab" };
    Time       Base      = P.MinTime();
    char       Buf[1024];

    Vars V{};
    for (Class m = 0; m < P.Classes(); m++) {
        for (Day d = 0; d < P.Days(); d++) {
            for (Time h = 0; h < P.Times(); h++) {
                std::sprintf(Buf, "%03u_%s%02u", m, Days[d], h+Base);
                V.Schedule[{ m, d, h }] = M.addVar(0.0, GRB_INFINITY, 0.0, GRB_BINARY, Buf);
            }
        }
    }

    for (Class m = 0; m < P.Classes(); m++) {
        for (Day d = 0; d < P.Days(); d++) {
            std::sprintf(Buf, "%u_%s", m, Days[d]);
            V.DaySchedule[{ m, d }] =  M.addVar(0.0, GRB_INFINITY, 0.0, GRB_BINARY, Buf);
        }
    }

    for (Class m = 0; m < P.Classes(); m++) {
        for (Day d = 0; d < P.Days(); d++) {
            std::sprintf(Buf, "aux1%u_%s", m, Days[d]);
            V.AuxAtLeastTwo[{ m, d }] =  M.addVar(0.0, GRB_INFINITY, 0.0, GRB_INTEGER, Buf);
        }
    }

    for (Class m = 0; m < P.Classes(); m++) {
        for (Day d = 0; d < P.Days(); d++) {
            std::sprintf(Buf, "aux2%u_%s", m, Days[d]);
            V.AuxConsecTime[{ m, d }] =  M.addVar(0.0, GRB_INFINITY, 0.0, GRB_INTEGER, Buf);
        }
    }

    Constraint_NoProfessorMultipresence(M, P, V);
    Constraint_NoClassSuperposing(M, P, V);
    Constraint_FulfillWorkload(M, P, V);
    Constraint_FulfillPreAllocations(M, P, V);
    Constraint_FulfillTimeRestrictions(M, P, V);
    Constraint_LimitClassesToTwoDaysAWeek(M, P, V);
    Constraint_VariableConsistency(M, P, V);

    GRBQuadExpr SplitClasses         = SoftConstraint_SplitClasses(P, V);
    GRBLinExpr  ContiguousClasses    = SoftConstraint_ContiguousClasses(M, P, V);
    GRBQuadExpr IntervalsBetweenDays = SoftConstraint_IntervalsBetweenDays(P, V);
    GRBLinExpr  AtLeastTwoPerAlloc   = SoftConstraint_AtLeastTwoPerAlloc(M, P, V);
    GRBLinExpr  ProfPreference       = SoftConstraint_ProfPreference(P, V);
    GRBLinExpr  PPCPreference        = SoftConstraint_PPCPreference(P, V);

    M.setObjective(
        SplitClasses + ContiguousClasses + IntervalsBetweenDays +
        AtLeastTwoPerAlloc + ProfPreference + PPCPreference,
        GRB_MINIMIZE
    );
    M.optimize();

    int status = M.get(GRB_IntAttr_Status);
    if (M.get(GRB_IntAttr_Status) != GRB_OPTIMAL) {
        // M.computeIIS();
        return status;
    }

    G->Resize(P.Classes(), P.Days(), P.Times());
    G->Zero();

    for (auto &[mdh, v] : V.Schedule) {
        auto [m, d, h] = mdh;

        if (v.get(GRB_DoubleAttr_X) > .5) {
            G->Set(m, d, h);
        }
    }

    G->SplitClasses         = SplitClasses.getValue();
    G->ContiguousClasses    = ContiguousClasses.getValue();
    G->IntervalsBetweenDays = IntervalsBetweenDays.getValue();
    G->AtLeastTwoPerAlloc   = AtLeastTwoPerAlloc.getValue();
    G->ProfPreference       = ProfPreference.getValue();
    G->PPCPreference        = PPCPreference.getValue();

    return 0;
}
