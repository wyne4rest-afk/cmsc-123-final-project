#include <algorithm>
#include <iostream>
#include <string>

#include "crypto_utils.h"
#include "terminal.h"
#include "ui.h"
#include "vault.h"

using namespace std;

int main() {
    Vault vault("vault.dat");

    if (!vault.exists()) {
        cout << "No vault found. Creating a new one.\n";
        string m1 = readSecret("Choose master password: ");
        string m2 = readSecret("Confirm master password: ");
        if (m1.empty() || m1 != m2) { cout << "Passwords empty or do not match.\n"; return 1; }
        vault.create(m1);
        vault.unlock(m1);
    } else if (!vault.unlock(readSecret("Master password: "))) {
        cout << "Wrong master password.\n";
        return 1;
    }

    while (true) {
        printMenu();
        string choice = readLine("> ");
        if (choice == "1") {
            string site = readLine("Site: ");
            string user = readLine("Username: ");
            string pass = readSecret("Password (blank = generate 16 chars): ");
            if (pass.empty()) { pass = generatePassword(16); cout << "Generated: " << pass << "\n"; }
            vault.add(site, user, pass);
            cout << "Saved.\n";
        } else if (choice == "2") {
            string site = readLine("Site: "), user, pass;
            if (vault.get(site, user, pass)) cout << "Username: " << user << "\nPassword: " << pass << "\n";
            else cout << "Not found.\n";
        } else if (choice == "3") {
            auto s = vault.sites();
            if (s.empty()) cout << "(empty)\n";
            for (size_t i = 0; i < s.size(); ++i) cout << " " << i + 1 << ". " << s[i] << "\n";
        } else if (choice == "4") {
            cout << (vault.remove(readLine("Site: ")) ? "Deleted.\n" : "Not found.\n");
        } else if (choice == "5") {
            int n = 16;
            try { n = stoi(readLine("Length: ")); } catch (...) {}
            cout << generatePassword(clamp(n, 8, 64)) << "\n";
        } else if (choice == "0") {
            break;
        }
    }
    return 0;
}
