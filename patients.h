// Member 1: patients ko add karna
#pragma once
#include "patientlist.h"

extern PatientList patients;
extern PatientList expected;
extern PatientList readyQueue;

int findPatient(int id);
int admitPatient(Patient p);
void registerPatient();
void getSamplePatients(PatientList& list);
void addSamplePatients();
void clearHospital();
void deleteAllRecords();
