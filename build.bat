@echo off
cd /d "%~dp0"
g++ -std=c++17 -static -pthread main.cpp common.cpp patientlist.cpp patients.cpp records.cpp mysemaphore.cpp doctors.cpp scheduling.cpp report.cpp race.cpp deadlock.cpp banker.cpp -o SmartHospital.exe
if errorlevel 1 (
    echo Build failed
    pause
    exit /b 1
)
echo Done. Now run SmartHospital.exe
pause
