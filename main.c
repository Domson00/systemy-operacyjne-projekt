#include "common.h"

void uruchom(const char *program) {
    pid_t pid = fork();
    CHECK_ERR(pid, "Blad fork");
    if (pid == 0) {
        execl(program, program, NULL);
        perror("Blad execl");
        exit(EXIT_FAILURE);
    }
}

int main(void) {
    printf("[MAIN] Start (PID: %d)\n", getpid());

    uruchom("./zawiadowca");
    uruchom("./kasa");
    uruchom("./maszynista");
    uruchom("./pasazer");

    while (wait(NULL) > 0);
    printf("[MAIN] Wszystkie procesy zakonczone.\n");
    return 0;
}
