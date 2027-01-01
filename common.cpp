// Chote helper functions jo har file use karti hai
#include "common.h"

bool inputEnded = false;

// User se aik line leta hai aur faltu spaces hata deta hai
string readLine(string message) {
    cout << message << flush;
    string line;
    if (!getline(cin, line)) {
        inputEnded = true;
        return "";
    }
    while (!line.empty() && (line.back() == ' ' || line.back() == '\r' || line.back() == '\t')) {
        line.pop_back();
    }
    while (!line.empty() && (line[0] == ' ' || line[0] == '\t')) {
        line.erase(0, 1);
    }
    return line;
}

// Tab tak poochta hai jab tak sahi number na mil jaye
int readInt(string message, int low, int high) {
    while (!inputEnded) {
        string text = readLine(message);
        bool valid = text.length() >= 1 && text.length() <= 6;
        for (char c : text) {
            if (c < '0' || c > '9') valid = false;
        }
        if (valid) {
            int value = stoi(text);
            if (value >= low && value <= high) return value;
        }
        if (!inputEnded) {
            cout << "  Please enter a number from " << low << " to " << high << ".\n";
        }
    }
    return low;
}

// Sirf y ya n qabool karta hai
bool readYesNo(string message) {
    while (!inputEnded) {
        string text = readLine(message + " (y/n): ");
        if (text == "y" || text == "Y") return true;
        if (text == "n" || text == "N") return false;
    }
    return false;
}

// Heading aur us ke neeche line print karta hai
void heading(string text) {
    cout << "\n" << text << "\n" << string(text.length(), '-') << "\n";
}

// Number ko point ke baad aik digit tak dikhata hai, jaise 12.3
string oneDecimal(double value) {
    string text = to_string(value + 0.05);
    return text.substr(0, text.find('.') + 2);
}

// Har lafz ka pehla letter bara aur baqi chote. "ali KHAN" ban jata hai "Ali Khan"
string formatName(string name) {
    bool firstLetter = true;
    for (int i = 0; i < (int)name.length(); i++) {
        if (name[i] >= 'A' && name[i] <= 'Z') name[i] = name[i] + 32;
        if (firstLetter && name[i] >= 'a' && name[i] <= 'z') name[i] = name[i] - 32;
        firstLetter = (name[i] == ' ');
    }
    return name;
}

// Lamba naam table mein fit karne ke liye chota karta hai
string shortName(string name) {
    if (name.length() <= 14) return name;
    return name.substr(0, 13) + ".";
}

// Id 1 ko P001 banata hai
string patientLabel(int id) {
    string digits = to_string(id);
    while (digits.length() < 3) {
        digits = "0" + digits;
    }
    return "P" + digits;
}

string severityName(int severity) {
    if (severity == 1) return "Critical";
    if (severity == 2) return "Urgent";
    if (severity == 3) return "Moderate";
    return "Routine";
}

string stateName(int state) {
    if (state == New) return "New";
    if (state == Ready) return "Ready";
    if (state == Waiting) return "Waiting resource";
    if (state == Running) return "In treatment";
    return "Treated";
}

string policyName(int policy) {
    if (policy == Fcfs) return "FCFS";
    return "Priority";
}

string resourceName(int type) {
    if (type == Bed) return "Bed";
    if (type == Ventilator) return "Ventilator";
    return "Monitor";
}

// Patient ki zarooratein aik line mein, jaise Bed+Monitor
string needsText(Patient p) {
    string text = "";
    for (int r = 0; r < totalTypes; r++) {
        if (p.needs[r] == 1) {
            if (text != "") text += "+";
            text += resourceName(r);
        }
    }
    if (text == "") return "none";
    return text;
}
