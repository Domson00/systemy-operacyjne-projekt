#include "common.h"
#include <time.h>

int main(void)
{
	/* Unikalne ziarno losowania dla kazdego procesu */
	 srand((unsigned int)(time(NULL) ^ (getpid() << 16)));
	
	pid_t moj_pid = getpid();
	
	/* 1. Losowanie cech pasazera */
	int wiek = (rand() % 80) + 1; /* 1 - 80 lat */
	int ma_opiekuna = (wiek < 8) ? 1 : 0; /* dziecko < 8 lat jedzie z opiekunem */
	int czy_rower = (rand() % 100 < 20) ? 1 : 0; /* 20% szans na rower */
	if (ma_opiekuna)
	{	
		czy_rower = 0; /* uproszczenie - opiekun z dzieckiem bez roweru */
	}
	char kierunek = (rand() % 2) ? 'A' : 'B';
	int czy_vip = (rand() %  1000 < 5) ? 1 : 0; /* 0,5% szans na bycie VIPem */
	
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

	/* 3. Podlaczenie do kolejki komunikatow (Kasa) */
         key_t msg_klucz = ftok(FTOK_PATH, FTOK_MSG_ID);
         CHECK_ERR(msg_klucz, "Pasazer: blad ftok msg");
         int msg_id = msgget(msg_klucz, 0600);
         CHECK_ERR(msg_id, "Pasazer: blad msgget");

        /* Sprawdzenie czy stacja jest jeszcze otwarta */
        if (!stan->stacja_otwarta || stan->koniec_symulacji)
	 {
        	printf("[PASAZER %d] Stacja zamknieta. Odchodze.\n", moj_pid);
        	shmdt(stan);
        	return 0;
    	}

	/* 4. Kupno biletu (VIP ma pierwszenstwo / idzie bez kolejki) */
        KomunikatBilet msg;
        size_t rozmiar_msg = sizeof(KomunikatBilet) - sizeof(long);

        msg.mtype = MTYPE_DO_KASY;
        msg.pid_pasazera = moj_pid;
        msg.kierunek = kierunek;
        msg.czy_rower = czy_rower;
        msg.bilet_wydany = 0;

       if (czy_vip)
       {
        	printf("[PASAZER %d] Jestem VIP! Kupuje bilet poza kolejnoscia.\n", moj_pid);
       }	
	
	if (msgsnd(msg_id, &msg, rozmiar_msg, 0) == -1)
	{
		if (errno != EIDRM && errno != EINVAL)
		{
			perror("Pasazer: blad msgsnd");
		}
		shmdt(stan);
		return 0;
	}
	
	/* Czekanie na odpowiedzzaadresowana wylacznie na nasz PID */
	if (msgrcv(msg_id, &msg, rozmiar_msg, moj_pid, 0) == -1)
	{
        	if (errno != EIDRM && errno != EINVAL && errno != EINTR)
		{
            		perror("Pasazer: blad msgrcv");
		}

		shmdt(stan);
		return 0;
        }
	
	if (msg.bilet_wydany) 
	{
        	printf("[PASAZER %d] Mam bilet na kierunek %c. Czekam na peronie na swoj pociag.\n",
               		moj_pid, kierunek);
    	}

    	/* Na tym etapie pasazer konczy */
    	shmdt(stan);
	return 0;
}
