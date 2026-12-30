#include "common.h"
#include <limits.h>

#define MAX_POCIAGOW 50
#define MAX_POJEMNOSC 1000
#define MAX_CZAS_T 60

static int msg_id = -1;
static int sem_id = -1;
static int shm_id = -1;
static StanStacji *stan = NULL;

void sprzataj_ipc(void)
{
   if (stan != NULL && stan != (void *)-1)
   {
        if (shmdt(stan) == -1) 
	{
            perror("Blad shmdt");
        }
        stan = NULL;
    }

    if (shm_id != -1) 
    {
        if (shmctl(shm_id, IPC_RMID, NULL) == -1)
        {
            perror("Blad shmctl IPC_RMID");
        }
        else
        {
            printf("[MAIN] Pamiec dzielona zostala usunieta.\n");
        }
        shm_id = -1;
    }

    if (sem_id != -1)
    {
        if (semctl(sem_id, 0, IPC_RMID) == -1)
	{
       		 perror("Blad semctl IPC_RMID");
        }
        else
        {
       		 printf("[MAIN] Zestaw semaforow zostal usuniety.\n");
        }

   	 sem_id = -1;
    }

   if (msg_id != -1)
   {
	if (msgctl(msg_id, IPC_RMID, NULL) == -1)
	{
		perror("Blad msgctl IPC_RMID");
	}
	else
	{
		printf("[MAIN] Kolejka komunikatow zostala usunieta.\n");
	}
	msg_id = -1;
   }

}

void obsluga_sigint(int sig) 
{
    (void)sig;
    printf("\n[MAIN] Otrzymano SIGINT (CTLR+C). Sprzatam IPC i koncze.\n");
    if (stan != NULL) 
    {
        stan->koniec_symulacji = 1;
    }
    sprzataj_ipc();
    exit(EXIT_FAILURE);
}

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
   
    /* Rejestracja obslugi CTRL+C */
    struct sigaction sa;
    sa.sa_handler = obsluga_sigint;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    CHECK_ERR(sigaction(SIGINT, &sa, NULL), "Blad sigaction SIGINT");   
    
   /* Generowanie klucza IPC */
   key_t klucz = ftok(FTOK_PATH, FTOK_ID);
   CHECK_ERR(klucz, "Blad ftok");

   /* Tworzenie segmentu pamieci dzielonej (prawa 0600) */
   shm_id = shmget(klucz, sizeof(StanStacji), IPC_CREAT | 0600);
   CHECK_ERR(shm_id, "Blad shmget");

   /* Dolaczanie pamieci do przestrzeni adresowej procesu */
   stan = (StanStacji *)shmat(shm_id, NULL, 0);
   if (stan == (void*)-1) 
   {
	perror("Blad shmat");
	sprzataj_ipc();
	exit(EXIT_FAILURE);
   }


   /* Inicjowanie stanow poczatkowych */
    stan->N = N;
    stan->P = P;
    stan->R = R;
    stan->T = T;
    stan->pociag_na_stacji = 0;
    stan->kierunek_pociagu = 'A';
    stan->liczba_pasazerow = 0;
    stan->liczba_rowerow = 0;
    stan->kolejka_drzwi[0] = 0;
    stan->kolejka_drzwi[1] = 0;
    stan->kolejka_drzwi[2] = 0;
    stan->stacja_otwarta = 1;
    stan->koniec_symulacji = 0;

   printf("[MAIN] Utworzono i zainicjalizowano pamiec dzielona (ID: %d).\n", shm_id);

   /* Utworzenie zestawu semaforow (prawa 0600) */
   key_t sem_klucz = ftok(FTOK_PATH, FTOK_SEM_ID);
   CHECK_ERR(sem_klucz, "Blad ftok dla semaforow");

   sem_id = semget(sem_klucz, LICZBA_SEM, IPC_CREAT | 0600);
   CHECK_ERR(sem_id, "Blad semget");

   /* Ustawienie wartosci poczatkowej 1 dla kazdego semafora */
   for (int i = 0; i < LICZBA_SEM; i++)
   {
   	 CHECK_ERR(semctl(sem_id, i, SETVAL, 1), "Blad semctl SETVAL"); 
   }

   printf("[MAIN] Utworzono i zainicjalizowano %d semaforow (ID: %d).\n", LICZBA_SEM, sem_id);
   
   /* Utworzenie kolejki komunikatow (prawa 0600) */
   key_t msg_klucz = ftok(FTOK_PATH, FTOK_MSG_ID);
   CHECK_ERR(msg_klucz, "Blad ftok dla kolejki");

   msg_id = msgget(msg_klucz, IPC_CREAT | 0600);
   CHECK_ERR(msg_id, "Blad msgget");

   printf("[MAIN] Utworzono kolejke komunikatow (ID: %d).\n", msg_id);

    uruchom("./zawiadowca");
    uruchom("./kasa");

    /* Uruchamiamy N procesow maszynisty */
    for (int i = 0; i < N; i++) {
        uruchom("./maszynista");
    }

    /* Generowanie 5 pasazerow do testow (tymczasowo) */
    for (int i = 0; i < 5; i++)
    {
    	uruchom("./pasazer");
	sleep(1);
    }

    while (wait(NULL) > 0);
    sprzataj_ipc();
    printf("[MAIN] Wszystkie procesy zakonczone.\n");
    return 0;
}
