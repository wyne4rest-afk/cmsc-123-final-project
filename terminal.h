// terminal.h - console input helpers (hidden password input)
#pragma once
#include <iostream>
#include <string>

#ifdef _WIN32
  #include <windows.h>
#else
  #include <termios.h>
  #include <unistd.h>
#endif

inline std::string readSecret(const std::string& prompt) {
    std::cout << prompt << std::flush;
    std::string s;
#ifdef _WIN32
    HANDLE h = GetStdHandle(STD_INPUT_HANDLE);
    DWORD mode; GetConsoleMode(h, &mode);
    SetConsoleMode(h, mode & ~ENABLE_ECHO_INPUT);
    std::getline(std::cin, s);
    SetConsoleMode(h, mode);
#else
    termios oldt{};
    bool tty = isatty(STDIN_FILENO) && tcgetattr(STDIN_FILENO, &oldt) == 0;
    if (tty) { termios t = oldt; t.c_lflag &= ~ECHO; tcsetattr(STDIN_FILENO, TCSANOW, &t); }
    std::getline(std::cin, s);
    if (tty) tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
#endif
    std::cout << "\n";
    return s;
}

inline std::string readLine(const std::string& prompt) {
    std::cout << prompt << std::flush;
    std::string s;
    std::getline(std::cin, s);
    return s;
}
