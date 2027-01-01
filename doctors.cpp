// Member 2: doctor threads aur live hospital
#include "doctors.h"
#include "patients.h"
#include "mysemaphore.h"
#include "scheduling.h"
#include "deadlock.h"
#include <thread>
#include <chrono>
#include <iomanip>

mutex dataLock;
condition_variable patientArrived;
thread* threads = nullptr;

// Har doctor: naam, patient id, kitne treat kiye, kitne minute masroof raha
Doctor doctors[totalDoctors] = {
    {"Dr. Khan", 0, 0, 0},
    {"Dr. Fatima", 0, 0, 0},
    {"Dr. Bilal", 0, 0, 0},
    {"Dr. Sana", 0, 0, 0}
};

// 3 beds, 1 ventilator, 2 monitors. Har aik ka apna semaphore hai
int totalUnits[totalTypes] = {3, 1, 2};
Semaphore resources[totalTypes] = {{3}, {1}, {2}};

// unitHolder batata hai ke unit kis patient ke paas hai. 0 matlab free
int unitHolder[totalTypes][maxUnits] = {};
double unitSince[totalTypes][maxUnits] = {};
double resourceBusy[totalTypes] = {0, 0, 0};

int policy = Priority;
int startedCount = 0;
bool hospitalOpen = false;
bool closing = false;
bool stopWatching = false;

// Events ka dynamic string array
string* events = nullptr;
int eventCount = 0;
int eventSize = 0;

double savedMinutes = 0;
chrono::steady_clock::time_point openedAt;

// Hospital ka time. 150 milliseconds = 1 minute
double currentMinute() {
    if (!hospitalOpen) return savedMinutes;
    chrono::duration<double, milli> passed = chrono::steady_clock::now() - openedAt;
    return savedMinutes + passed.count() / msPerMinute;
}

// Aik event likhta hai. Array bhar jaye to bara array banata hai
void addEvent(string text) {
    if (eventCount == eventSize) {
        int newSize = eventSize * 2;
        if (newSize == 0) newSize = 50;
        string* bigger = new string[newSize];
        for (int i = 0; i < eventCount; i++) {
            bigger[i] = events[i];
        }
        delete[] events;
        events = bigger;
        eventSize = newSize;
    }
    string time = oneDecimal(currentMinute());
    while (time.length() < 6) {
        time = " " + time;
    }
    events[eventCount] = "[" + time + " min] " + text;
    eventCount++;
}

void clearEvents() {
    delete[] events;
    events = nullptr;
    eventCount = 0;
    eventSize = 0;
}

// CPU scheduling: ready queue se sab se pehla patient nikalta hai
int takeNextPatient() {
    int best = 0;
    for (int i = 0; i < readyQueue.count; i++) {
        readyQueue.data[i].rank = getRank(readyQueue.data[i], policy);
        if (goesBefore(readyQueue.data[i], readyQueue.data[best])) best = i;
    }
    int index = findPatient(readyQueue.data[best].id);
    patients.data[index].rank = readyQueue.data[best].rank;
    removeFromList(readyQueue, best);
    return index;
}

// Semaphore par intezar karta hai, phir likhta hai ke kaunsa unit mila
void takeResource(int index, int type) {
    dataLock.lock();
    patients.data[index].waitingFor = type;
    Patient p = patients.data[index];
    dataLock.unlock();

    resources[type].wait(p);

    dataLock.lock();
    int u = 0;
    while (unitHolder[type][u] != 0) u++;
    unitHolder[type][u] = p.id;
    unitSince[type][u] = currentMinute();
    patients.data[index].unit[type] = u;
    patients.data[index].heldFrom[type] = unitSince[type][u];
    patients.data[index].waitingFor = -1;
    dataLock.unlock();
}

// Patient ke paas jo units hain un ke naam, jaise "Bed 1, Monitor 2"
string heldUnits(Patient p) {
    string text = "";
    for (int r = 0; r < totalTypes; r++) {
        if (p.needs[r] == 0) continue;
        if (text != "") text += ", ";
        text += resourceName(r) + " " + to_string(p.unit[r] + 1);
    }
    return text;
}

// Ilaj shuru: state Running ho jati hai
void startTreatment(int index, int d) {
    dataLock.lock();
    startedCount++;
    patients.data[index].state = Running;
    patients.data[index].start = currentMinute();
    patients.data[index].order = startedCount;
    Patient p = patients.data[index];
    string message = doctors[d].name + " starts treating " + patientLabel(p.id);
    if (heldUnits(p) != "") message += " using " + heldUnits(p);
    addEvent(message);
    dataLock.unlock();
}

// Ilaj khatam: sab units wapas aur doctor free
void finishTreatment(int index, int d) {
    dataLock.lock();
    patients.data[index].state = Terminated;
    patients.data[index].finish = currentMinute();
    Patient p = patients.data[index];
    for (int r = 0; r < totalTypes; r++) {
        if (p.needs[r] == 0) continue;
        unitHolder[r][p.unit[r]] = 0;
        resourceBusy[r] += p.finish - p.heldFrom[r];
    }
    doctors[d].patientId = 0;
    doctors[d].treated++;
    doctors[d].busyMinutes += p.finish - p.start;
    string message = patientLabel(p.id) + " treated by " + doctors[d].name;
    if (heldUnits(p) != "") message += ", releasing " + heldUnits(p);
    addEvent(message);
    dataLock.unlock();

    for (int r = 0; r < totalTypes; r++) {
        if (p.needs[r] == 1) resources[r].signal();
    }
}

// Har doctor aik thread hai jo ye function chalata hai
void doctorThread(int d) {
    while (true) {
        // Step 1: patient aane tak so jao, phir sab se behtar patient lo
        unique_lock<mutex> lock(dataLock);
        while (readyQueue.count == 0 && !closing) {
            patientArrived.wait(lock);
        }
        if (closing) return;
        int index = takeNextPatient();
        patients.data[index].state = Waiting;
        patients.data[index].doctor = d;
        Patient p = patients.data[index];
        doctors[d].patientId = p.id;
        addEvent(doctors[d].name + " takes " + patientLabel(p.id) + " (" + severityName(p.severity) + ")");
        lock.unlock();

        // Step 2: resources hamesha bed, ventilator, monitor ke order mein lo
        for (int r = 0; r < totalTypes; r++) {
            if (p.needs[r] == 1) takeResource(index, r);
        }

        // Step 3: ilaj karo. Is waqt koi lock nahi hota
        startTreatment(index, d);
        this_thread::sleep_for(chrono::milliseconds(p.treatment * msPerMinute));

        // Step 4: sab kuch free karo
        finishTreatment(index, d);
    }
}

// Jin patients ka time ho jaye unhein andar aane deta hai
void receptionThread() {
    while (true) {
        dataLock.lock();
        if (closing) {
            dataLock.unlock();
            return;
        }
        int i = 0;
        while (i < expected.count) {
            if (expected.data[i].arrival <= currentMinute()) {
                Patient p = expected.data[i];
                removeFromList(expected, i);
                admitPatient(p);
            } else {
                i++;
            }
        }
        dataLock.unlock();
        this_thread::sleep_for(chrono::milliseconds(10));
    }
}

// 4 doctor threads aur 1 reception thread shuru karta hai
void openHospital() {
    if (hospitalOpen) return;
    dataLock.lock();
    closing = false;
    openedAt = chrono::steady_clock::now();
    hospitalOpen = true;
    addEvent("Hospital opened, scheduling by " + policyName(policy));
    dataLock.unlock();

    threads = new thread[totalDoctors + 1];
    for (int d = 0; d < totalDoctors; d++) {
        threads[d] = thread(doctorThread, d);
    }
    threads[totalDoctors] = thread(receptionThread);
}

// Doctors apna patient poora karte hain, phir threads band hote hain
void closeHospital() {
    if (!hospitalOpen) return;
    dataLock.lock();
    closing = true;
    dataLock.unlock();
    patientArrived.notify_all();
    for (int i = 0; i < totalDoctors + 1; i++) {
        threads[i].join();
    }
    delete[] threads;
    threads = nullptr;
    savedMinutes = currentMinute();
    hospitalOpen = false;
    addEvent("Hospital closed");
}

// True jab koi patient baqi na ho
bool allTreated() {
    for (int d = 0; d < totalDoctors; d++) {
        if (doctors[d].patientId != 0) return false;
    }
    return readyQueue.count == 0 && expected.count == 0;
}

// Naye events print karta rehta hai jab tak sab ka ilaj na ho jaye
void printEvents(int next) {
    bool finished = false;
    while (!finished) {
        dataLock.lock();
        finished = stopWatching || allTreated();
        while (next < eventCount) {
            cout << events[next] << "\n";
            next++;
        }
        if (allTreated() && !stopWatching) cout << "\nEveryone has been treated.\n";
        cout << flush;
        dataLock.unlock();
        this_thread::sleep_for(chrono::milliseconds(50));
    }
}

// Aik thread print karta hai aur main thread Enter ka intezar karta hai
void watchLive(int from) {
    cout << "\nPress Enter to go back to the menu. Treatment carries on.\n\n";
    stopWatching = false;
    thread printer(printEvents, from);
    readLine("");
    dataLock.lock();
    stopWatching = true;
    dataLock.unlock();
    printer.join();
    stopWatching = false;
}

void showDoctors() {
    cout << "Doctors\n";
    for (int d = 0; d < totalDoctors; d++) {
        cout << "  " << left << setw(13) << doctors[d].name;
        if (doctors[d].patientId == 0) {
            cout << "available\n";
        } else {
            Patient p = patients.data[findPatient(doctors[d].patientId)];
            cout << patientLabel(p.id) << " " << p.name << ": " << stateName(p.state) << "\n";
        }
    }
}

void showResources() {
    cout << "Resources\n";
    for (int r = 0; r < totalTypes; r++) {
        cout << "  " << left << setw(12) << resourceName(r);
        for (int u = 0; u < totalUnits[r]; u++) {
            if (unitHolder[r][u] == 0) cout << " [free]";
            else cout << " [" << patientLabel(unitHolder[r][u]) << "]";
        }
        cout << "\n";
    }
}

void showReadyQueue() {
    cout << "Ready queue, next patient first\n";
    for (int i = 0; i < readyQueue.count; i++) {
        readyQueue.data[i].rank = getRank(readyQueue.data[i], policy);
    }
    sortByRank(readyQueue);
    if (readyQueue.count == 0) cout << "  empty\n";
    for (int i = 0; i < readyQueue.count; i++) {
        Patient p = readyQueue.data[i];
        cout << "  " << patientLabel(p.id) << " " << left << setw(15) << shortName(p.name);
        cout << setw(10) << severityName(p.severity) << "arrived " << right << setw(6) << p.arrival;
        cout << "  needs " << needsText(p) << "\n";
    }
    if (expected.count > 0) cout << "  " << expected.count << " more expected to arrive\n";
}

// Hospital ki abhi ki halat dikhata hai
void showStatus() {
    dataLock.lock();
    string title = "Hospital status at minute " + oneDecimal(currentMinute());
    if (hospitalOpen) title += " (open, ";
    else title += " (closed, ";
    heading(title + policyName(policy) + " scheduling)");
    showDoctors();
    showResources();
    showReadyQueue();
    cout << "Deadlock check: ";
    if (isHospitalDeadlocked()) cout << "deadlock found\n";
    else cout << "none\n";
    dataLock.unlock();
}
