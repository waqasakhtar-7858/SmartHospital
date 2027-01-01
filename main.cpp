// Main menu. Program yahan se shuru hota hai
#include "common.h"
#include "patients.h"
#include "records.h"
#include "doctors.h"
#include "scheduling.h"
#include "report.h"
#include "race.h"
#include "deadlock.h"
#include "banker.h"
#include <iomanip>

// Sab features khud chalata hai, kuch poochta nahi
void runDemo() {
    heading("Live run with the sample patients, priority scheduling");
    addSamplePatients();
    openHospital();
    printEvents(0);
    closeHospital();
    showReport();
    clearHospital();
    compareSchedulers();
    raceDemo();
    deadlockDemo(false);
    deadlockDemo(true);
    bankerDemo();
}

void showMenu() {
    dataLock.lock();
    int waiting = readyQueue.count;
    int coming = expected.count;
    dataLock.unlock();
    heading("Smart Hospital Queue & Resource Management");
    if (hospitalOpen) cout << "Open, ";
    else cout << "Closed, ";
    cout << policyName(policy) << " scheduling, " << waiting << " waiting, " << coming << " expected\n\n";
    cout << "1. Register a patient\n";
    cout << "2. Add the 12 sample patients (they arrive over 14 minutes)\n";
    if (hospitalOpen) cout << "3. Close the hospital (stop the doctor threads)\n";
    else cout << "3. Open the hospital (start the doctor threads)\n";
    cout << "4. Watch live events\n";
    cout << "5. Show status: doctors, resources, queue\n";
    cout << "6. Show report: waiting times, workload, utilization\n";
    cout << "7. Switch between FCFS and Priority scheduling\n";
    cout << "8. Compare FCFS and Priority\n";
    cout << "9. Race condition demo\n";
    cout << "10. Deadlock: detection, prevention, avoidance\n";
    cout << "11. Delete all patient records and start again\n";
    cout << "0. Save and exit\n";
}

// Hospital band ho to kholta hai, khula ho to band karta hai
void openOrClose() {
    if (hospitalOpen) {
        cout << "Closing. Doctors are finishing their current patients...\n";
        closeHospital();
        cout << "Closed.\n";
    } else {
        int from = eventCount;
        openHospital();
        watchLive(from);
    }
}

void watchEvents() {
    if (!hospitalOpen) {
        cout << "The hospital is closed. Open it first (3).\n";
        return;
    }
    dataLock.lock();
    int from = eventCount;
    dataLock.unlock();
    watchLive(from);
}

void switchPolicy() {
    dataLock.lock();
    if (policy == Fcfs) policy = Priority;
    else policy = Fcfs;
    dataLock.unlock();
    cout << "Now scheduling by " << policyName(policy) << ".\n";
}

// True matlab program ab band ho sakta hai
bool saveAndExit() {
    if (hospitalOpen) cout << "Doctors are finishing their current patients...\n";
    closeHospital();
    if (saveRecords()) {
        cout << "Saved to " << recordsFile << "\n";
        return true;
    }
    return inputEnded || readYesNo("Exit without saving?");
}

void runMenu() {
    while (true) {
        showMenu();
        int choice = readInt("Choose: ", 0, 11);
        if (choice == 0) {
            if (saveAndExit()) return;
            continue;
        }
        if (choice == 1) registerPatient();
        else if (choice == 2) addSamplePatients();
        else if (choice == 3) openOrClose();
        else if (choice == 4) watchEvents();
        else if (choice == 5) showStatus();
        else if (choice == 6) showReport();
        else if (choice == 7) switchPolicy();
        else if (choice == 8) compareSchedulers();
        else if (choice == 9) raceDemo();
        else if (choice == 10) deadlockMenu();
        else if (choice == 11) deleteAllRecords();
        saveRecords();
    }
}

int main(int argc, char* argv[]) {
    cout << fixed << setprecision(1);
    if (argc > 1 && string(argv[1]) == "--demo") {
        runDemo();
    } else {
        // Record file usi folder mein banti hai jahan program hai
        string path = argv[0];
        int slash = path.find_last_of("/\\");
        recordsFile = path.substr(0, slash + 1) + "hospital_records.csv";
        loadRecords();
        runMenu();
    }
    // Aakhir mein dynamic memory wapas karo
    clearHospital();
    return 0;
}
