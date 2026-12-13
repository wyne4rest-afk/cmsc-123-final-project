// crypto_utils.h - hex encoding, randomness, key derivation, toy cipher, password generator
#pragma once
#include <iomanip>
#include <random>
#include <sstream>
#include <string>

#include "sha256.h"

inline std::string toHex(const std::string& s) {
    std::ostringstream o;
    for (unsigned char c : s) o << std::hex << std::setw(2) << std::setfill('0') << int(c);
    return o.str();
}

inline std::string fromHex(const std::string& h) {
    std::string out;
    for (size_t i = 0; i + 1 < h.size(); i += 2)
        out.push_back(static_cast<char>(std::stoi(h.substr(i, 2), nullptr, 16)));
    return out;
}

inline std::string randomBytes(size_t n) {
    std::random_device rd;
    std::string s;
    for (size_t i = 0; i < n; ++i) s.push_back(static_cast<char>(rd() & 0xff));
    return s;
}

// Key stretching: repeated hashing slows down brute-force guessing.
inline std::string deriveKey(const std::string& password, const std::string& salt, int rounds = 100000) {
    std::string k = sha256::toBytes(sha256::hash(salt + password));
    for (int i = 0; i < rounds; ++i) k = sha256::toBytes(sha256::hash(k + salt + password));
    return k;
}

// Toy stream cipher: keystream = SHA256(key || nonce || counter), XORed with data.
inline std::string streamXor(const std::string& data, const std::string& key, const std::string& nonce) {
    std::string out = data;
    for (size_t block = 0; block * 32 < data.size(); ++block) {
        std::string ks = sha256::toBytes(sha256::hash(key + nonce + std::to_string(block)));
        for (size_t i = 0; i < 32 && block * 32 + i < data.size(); ++i) out[block * 32 + i] ^= ks[i];
    }
    return out;
}

inline std::string generatePassword(int length) {
    static const std::string chars =
        "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789!@#$%^&*-_=+";
    std::random_device rd;
    std::uniform_int_distribution<size_t> dist(0, chars.size() - 1);
    std::string p;
    for (int i = 0; i < length; ++i) p.push_back(chars[dist(rd)]);
    return p;
}
