// Member 4: race condition, lock ke baghair aur lock ke sath
#include "race.h"
#include "common.h"
#include <thread>
#include <mutex>
#include <chrono>

const int raceThreads = 4;
const int idsPerThread = 25;
const int totalIds = raceThreads * idsPerThread;
const int bedRounds = 20;

mutex raceLock;
int nextId;
int givenIds[raceThreads][idsPerThread];
bool bedFree;
bool gotBed[raceThreads];

// Critical section: id parho, phir agli id likho
// Lock na ho to do threads aik hi id parh sakte hain
void giveIds(int t, bool useMutex) {
    for (int i = 0; i < idsPerThread; i++) {
        if (useMutex) raceLock.lock();
        int id = nextId;
        this_thread::sleep_for(chrono::milliseconds(1));
        nextId = id + 1;
        givenIds[t][i] = id;
        if (useMutex) raceLock.unlock();
    }
}

// Critical section: dekho bed free hai, phir le lo
void takeLastBed(int t, bool useMutex) {
    if (useMutex) raceLock.lock();
    if (bedFree) {
        this_thread::sleep_for(chrono::milliseconds(1));
        bedFree = false;
        gotBed[t] = true;
    }
    if (useMutex) raceLock.unlock();
}

// Ginta hai ke kitni ids aik se zyada patients ko mili
int countDuplicateIds(bool useMutex) {
    nextId = 1;
    thread workers[raceThreads];
    for (int t = 0; t < raceThreads; t++) workers[t] = thread(giveIds, t, useMutex);
    for (int t = 0; t < raceThreads; t++) workers[t].join();

    bool used[totalIds + 1] = {};
    int duplicates = 0;
    for (int t = 0; t < raceThreads; t++) {
        for (int i = 0; i < idsPerThread; i++) {
            int id = givenIds[t][i];
            if (used[id]) duplicates++;
            used[id] = true;
        }
    }
    return duplicates;
}

// Ginta hai ke kitni dafa aik bed do ya zyada doctors ko mil gaya
int countDoubleBookings(bool useMutex) {
    int doubleBooked = 0;
    for (int round = 0; round < bedRounds; round++) {
        bedFree = true;
        for (int t = 0; t < raceThreads; t++) gotBed[t] = false;

        thread workers[raceThreads];
        for (int t = 0; t < raceThreads; t++) workers[t] = thread(takeLastBed, t, useMutex);
        for (int t = 0; t < raceThreads; t++) workers[t].join();

        int winners = 0;
        for (int t = 0; t < raceThreads; t++) {
            if (gotBed[t]) winners++;
        }
        if (winners > 1) doubleBooked++;
    }
    return doubleBooked;
}

void showRaceResult(string title, bool useMutex) {
    int duplicates = countDuplicateIds(useMutex);
    int doubleBooked = countDoubleBookings(useMutex);
    cout << title << duplicates << " duplicate ids in " << totalIds << " registrations, ";
    cout << "bed double-booked in " << doubleBooked << " of " << bedRounds << " rounds\n";
}

void raceDemo() {
    heading("Race condition demo");
    cout << "Four threads register patients, then compete for one free bed.\n\n";
    showRaceResult("Without a mutex: ", false);
    showRaceResult("With a mutex:    ", true);
}
