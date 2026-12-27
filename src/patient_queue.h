#ifndef PATIENT_QUEUE_H
#define PATIENT_QUEUE_H
#include "game.h"

/* True when another active, unserved patient in the same stage has an earlier ticket. */
int patient_has_older_waiter(const Patient *patient,int roomType);

#endif
