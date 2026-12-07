#ifndef COMMON_H
#define COMMON_H

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>
#include <sys/wait.h>

#define CHECK_ERR(expr, msg) \
    do { \
        if ((expr) == -1) { \
            perror(msg); \
            exit(EXIT_FAILURE); \
        } \
    } while (0)

#endif
