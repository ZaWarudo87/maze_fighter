#ifndef SIGNALWRAP_H
#define SIGNALWRAP_H

#define _GNU_SOURCE
#include <signal.h>

typedef void Sigfunc(int);

Sigfunc *signal(int, Sigfunc*);

#endif