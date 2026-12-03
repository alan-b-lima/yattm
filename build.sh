#!/bin/bash

GUROBI="/opt/gurobi/linux64"

g++                                \
    -std=c++23                     \
    -I.                            \
    -I"$GUROBI/include"            \
    cmd/solve/main.cpp             \
    internal/solver/solver.cpp     \
    "$GUROBI/lib/libgurobi_c++.a"  \
    "$GUROBI/lib/libgurobi130.so"  \
    -Wall -Wextra -Wpedantic       \
    -Wconversion -Wsign-conversion \
    -Werror                        \
    -g                             \
    -o "./bin/solve"
