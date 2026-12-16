#pragma once
#include <iomanip>
#include <random>
#include <sstream>
#include <string>

#include "sha256.h"

using namespace std;

inline string toHex(const string& s) {
    ostringstream o;
    for (unsigned char c : s) o << hex << setw(2) << setfill('0') << int(c);
    return o.str();
}

inline string fromHex(const string& h) {
    string out;
    for (size_t i = 0; i + 1 < h.size(); i += 2)
        out.push_back(static_cast<char>(stoi(h.substr(i, 2), nullptr, 16)));
    return out;
}

inline string randomBytes(size_t n) {
    random_device rd;
    string s;
    for (size_t i = 0; i < n; ++i) s.push_back(static_cast<char>(rd() & 0xff));
    return s;
}

inline string deriveKey(const string& password, const string& salt, int rounds = 100000) {
    string k = sha256::toBytes(sha256::hash(salt + password));
    for (int i = 0; i < rounds; ++i) k = sha256::toBytes(sha256::hash(k + salt + password));
    return k;
}

inline string streamXor(const string& data, const string& key, const string& nonce) {
    string out = data;
    for (size_t block = 0; block * 32 < data.size(); ++block) {
        string ks = sha256::toBytes(sha256::hash(key + nonce + to_string(block)));
        for (size_t i = 0; i < 32 && block * 32 + i < data.size(); ++i) out[block * 32 + i] ^= ks[i];
    }
    return out;
}

inline string generatePassword(int length) {
    static const string chars =
        "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789!@#$%^&*-_=+";
    random_device rd;
    uniform_int_distribution<size_t> dist(0, chars.size() - 1);
    string p;
    for (int i = 0; i < length; ++i) p.push_back(chars[dist(rd)]);
    return p;
}
