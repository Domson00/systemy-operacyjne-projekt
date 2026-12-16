#include "common.h"
#include <limits.h>

#define MAX_POCIAGOW 50
#define MAX_POJEMNOSC 1000
#define MAX_CZAS_T 60

/* Funkcja zamieniająca napis na liczbę całkowitą i sprawdzająca błędy */
int parsuj_liczbe(const char *str, const char *nazwa_parametru) {
    char *endptr;
    errno = 0;
    long val = strtol(str, &endptr, 10);

    if (errno == ERANGE || val > INT_MAX || val < INT_MIN) {
        fprintf(stderr, "Blad: Parametr %s wykracza poza zakres int.\n", nazwa_parametru);
        exit(EXIT_FAILURE);
    }
    if (endptr == str || *endptr != '\0') {
        fprintf(stderr, "Blad: Parametr %s ('%s') nie jest poprawna liczba calkowita.\n", nazwa_parametru, str);
        exit(EXIT_FAILURE);
    }
    return (int)val;
}

/* Funkcja uruchamiająca procesy */
void uruchom(const char *program) {
    pid_t pid = fork();
    CHECK_ERR(pid, "Blad fork");
    if (pid == 0) {
        execl(program, program, NULL);
        perror("Blad execl");
        exit(EXIT_FAILURE);
    }
}

int main(int argc, char *argv[]) {
    if (argc != 5) {
        fprintf(stderr, "Niepoprawna ilosc argumentow. Podano %d, powinny byc 4.\n", argc - 1);
        fprintf(stderr, "Poprawne uzycie: %s <N_pociagow> <P_pojemnosc> <R_rowery> <T_czas_postoju>\n", argv[0]);
        return EXIT_FAILURE;
    }

    /* Parsowanie wprowadzonych argumentow */
    int N = parsuj_liczbe(argv[1], "N - liczba pociagow");
    int P = parsuj_liczbe(argv[2], "P - pojemnosc pociagu");
    int R = parsuj_liczbe(argv[3], "R - miejsca na rowery");
    int T = parsuj_liczbe(argv[4], "T - czas postoju");

    /* Walidacja parametrow */
    if (N <= 0 || N > MAX_POCIAGOW) {
        fprintf(stderr, "Blad: Liczba pociagow musi byc z przedzialu <1, %d>\n", MAX_POCIAGOW);
        return EXIT_FAILURE;
    }
    if (P <= 0 || P > MAX_POJEMNOSC) {
        fprintf(stderr, "Blad: Pojemnosc musi byc z przedzialu <1, %d>\n", MAX_POJEMNOSC);
        return EXIT_FAILURE;
    }
    if (R < 0 || R > P) {
        fprintf(stderr, "Blad: Liczba miejsc na rowery musi byc z przedzialu <0, %d>\n", P);
        return EXIT_FAILURE;
    }
    if (T <= 0 || T > MAX_CZAS_T) {
        fprintf(stderr, "Blad: Czas postoju musi byc z przedzialu <1, %d>\n", MAX_CZAS_T);
        return EXIT_FAILURE;
    }

    printf("[MAIN] Wprowadzone parametry: N=%d pociagow, P=%d miejsc, R=%d rowerow, T=%ds\n", N, P, R, T);
    printf("[MAIN] Start (PID: %d)\n", getpid());

    uruchom("./zawiadowca");
    uruchom("./kasa");

    /* Uruchamiamy N procesow maszynisty */
    for (int i = 0; i < N; i++) {
        uruchom("./maszynista");
    }

    uruchom("./pasazer");

    while (wait(NULL) > 0);
    printf("[MAIN] Wszystkie procesy zakonczone.\n");
    return 0;
}
