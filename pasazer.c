#include "common.h"

int main(void) {
    printf("[PASAZER] Dzialam! Moj PID: %d\n", getpid());
    sleep(2);
    printf("[PASAZER] Koncze.\n");
    return 0;
}
