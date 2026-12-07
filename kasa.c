#include "common.h"

int main(void) {
    printf("[KASA] Dzialam! Moj PID: %d\n", getpid());
    sleep(2);
    printf("[KASA] Koncze.\n");
    return 0;
}
