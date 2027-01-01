// Member 3: FCFS aur Priority scheduling
#pragma once
#include "patientlist.h"

// Aik algorithm ka poora result
struct Schedule {
    PatientList list;
    double averageWaiting = 0;
    double averageTurnaround = 0;
    double lastFinish = 0;
    double busy[totalTypes] = {0, 0, 0};
};

int getRank(Patient p, int policy);
bool goesBefore(Patient a, Patient b);
void sortByRank(PatientList& list);
void simulate(PatientList& input, int policy, Schedule& result);
void compareSchedulers();
