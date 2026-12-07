#pragma once

#include <gurobi_c++.h>

#include "internal/solver/internal/gurobi/vars.cpp"
#include "internal/solver/solver.hpp"

static void Constraint_NoProfessorMultipresence(GRBModel &M, const Params &P, Vars &V) {
    for (Prof p = 0; p < P.Profs(); p++) {
        for (Day d = 0; d < P.Days(); d++) {
            for (Time h = 0; h < P.Times(); h++) {
                GRBLinExpr Expr{};
                bool set = false;

                for (Class m = 0; m < P.Classes(); m++) {
                    if (P.ProfLectures(p, m)) {
                        Expr += V.Schedule[{ m, d, h }];
                        set = true;
                    }
                }

                if (set) {
                    M.addConstr(Expr <= 1, "R1");
                }
            }
        }
    }
}

static void Constraint_NoClassSuperposing(GRBModel &M, const Params &P, Vars &V) {
    for (Day d = 0; d < P.Days(); d++) {
        for (Time h = 0; h < P.Times(); h++) {
            for (PPC c = 0; c < P.PPCs(); c++) {
                for (Sem s = 0; s < P.Sems(); s++) {
                    GRBLinExpr Expr{};
                    bool set = false;

                    for (Class m = 0; m < P.Classes(); m++) {
                        if (P.InPPCSemester(c, s, m)) {
                            Expr += V.Schedule[{ m, d, h }];
                            set = true;
                        }
                    }

                    if (set) {
                        M.addConstr(Expr <= 1, "R2");
                    }
                }
            }
        }
    }
}

static void Constraint_FulfillWorkload(GRBModel &M, const Params &P, Vars &V) {
    for (Class m = 0; m < P.Classes(); m++) {
        GRBLinExpr Expr{};
        for (Day d = 0; d < P.Days(); d++) {
            for (Time h = 0; h < P.Times(); h++) {
                Expr += V.Schedule[{ m, d, h }];
            }
        }

        M.addConstr(Expr == P.Workload(m), "R3");
    }
}

static void Constraint_FulfillPreAllocations(GRBModel &M, const Params &P, Vars &V) {
    for (Class m = 0; m < P.Classes(); m++) {
        for (Day d = 0; d < P.Days(); d++) {
            for (Time h = 0; h < P.Times(); h++) {
                if (P.PreAllocated(m, d, h)) {
                    M.addConstr(V.Schedule[{ m, d, h }] == 1, "R4");
                }
            }
        }
    }
}

static void Constraint_FulfillTimeRestrictions(GRBModel &M, const Params &P, Vars &V) {
    for (PPC c = 0; c < P.PPCs(); c++) {
        for (Sem s = 0; s < P.Sems(); s++) {
            for (Class m = 0; m < P.Classes(); m++) {
                if (P.InPPCSemester(c, s, m)) {
                    for (Day d = 0; d < P.Days(); d++) {
                        for (Time h = 0; h < P.Times(); h++) {
                            if (!P.SlotAllowed(c, d, h)) {
                                M.addConstr(V.Schedule[{ m, d, h }] == 0, "R5");
                            }
                        }
                    }
                }
            }
        }
    }
}

static void Constraint_LimitClassesToTwoDaysAWeek(GRBModel &M, const Params &P, Vars &V) {
    for (Class m = 0; m < P.Classes(); m++) {
        GRBLinExpr Expr{};
        bool set = false;

        for (Day d = 0; d < P.Days(); d++) {
            Expr += V.DaySchedule[{ m, d }];
            set = true;
        }

        if (set) {
            M.addConstr(Expr <= 2, "R6");
        }
    }
}

static void Constraint_VariableConsistency(GRBModel &M, const Params &P, Vars &V) {
    for (Class m = 0; m < P.Classes(); m++) {
        for (Day d = 0; d < P.Days(); d++) {
            GRBLinExpr Expr{};
            for (Time h = 0; h < P.Times(); h++) {
                Expr += V.Schedule[{ m, d, h }];
            }

            M.addConstr(Expr <= P.Times() * V.DaySchedule[{ m, d }], "R7.1");
            M.addConstr(Expr >= V.DaySchedule[{ m, d }], "R7.2");
        }
    }
}

static GRBLinExpr SoftConstraint_SplitClasses(GRBModel &M, const Params &P, Vars &V) {
    GRBLinExpr Aux{};
    for (Class m = 0; m < P.Classes(); m++) {
        GRBLinExpr Expr{};
        for (Day d = 0; d < P.Days(); d++) {
            Expr += V.DaySchedule[{ m, d }];
        }

        GRBVar AuxVar = M.addVar(0.0, GRB_INFINITY, 0.0, GRB_CONTINUOUS);

        M.addConstr(Expr - (P.Split(m)+1) <= AuxVar, "R8");
        M.addConstr(Expr - (P.Split(m)+1) >= -AuxVar, "R8");
        Aux += AuxVar;
    }

    return Aux;
}

static GRBLinExpr SoftConstraint_ContiguousClasses(GRBModel &M, const Params &P, Vars &V) {
    GRBLinExpr Aux{};
    for (Class m = 0; m < P.Classes(); m++) {
        for (Day d = 0; d < P.Days(); d++) {
            for (Time h = 0; h < P.Times() - 1; h++) {
                GRBVar AuxVar = M.addVar(0.0, GRB_INFINITY, 0.0, GRB_CONTINUOUS);

                M.addQConstr(AuxVar <= V.Schedule[{m, d, h}], "R8");
                M.addQConstr(AuxVar <= V.Schedule[{m, d, h+1}], "R8");
                Aux += AuxVar;
            }
        }
    }

    return Aux;
}

static GRBLinExpr SoftConstraint_IntervalsBetweenDays(GRBModel &M, const Params &P, Vars &V) {
    GRBLinExpr Aux{};
    for (Class m = 0; m < P.Classes(); m++) {
        for (Day d = 0; d < P.Days() - 1; d++) {
            GRBVar AuxVar = M.addVar(0.0, GRB_INFINITY, 0.0, GRB_CONTINUOUS);

            M.addConstr(V.DaySchedule[{ m, d }] + V.DaySchedule[{ m, d+1 }] - AuxVar <= 1, "R10");
            Aux += AuxVar;
        }
    }

    return Aux;
}

static GRBLinExpr SoftConstraint_AtLeastTwoPerAlloc(GRBModel &M, const Params &P, Vars &V) {
    GRBLinExpr Aux{};
    for (Class m = 0; m < P.Classes(); m++) {
        for (Day d = 0; d < P.Days(); d++) {
            GRBLinExpr Expr{};
            for (Time h = 0; h < P.Times(); h++) {
                Expr += V.Schedule[{ m, d, h }];
            }

            GRBVar AuxVar = M.addVar(0.0, GRB_INFINITY, 0.0, GRB_CONTINUOUS);

            M.addConstr(Expr + AuxVar >= 2 * V.DaySchedule[{ m, d }], "R11");
            Aux += AuxVar;
        }
    }

    return Aux;
}

static GRBLinExpr SoftConstraint_ProfPreference(const Params &P, Vars &V) {
    GRBLinExpr Aux{};
    for (Prof p = 0; p < P.Profs(); p++) {
        for (Class m = 0; m < P.Classes(); m++) {
            if (P.ProfLectures(p, m)) {
                for (Day d = 0; d < P.Days(); d++) {
                    if (!P.ProfPreference(p, d)) {
                        Aux += V.DaySchedule[{ m, d }];
                    }
                }
            }
        }
    }

    return Aux;
}

static GRBLinExpr SoftConstraint_PPCPreference(const Params &P, Vars &V) {
    GRBLinExpr Aux{};
    for (PPC c = 0; c < P.PPCs(); c++) {
        for (Sem s = 0; s < P.Sems(); s++) {
            for (Class m = 0; m < P.Classes(); m++) {
                if (P.InPPCSemester(c, s, m)) {
                    for (Day d = 0; d < P.Days(); d++) {
                        for (Time h = 0; h < P.Times(); h++) {
                            if (!P.SlotPreference(c, d, h)) {
                                Aux += V.Schedule[{ m, d, h }];
                            }
                        }
                    }
                }
            }
        }
    }

    return Aux;
}
