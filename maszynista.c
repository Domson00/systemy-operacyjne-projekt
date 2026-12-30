#include "common.h"
#include <time.h>

int main(void)
{
	pid_t moj_pid = getpid();
	srand((unsigned int)(time(NULL) ^ (moj_pid << 16)));	
	
	printf("[MASZYNISTA %d] Start sluzby.\n", moj_pid);

	/* 1. Podlaczenie do pamieci dzielonej */
	key_t shm_klucz = ftok(FTOK_PATH, FTOK_ID);
	CHECK_ERR(shm_id, "Maszynista: blad ftok shm");
	int shm_id = shmget(shm_klucz, sizeof(StanStacji), 0600);
	CHECK_ERR(shm_id, "Maszynista: blad shmget");
	
	StanStacji *stan = (StanStacji *)shmat(shm_id, NULL, 0);
	if (stan == (void *)-1)
	{
		perror("Maszynista: blad shmat");
		exit(EXIT_FAILURE);
	}	
	
	/* 2. Podlaczenie do zestawu semaforow */
	key_t sem_klucz = ftok(FTOK_PATH, FTOK_SEM_ID);
	CHECK_ERR(sem_klucz, "Maszynista: blad ftok sem");
	int sem_id = semget(sem_klucz, LICZBA_SEM, 0600);
	CHECK_ERR(sem_id, "Maszynista: blad semget);

	/* Losowy kierunek startowy dla tego pociagu */
	char kierunek = (rand() % 2 == 0 ) ? 'A' : 'B';

	/* Glowna petla kursowania pociagu */
	while (!stan->koniec_symulacji)
	{
		;
	}
	return 0;
}
