#include "common.h"

int main(void) {
    printf("[MASZYNISTA] Dzialam! Moj PID: %d\n", getpid());
    sleep(2);
    printf("[MASZYNISTA] Koncze.\n");
    return 0;
}
