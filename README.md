<div align="center">

# 🔐 Password Manager

**A C++ command-line password vault with a hand-written SHA-256**

![C++](https://img.shields.io/badge/C%2B%2B-17-blue?logo=cplusplus)
![Platform](https://img.shields.io/badge/platform-Windows%20%7C%20Linux%20%7C%20macOS-lightgrey)
![Status](https://img.shields.io/badge/status-in%20progress-yellow)

*Code explanation and walkthrough*

</div>

---

## 📑 Table of Contents

1. [Overview](#-overview)
2. [Project Structure](#-project-structure)
3. [Header Order](#-header-order)
4. [How to Build and Run](#-how-to-build-and-run)
5. [Code Walkthrough](#-code-walkthrough)
   - [sha256.h](#1-sha256h)
   - [crypto_utils.h](#2-crypto_utilsh)
   - [terminal.h](#3-terminalh)
   - [vault.h](#4-vaulth)
   - [ui.h](#5-uih)
   - [main.cpp](#6-maincpp)
6. [Vault File Format](#-vault-file-format)
7. [Security Notes](#-security-notes)
8. [Author](#-author)

---

## 📖 Overview

This is a password manager that runs in the terminal. You make one master password, and everything else (your sites, usernames and passwords) gets locked inside a file called `vault.dat`. Without the master password, that file is just a bunch of hex gibberish.

What makes this one different is that we did not use any crypto library. The SHA-256 is written by hand in `sha256.h`, and everything else (the key derivation, the encryption, the vault) is built on top of that one hash function. So when you read through this, you are basically seeing how a password manager is made from the ground up.

Features:
- Create a vault with a master password (and confirm it)
- Add or update an entry (site, username, password)
- View an entry, list all sites, delete an entry
- Generate a random password (or let the program generate one when you leave the password blank)

---

## 📂 Project Structure

```text
password-manager/
├── sha256.h
├── crypto_utils.h
├── terminal.h
├── vault.h
├── ui.h
├── main.cpp
└── vault.dat        <!-- created at runtime -->
```

| File | Purpose |
|------|---------|
| `sha256.h` | The SHA-256 hash function, written by hand |
| `crypto_utils.h` | Helpers: hex conversion, random bytes, key derivation, encryption, password generator |
| `terminal.h` | Reading input from the terminal, including hidden (no echo) input for secrets |
| `vault.h` | The `Vault` class that stores, encrypts, saves and loads the entries |
| `ui.h` | Prints the menu |
| `main.cpp` | The program itself: creates or unlocks the vault, then runs the menu loop |

---

## 🔗 Header Order

The order matters because a header can only use what was already included before it. Basically you start with the ones that depend on nothing and end with `main.cpp`, which includes everyone else.

| # | File | Depends on |
|---|------|------------|
| 1 | `sha256.h` | Nothing |
| 2 | `crypto_utils.h` | `sha256.h` |
| 3 | `terminal.h` | Nothing, so it could go anywhere before `main.cpp` |
| 4 | `vault.h` | `crypto_utils.h` and `sha256.h` |
| 5 | `ui.h` | Nothing |
| 6 | `main.cpp` | All the others, so it goes last |

---

## 🛠️ How to Build and Run

Only `main.cpp` gets compiled, because the rest are headers that it includes. Put all the files in one folder, open a terminal there, then:

```bash
# build
g++ -std=c++17 main.cpp -o pwmanager
```

```bash
# run
./pwmanager        # Linux / macOS
pwmanager.exe      # Windows
```

The `-std=c++17` is needed because of the `inline constexpr` in `sha256.h` and the structured bindings (`auto& [site, e]`) in `vault.h`. On the first run it will ask you to create a master password and it will make `vault.dat` in the folder where you ran it. If you run it from another folder, it won't find the vault and will make a new one.

---

## 🧠 Code Walkthrough

### 1. `sha256.h`

#### Preprocessor and includes

##### `#pragma once`

What does `#pragma once` do? Well, it basically tells the compiler to include this header only once, even if several files include it. Without it, since `crypto_utils.h` as well as `vault.h` use this header, it will cause the redefinition of this code, which is an error per compiler.

##### `#include <array>`

The reason why it is included is because in `<array>` there is this `std::array`, which is a fixed-sized array wrapper that is basically safer than the raw C array because this array type knows its size and can also be copied and compared directly by using the `==` operator.

##### `#include <cstdint>`

The `<cstdint>` on the other hand provides the fixed-width integer types like `uint8_t`, which is basically an unsigned integer with a size of exactly 8 bits. The reason why we include it? SHA-256 is dependent on exact bit widths, which is just 256 bits, to be parsed later as an array of `uint8_t` with a size of 32, because 256 is just 32 × 8 bits.

##### `#include <string>`

This one is here because it brings `std::string`, which helps the `hash()` function for its input and `toBytes()` for its output.

##### `using namespace std;`

The reason why we used this is for the sake of cleanliness sa amo code, since maomit namo ang paggamit anang `std::` nga prefix on every function that resides on the standard library.

#### Namespace and types

##### `namespace sha256 { ... }`

This one is just for grouping everything inside under the name `sha256`, so later you will call the declared functions as `sha256::hash( ... )`, for example, as well as `toBytes( ... )` under there. This will prevent name clashes kay basin naay lahi nga declaration sa `hash()` on other libraries. Then the compiler will know which `hash( ... )` you are talking about.

##### `using Digest = array<uint8_t, 32>;`

This one creates a type alias, basically saying `Digest` is now another name for `array<uint8_t, 32>`, which is an array of 32 bytes (8 bits each), equal to 256 bits, basically the size needed for the SHA-256 output. This is so that a digest always fits exactly. Instead of writing a long type (`array<uint8_t, 32>`), you will just type `Digest`. For example, if you are putting the result of the hash into a `Digest`, you will just say `inline Digest hash(const string& msg)`.

#### Constants and helpers

##### `K[64]` (round constants)

This is an array of 64 unsigned 32-bit values, one per round of the algorithm.

**What does `constexpr` mean?** Well, that means that this array (`K[64]`) has all its values constant or fixed at compile time, so it can never change. And the `inline` here lets the variable be defined in a header that several files include. You can think of it as somewhat similar to a global variable in a monolithic code: when you declare a global variable, it can be accessed by any function. This prevents the "multiple definition" error. The only caveat here is that this one needs **C++17** to work.

**Why do we need this random-looking array?** This array is not random. While it may look like one, it is not. Each one is the first 32 bits of the fractional part of the cube root of one of the first 64 prime numbers (2, 3, 5, 7, 11, ...). One example is `0x428a2f98`, which comes from the cube root of 2.

Why this, you say? Well, this is used because we want to show that there is no hidden algorithm that can give us a backdoor and know your passwords. Basically it is similar to the thought of magicians telling the audience that there is nothing up their sleeve before they proceed to do the trick. With this, to get the correct hash you must copy the exact 32 bits that are part of the `K` array.

##### `rotr()` (rotate right)

This is basically a function that rotates the bits of a 32-bit value right by `n`. Bits that fall off are lost in a normal shift, and the top `n` bits become zeroes, just like how you push a line of boxes off the edge of a cliff. `uint32_t` is the return type here, obviously.

The part that says `return (x >> n) | (x << 32-n)` is basically doing a bitwise OR on the result of `(x >> n)` with the result of `(x << 32-n)`.

For example, you have the 8-bit `10110001` and you are going to rotate this by 3. Instead of doing loops, you can easily do this with the function `rotr`, which is `(x >> n) | (x << 8-n)` in our case. So `(x >> n)` will give us `00010110`, because those `001` fell off "the cliff" (the analogy). And how are you going to put those that fell off at the head of the 8 bits? Well, you are just going to add them to the front by doing the `|` (bitwise OR) operation, which is basically addition.

How, you say? Remember you have that `x << 8-n` part. Well, this one shifts your bits to the left until the three bits that fell off are there at the top. This way you can just add them and you will get the rotation to the right of the 8-bit number that you gave. So the result for `(x << 8-3)` will be `00100000`, and when you add (OR) it with the result of `(x >> 3)`, you will have `00110110`, which is the rotation to the right of the 8-bit digit that you gave.

#### The `hash()` function

##### Function signature

`inline Digest hash(const string& msg)` is where it all starts. The `inline` is there so the function can live in a header without the "multiple definition" error, `Digest` is the return type (the 32-byte array), and `const string& msg` means we take the input by reference so it is not copied, and the `const` promises that we won't change it.

##### Initial hash values `h[8]`

`h[8]` is the starting state of the hash. Just like `K`, these are not random: they are the first 32 bits of the fractional part of the **square roots** of the first 8 primes (`0x6a09e667` is the square root of 2), while `K` uses the **cube roots** of the first 64 primes. Same magician trick, different roots. As every block gets processed, `h` is updated, and when everything is done, `h` becomes your final digest.

##### Padding

SHA-256 only works on blocks of exactly 64 bytes, so first we have to pad the message until it fits. Here is how it goes:

- `string data = msg;` makes a copy of the input, because `msg` is `const` and we need to add bytes to it.
- `uint64_t bitLen = static_cast<uint64_t>(msg.size()) * 8;` is the length of the message in **bits**. Why times 8? Well, `size()` gives bytes, and 1 byte = 8 bits (a nibble is only 4 bits, half a byte), but the SHA-256 rule wants the length in bits. The cast happens first so the multiplication can't overflow.
- `data.push_back(static_cast<char>(0x80));` adds the byte `10000000`, which is basically a single `1` bit then zeroes. This is the marker that says "the message ends here".
- `while (data.size() % 64 != 56) data.push_back('\0');` keeps adding zero bytes until we are at 56 bytes of the 64-byte block. The last 8 bytes are reserved for the length (56 + 8 = 64).
- `for (int i = 7; i >= 0; --i) data.push_back(...)` adds `bitLen` as 8 bytes, **big-endian** (biggest byte first). `bitLen >> (i * 8)` moves the byte we want down to the bottom and `& 0xff` keeps only that 8 bits.

For example, `"abc"` is 3 bytes. Then 3 + 1 (the `0x80`) + 52 zero bytes = 56, then the 8 length bytes (the value is 24 bits) = 64 bytes, exactly one block.

##### Message schedule `w[64]`

Now we loop through the padded data one 64-byte block at a time (`for (size_t off = 0; off < data.size(); off += 64)`). `"abc"` has only one block so it runs once.

`uint32_t w[64];` is called the message schedule: 64 words of 32 bits, one for each round.

The first 16 words are copied straight from the block, 4 bytes per word, big-endian: `(uint8_t(data[off + i*4]) << 24) | ... | uint8_t(data[off + i*4 + 3])`. The `uint8_t(...)` is there so each byte is treated as 0 to 255, because a plain `char` can be negative, and that would mess up the combined value. The `<< 24`, `<< 16`, `<< 8` and no shift just move each byte to its place, and `|` joins them. For `"abc"`, the first 4 bytes are `0x61 0x62 0x63 0x80`, so `w[0] = 0x61626380`.

The other 48 words (`i = 16` to `63`) are made from the earlier ones:
- `s0 = rotr(w[i-15], 7) ^ rotr(w[i-15], 18) ^ (w[i-15] >> 3)`
- `s1 = rotr(w[i-2], 17) ^ rotr(w[i-2], 19) ^ (w[i-2] >> 10)`
- `w[i] = w[i-16] + s0 + w[i-7] + s1`

Take note that the last part of `s0` and `s1` is a plain shift (`>>`), not `rotr`, so those bits are really thrown away. Also since the type is `uint32_t`, the addition automatically wraps around after 2^32, which is exactly the "addition modulo 2^32" that SHA-256 asks for. This part is the reason why 16 words of input become 64, so every bit of the input affects many rounds.

##### Compression loop

First we copy the state into 8 working variables: `a, b, c, d, e, f, g, hh`. The last one is named `hh` because `h` is already the name of the array. The `h` stays untouched until the block is done.

Then comes the 64 rounds (`for (int i = 0; i < 64; ++i)`), and in every round:

- `S1 = rotr(e, 6) ^ rotr(e, 11) ^ rotr(e, 25)` mixes the bits of `e` (this is where `rotr` is used a lot).
- `ch = (e & f) ^ (~e & g)` is the **choose** function. For every bit, if the bit of `e` is 1 it takes the bit from `f`, if it is 0 it takes from `g`. So `e` is like a switch that picks between `f` and `g`.
- `t1 = hh + S1 + ch + K[i] + w[i]` is where the round constant `K[i]` and the message word `w[i]` finally get mixed into the state.
- `S0 = rotr(a, 2) ^ rotr(a, 13) ^ rotr(a, 22)` is the same kind of mixing, but for `a`.
- `maj = (a & b) ^ (a & c) ^ (b & c)` is the **majority** function. For every bit, the result is whichever value (0 or 1) shows up in at least 2 of the 3 inputs `a`, `b`, `c`.
- `t2 = S0 + maj`.

Then this line: `hh = g; g = f; f = e; e = d + t1; d = c; c = b; b = a; a = t1 + t2;` is like a conveyor belt. Everything moves one place down, and two new values come in (`e` and `a`). The order matters here: each variable is overwritten only after its old value was already copied to the next one, so it must be top to bottom exactly as written.

After the 64 rounds, we add the working variables back to the state: `h[0] += a; h[1] += b; ... h[7] += hh;`. If there is another block, it will start from this new `h`, which means each block depends on all the blocks before it.

##### Building the final digest

```cpp
Digest out;
for (int i = 0; i < 8; ++i)
    for (int j = 0; j < 4; ++j) out[i * 4 + j] = (h[i] >> (24 - j * 8)) & 0xff;
return out;
```

This turns the 8 words of `h` into 32 bytes, big-endian. For every word `h[i]`, `j` goes from 0 to 3 so the shift is 24, 16, 8, 0, which pulls out the top byte first, and `& 0xff` keeps only 8 bits. 8 words × 4 bytes = 32 bytes, which is the size of `Digest`.

To check if your SHA-256 is correct, `hash("abc")` should give `ba7816bf 8f01cfea 414140de 5dae2223 b00361a3 96177a9c b410ff61 f20015ad`. If it matches, the implementation is correct.

##### Why `inline` again?

`inline` here is not really about pasting the function inside the caller (the compiler decides that on its own now). What matters is that it says "this definition can appear in many `.cpp` files, just merge them". Remember that `#include` copies the header into every file that includes it, so without `inline` the linker will see two or more `hash()` and say "multiple definition". And take note: `#pragma once` is a different thing, it only stops the header from being included twice inside **one** file.

#### `toBytes()`

`inline string toBytes(const Digest& d) { return string(d.begin(), d.end()); }` converts the `Digest` (array of 32 bytes) into a `std::string` of 32 characters. Why? Because the rest of the code (`deriveKey`, the `Vault`, the encryption) all work with `string`, so this is the bridge. Take note that the characters here are raw bytes and not readable text, and some of them can even be `'\0'`. That is fine with `std::string` because it knows its own length, unlike a C-string.

---

### 2. `crypto_utils.h`

This header is the toolbox. It has everything that the vault needs but is not the hash itself: converting to hex, getting random bytes, turning the master password into a key, encrypting, and generating passwords.

#### `toHex()`

Converts raw bytes into a hex string, because the vault file is plain text and raw bytes can contain newlines or tabs or zeros that would break it. For every byte, `hex << setw(2) << setfill('0') << int(c)` writes it as exactly 2 hex digits (a byte is 8 bits, so 2 nibbles, so 2 hex digits). The `setfill('0')` is important so that `0x05` becomes `05` and not just `5`. The `int(c)` is there so it prints a number and not a character. The loop variable is `unsigned char` so that the values don't go negative.

#### `fromHex()`

The reverse of `toHex()`. It takes 2 hex digits at a time (`h.substr(i, 2)`), converts them to a number with `stoi(..., nullptr, 16)` (the 16 means base 16), and pushes that as one byte. So `"6a09"` becomes 2 bytes: `0x6a` and `0x09`.

#### `randomBytes()`

Makes `n` random bytes using `random_device`, which asks the operating system for randomness. We take the lowest 8 bits of each number (`rd() & 0xff`). This is used for the **salt** (16 bytes) and the **nonce** (12 bytes).

#### `deriveKey()`

Turns your master password into the actual key. Why not use the password directly? Because passwords are short and guessable, and we want guessing to be slow. So:

1. First we hash `salt + password`.
2. Then we repeat 100,000 times: `k = hash(k + salt + password)`.

The **salt** is random bytes saved in the vault file, so that two people with the same master password get different keys. The **100,000 rounds** is called key stretching: for you it only takes a moment, but for someone trying millions of guesses, each guess costs 100,000 hashes. That is what makes guessing slow. The result is 32 bytes, which is the key.

#### `streamXor()`

This is the encryption. The idea is like a one-time pad: we make a long stream of random-looking bytes (the **keystream**) and XOR it with the data. For every 32-byte block of the data, the keystream is `hash(key + nonce + block number)`, which is exactly 32 bytes because that is the size of a SHA-256 output. Then `out[...] ^= ks[i]` XORs each byte.

The nice part: XOR twice gives back the original, so **the same function encrypts and decrypts**. That is why `Vault::add` and `Vault::get` both call `streamXor`. The **nonce** (a random number used once) is there so that the keystream is different for every entry, even though the key is the same. If the nonce were reused, two entries would share the same keystream and that would leak information.

#### `generatePassword()`

Makes a random password of the length that you give. It has a string of allowed characters (lowercase, uppercase, digits and symbols), and `uniform_int_distribution` picks a random position for each character, with every position equally likely. `random_device` is again the source of the randomness.

---

### 3. `terminal.h`

This one handles reading from the keyboard. It is separate because hiding the password while you type is different on each operating system.

#### `readSecret()`

Reads a line **without showing** what you type, like when you type a password and nothing appears. It prints the prompt first and flushes it so it appears right away, then turns off echo, reads the line with `getline`, turns echo back on, and prints a newline (since the user's Enter was not echoed).

The `#ifdef _WIN32` part decides which code gets compiled:
- **Windows:** gets the console handle with `GetStdHandle`, reads the current mode with `GetConsoleMode`, and removes the echo flag with `mode & ~ENABLE_ECHO_INPUT`. After reading, it puts back the old mode.
- **Linux / macOS:** uses `termios`. It saves the old settings with `tcgetattr`, clears the `ECHO` flag, applies it with `tcsetattr`, and restores the old settings after reading. It first checks `isatty` so that it won't break when the input comes from a pipe or a file and not from a real terminal.

Whichever way, the old settings are always restored so your terminal won't be left stuck with no echo.

#### `readLine()`

The simple one. It prints the prompt, flushes, and reads a normal visible line with `getline`. This is used for things like the site name, the username and the menu choice.

---

### 4. `vault.h`

This is the heart of the program. The `Vault` class keeps everything in memory while the program is running, and saves it to `vault.dat` every time something changes.

#### `struct Entry`

Holds one encrypted record: the `nonce` (the 12 random bytes used for that entry) and the `cipherBlob` (the encrypted username and password). Notice that the site name is not here, because it is the key of the map.

#### `class Vault`

##### Constructor

`explicit Vault(string path) : path_(move(path)) {}` just stores the file path. The `explicit` stops accidental conversions from a string to a `Vault`, and `move` avoids an extra copy of the string.

##### `exists()`

`ifstream(path_).good()` tries to open the file and checks if it worked. If the file is there, it returns true. This is how `main.cpp` decides between "create a new vault" and "unlock the existing one".

##### `create()`

Used for a brand-new vault:
1. `salt_ = randomBytes(16)` makes a new random salt.
2. `key_ = deriveKey(master, salt_)` turns the master password into the key.
3. `verifier_ = hash("verify" + key_)` makes a **verifier**. Later, this is how we know if the master password you typed is right, without saving the password or the key themselves.
4. `save()` writes the file.

##### `unlock()`

Used when the vault already exists:
1. Reads line 1 (the salt) and line 2 (the verifier) and converts them back from hex.
2. Derives the key from the password you typed, using the saved salt.
3. Computes `hash("verify" + key)` and compares it to the saved verifier. If it is not the same, the password is wrong, so it returns `false`.
4. If it matches, the key is kept and the rest of the lines are loaded. Each line is split by tabs into the site, nonce and blob (`getline(ss, site, '\t')`), and the hex is converted back to bytes.

##### `add()`

Adds or updates an entry. It makes a fresh nonce every time, joins the username and password with a separator byte (`user + '\x1f' + pass`), encrypts it with `streamXor`, stores it in the map under the site name, and saves. Since the map is keyed by site, adding the same site again simply **replaces** the old one. That is the "update" part of "Add / update entry". The `'\x1f'` is a special control character that almost never appears in real text, so it is used to tell where the username ends and the password starts.

##### `get()`

Looks for the site in the map. If it is not there, returns `false`. If it is, it decrypts with `streamXor` (same function, remember) and splits the result at the `'\x1f'`: everything before is the username and everything after is the password. The result is given back through the `user` and `pass` reference parameters.

##### `remove()`

`entries_.erase(site) > 0` removes the site and tells us if something was really removed. If yes, it saves the file again. Returns `true` or `false` so `main.cpp` can print "Deleted." or "Not found."

##### `sites()`

Collects all the site names into a vector and sorts them alphabetically. This is needed because `unordered_map` has no order, so without sorting, the list would show up in a random order.

##### `save()` (private)

Rewrites the whole file every time (`ios::trunc` wipes the old content first). It writes the salt in hex on line 1, the verifier in hex on line 2, then one line per entry: `site<TAB>nonce<TAB>blob`. The loop `for (const auto& [site, e] : entries_)` is the structured binding, which is why we need C++17.

##### Private members

`path_` (the file path), `salt_`, `verifier_` and `key_` (all stored as raw byte strings), and `entries_` (the `unordered_map` from the site name to its `Entry`). They are private so that nothing outside the class can touch the key directly.

---

### 5. `ui.h`

#### `printMenu()`

This one only prints the menu box. The strings are written one after another and C++ joins them automatically at compile time into one long string. It is in its own file just to keep `main.cpp` clean, because it has nothing to do with logic. If you want to change how the menu looks, this is the only place you need to edit.

---

### 6. `main.cpp`

#### Startup (create or unlock the vault)

First it makes the vault object pointing to `"vault.dat"`. Then:

- **If the file does not exist:** it asks for a master password twice (hidden, using `readSecret`). If they are empty or not the same, it prints a message and exits with `return 1`. If they match, `vault.create(m1)` makes the file, and then `vault.unlock(m1)` loads it so the key is ready in memory.
- **If the file exists:** it asks for the master password and calls `vault.unlock()`. If that returns `false`, it prints "Wrong master password." and exits.

#### Main loop

`while (true)` keeps showing the menu (`printMenu()`), reads the choice with `readLine`, and runs the matching option. It only stops when you choose `0`.

##### Option 1: Add / update entry

Asks for the site and username (visible) and the password (hidden). If the password is left blank, it generates a 16-character one and shows it to you so you can see it. Then `vault.add(...)` saves it.

##### Option 2: View entry

Asks for the site, and if `vault.get(...)` finds it, prints the username and password. If not, "Not found."

##### Option 3: List sites

Gets the sorted list from `vault.sites()` and prints them as a numbered list. If there is nothing yet, it prints `(empty)`.

##### Option 4: Delete entry

Asks for the site and calls `vault.remove(...)`, which prints "Deleted." or "Not found." using the ternary operator.

##### Option 5: Generate password

Asks for the length. `stoi` turns the text into a number, and the `try { ... } catch (...) {}` means that if you typed something that is not a number, it just keeps the default of 16 instead of crashing. Then `clamp(n, 8, 64)` forces the length to stay between 8 and 64, so you can't ask for a 2-character or a 10,000-character password.

##### Option 0: Lock and quit

`break` leaves the loop, and then `return 0` ends the program. Because the vault is saved after every change, there is nothing else to save when you quit. Any other input is ignored and the menu is shown again.

---

## 🗄️ Vault File Format

`vault.dat` is a plain text file, but everything inside is in hex so that raw bytes can't break the lines.

```text
line 1:  <salt, 16 bytes, as 32 hex characters>
line 2:  <verifier, 32 bytes, as 64 hex characters>
line 3+: <site> TAB <nonce in hex, 12 bytes> TAB <encrypted username + password in hex>
```

Take note that the site name is **not** encrypted. Only the username and password are.

---

## 🛡️ Security Notes

What it does well:
- The master password is never saved. Only a salt and a verifier are.
- The 100,000-round key stretching makes guessing the master password slow.
- A fresh nonce for every entry, so no two entries share a keystream.
- The password is hidden while you type it.

What to be careful about (this is a learning project, so it is not meant to protect real passwords):
- The SHA-256 and the encryption are **homemade**. Real programs use audited libraries (like OpenSSL or libsodium) because small mistakes in crypto code are easy to miss. We also did not test the SHA-256 against many test vectors, only `"abc"`.
- The key stretching is a simple repeated hash. Real ones use PBKDF2, bcrypt, scrypt or Argon2, which are designed to be harder for GPUs to attack.
- There is **no integrity check** on the entries. The encryption hides the data, but if someone edits the file, the program can't tell that it was changed.
- The **site names are stored in plain text**, so anyone with the file can see which sites you have accounts on.
- A site name with a tab in it would break the line format of the file.
- Passwords are printed on the screen when you view them or generate them.
- `random_device` is fine on most systems, but on some older compilers it can be predictable, which would weaken the salt, nonce and generated passwords.

---

## 👤 Author

<!-- add your name, course and date here -->
