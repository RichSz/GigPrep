@echo off
cmake -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build build
if errorlevel 1 (
    echo Build failed!
    pause
) else (
    echo Build succeeded! Run build\GigPrep.exe
    pause
)
