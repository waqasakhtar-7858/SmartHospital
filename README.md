# Smart Hospital Queue & Resource Management

Operating Systems project, 5th semester. A C++ console program that shows OS concepts through a hospital: patients are processes, doctors are threads, and beds, ventilators and monitors are resources.

## Team

| Member | Part | Files |
|---|---|---|
| 1. Waqas | Patients, queue, saved records | common, patientlist, patients, records |
| 2. Asjad | Doctor threads, semaphore | mysemaphore, doctors |
| 3. Mujtaba | FCFS and Priority scheduling, report, menu | scheduling, report, main |
| 4. Kashif | Race condition, deadlock, Banker's algorithm | race, deadlock, banker |

## How to run

All four parts must be merged first, because the files use each other.

- **CLion:** open the folder and press Run.
- **Windows without CLion:** double-click `build.bat`, then run `SmartHospital.exe`. This needs MinGW g++.
- **All features at once:** `SmartHospital.exe --demo`
