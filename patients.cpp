// Member 1: patients ko add karna
#include "patients.h"
#include "doctors.h"

// patients = sab patients, expected = jo abhi aane wale hain
// readyQueue = jo doctor ka intezar kar rahe hain
PatientList patients;
PatientList expected;
PatientList readyQueue;

// Id se patient dhoondta hai. Na mile to -1 deta hai
int findPatient(int id) {
    for (int i = 0; i < patients.count; i++) {
        if (patients.data[i].id == id) return i;
    }
    return -1;
}

// Patient ko id deta hai aur ready queue mein dalta hai
// Is se pehle dataLock lock hona chahiye
int admitPatient(Patient p) {
    p.id = 1;
    if (patients.count > 0) p.id = patients.data[patients.count - 1].id + 1;
    p.arrival = currentMinute();
    p.state = Ready;
    addToList(patients, p);
    addToList(readyQueue, p);
    addEvent(patientLabel(p.id) + " " + p.name + " registered (" + severityName(p.severity) + ")");
    // Aik sote hue doctor ko jagao
    patientArrived.notify_one();
    return p.id;
}

// User se patient ki maloomat leta hai
void registerPatient() {
    heading("Register a patient");
    Patient p;
    while (p.name == "" && !inputEnded) {
        p.name = formatName(readLine("Name: "));
    }
    p.age = readInt("Age: ", 0, 130);
    p.severity = readInt("Severity (1 Critical, 2 Urgent, 3 Moderate, 4 Routine): ", 1, 4);
    p.treatment = readInt("Treatment time in minutes (1-240): ", 1, 240);
    for (int r = 0; r < totalTypes; r++) {
        if (readYesNo("Needs a " + resourceName(r) + "?")) p.needs[r] = 1;
        if (p.needs[r] > totalUnits[r]) {
            cout << "Not registered. The hospital has no " << resourceName(r) << ".\n";
            return;
        }
    }
    if (inputEnded) return;

    // Lock is liye ke doctor threads bhi yehi list use karte hain
    dataLock.lock();
    int id = admitPatient(p);
    dataLock.unlock();
    cout << "Registered as " << patientLabel(id) << ".\n";
}

// Aik sample patient bana kar list mein dalta hai
void addSample(PatientList& list, string name, int age, int severity, double arrival, int treatment, int bed, int ventilator, int monitor) {
    Patient p;
    p.name = name;
    p.age = age;
    p.severity = severity;
    p.arrival = arrival;
    p.treatment = treatment;
    p.needs[Bed] = bed;
    p.needs[Ventilator] = ventilator;
    p.needs[Monitor] = monitor;
    addToList(list, p);
}

// Order: naam, umar, severity, arrival, treatment, bed, ventilator, monitor
void getSamplePatients(PatientList& list) {
    addSample(list, "Hamza", 34, 4, 0, 15, 1, 0, 0);
    addSample(list, "Ayesha", 27, 4, 1, 12, 1, 0, 0);
    addSample(list, "Omar", 61, 3, 2, 18, 1, 0, 1);
    addSample(list, "Zainab", 45, 4, 3, 10, 0, 0, 0);
    addSample(list, "Imran", 52, 4, 4, 14, 1, 0, 0);
    addSample(list, "Sadia", 8, 3, 5, 12, 1, 0, 0);
    addSample(list, "Tariq", 70, 1, 7, 20, 1, 1, 1);
    addSample(list, "Nida", 30, 4, 8, 8, 0, 0, 0);
    addSample(list, "Yusuf", 58, 2, 9, 15, 1, 0, 1);
    addSample(list, "Hira", 66, 1, 11, 16, 1, 1, 0);
    addSample(list, "Danish", 22, 4, 12, 10, 1, 0, 0);
    addSample(list, "Rabia", 39, 2, 14, 12, 1, 0, 0);
}

// 12 sample patients ko expected list mein dalta hai
void addSamplePatients() {
    PatientList samples;
    getSamplePatients(samples);
    dataLock.lock();
    for (int i = 0; i < samples.count; i++) {
        samples.data[i].arrival += currentMinute();
        addToList(expected, samples.data[i]);
    }
    dataLock.unlock();
    clearList(samples);
    cout << "Added 12 sample patients.";
    if (!hospitalOpen) cout << " Open the hospital (3) to let them arrive.";
    cout << "\n";
}

// Sab kuch shuru jaisa kar deta hai. Hospital band hona chahiye
void clearHospital() {
    clearList(patients);
    clearList(expected);
    clearList(readyQueue);
    clearEvents();
    for (int d = 0; d < totalDoctors; d++) {
        doctors[d].patientId = 0;
        doctors[d].treated = 0;
        doctors[d].busyMinutes = 0;
    }
    for (int r = 0; r < totalTypes; r++) {
        resourceBusy[r] = 0;
    }
    savedMinutes = 0;
    startedCount = 0;
}

void deleteAllRecords() {
    if (hospitalOpen) {
        cout << "Close the hospital first (3).\n";
        return;
    }
    int total = patients.count + expected.count;
    if (readYesNo("Delete the records of all " + to_string(total) + " patients? This cannot be undone.")) {
        clearHospital();
        policy = Priority;
        cout << "All records deleted.\n";
    }
}
