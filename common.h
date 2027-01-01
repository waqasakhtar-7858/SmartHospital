// Ye file poore project mein use hoti hai
#pragma once
#include <iostream>
#include <string>
using namespace std;

// Hospital ki basic settings
const int totalDoctors = 4;
const int totalTypes = 3;
const int maxUnits = 10;
const int msPerMinute = 150;

// Resources ke number. Doctor hamesha isi order mein mangta hai
const int Bed = 0;
const int Ventilator = 1;
const int Monitor = 2;

// Scheduling ke do tareeqe
const int Fcfs = 0;
const int Priority = 1;

// Patient ki states, bilkul process ki states jaisi
const int New = 0;
const int Ready = 1;
const int Waiting = 2;
const int Running = 3;
const int Terminated = 4;

// Patient aik process ki tarah hai, is liye ye struct PCB hai
struct Patient {
    int id = 0;
    string name;
    int age = 0;
    int severity = 4;
    double arrival = 0;
    int treatment = 0;
    int needs[totalTypes] = {0, 0, 0};
    int state = New;
    int rank = 0;
    int doctor = -1;
    int waitingFor = -1;
    int unit[totalTypes] = {-1, -1, -1};
    double heldFrom[totalTypes] = {0, 0, 0};
    double start = 0;
    double finish = 0;
    int order = 0;
};

// Jab input khatam ho jaye to ye true ho jata hai
extern bool inputEnded;

string readLine(string message);
int readInt(string message, int low, int high);
bool readYesNo(string message);

void heading(string text);
string oneDecimal(double value);
string formatName(string name);
string shortName(string name);
string patientLabel(int id);
string severityName(int severity);
string stateName(int state);
string policyName(int policy);
string resourceName(int type);
string needsText(Patient p);
