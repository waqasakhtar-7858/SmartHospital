// Dynamic array ke functions, new aur delete ke sath
#include "patientlist.h"

// Patient ko array ke end mein dalta hai
void addToList(PatientList& list, Patient p) {
    // Agar jagah khatam ho to do guna bara array banao
    if (list.count == list.size) {
        int newSize = list.size * 2;
        if (newSize == 0) newSize = 10;
        Patient* bigger = new Patient[newSize];
        for (int i = 0; i < list.count; i++) {
            bigger[i] = list.data[i];
        }
        delete[] list.data;
        list.data = bigger;
        list.size = newSize;
    }
    list.data[list.count] = p;
    list.count++;
}

// Aik patient nikalta hai aur baqi sab ko aik qadam peeche lata hai
void removeFromList(PatientList& list, int index) {
    for (int i = index; i < list.count - 1; i++) {
        list.data[i] = list.data[i + 1];
    }
    list.count--;
}

// Poori list ki alag copy banata hai
void copyList(PatientList& from, PatientList& to) {
    clearList(to);
    for (int i = 0; i < from.count; i++) {
        addToList(to, from.data[i]);
    }
}

// Memory wapas karta hai aur list khali ho jati hai
void clearList(PatientList& list) {
    delete[] list.data;
    list.data = nullptr;
    list.count = 0;
    list.size = 0;
}
