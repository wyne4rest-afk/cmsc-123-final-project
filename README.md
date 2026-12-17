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

<!-- What the project is, what it does, and why you made it -->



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
| `sha256.h` | |
| `crypto_utils.h` | |
| `terminal.h` | |
| `vault.h` | |
| `ui.h` | |
| `main.cpp` | |

---

## 🔗 Header Order

<!-- Explain the include/dependency order -->

| # | File | Depends on |
|---|------|------------|
| 1 | `sha256.h` | |
| 2 | `crypto_utils.h` | |
| 3 | `terminal.h` | |
| 4 | `vault.h` | |
| 5 | `ui.h` | |
| 6 | `main.cpp` | |

---

## 🛠️ How to Build and Run

```bash
# build

```

```bash
# run

```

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

How, you say? Remember you have that `x << 8-n` part. Well, this one shifts your bits to the right until the three bits that fell off are there. This way you can just add them and you will get the rotation to the right of the 8-bit number that you gave. So the result for `(x << 8-3)` will be `00100000`, and when you add (OR) it with the result of `(x >> 3)`, you will have `001110110`, which is the rotation to the right of the 8-bit digit that you gave.

#### The `hash()` function

##### Function signature

##### Initial hash values `h[8]`

##### Padding

##### Message schedule `w[64]`

##### Compression loop

##### Building the final digest

#### `toBytes()`

---

### 2. `crypto_utils.h`

#### `toHex()`

#### `fromHex()`

#### `randomBytes()`

#### `deriveKey()`

#### `streamXor()`

#### `generatePassword()`

---

### 3. `terminal.h`

#### `readSecret()`

#### `readLine()`

---

### 4. `vault.h`

#### `struct Entry`

#### `class Vault`

##### Constructor

##### `exists()`

##### `create()`

##### `unlock()`

##### `add()`

##### `get()`

##### `remove()`

##### `sites()`

##### `save()` (private)

##### Private members

---

### 5. `ui.h`

#### `printMenu()`

---

### 6. `main.cpp`

#### Startup (create or unlock the vault)

#### Main loop

##### Option 1: Add / update entry

##### Option 2: View entry

##### Option 3: List sites

##### Option 4: Delete entry

##### Option 5: Generate password

##### Option 0: Lock and quit

---

## 🗄️ Vault File Format

<!-- Describe how vault.dat is laid out on disk -->

```text
line 1: 
line 2: 
line 3+: 
```

---

## 🛡️ Security Notes

<!-- Strengths, limitations, and what could be improved -->

---

## 👤 Author

<!-- Name, course, school, date -->
