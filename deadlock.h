// Member 4: deadlock detection aur prevention
#pragma once
#include "common.h"

bool canGive(int wants[], int available[]);
int finishAll(int n, int available[], int holds[][totalTypes], int wants[][totalTypes], int order[]);
int findDeadlock(int n, int available[], int holds[][totalTypes], int wants[][totalTypes]);
bool isHospitalDeadlocked();
void deadlockDemo(bool sameOrder);
void deadlockMenu();
