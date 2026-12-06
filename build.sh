#!/bin/bash

GUROBI="/opt/gurobi/linux64"
GUROBI_LIB=$(find "$GUROBI/lib" -name libgurobi*.so | head -n 1)

mkdir ./bin 2> /dev/null

g++                                       \
	-std=c++23                            \
	-I.                                   \
	-I"$GUROBI/include"                   \
	cmd/solve/main.cpp                    \
	internal/solver/solver.cpp            \
	"$GUROBI/lib/libgurobi_c++.a"         \
	"$GUROBI_LIB"                         \
	-Wall -Wextra -Wpedantic              \
	-Wconversion -Wsign-conversion        \
	-Wformat -Wformat-security            \
	-Wunused                              \
	-Wuninitialized -Wmaybe-uninitialized \
	-Warray-bounds -Wstrict-aliasing      \
	-Werror                               \
	-g                                    \
	-o bin/solve