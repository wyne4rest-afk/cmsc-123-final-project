#pragma once
#include <algorithm>
#include <fstream>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

#include "crypto_utils.h"
#include "sha256.h"

using namespace std;

struct Entry {
    string nonce;
    string cipherBlob;
};

class Vault {
public:
    explicit Vault(string path) : path_(move(path)) {}

    bool exists() const { return ifstream(path_).good(); }

    void create(const string& master) {
        salt_ = randomBytes(16);
        key_ = deriveKey(master, salt_);
        verifier_ = sha256::toBytes(sha256::hash("verify" + key_));
        save();
    }

    bool unlock(const string& master) {
        ifstream in(path_);
        string line;
        if (!getline(in, line)) return false;
        salt_ = fromHex(line);
        getline(in, line);
        verifier_ = fromHex(line);

        string key = deriveKey(master, salt_);
        if (sha256::toBytes(sha256::hash("verify" + key)) != verifier_) return false;
        key_ = key;

        entries_.clear();
        while (getline(in, line)) {
            istringstream ss(line);
            string site, nonce, blob;
            getline(ss, site, '\t');
            getline(ss, nonce, '\t');
            getline(ss, blob, '\t');
            if (!site.empty()) entries_[site] = {fromHex(nonce), fromHex(blob)};
        }
        return true;
    }

    void add(const string& site, const string& user, const string& pass) {
        Entry e;
        e.nonce = randomBytes(12);
        e.cipherBlob = streamXor(user + '\x1f' + pass, key_, e.nonce);
        entries_[site] = e;
        save();
    }

    bool get(const string& site, string& user, string& pass) const {
        auto it = entries_.find(site);
        if (it == entries_.end()) return false;
        string plain = streamXor(it->second.cipherBlob, key_, it->second.nonce);
        size_t sep = plain.find('\x1f');
        user = plain.substr(0, sep);
        pass = plain.substr(sep + 1);
        return true;
    }

    bool remove(const string& site) {
        bool ok = entries_.erase(site) > 0;
        if (ok) save();
        return ok;
    }

    vector<string> sites() const {
        vector<string> v;
        for (const auto& kv : entries_) v.push_back(kv.first);
        sort(v.begin(), v.end());
        return v;
    }

private:
    void save() const {
        ofstream out(path_, ios::trunc);
        out << toHex(salt_) << "\n" << toHex(verifier_) << "\n";
        for (const auto& [site, e] : entries_)
            out << site << "\t" << toHex(e.nonce) << "\t" << toHex(e.cipherBlob) << "\n";
    }

    string path_, salt_, verifier_, key_;
    unordered_map<string, Entry> entries_;
};
