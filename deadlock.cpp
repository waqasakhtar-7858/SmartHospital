// Member 4: deadlock detection aur prevention
#include "deadlock.h"
#include "banker.h"
#include "patients.h"
#include "doctors.h"
#include <thread>
#include <chrono>

// Kya jo manga hai wo free units mein se mil sakta hai?
bool canGive(int wants[], int available[]) {
    for (int r = 0; r < totalTypes; r++) {
        if (wants[r] > available[r]) return false;
    }
    return true;
}

// Jo process khatam ho sakta hai usay khatam karo aur us ke units wapas lo
// Ye batata hai ke kitne process khatam ho sake, aur order bhi save karta hai
int finishAll(int n, int available[], int holds[][totalTypes], int wants[][totalTypes], int order[]) {
    int work[totalTypes];
    for (int r = 0; r < totalTypes; r++) work[r] = available[r];
    bool* done = new bool[n];
    for (int p = 0; p < n; p++) done[p] = false;

    int count = 0;
    bool progress = true;
    while (progress) {
        progress = false;
        for (int p = 0; p < n; p++) {
            if (done[p] || !canGive(wants[p], work)) continue;
            for (int r = 0; r < totalTypes; r++) work[r] += holds[p][r];
            done[p] = true;
            order[count] = p;
            count++;
            progress = true;
        }
    }
    delete[] done;
    return count;
}

// Jo kabhi khatam nahi ho sakte wo deadlock mein hain. Un ki ginti deta hai
int findDeadlock(int n, int available[], int holds[][totalTypes], int wants[][totalTypes]) {
    int* order = new int[n];
    int finished = finishAll(n, available, holds, wants, order);
    delete[] order;
    return n - finished;
}

// Chalte hue hospital mein deadlock check karta hai
bool isHospitalDeadlocked() {
    int available[totalTypes] = {};
    int holds[totalDoctors][totalTypes] = {};
    int wants[totalDoctors][totalTypes] = {};
    for (int r = 0; r < totalTypes; r++) {
        for (int u = 0; u < totalUnits[r]; u++) {
            if (unitHolder[r][u] == 0) available[r]++;
        }
    }
    for (int d = 0; d < totalDoctors; d++) {
        if (doctors[d].patientId == 0) continue;
        Patient p = patients.data[findPatient(doctors[d].patientId)];
        for (int r = 0; r < totalTypes; r++) {
            for (int u = 0; u < totalUnits[r]; u++) {
                if (unitHolder[r][u] == p.id) holds[d][r]++;
            }
        }
        if (p.waitingFor != -1) wants[d][p.waitingFor] = 1;
    }
    return findDeadlock(totalDoctors, available, holds, wants) > 0;
}

// Neeche do doctor threads hain jo sach mein deadlock mein phanste hain
mutex demoLock;
mutex printLock;
condition_variable demoChanged;
int demoFree[totalTypes];
int demoHolds[2][totalTypes];
int demoWants[2][totalTypes];
bool giveUp[2];
int holdingCount;
int finishedCount;
int treatedCount;

string demoDoctor(int d) {
    if (d == 0) return "Doctor A";
    return "Doctor B";
}

string demoResource(int r) {
    if (r == Bed) return "the bed";
    return "the ventilator";
}

// Lock is liye ke do threads ka text mix na ho
void say(string text) {
    printLock.lock();
    cout << "  " << text << "\n" << flush;
    printLock.unlock();
}

// Unit leta hai ya intezar karta hai. Agar doctor ko chorna pare to false
bool demoTake(int me, int r) {
    unique_lock<mutex> lock(demoLock);
    demoWants[me][r] = 1;
    demoChanged.notify_all();
    while (demoFree[r] == 0 && !giveUp[me]) {
        demoChanged.wait(lock);
    }
    demoWants[me][r] = 0;
    if (giveUp[me]) return false;
    demoFree[r]--;
    demoHolds[me][r] = 1;
    return true;
}

// Dono doctors ke paas aik aik cheez ho, tab hi aage barho
void waitForOtherDoctor() {
    unique_lock<mutex> lock(demoLock);
    holdingCount++;
    demoChanged.notify_all();
    while (holdingCount < 2) {
        demoChanged.wait(lock);
    }
}

// Doctor apne sab units wapas karta hai
void demoRelease(int me, bool treated) {
    demoLock.lock();
    for (int r = 0; r < totalTypes; r++) {
        demoFree[r] += demoHolds[me][r];
        demoHolds[me][r] = 0;
    }
    if (treated) treatedCount++;
    finishedCount++;
    demoLock.unlock();
    demoChanged.notify_all();
}

void demoDoctorThread(int me, bool sameOrder) {
    int first = Bed;
    int second = Ventilator;
    // Doctor B ulta order leta hai, is se circular wait banta hai
    if (!sameOrder && me == 1) {
        first = Ventilator;
        second = Bed;
    }
    demoTake(me, first);
    say(demoDoctor(me) + " holds " + demoResource(first));
    if (!sameOrder) waitForOtherDoctor();
    say(demoDoctor(me) + " asks for " + demoResource(second));
    bool gotBoth = demoTake(me, second);
    if (gotBoth) {
        say(demoDoctor(me) + " holds both and treats the patient");
        this_thread::sleep_for(chrono::milliseconds(100));
    } else {
        say(demoDoctor(me) + " gives up " + demoResource(first) + " to break the deadlock");
    }
    demoRelease(me, gotBoth);
}

// Demo shuru hone se pehle sab values reset
void resetDemo() {
    for (int r = 0; r < totalTypes; r++) {
        demoFree[r] = 1;
        for (int d = 0; d < 2; d++) {
            demoHolds[d][r] = 0;
            demoWants[d][r] = 0;
        }
    }
    giveUp[0] = false;
    giveUp[1] = false;
    holdingCount = 0;
    finishedCount = 0;
    treatedCount = 0;
}

// Do doctors chalata hai. Deadlock mile to true deta hai
bool runTwoDoctors(bool sameOrder) {
    resetDemo();
    thread a(demoDoctorThread, 0, sameOrder);
    thread b(demoDoctorThread, 1, sameOrder);

    // Main thread har tabdeeli ke baad deadlock check karta hai
    unique_lock<mutex> lock(demoLock);
    int stuck = findDeadlock(2, demoFree, demoHolds, demoWants);
    while (stuck == 0 && finishedCount < 2) {
        demoChanged.wait(lock);
        stuck = findDeadlock(2, demoFree, demoHolds, demoWants);
    }
    // Deadlock khatam karne ke liye Doctor B apni cheez chorta hai
    if (stuck > 0) {
        say("Deadlock detected: Doctor A and Doctor B are waiting for each other");
        giveUp[1] = true;
        demoChanged.notify_all();
    }
    lock.unlock();
    a.join();
    b.join();
    return stuck > 0;
}

// sameOrder false ho to deadlock hota hai, true ho to nahi hota
void deadlockDemo(bool sameOrder) {
    if (sameOrder) heading("Prevention: both doctors take the bed first");
    else heading("Detection: the doctors take resources in opposite order");
    if (runTwoDoctors(sameOrder)) cout << "Result: deadlock detected and broken, ";
    else cout << "Result: no deadlock, ";
    cout << treatedCount << " of 2 patients treated\n";
}

void deadlockMenu() {
    while (true) {
        heading("Deadlock");
        cout << "1. Cause a real deadlock and detect it\n";
        cout << "2. Prevent it by ordering resources\n";
        cout << "3. Avoid it with the Banker's algorithm\n";
        cout << "0. Back\n";
        int choice = readInt("Choose: ", 0, 3);
        if (choice == 0) return;
        if (choice == 1) deadlockDemo(false);
        if (choice == 2) deadlockDemo(true);
        if (choice == 3) bankerMenu();
    }
}
