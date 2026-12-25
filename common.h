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
#include <sys/sem.h>
#include <sys/msg.h>

#define FTOK_PATH "common.h"
#define FTOK_ID   'M'
#define FTOK_SEM_ID 'S'

#define CHECK_ERR(expr, msg) \
    do { \
        if ((expr) == -1) { \
            perror(msg); \
            exit(EXIT_FAILURE); \
        } \
    } while (0)

#define FTOK_MSG_ID 'Q'
#define MTYPE_DO_KASY 1 /* Wszystkie prosby o bilet ide na typ 1  */

/* Indeksy semaforów w zestawie */
enum {
	SEM_SHM = 0, /* ochrona pamieci dzielonej */
	SEM_PERON, /* dostep do peronu (maksmalnie 1 pociag) */
	SEM_DRZWI_0, /* wejscie nr 1 -  dla pieszych */
	SEM_DRZWI_1, /* wejscie nr 2 -  dla pieszych */
	SEM_DRZWI_2, /* wejscie nr 3 -  dla rowerzystow */
	SEM_LOG, /* ochrona pliku logów */
	LICZBA_SEM /* laczna liczba semaforow  */
};

/* Struktura komunikatu w kolejce  */
typedef struct 
{
	long mtype; /* Adresat: 1 - Kasa, lub PID pasazera - odpowiedz */
	pid_t pid_pasazera; /* Kto prosi o bilet */
	char kierunek; /* 'A' lub 'B'  */
	int czy_rower; /* 0 - pieszy, 1 - z rowerem  */
	int bilet_wydany; /* 1 - bilet przyznany  */
} KomunikatBilet;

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

/* Operacja P (czekaj/zamknij) - zmniejsza semafor o 1 */
static inline void semafor_P(int sem_id, int sem_num)
{
	struct sembuf op =
	{
		(unsigned short)sem_num, -1, 0
	};
	
	while(semop(sem_id, &op, 1) == -1)
	{
		/* Jesli proces otrzymal sygnal podczas czekania -> ponawiamy operacje */
		if (errno == EINTR)
			continue;
		
		perror("Blad semop P");
		exit(EXIT_FAILURE);
	}
}

/* Operacja V (zwolnij/otworz) - zwieksza semafor o 1 */
static inline void semafor_V(int sem_id, int sem_num)
 {
    struct sembuf op =
    {
	 (unsigned short)sem_num, 1, 0
    };
   
     if (semop(sem_id, &op, 1) == -1)
     {
        perror("Blad semop V");
        exit(EXIT_FAILURE);
     }
 }



#endif
