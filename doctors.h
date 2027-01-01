// Member 2: doctor threads aur live hospital
#pragma once
#include "patientlist.h"
#include <mutex>
#include <condition_variable>

struct Doctor {
    string name;
    int patientId;
    int treated;
    double busyMinutes;
};

// Shared data use karne se pehle dataLock lock karna zaroori hai
extern mutex dataLock;
extern condition_variable patientArrived;

extern Doctor doctors[totalDoctors];
extern int totalUnits[totalTypes];
extern int unitHolder[totalTypes][maxUnits];
extern double unitSince[totalTypes][maxUnits];
extern double resourceBusy[totalTypes];

extern int policy;
extern int startedCount;
extern int eventCount;
extern bool hospitalOpen;
extern double savedMinutes;

double currentMinute();
void addEvent(string text);
void clearEvents();
void openHospital();
void closeHospital();
void printEvents(int next);
void watchLive(int from);
void showStatus();
