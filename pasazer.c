#include "common.h"
#include <time.h>

int main(void)
{
	/* Unikalne ziarno losowania dla kazdego procesu */
	 srand((unsigned int)(time(NULL) ^ (getpid() << 16)));
	
	pid_t moj_pid = getpid();
	
	/* 1. Losowanie cech pasazera */
	int wiek = (rand() % 80) + 1; /* 1 - 80 lat */
	int ma_opiekuna = if (wiek < 8) ? 1 : 0; /* dziecko < 8 lat jedzie z opiekunem */
	int czy_rower = (rand() % 100 < 20) ? 1 : 0; /* 20% szans na rower */
	if (ma_opiekuna)
	{	
		czy_rower = 0; /* uproszczenie - opiekun z dzieckiem bez roweru */
	}
	char kierunek = (rand() % 2) ? 'A' : 'B';
	int czy_vip = (rand() 1000 < 5) ? 1 : 0; /* 0,5% szans na bycie VIPem */
	
	printf("[PASAZER %d] Przybylem na stacje: wiek=%d (opiekun=%d), rower=%d, kierunek=%c, VIP=%d\n",
           moj_pid, wiek, ma_opiekuna, czy_rower, kierunek, czy_vip);
	
	/* 2. Podlaczenie do pamieci dzielonej */
	key_t shm_klucz = ftok(FTOK_PATH, FTOK_ID);
	CHECK_ERR(shm_klucz, "Pasazer: blad ftok shm");
	int shm_id = shmget(shm_klucz, sizeof(StanStacji), 0600);
	CHECK_ERR(shm_id, "Pasazer: blad shmget");
	StanStacji *stan = (StanStacji *)shmat(shm_id, NULL, 0);
	if (stan == (void*)-1)
	{
		perror("Pasazer blad shmat");
		exit(EXIT_FAILURE);
	}
	
	return 0;
}
