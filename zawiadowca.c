#include "common.h"

int main(void) {
    printf("[ZAWIADOWCA] Dzialam! Moj PID: %d\n", getpid());
    sleep(2);
    printf("[ZAWIADOWCA] Koncze.\n");
    return 0;
}
