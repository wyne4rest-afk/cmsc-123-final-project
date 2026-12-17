/*  # for the pragma once
    what does the pragma once do? well it basically tells the compiler to include this header only once
    even if several files include it without this since crypto_utils.h as well as vault.h uses this header
    it will cause the redefinition of this code which is an error per compiler.

    # for the <array> <cstdint> <string> libraries that are included
    <array>
    The reason why they are included is because in the <array> there is this std::array which is a fixed
    -sized array wrapper that is basically safer than the raw C array because this array type knows its size
    and can also be copied and compared directly by using the == operator.

    <cstdint>
    For the cstdint on the other hand, it provides with the fixed-width integer types like uint8_t which is
    basically unsigned integer with size of exactly 8 bits. The reason why we include it? is because SHA-256
    is dependent on the exact bit widths which is just 256 bits to which will be parsed later as an array of
    uint8_t with the size of 32 because 256 is just 32, 8 bits.

    <string>
    This one is here because it brings std::string which helps the hash() function for its input and toBytes()
    for its output.

    # Now for the using namespace std;
    The reason why we used this is for the sake of cleanliness sa amo code since maomit namo ang paggamit anang
    std:: nga prefix on every functions that reside on the standard library.

    # namespace sha256{ ... }
    This one is just for grouping everything inside under the name sha256 so for later you will call te declared
    functions as sha256::hash( ... ) for example and as well as the toBytes( ... ) under there. This will prevent
    name clashes kay basin naay lahi nga declaration sa hash() on another libraries. Then the compiler will know
    which hash( ... ) are you talking about.

    # using Digest = array <uint8_t, 32>
    This one creates a type alias basically saying Digest now is the another name for array <uint8_t, 32> which is
    an array of 32 bytes (8 bits) which is equal to 256 bits basically the one needed for SHA-256 output. This is
    so that a digest always fits exaclty. Instead of writing a long type (array <uint8_t, 32>) you will just type
    Digest for example you are trying to put now the result of the hash into Digest. Then you will just say inline
    Digest hash(const string& msg).

    # Now for the K[64] part
    This is an array of 64 unsigned 32-bit values one per round of algorithm. What does that constexpr mean? 
    Well that means that this array (K[64]) have its values all constant or fixed at compile time, that means that
    it can never change. And the Inline here lets the variable be defined in a header that several files include
    you can think of it as somewhat similar analogy to a global variable in a monolithic code. When you declare a
    global variable it can be accessed by any function. This prevents the errror "multiple defintion" well the only 
    caveat here is that this one needs C++17 to work.

    - Why need this random-looking array? This array is not random - while it may look like one - it is not. Each one
    is the first 32 bits of the fractional part of the cube root of one of the first 64 prime numbers (2, 3, 5, 7, 11, ...).
    One example is that 0x428a2f98 which comes from the cubreroot of 2. Why this? you say? well this is used because we
    want to tell you that there is none or no algorithm that we hide that it can give us backdoor and know your passwords.
    Basically it is similar to the thought of magicians telling the audience that there is nothing in his sleeve before he 
    proceeds to do the trick. With this, for you teo get the correct hash you must copy the exact 32bit that is part of the
    K array.

    # for the rotr
    This is basically a function that rotates the bits of a 32-bit value right by n bits fall off and are lost, and the top n
    bits becomes zeroes. Just like how you push a line of boxes on the edge of a cliff. uint32_t is the return type here obviously.
    And the part that says return (x >> n) | (x << 32-n) is basically doing a bitwise or on the result of (x >> n) with the result.
    For example you have an 8 bit 10110001 and you are going to rotate this by 3, instead of you doing loops you can easily do this
    by doing the function of rotr which is (x >> n) | (x << 8-n) in our case. So for (x >> n) this will give us 00010110 beacause
    those 001 fell off "the cliff analogy". and how are you going to put those who fell off on the head of the 8 bit? Well, you are
    just going to add them to the front by doing the | (bitwise OR) operation which is basically addition. How? you say? Remember you
    have that x << 8-n part well this one shifts ur bits to the right until the three bits that fell off are there. This way you can
    just add them and you will get the rotation to the right of the 8 bit number that you gave. So then the result for that (x << 8-3)
    will be 00100000 and when you add (OR) them with the result of (x >> 3) you will have 001110110 which is the rotation to the right
    of the 8 bit digit that you gave.

    # 

*/

#pragma once
#include <array>
#include <cstdint>
#include <string>

using namespace std;

namespace sha256 {
using Digest = array<uint8_t, 32>;

inline constexpr uint32_t K[64] = {
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
    0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
    0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
    0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
    0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
    0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
    0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
    0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2};

inline uint32_t rotr(uint32_t x, int n) { return (x >> n) | (x << (32 - n)); }

inline Digest hash(const string& msg) {
    uint32_t h[8] = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a,
                     0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};

    string data = msg;
    uint64_t bitLen = static_cast<uint64_t>(msg.size()) * 8;
    data.push_back(static_cast<char>(0x80));
    while (data.size() % 64 != 56) data.push_back('\0');
    for (int i = 7; i >= 0; --i) data.push_back(static_cast<char>((bitLen >> (i * 8)) & 0xff));

    for (size_t off = 0; off < data.size(); off += 64) {
        uint32_t w[64];
        for (int i = 0; i < 16; ++i)
            w[i] = (uint8_t(data[off + i * 4]) << 24) | (uint8_t(data[off + i * 4 + 1]) << 16) |
                   (uint8_t(data[off + i * 4 + 2]) << 8) | uint8_t(data[off + i * 4 + 3]);
        for (int i = 16; i < 64; ++i) {
            uint32_t s0 = rotr(w[i - 15], 7) ^ rotr(w[i - 15], 18) ^ (w[i - 15] >> 3);
            uint32_t s1 = rotr(w[i - 2], 17) ^ rotr(w[i - 2], 19) ^ (w[i - 2] >> 10);
            w[i] = w[i - 16] + s0 + w[i - 7] + s1;
        }
        uint32_t a = h[0], b = h[1], c = h[2], d = h[3], e = h[4], f = h[5], g = h[6], hh = h[7];
        for (int i = 0; i < 64; ++i) {
            uint32_t S1 = rotr(e, 6) ^ rotr(e, 11) ^ rotr(e, 25);
            uint32_t ch = (e & f) ^ (~e & g);
            uint32_t t1 = hh + S1 + ch + K[i] + w[i];
            uint32_t S0 = rotr(a, 2) ^ rotr(a, 13) ^ rotr(a, 22);
            uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
            uint32_t t2 = S0 + maj;
            hh = g; g = f; f = e; e = d + t1; d = c; c = b; b = a; a = t1 + t2;
        }
        h[0] += a; h[1] += b; h[2] += c; h[3] += d; h[4] += e; h[5] += f; h[6] += g; h[7] += hh;
    }

    Digest out;
    for (int i = 0; i < 8; ++i)
        for (int j = 0; j < 4; ++j) out[i * 4 + j] = (h[i] >> (24 - j * 8)) & 0xff;
    return out;
}

inline string toBytes(const Digest& d) { return string(d.begin(), d.end()); }
}
