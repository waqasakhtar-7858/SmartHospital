// Member 2: semaphore, jo free units ginta hai
#pragma once
#include "patientlist.h"
#include <mutex>
#include <condition_variable>

class Semaphore {
private:
    int count;
    mutex countLock;
    condition_variable changed;
    PatientList waitingList;
    bool isFirst(int id);
    void removeWaiting(int id);
public:
    Semaphore(int c);
    ~Semaphore();
    void wait(Patient p);
    void signal();
};
