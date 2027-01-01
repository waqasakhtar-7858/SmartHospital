// Member 3: FCFS aur Priority scheduling
#include "scheduling.h"
#include "patients.h"
#include "doctors.h"
#include <iomanip>

// FCFS mein sab ka rank 0 hai, is liye sirf arrival time dekha jata hai
int getRank(Patient p, int policy) {
    if (policy == Priority) return p.severity;
    return 0;
}

// Chota rank pehle, phir jo pehle aaya, phir choti id
bool goesBefore(Patient a, Patient b) {
    if (a.rank != b.rank) return a.rank < b.rank;
    if (a.arrival != b.arrival) return a.arrival < b.arrival;
    return a.id < b.id;
}

// Bubble sort
void sortByRank(PatientList& list) {
    for (int i = 0; i < list.count - 1; i++) {
        for (int j = 0; j < list.count - 1 - i; j++) {
            if (goesBefore(list.data[j + 1], list.data[j])) swap(list.data[j], list.data[j + 1]);
        }
    }
}

// Free jagah dhoond kar busy karta hai. Koi free na ho to -1
int takeFree(bool busy[], int total) {
    for (int i = 0; i < total; i++) {
        if (!busy[i]) {
            busy[i] = true;
            return i;
        }
    }
    return -1;
}

// Kya patient ko is type se pehle wala koi resource abhi nahi mila?
bool isMissing(Patient p, int type) {
    for (int r = 0; r < type; r++) {
        if (p.needs[r] == 1 && p.unit[r] == -1) return true;
    }
    return false;
}

// Agla waqia kab hoga: koi naya patient aaye ya kisi ka ilaj khatam ho
double nextEventTime(PatientList& list) {
    double next = -1;
    for (int i = 0; i < list.count; i++) {
        double time = -1;
        if (list.data[i].state == New) time = list.data[i].arrival;
        if (list.data[i].state == Running) time = list.data[i].finish;
        if (time >= 0 && (next < 0 || time < next)) next = time;
    }
    return next;
}

// Sirf hisab se schedule banata hai, koi thread use nahi hota
void simulate(PatientList& input, int policy, Schedule& result) {
    bool doctorBusy[totalDoctors] = {};
    bool unitBusy[totalTypes][maxUnits] = {};
    PatientList list;
    copyList(input, list);
    int n = list.count;
    for (int i = 0; i < n; i++) {
        Patient& p = list.data[i];
        if (p.id == 0) p.id = i + 1;
        p.state = New;
        p.rank = getRank(p, policy);
        for (int r = 0; r < totalTypes; r++) p.unit[r] = -1;
    }
    sortByRank(list);

    int finished = 0;
    while (finished < n) {
        double now = nextEventTime(list);
        result.lastFinish = now;

        // Step 1: naye patients aate hain aur theek hone wale jate hain
        for (int i = 0; i < n; i++) {
            Patient& p = list.data[i];
            if (p.state == New && p.arrival <= now) {
                p.state = Ready;
            } else if (p.state == Running && p.finish <= now) {
                p.state = Terminated;
                finished++;
                doctorBusy[p.doctor] = false;
                for (int r = 0; r < totalTypes; r++) {
                    if (p.needs[r] == 1) unitBusy[r][p.unit[r]] = false;
                }
            }
        }

        // Step 2: free doctors patients lete hain
        for (int i = 0; i < n; i++) {
            Patient& p = list.data[i];
            if (p.state != Ready) continue;
            int d = takeFree(doctorBusy, totalDoctors);
            if (d == -1) break;
            p.doctor = d;
            p.state = Waiting;
        }

        // Step 3: pehle beds do, phir ventilators, phir monitors
        for (int r = 0; r < totalTypes; r++) {
            for (int i = 0; i < n; i++) {
                Patient& p = list.data[i];
                if (p.state != Waiting || p.needs[r] == 0 || p.unit[r] != -1) continue;
                if (isMissing(p, r)) continue;
                p.unit[r] = takeFree(unitBusy[r], totalUnits[r]);
                if (p.unit[r] == -1) break;
                p.heldFrom[r] = now;
            }
        }

        // Step 4: jis ke paas sab kuch hai us ka ilaj shuru
        for (int i = 0; i < n; i++) {
            Patient& p = list.data[i];
            if (p.state != Waiting || isMissing(p, totalTypes)) continue;
            p.state = Running;
            p.start = now;
            p.finish = now + p.treatment;
            for (int r = 0; r < totalTypes; r++) {
                if (p.needs[r] == 1) result.busy[r] += p.finish - p.heldFrom[r];
            }
            result.averageWaiting += (p.start - p.arrival) / n;
            result.averageTurnaround += (p.finish - p.arrival) / n;
            addToList(result.list, p);
        }
    }
    clearList(list);
}

// Aik severity ka average waiting time. Koi patient na ho to -1
double averageWaitingOf(PatientList& list, int severity) {
    double total = 0;
    int count = 0;
    for (int i = 0; i < list.count; i++) {
        if (list.data[i].severity == severity) {
            total += list.data[i].start - list.data[i].arrival;
            count++;
        }
    }
    if (count == 0) return -1;
    return total / count;
}

// Gantt chart: har doctor ki aik line
void showGanttChart(Schedule& s, string title) {
    heading(title + " schedule");
    cout << "Treatment order:";
    for (int i = 0; i < s.list.count; i++) {
        cout << " " << patientLabel(s.list.data[i].id);
    }
    cout << "\n\n";

    const int width = 60;
    double scale = s.lastFinish / width;
    if (scale < 1) scale = 1;
    for (int d = 0; d < totalDoctors; d++) {
        string row(width + 1, '.');
        for (int i = 0; i < s.list.count; i++) {
            Patient p = s.list.data[i];
            if (p.doctor != d) continue;
            int from = p.start / scale;
            int to = p.finish / scale;
            if (to <= from) to = from + 1;
            string number = to_string(p.id);
            for (int x = from; x < to && x <= width; x++) {
                if (x - from < (int)number.length()) row[x] = number[x - from];
                else row[x] = '=';
            }
        }
        cout << "  " << left << setw(13) << doctors[d].name << "|" << row << "|\n";
    }
    cout << "  1 character = " << scale << " min, '.' = not treating\n";
}

void showRow(string name, double a, double b, string unit) {
    cout << left << setw(28) << name << right << setw(10) << oneDecimal(a) + unit;
    cout << setw(10) << oneDecimal(b) + unit << "\n";
}

// Aik hi patients par dono algorithms chala kar muqabla karta hai
void compareSchedulers() {
    PatientList list;
    dataLock.lock();
    copyList(patients, list);
    dataLock.unlock();
    if (list.count == 0) {
        getSamplePatients(list);
        cout << "\nComparing on the built-in sample patients (" << list.count << ").\n";
    } else {
        cout << "\nComparing on the patients registered so far (" << list.count << ").\n";
    }
    Schedule fcfs;
    Schedule priority;
    simulate(list, Fcfs, fcfs);
    simulate(list, Priority, priority);
    showGanttChart(fcfs, "FCFS");
    showGanttChart(priority, "Priority");

    heading("Comparison (minutes)");
    cout << setw(28) << "" << right << setw(10) << "FCFS" << setw(10) << "Priority" << "\n";
    showRow("Average waiting time", fcfs.averageWaiting, priority.averageWaiting, "");
    for (int s = 1; s <= 4; s++) {
        double a = averageWaitingOf(fcfs.list, s);
        double b = averageWaitingOf(priority.list, s);
        if (a >= 0) showRow("  " + severityName(s) + " patients", a, b, "");
    }
    showRow("Average turnaround time", fcfs.averageTurnaround, priority.averageTurnaround, "");
    showRow("Last patient finished at", fcfs.lastFinish, priority.lastFinish, "");
    for (int r = 0; r < totalTypes; r++) {
        double a = 100 * fcfs.busy[r] / (totalUnits[r] * fcfs.lastFinish);
        double b = 100 * priority.busy[r] / (totalUnits[r] * priority.lastFinish);
        showRow(resourceName(r) + " utilization", a, b, "%");
    }
    clearList(list);
    clearList(fcfs.list);
    clearList(priority.list);
}
