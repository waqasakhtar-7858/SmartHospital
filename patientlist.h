// Patients ka dynamic array
#pragma once
#include "common.h"

// data = array, count = kitne patients hain, size = kitni jagah hai
struct PatientList {
    Patient* data = nullptr;
    int count = 0;
    int size = 0;
};

void addToList(PatientList& list, Patient p);
void removeFromList(PatientList& list, int index);
void copyList(PatientList& from, PatientList& to);
void clearList(PatientList& list);
