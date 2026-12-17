#ifndef COMMON_H
#define COMMON_H

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>
#include <sys/wait.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <signal.h>

#define FTOK_PATH "common.h"
#define FTOK_ID   'M'

#define CHECK_ERR(expr, msg) \
    do { \
        if ((expr) == -1) { \
            perror(msg); \
            exit(EXIT_FAILURE); \
        } \
    } while (0)


/* Struktura przechowywana w pamięci dzielonej */
typedef struct
{
	int N; /* liczba pociagow */
	int P; /* pojemnosc pociagu */
	int R; /* maksymalna liczba rowerow */
	int T; /* czas postoju na stacji */

	int pociag_na_stacji; /* 1 - stoi pociag, 0 - peron pusty */
	char kierunek_pociagu; /* 'A' lub 'B' */
	int liczba_pasazerow; /* aktualna liczba osob w pociagu na peronie */
	int liczba_rowerow; /* aktualna liczba rowerow w pociagu na peronie */

	int kolejka_drzwi[3]; /* 0 i 1: piesi, 2: rowery */
	
	int stacja_otwarta; /* 1 - otwarta, 0 - zamknieta (sygnal 2) */
	int koniec_symulacji; /* 1 - czas zakonczyc prace procesow */
 
} StanStacji;

#endif
