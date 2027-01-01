// Member 2: semaphore, mutex aur condition variable se bana hua
#include "mysemaphore.h"
#include "scheduling.h"

Semaphore::Semaphore(int c) {
    count = c;
}

Semaphore::~Semaphore() {
    clearList(waitingList);
}

// Kya is patient ki bari sab se pehle hai?
bool Semaphore::isFirst(int id) {
    Patient best = waitingList.data[0];
    for (int i = 1; i < waitingList.count; i++) {
        if (goesBefore(waitingList.data[i], best)) best = waitingList.data[i];
    }
    return best.id == id;
}

void Semaphore::removeWaiting(int id) {
    for (int i = 0; i < waitingList.count; i++) {
        if (waitingList.data[i].id == id) {
            removeFromList(waitingList, i);
            return;
        }
    }
}

// P operation: unit free na ho to thread so jata hai
void Semaphore::wait(Patient p) {
    unique_lock<mutex> lock(countLock);
    addToList(waitingList, p);
    while (count == 0 || !isFirst(p.id)) {
        changed.wait(lock);
    }
    removeWaiting(p.id);
    count--;
    changed.notify_all();
}

// V operation: unit wapas aaya, sab ko jagao
void Semaphore::signal() {
    countLock.lock();
    count++;
    countLock.unlock();
    changed.notify_all();
}
