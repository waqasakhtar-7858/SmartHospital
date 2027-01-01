// Member 1: patients ka record file mein save aur load karna
#include "records.h"
#include "patients.h"
#include "doctors.h"
#include <fstream>
#include <iomanip>
#include <cstdio>

string recordsFile = "hospital_records.csv";

// File ki pehli line, yani columns ke naam
const int totalColumns = 20;
const string fileHeader = "id,name,age,severity,status,arrival,treatment_minutes,"
                          "needs_bed,needs_ventilator,needs_monitor,order,doctor,start,finish,"
                          "bed,bed_from,ventilator,ventilator_from,monitor,monitor_from";

// Ye nishan Excel ko batata hai ke file UTF-8 mein hai
const string excelMark = "\xEF\xBB\xBF";

// Agar naam mein comma ho to naam ko quotes mein likhte hain
string addQuotes(string text) {
    if (text.find(',') == string::npos && text.find('"') == string::npos) return text;
    string result = "\"";
    for (char c : text) {
        if (c == '"') result += '"';
        result += c;
    }
    return result + "\"";
}

// Aik patient ko file ki aik line mein likhta hai
void writePatient(ofstream& file, Patient p) {
    bool treated = (p.state == Terminated);
    string status = "Waiting";
    if (treated) status = "Treated";
    if (p.state == New) status = "Expected";

    if (p.state != New) file << p.id;
    file << "," << addQuotes(p.name) << "," << p.age << "," << severityName(p.severity) << "," << status;
    file << "," << p.arrival << "," << p.treatment;
    for (int r = 0; r < totalTypes; r++) {
        file << "," << p.needs[r];
    }
    if (treated) file << "," << p.order << "," << p.doctor + 1 << "," << p.start << "," << p.finish;
    else file << ",,,,";
    for (int r = 0; r < totalTypes; r++) {
        if (treated && p.needs[r] == 1) file << "," << p.unit[r] + 1 << "," << p.heldFrom[r];
        else file << ",,";
    }
    file << "\n";
}

// Pehle nayi file likhta hai, phir purani ki jagah rakhta hai
bool saveRecords() {
    string newFile = recordsFile + ".tmp";
    ofstream file(newFile);
    file << fixed << setprecision(3);
    file << excelMark << fileHeader << "\n";
    dataLock.lock();
    for (int i = 0; i < patients.count; i++) writePatient(file, patients.data[i]);
    for (int i = 0; i < expected.count; i++) writePatient(file, expected.data[i]);
    dataLock.unlock();
    file.close();
    if (!file) {
        cout << "\nNot saved. Could not write " << newFile << "\n";
        return false;
    }
    remove(recordsFile.c_str());
    if (rename(newFile.c_str(), recordsFile.c_str()) != 0) {
        cout << "\nNot saved. If " << recordsFile << " is open in Excel, close it there.\n";
        return false;
    }
    return true;
}

// Aik line ko comma par kaat kar cells banata hai
// Agar quote band na ho to false deta hai
bool splitLine(string line, string cells[]) {
    int c = 0;
    bool inQuotes = false;
    for (int i = 0; i < totalColumns; i++) cells[i] = "";
    for (int i = 0; i < (int)line.length(); i++) {
        if (line[i] == '"' && inQuotes && i + 1 < (int)line.length() && line[i + 1] == '"') {
            cells[c] += '"';
            i++;
        } else if (line[i] == '"') {
            inQuotes = !inQuotes;
        } else if (line[i] == ',' && !inQuotes) {
            c++;
            if (c == totalColumns) return true;
        } else if (line[i] != '\r') {
            cells[c] += line[i];
        }
    }
    return !inQuotes;
}

// Text ko number banata hai. Ghalat ho to ok false ho jata hai
double toNumber(string text, bool& ok) {
    int dots = 0;
    int digits = 0;
    for (char c : text) {
        if (c == '.') dots++;
        else if (c >= '0' && c <= '9') digits++;
        else ok = false;
    }
    if (digits == 0 || dots > 1 || text.length() > 12) ok = false;
    if (!ok) return 0;
    return stod(text);
}

// Ye sirf poora number leta hai, point wala nahi
int toWhole(string text, bool& ok) {
    if (text.find('.') != string::npos || text.length() > 9) ok = false;
    return (int)toNumber(text, ok);
}

// Cells se patient banata hai. Kuch ghalat ho to false deta hai
bool readPatient(string cells[], Patient& p) {
    bool ok = true;
    p.name = cells[1];
    p.age = toWhole(cells[2], ok);
    p.severity = 0;
    for (int s = 1; s <= 4; s++) {
        if (cells[3] == severityName(s)) p.severity = s;
    }
    string status = cells[4];
    p.arrival = toNumber(cells[5], ok);
    p.treatment = toWhole(cells[6], ok);
    for (int r = 0; r < totalTypes; r++) {
        p.needs[r] = toWhole(cells[7 + r], ok);
        if (p.needs[r] > 1 || p.needs[r] > totalUnits[r]) ok = false;
    }
    if (p.name == "" || p.severity == 0 || p.treatment < 1) ok = false;
    if (status == "Expected") return ok;

    p.id = toWhole(cells[0], ok);
    if (p.id < 1 || findPatient(p.id) != -1) ok = false;
    p.state = Ready;
    if (status == "Waiting") return ok;
    if (status != "Treated") return false;

    // Jis ka ilaj ho chuka hai us ke times bhi parho
    p.state = Terminated;
    p.order = toWhole(cells[10], ok);
    p.doctor = toWhole(cells[11], ok) - 1;
    p.start = toNumber(cells[12], ok);
    p.finish = toNumber(cells[13], ok);
    if (p.doctor < 0 || p.doctor >= totalDoctors) ok = false;
    if (p.start < p.arrival || p.finish < p.start) ok = false;
    for (int r = 0; r < totalTypes; r++) {
        if (p.needs[r] == 0) continue;
        p.unit[r] = toWhole(cells[14 + 2 * r], ok) - 1;
        p.heldFrom[r] = toNumber(cells[15 + 2 * r], ok);
        if (p.unit[r] < 0 || p.unit[r] >= totalUnits[r]) ok = false;
        if (p.heldFrom[r] < p.arrival || p.heldFrom[r] > p.start) ok = false;
    }
    return ok;
}

// File se aaye patient ko sahi list mein wapas rakhta hai
void restorePatient(Patient p) {
    if (p.state == New) {
        addToList(expected, p);
        return;
    }
    // List ko id ke order mein rakho
    addToList(patients, p);
    for (int i = patients.count - 1; i > 0 && patients.data[i - 1].id > patients.data[i].id; i--) {
        swap(patients.data[i - 1], patients.data[i]);
    }
    if (p.arrival > savedMinutes) savedMinutes = p.arrival;
    if (p.state == Ready) {
        addToList(readyQueue, p);
        return;
    }
    if (p.finish > savedMinutes) savedMinutes = p.finish;
    if (p.order > startedCount) startedCount = p.order;
    doctors[p.doctor].treated++;
    doctors[p.doctor].busyMinutes += p.finish - p.start;
    for (int r = 0; r < totalTypes; r++) {
        if (p.needs[r] == 1) resourceBusy[r] += p.finish - p.heldFrom[r];
    }
}

// File parhta hai. Ghalti ho to message deta hai, warna khali string
string readFile() {
    ifstream file(recordsFile);
    if (!file) return "";
    string line;
    getline(file, line);
    if (line.substr(0, 3) == excelMark) line = line.substr(3);
    if (!line.empty() && line.back() == '\r') line.pop_back();
    if (line != fileHeader) return "This is not a patient records file.";

    string* cells = new string[totalColumns];
    string error = "";
    int lineNumber = 1;
    while (error == "" && getline(file, line)) {
        lineNumber++;
        if (line == "" || line == "\r") continue;
        Patient p;
        if (splitLine(line, cells) && readPatient(cells, p)) restorePatient(p);
        else error = "Line " + to_string(lineNumber) + " is wrong.";
    }
    delete[] cells;
    return error;
}

// Program shuru hone par purana record load karta hai
void loadRecords() {
    string error = readFile();
    if (error == "") {
        int total = patients.count + expected.count;
        if (total > 0) {
            addEvent("Loaded " + to_string(total) + " saved records");
            cout << "Loaded " << total << " patients from " << recordsFile << ".\n";
        }
        return;
    }
    // Kharab file ko delete nahi karte, sirf naam badalte hain
    clearHospital();
    int number = 1;
    while (ifstream(recordsFile + ".unreadable" + to_string(number))) {
        number++;
    }
    string newName = recordsFile + ".unreadable" + to_string(number);
    rename(recordsFile.c_str(), newName.c_str());
    cout << "The saved records could not be used. " << error << "\n";
    cout << "They are kept as " << newName << ", and you are starting with no patients.\n";
}
