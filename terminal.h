#pragma once
#include <iostream>
#include <string>

#ifdef _WIN32
  #include <windows.h>
#else
  #include <termios.h>
  #include <unistd.h>
#endif

using namespace std;

inline string readSecret(const string& prompt) {
    cout << prompt << flush;
    string s;
#ifdef _WIN32
    HANDLE h = GetStdHandle(STD_INPUT_HANDLE);
    DWORD mode; GetConsoleMode(h, &mode);
    SetConsoleMode(h, mode & ~ENABLE_ECHO_INPUT);
    getline(cin, s);
    SetConsoleMode(h, mode);
#else
    termios oldt{};
    bool tty = isatty(STDIN_FILENO) && tcgetattr(STDIN_FILENO, &oldt) == 0;
    if (tty) { termios t = oldt; t.c_lflag &= ~ECHO; tcsetattr(STDIN_FILENO, TCSANOW, &t); }
    getline(cin, s);
    if (tty) tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
#endif
    cout << "\n";
    return s;
}

inline string readLine(const string& prompt) {
    cout << prompt << flush;
    string s;
    getline(cin, s);
    return s;
}
