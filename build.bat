@echo off
set GCC="C:\Program Files (x86)\Dev-Cpp\MinGW64\bin\gcc.exe"
if not exist %GCC% set GCC=gcc

%GCC% -Wall -Wextra -std=c11 playlist.c main.c -o playlist_app.exe
if errorlevel 1 exit /b 1

%GCC% -Wall -Wextra -std=c11 playlist.c test_playlist.c -o test_playlist.exe
if errorlevel 1 exit /b 1

echo Build succeeded! Running automated tests...
test_playlist.exe
