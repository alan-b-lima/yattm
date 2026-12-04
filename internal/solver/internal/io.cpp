#pragma once

#include "internal/solver/solver.hpp"

#include <bit>
#include <string.h>
#include <stdio.h>
#include <unistd.h>

#include "vendor/integers.hpp"

typedef union {
    struct {
        uint8 Magic[5];
        struct {
            uint8 Major;
            uint8 Minor;
            uint8 Patch;
        } Ver;
        uint16 P;
        uint16 M;
        uint8  C;
        uint8  S;
        uint8  D;
        uint8  H;
        uint8  t;
    } Lit;
    uint8 Raw[32];
} Header;

static_assert(sizeof(Header) == sizeof(Header::Raw));

static int ParamsFromReader(Params *P, void *H, size(*Read)(void *H, void *Buf, size Sz)) {
    Header Header;
    size   N;

    N = Read(H, (void*)(Header.Raw), sizeof(Header));
    if (N < 0 || usize(N) != sizeof(Header)) {
        return 1;
    }

    if (strncmp("YATTM", (char*)(Header.Lit.Magic), 5) != 0) {
        return 2;
    }
    if (Header.Lit.Ver.Major != 0) {
        return 3;
    }

    if (std::endian::native == std::endian::big) {
        Header.Lit.P =
            ((Header.Lit.P & 0x00'FF) << 8) |
            ((Header.Lit.P & 0xFF'00) >> 8);

        Header.Lit.M =
            ((Header.Lit.M & 0x00'FF) << 8) |
            ((Header.Lit.M & 0xFF'00) >> 8);
    }

    int Err = P->Resize(
        Header.Lit.P,
        Header.Lit.M,
        Header.Lit.C,
        Header.Lit.S,
        Header.Lit.D,
        Header.Lit.H,
        Header.Lit.t
    );
    if (Err < 0) {
        return 4;
    }

    N = Read(H, P->Bytes(), size(P->Size()));
    if (N < 0 || usize(N) != P->Size()) {
        return 5;
    }

    return 0;
}

static size fd_read(void *H, void *Buf, size Sz);
static size file_read(void *H, void *Buf, size Sz);

int ParamsFromFd(Params *P, int Fd) {
    return ParamsFromReader(P, &Fd, fd_read);
}

int ParamsFromFile(Params *P, FILE *File) {
    return ParamsFromReader(P, File, file_read);
}

static size fd_read(void *H, void *Buf, size Sz) {
    if (Sz < 0) {
        return -1;
    }
    if (Sz == 0) {
        return 0;
    }

    volatile char _ = ((char*)(Buf))[Sz - 1];

    int Fd = *(int*)(H);
    return read(Fd, Buf, usize(Sz));
}

static size file_read(void *H, void *Buf, size Sz) {
    if (Sz < 0) {
        return -1;
    }
    if (Sz == 0) {
        return 0;
    }

    volatile char _ = ((char*)(Buf))[Sz - 1];

    FILE*File = (FILE*)(H);
    usize N   = fread(Buf, 1, usize(Sz), File);

    return size(N);
}
