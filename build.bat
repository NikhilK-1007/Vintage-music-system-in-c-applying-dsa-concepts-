@echo off
set GCC="C:\Program Files (x86)\Dev-Cpp\MinGW64\bin\gcc.exe"
if not exist %GCC% set GCC=gcc

%GCC% -Wall -Wextra -std=c11 main.c -o playlist_app.exe
if errorlevel 1 exit /b 1

%GCC% -Wall -Wextra -std=c11 test_playlist.c -o test_playlist.exe
if errorlevel 1 exit /b 1

%GCC% -Wall -Wextra -std=c11 music_playlist_gui.c -o music_playlist_gui.exe -lole32 -lstrmiids -luuid -lcomdlg32 -mwindows
if errorlevel 1 exit /b 1

echo Build succeeded! Running automated tests...
test_playlist.exe
