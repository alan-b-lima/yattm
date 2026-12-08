#pragma once

#include "internal/solver/solver.hpp"

#include <bit>
#include <string.h>
#include <stdio.h>
#include <unistd.h>

#include "vendor/integers.hpp"

#define FLAG_INPUT  (byte(1) << 0)
#define FLAG_OUTPUT (byte(1) << 1)

typedef union {
    struct {
        uint8 Magic[5];
        struct {
            uint8 Major;
            uint8 Minor;
            uint8 Patch;
        } Ver;
        uint8  Flags;
        uint8  Crit;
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

static Exit ParamsFromReader(Params *P, void *H, size(*Read)(void *H, void *Buf, size Sz)) {
    Header Header{};
    size   N;

    N = Read(H, (void*)(Header.Raw), sizeof(Header));
    if (N < 0 || usize(N) != sizeof(Header)) {
        return Exit::ErrIO_ExtIOError;
    }

    if (strncmp("YATTM", (char*)(Header.Lit.Magic), 5) != 0) {
        return Exit::ErrIO_BadMagic;
    }
    if (Header.Lit.Ver.Major != 0) {
        return Exit::ErrIO_UnsupportedVersion;
    }
    if ((Header.Lit.Flags & FLAG_INPUT) == 0) {
        return Exit::ErrIO_NotInput;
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
        return Exit::ErrIO_DimsTooLarge;
    }

    N = Read(H, P->Bytes(), size(P->Size()));
    if (N < 0 || usize(N) != P->Size()) {
        return Exit::ErrIO_ExtIOError;
    }

    return Exit::Ok;
}

static Exit ScheduleToWriter(const Schedule &G, void *H, size(*Write)(void *H, const void *Buf, size Sz)) {
    Header Header{};
    memset(Header.Raw, 0, sizeof(Header.Raw));

    memcpy(Header.Lit.Magic, "YATTM", 5);
    Header.Lit.Ver   = { 0, 0, 0 };
    Header.Lit.Flags = FLAG_OUTPUT;
    Header.Lit.Crit  = 6;
    Header.Lit.M     = uint16(G.Classes());
    Header.Lit.D     = uint8(G.Days());
    Header.Lit.H     = uint8(G.Times());

    if (std::endian::native == std::endian::big) {
        Header.Lit.M =
            ((Header.Lit.M & 0x00'FF) << 8) |
            ((Header.Lit.M & 0xFF'00) >> 8);
    }

    size N = Write(H, (void*)(Header.Raw), sizeof(Header));
    if (N < 0 || usize(N) != sizeof(Header)) {
        return Exit::ErrIO_ExtIOError;
    }

    return Exit::Ok;
}

static size read_fd(void *H, void *Buf, size Sz);
static size read_file(void *H, void *Buf, size Sz);

static size write_fd(void *H, const void *Buf, size Sz);
static size write_file(void *H, const void *Buf, size Sz);

Exit ParamsFromFd(Params *P, int Fd) {
    return ParamsFromReader(P, &Fd, read_fd);
}

Exit ParamsFromFile(Params *P, FILE *File) {
    return ParamsFromReader(P, File, read_file);
}

Exit ScheduleToFd(const Schedule &G, int FD) {
    return ScheduleToWriter(G, &FD, write_fd);
}

Exit ScheduleToFile(const Schedule &G, FILE *File) {
    return ScheduleToWriter(G, File, write_file);
}

static size read_fd(void *H, void *Buf, size Sz) {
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

static size read_file(void *H, void *Buf, size Sz) {
    if (Sz < 0) {
        return -1;
    }
    if (Sz == 0) {
        return 0;
    }

    volatile char _ = ((char*)(Buf))[Sz - 1];

    FILE *File = (FILE*)(H);
    usize N    = fread(Buf, 1, usize(Sz), File);

    return size(N);
}

static size write_fd(void *H, const void *Buf, size Sz) {
    if (Sz < 0) {
        return -1;
    }
    if (Sz == 0) {
        return 0;
    }

    volatile char _ = ((char*)(Buf))[Sz - 1];

    FILE *File = (FILE*)(H);
    usize N    = fwrite(Buf, 1, usize(Sz), File);

    return size(N);
}

static size write_file(void *H, const void *Buf, size Sz) {
    if (Sz < 0) {
        return -1;
    }
    if (Sz == 0) {
        return 0;
    }

    volatile char _ = ((char*)(Buf))[Sz - 1];

    int Fd = *(int*)(H);
    return read(Fd, (void*)(Buf), usize(Sz));
}