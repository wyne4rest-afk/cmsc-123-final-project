// vault.h - Vault class: hash-table storage, master-password check, encrypted entries
#pragma once
#include <algorithm>
#include <fstream>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

#include "crypto_utils.h"
#include "sha256.h"

struct Entry {
    std::string nonce;       // random per entry
    std::string cipherBlob;  // encrypt(username \x1f password)
};

class Vault {
public:
    explicit Vault(std::string path) : path_(std::move(path)) {}

    bool exists() const { return std::ifstream(path_).good(); }

    void create(const std::string& master) {
        salt_ = randomBytes(16);
        key_ = deriveKey(master, salt_);
        verifier_ = sha256::toBytes(sha256::hash("verify" + key_));
        save();
    }

    bool unlock(const std::string& master) {
        std::ifstream in(path_);
        std::string line;
        if (!std::getline(in, line)) return false;
        salt_ = fromHex(line);
        std::getline(in, line);
        verifier_ = fromHex(line);

        std::string key = deriveKey(master, salt_);
        if (sha256::toBytes(sha256::hash("verify" + key)) != verifier_) return false;
        key_ = key;

        entries_.clear();
        while (std::getline(in, line)) {
            std::istringstream ss(line);
            std::string site, nonce, blob;
            std::getline(ss, site, '\t');
            std::getline(ss, nonce, '\t');
            std::getline(ss, blob, '\t');
            if (!site.empty()) entries_[site] = {fromHex(nonce), fromHex(blob)};
        }
        return true;
    }

    void add(const std::string& site, const std::string& user, const std::string& pass) {
        Entry e;
        e.nonce = randomBytes(12);
        e.cipherBlob = streamXor(user + '\x1f' + pass, key_, e.nonce);
        entries_[site] = e;  // O(1) average insert / overwrite
        save();
    }

    bool get(const std::string& site, std::string& user, std::string& pass) const {
        auto it = entries_.find(site);  // O(1) average lookup
        if (it == entries_.end()) return false;
        std::string plain = streamXor(it->second.cipherBlob, key_, it->second.nonce);
        size_t sep = plain.find('\x1f');
        user = plain.substr(0, sep);
        pass = plain.substr(sep + 1);
        return true;
    }

    bool remove(const std::string& site) {
        bool ok = entries_.erase(site) > 0;
        if (ok) save();
        return ok;
    }

    std::vector<std::string> sites() const {
        std::vector<std::string> v;
        for (const auto& kv : entries_) v.push_back(kv.first);
        std::sort(v.begin(), v.end());
        return v;
    }

private:
    void save() const {
        std::ofstream out(path_, std::ios::trunc);
        out << toHex(salt_) << "\n" << toHex(verifier_) << "\n";
        for (const auto& [site, e] : entries_)
            out << site << "\t" << toHex(e.nonce) << "\t" << toHex(e.cipherBlob) << "\n";
    }

    std::string path_, salt_, verifier_, key_;
    std::unordered_map<std::string, Entry> entries_;
};
