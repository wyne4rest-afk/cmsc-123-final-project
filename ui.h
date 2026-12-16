#pragma once
#include <iostream>

using namespace std;

inline void printMenu() {
    cout << "\n+--------------------------------+\n"
                 "|        PASSWORD MANAGER        |\n"
                 "+--------------------------------+\n"
                 "| 1) Add / update entry          |\n"
                 "| 2) View entry                  |\n"
                 "| 3) List sites                  |\n"
                 "| 4) Delete entry                |\n"
                 "| 5) Generate password           |\n"
                 "| 0) Lock & quit                 |\n"
                 "+--------------------------------+\n";
}
