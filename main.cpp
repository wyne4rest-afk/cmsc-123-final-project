// main.cpp - entry point: unlock flow + menu loop
// Build: g++ -std=c++17 -O2 main.cpp -o passman
#include <algorithm>
#include <iostream>
#include <string>

#include "crypto_utils.h"
#include "terminal.h"
#include "ui.h"
#include "vault.h"

int main() {
    Vault vault("vault.dat");

    if (!vault.exists()) {
        std::cout << "No vault found. Creating a new one.\n";
        std::string m1 = readSecret("Choose master password: ");
        std::string m2 = readSecret("Confirm master password: ");
        if (m1.empty() || m1 != m2) { std::cout << "Passwords empty or do not match.\n"; return 1; }
        vault.create(m1);
        vault.unlock(m1);
    } else if (!vault.unlock(readSecret("Master password: "))) {
        std::cout << "Wrong master password.\n";
        return 1;
    }

    while (true) {
        printMenu();
        std::string choice = readLine("> ");
        if (choice == "1") {
            std::string site = readLine("Site: ");
            std::string user = readLine("Username: ");
            std::string pass = readSecret("Password (blank = generate 16 chars): ");
            if (pass.empty()) { pass = generatePassword(16); std::cout << "Generated: " << pass << "\n"; }
            vault.add(site, user, pass);
            std::cout << "Saved.\n";
        } else if (choice == "2") {
            std::string site = readLine("Site: "), user, pass;
            if (vault.get(site, user, pass)) std::cout << "Username: " << user << "\nPassword: " << pass << "\n";
            else std::cout << "Not found.\n";
        } else if (choice == "3") {
            auto s = vault.sites();
            if (s.empty()) std::cout << "(empty)\n";
            for (size_t i = 0; i < s.size(); ++i) std::cout << " " << i + 1 << ". " << s[i] << "\n";
        } else if (choice == "4") {
            std::cout << (vault.remove(readLine("Site: ")) ? "Deleted.\n" : "Not found.\n");
        } else if (choice == "5") {
            int n = 16;
            try { n = std::stoi(readLine("Length: ")); } catch (...) {}
            std::cout << generatePassword(std::clamp(n, 8, 64)) << "\n";
        } else if (choice == "0") {
            break;
        }
    }
    return 0;
}
