#pragma once

#include "internal/solver/solver.hpp"

#include <bit>
#include <string.h>
#include <stdio.h>
#include <unistd.h>

#include "vendor/integers.hpp"

static_assert(std::endian::native == std::endian::little);

typedef union {
    struct {
        uint8_t Magic[5];
        struct {
            uint8_t Major;
            uint8_t Minor;
            uint8_t Patch;
        } Ver;
        uint16_t P;
        uint16_t M;
        uint8_t  C;
        uint8_t  S;
        uint8_t  D;
        uint8_t  H;
    } Lit;
    uint8_t Raw[32];
} Header;

static int ParamsFromReader(Params *P, void *H, size(*Read)(void *H, void *Buf, size Sz)) {
    Header Header;
    size   N;

    N = Read(H, (void*)(Header.Raw), sizeof(Header));
    if (N < 0 || usize(N) != sizeof(Header)) {
        return -1;
    }

    if (strncmp("YATTM", (char*)(Header.Lit.Magic), 5) != 0) {
        return -1;
    }
    if (Header.Lit.Ver.Major != 0) {
        return -1;
    }

    int Err = P->Resize(
        Header.Lit.P,
        Header.Lit.M,
        Header.Lit.C,
        Header.Lit.S,
        Header.Lit.D,
        Header.Lit.H
    );
    if (Err < 0) {
        return -1;
    }

    N = Read(H, P->Bytes(), size(P->Size()));
    if (N < 0 || usize(N) != P->Size()) {
        return -1;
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
