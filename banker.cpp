// Member 4: Banker's algorithm, yani deadlock se pehle hi bachna
#include "banker.h"
#include "deadlock.h"
#include <iomanip>

const int totalWards = 3;
int bankFree[totalTypes];
int bankHolds[totalWards][totalTypes];
int bankMax[totalWards][totalTypes];

// 3 wards ke paas mila kar 3 beds, 2 ventilators aur 3 monitors hain
void resetBanker() {
    int holds[totalWards][totalTypes] = {{1, 0, 1}, {1, 0, 1}, {0, 1, 0}};
    int maximum[totalWards][totalTypes] = {{2, 1, 2}, {1, 2, 2}, {2, 1, 1}};
    for (int r = 0; r < totalTypes; r++) {
        bankFree[r] = 1;
        for (int w = 0; w < totalWards; w++) {
            bankHolds[w][r] = holds[w][r];
            bankMax[w][r] = maximum[w][r];
        }
    }
}

// Need = Maximum - Holds. Agar sab wards khatam ho sakein to state safe hai
bool isSafe(int order[]) {
    int need[totalWards][totalTypes];
    for (int w = 0; w < totalWards; w++) {
        for (int r = 0; r < totalTypes; r++) {
            need[w][r] = bankMax[w][r] - bankHolds[w][r];
        }
    }
    return finishAll(totalWards, bankFree, bankHolds, need, order) == totalWards;
}

// Pehle units de kar dekhta hai. Safe na ho to wapas le leta hai
string askBanker(int ward, int request[]) {
    for (int r = 0; r < totalTypes; r++) {
        if (bankHolds[ward][r] + request[r] > bankMax[ward][r]) return "Refused, more than the ward's maximum";
    }
    if (!canGive(request, bankFree)) return "Must wait, not enough are free";
    for (int r = 0; r < totalTypes; r++) {
        bankFree[r] -= request[r];
        bankHolds[ward][r] += request[r];
    }
    int order[totalWards];
    if (isSafe(order)) return "Granted, the state stays safe";
    for (int r = 0; r < totalTypes; r++) {
        bankFree[r] += request[r];
        bankHolds[ward][r] -= request[r];
    }
    return "Refused, it would leave an unsafe state";
}

void tryRequest(int ward, int request[]) {
    cout << "\nWard " << ward << " asks for " << request[Bed] << " beds, " << request[Ventilator];
    cout << " ventilators, " << request[Monitor] << " monitors: " << askBanker(ward - 1, request) << "\n";
}

// Table print karta hai. Numbers ka order: bed, ventilator, monitor
void showBanker() {
    cout << "\nNumbers are in the order bed, ventilator, monitor\n";
    cout << left << setw(8) << "Ward" << setw(10) << "Holds" << setw(10) << "Maximum" << "Still needs\n";
    for (int w = 0; w < totalWards; w++) {
        string holds = "";
        string maximum = "";
        string need = "";
        for (int r = 0; r < totalTypes; r++) {
            holds += to_string(bankHolds[w][r]) + " ";
            maximum += to_string(bankMax[w][r]) + " ";
            need += to_string(bankMax[w][r] - bankHolds[w][r]) + " ";
        }
        cout << setw(8) << w + 1 << setw(10) << holds << setw(10) << maximum << need << "\n";
    }
    cout << "Free: " << bankFree[Bed] << " beds, " << bankFree[Ventilator] << " ventilators, ";
    cout << bankFree[Monitor] << " monitors\n";
    int order[totalWards];
    if (isSafe(order)) {
        cout << "State is safe, wards can finish in the order";
        for (int w = 0; w < totalWards; w++) cout << " " << order[w] + 1;
        cout << "\n";
    } else {
        cout << "State is unsafe\n";
    }
}

// Do tayyar misalein: pehli refuse hoti hai, doosri grant
void bankerDemo() {
    heading("Avoidance: Banker's algorithm");
    resetBanker();
    showBanker();
    int request[totalTypes] = {0, 1, 0};
    tryRequest(2, request);
    tryRequest(1, request);
    showBanker();
}

// User khud request de kar dekh sakta hai
void bankerMenu() {
    heading("Banker's algorithm");
    resetBanker();
    showBanker();
    while (true) {
        int ward = readInt("\nWhich ward makes a request? (1-3, 0 to go back): ", 0, totalWards);
        if (ward == 0) return;
        int request[totalTypes];
        for (int r = 0; r < totalTypes; r++) {
            request[r] = readInt("  " + resourceName(r) + "s wanted: ", 0, 9);
        }
        tryRequest(ward, request);
        showBanker();
    }
}
