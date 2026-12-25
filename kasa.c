#include "common.h"

int main(void) 
{
    printf("[KASA] Start (PID: %d)\n", getpid());

    /* 1. Podlaczenie do pamieci dzielonej (info kiedy koniec symulacji) */
    key_t shm_klucz = ftok(FTOK_PATH, FTOK_ID);
    CHECK_ERR(shm_klucz, "Kasa: blad ftok shm");
    int shm_id = shmget(shm_klucz, sizeof(StanStacji), 0600);
    CHECK_ERR(shm_id, "Kasa: blad shmget");

    StanStacji *stan = (StanStacji *)shmat(shm_id, NULL, 0);
    if (stan == (void *)-1) 
    {
        perror("Kasa: blad shmat");
        exit(EXIT_FAILURE);
    }

    /* 2. Podlaczenie do kolejki komunikatow */
    key_t msg_klucz = ftok(FTOK_PATH, FTOK_MSG_ID);
    CHECK_ERR(msg_klucz, "Kasa: blad ftok msg");
    int msg_id = msgget(msg_klucz, 0600);
    CHECK_ERR(msg_id, "Kasa: blad msgget");

    /* 3. Otwarcie pliku rejestru wydanych biletow */
    FILE *rejestr = fopen("rejestr_biletow.txt", "w");
    if (rejestr == NULL) 
    {
        perror("Kasa: blad fopen rejestr_biletow.txt");
        shmdt(stan);
        exit(EXIT_FAILURE);
    }

    KomunikatBilet msg;
    size_t rozmiar_msg = sizeof(KomunikatBilet) - sizeof(long);
    int licznik_biletow = 0;

    printf("[KASA] Okienko otwarte. Czekam na pasazerow...\n");

    /* Glowna petla obslugi pasazerow */
    while (!stan->koniec_symulacji)
    {
        /* Odbieramy TYLKO wiadomosci typu MTYPE_DO_KASY (czyli 1) */
        if (msgrcv(msg_id, &msg, rozmiar_msg, MTYPE_DO_KASY, 0) == -1)
	 {
            if (errno == EINTR) continue; /* Przerwano sygnalem - sprawdz petle */
            if (errno == EIDRM || errno == EINVAL) break; /* Kolejka usunieta - koniec */
            perror("Kasa: blad msgrcv");
            break;
        }

        /* Zapisujemy bilet do rejestru */
        licznik_biletow++;
        fprintf(rejestr, "Bilet #%d | PID: %d | Kierunek: %c | Rower: %d\n",
                licznik_biletow, msg.pid_pasazera, msg.kierunek, msg.czy_rower);
        fflush(rejestr); /* Wymusza natychmiastowy zapis na dysk */

        /* Odsylamy odpowiedz zaadresowana konkretnie do PID pasazera */
        msg.mtype = msg.pid_pasazera;
        msg.bilet_wydany = 1;
        if (msgsnd(msg_id, &msg, rozmiar_msg, 0) == -1)
	{
            if (errno == EIDRM || errno == EINVAL) break;
            perror("Kasa: blad msgsnd");
            break;
        }

        printf("[KASA] Sprzedano bilet #%d dla PID %d (kierunek %c, rower=%d)\n",
               licznik_biletow, msg.pid_pasazera, msg.kierunek, msg.czy_rower);
    }

    fclose(rejestr);
    shmdt(stan);
    printf("[KASA] Koniec pracy. Lacznie wydano biletow: %d\n", licznik_biletow);
    return 0;
}
