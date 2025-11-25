@echo off
echo Compiling scheduler tests...
gcc -o test_scheduler.exe scheduler.c test_scheduler_properties.c -I.
if %errorlevel% neq 0 (
    echo Compilation failed!
    exit /b 1
)

echo Running tests...
test_scheduler.exe