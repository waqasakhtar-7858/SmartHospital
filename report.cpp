// Member 3: hospital ki report
#include "report.h"
#include "patients.h"
#include "doctors.h"
#include <iomanip>

// Jin ka ilaj ho gaya un ko ilaj ke order mein list mein dalta hai
void getTreatedPatients(PatientList& treated) {
    for (int i = 0; i < patients.count; i++) {
        if (patients.data[i].state == Terminated) addToList(treated, patients.data[i]);
    }
    for (int i = 0; i < treated.count; i++) {
        for (int j = i + 1; j < treated.count; j++) {
            if (treated.data[j].order < treated.data[i].order) swap(treated.data[i], treated.data[j]);
        }
    }
}

// Table aur average times print karta hai
void showTreatedPatients(PatientList& treated) {
    double waiting = 0;
    double turnaround = 0;
    cout << "\n" << left << setw(6) << "Order" << setw(6) << "Id" << setw(15) << "Name" << setw(10) << "Severity";
    cout << right << setw(9) << "Arrival" << setw(9) << "Start" << setw(9) << "Finish" << setw(9) << "Waited" << "  Doctor\n";
    for (int i = 0; i < treated.count; i++) {
        Patient p = treated.data[i];
        cout << left << setw(6) << p.order << setw(6) << patientLabel(p.id);
        cout << setw(15) << shortName(p.name) << setw(10) << severityName(p.severity);
        cout << right << setw(9) << p.arrival << setw(9) << p.start << setw(9) << p.finish;
        cout << setw(9) << p.start - p.arrival << "  " << doctors[p.doctor].name << "\n";
        waiting += p.start - p.arrival;
        turnaround += p.finish - p.arrival;
    }
    cout << "\nAverage waiting time    " << setw(6) << waiting / treated.count << " min\n";
    cout << "Average turnaround time " << setw(6) << turnaround / treated.count << " min\n";
}

// Har doctor ne kitna kaam kiya
void showWorkload(double now) {
    cout << "\nDoctor workload\n";
    for (int d = 0; d < totalDoctors; d++) {
        double busy = doctors[d].busyMinutes;
        if (doctors[d].patientId != 0) {
            Patient p = patients.data[findPatient(doctors[d].patientId)];
            if (p.state == Running) busy += now - p.start;
        }
        double percent = 0;
        if (now > 0) percent = 100 * busy / now;
        cout << "  " << left << setw(13) << doctors[d].name << right << setw(2) << doctors[d].treated;
        cout << " patients  " << setw(6) << busy << " min treating  " << percent << "%\n";
    }
}

// Beds aur machines kitna waqt istemal huin
void showUtilization(double now) {
    cout << "Resource utilization\n";
    for (int r = 0; r < totalTypes; r++) {
        double busy = resourceBusy[r];
        for (int u = 0; u < totalUnits[r]; u++) {
            if (unitHolder[r][u] != 0) busy += now - unitSince[r][u];
        }
        double percent = 0;
        if (now > 0) percent = 100 * busy / (totalUnits[r] * now);
        cout << "  " << left << setw(13) << resourceName(r) << percent << "%\n";
    }
}

void showReport() {
    dataLock.lock();
    double now = currentMinute();
    PatientList treated;
    getTreatedPatients(treated);
    heading("Report at minute " + oneDecimal(now));
    cout << "Treated: " << treated.count;
    cout << "   Still waiting or in treatment: " << patients.count - treated.count << "\n";
    if (treated.count > 0) showTreatedPatients(treated);
    showWorkload(now);
    showUtilization(now);
    dataLock.unlock();
    clearList(treated);
}
