#include <fcntl.h>
#include <unistd.h>
#include <iostream>

#include "internal/solver/solver.hpp"

char Classes[][57] = {
    "Algoritmos e Estrutura de Dados I (1)               ",
    "Algoritmos e Estrutura de Dados I (2)               ",
    "Fundamentos de Matemática                           ",
    "Fundamentos de Sistemas de Informação               ",
    "Geometria Analítica e Álgebra Linear                ",
    "Introdução à Lógica Computacional                   ",
    "Administração I                                     ",
    "Algoritmos e Estrutura de Dados II                  ",
    "Cálculo Diferencial e Integral I                    ",
    "Direito Digital                                     ",
    "Matemática Discreta                                 ",
    "Sistemas de Computação                              ",
    "Administração II                                    ",
    "Algoritmos e Estrutura de Dados III                 ",
    "Estatística                                         ",
    "Contabilidade e Finanças                            ",
    "Organização e Arquitetura de Computadores           ",
    "Computação e Sociedade                              ",
    "Fundamentos de Economia                             ",
    "Gestão de Sistemas de Informação                    ",
    "Pesquisa Operacional                                ",
    "Programação Orientada a Objetos                     ",
    "Sistemas Operacionais                               ",
    "Banco de Dados I                                    ",
    "Engenharia de Software I                            ",
    "Programação Web                                     ",
    "Modelagem e Simulação Computacional                 ",
    "Gestão Estratégica                                  ",
    "Eletiva 1                                           ",
    "Banco de Dados II                                   ",
    "Empreendedorismo e Inovação                         ",
    "Engenharia de Software II                           ",
    "Inteligência Artificial                             ",
    "Redes de Computadores                               ",
    "Leitura, Escrita Acadêmica e Metodologia de Pesquisa",
    "Descoberta de Conhecimento                          ",
    "Sistemas Distribuídos                               ",
    "Interação Humano-Computador                         ",
    "Segurança e Auditoria de Sistemas de Informação     ",
    "Eletiva 2                                           ",
    "Gerência de Projetos                                ",
    "Computação em Nuvem                                 ",
    "Visualização de Dados                               ",
};

char Days[][4] = { "seg", "ter", "qua", "qui", "sex", "sab" };

int main(int ArgC, char *ArgV[]) {
    if (ArgC < 2) {
        std::printf("solve <input.yattm> [ <logfile> ]\n");
        return 1;
    }

    const char *InputFile = ArgV[1];
    const char *LogFile   = nullptr;

    if (ArgC >= 3) {
        LogFile = ArgV[2];
    }

    int Fd = open(InputFile, O_RDONLY);
    if (Fd < 0) {
        perror("open file");
        return 1;
    }

    Params P{};
    Exit Err = ParamsFromFd(&P, Fd);
    close(Fd);
    if (Err != Exit::Ok) {
        std::printf("Error[%d] failed to parse parameter file\n", int(Err));
        return 1;
    }

    Solver   S{};
    Schedule G{};

    if (S.Solve(&G, P, LogFile) != 0) {
        std::printf("Unfeasible\n");
        return 1;
    }

    std::printf("Feasible:\n");
    for (Class m = 0; m < P.Classes(); m++) {
        std::printf("%s", Classes[m]);
        for (Day d = 0; d < P.Days(); d++) {
            for (Time h = 0; h < P.Times(); h++) {
                if (G.At(m, d, h)) {
                    std::printf(" \033[%um%s\033[m%02u", 31+d, Days[d], h+P.MinTime());
                }
            }
        }
        std::printf("\n");
    }

    std::printf("SplitClasses:         %f\n", G.SplitClasses);
    std::printf("ContiguousClasses:    %f\n", G.ContiguousClasses);
    std::printf("IntervalsBetweenDays: %f\n", G.IntervalsBetweenDays);
    std::printf("AtLeastTwoPerAlloc:   %f\n", G.AtLeastTwoPerAlloc);
    std::printf("ProfPreference:       %f\n", G.ProfPreference);
    std::printf("PPCPreference:        %f\n", G.PPCPreference);

    return 0;
}
