// ============================================================================
//  Experiment 04 - Error detection with CRC (Cyclic Redundancy Check)
//
//  The message is treated as a polynomial.  It is multiplied by x^width
//  (i.e. 'width' zero bits are appended), divided modulo-2 by the generator
//  polynomial, and the remainder (FCS) is appended to the message.
//  At the receiver the whole code word is divided again: remainder 0 means
//  "no error detected".
//
//  Build : g++ -std=c++17 -O2 exp04_crc.cpp -o exp04
//  Run   : exp04                        check the default text with CRC-32
//          exp04 "Hello CN Lab"         check a custom text
//          exp04 --spec crc16 "HELLO"   pick crc8 / crc16 / crc32
//          exp04 --steps                show the binary long division
//          exp04 --selftest             exhaustive checks for all polynomials
// ============================================================================
#include <iostream>
#include <iomanip>
#include <string>
#include <vector>
#include <cstdint>
#include <cstdlib>

using namespace std;

struct CrcSpec {
    string  name;
    int     width;
    uint32_t poly;
};

static const vector<CrcSpec> SPECS = {
    { "CRC-8  (x^8 + x^2 + x + 1, poly 0x07)",        8,  0x07u     },
    { "CRC-16/CCITT (x^16 + x^12 + x^5 + 1, 0x1021)", 16, 0x1021u   },
    { "CRC-32 (IEEE 802.3, poly 0x04C11DB7)",         32, 0x04C11DB7u },
};

static uint32_t maskFor(int width) {
    return (width == 32) ? 0xFFFFFFFFu : ((1u << width) - 1u);
}

// MSB-first, init = 0, no reflection, no final XOR: the textbook algorithm
// whose remainder is exactly 0 when the received code word is error free.
static uint32_t crcRemainder(const vector<uint8_t>& data, int width, uint32_t poly) {
    uint32_t mask = maskFor(width);
    uint32_t top  = 1u << (width - 1);
    uint32_t reg  = 0;

    for (uint8_t byte : data) {
        reg ^= (uint32_t)byte << (width - 8);
        reg &= mask;
        for (int i = 0; i < 8; ++i) {
            if (reg & top) reg = ((reg << 1) ^ poly) & mask;
            else           reg = (reg << 1) & mask;
        }
    }
    return reg & mask;
}

static vector<uint8_t> toBytes(const string& s) { return vector<uint8_t>(s.begin(), s.end()); }

static vector<uint8_t> appendRemainder(const vector<uint8_t>& data, uint32_t rem, int width) {
    vector<uint8_t> out = data;
    for (int i = width / 8 - 1; i >= 0; --i) out.push_back((rem >> (i * 8)) & 0xFF);
    return out;
}

static string bitsOf(uint32_t value, int width) {
    string s;
    for (int i = width - 1; i >= 0; --i) s.push_back(((value >> i) & 1) ? '1' : '0');
    return s;
}

static string hexOf(uint32_t value, int width) {
    stringstream ss;
    ss << "0x" << uppercase << hex << setw(width / 4) << setfill('0') << value;
    return ss.str();
}

static string toHex(const vector<uint8_t>& bytes) {
    stringstream ss;
    ss << uppercase << hex << setfill('0');
    for (uint8_t b : bytes) ss << setw(2) << (int)b;
    return ss.str();
}

// Aligned binary long division, used to demonstrate the algorithm by hand.
static void printDivision(const string& dividend, const string& poly) {
    vector<char> work(dividend.begin(), dividend.end());
    const int n = (int)work.size(), m = (int)poly.size();

    cout << "\n  binary long division (modulo-2, XOR):\n\n";
    cout << "   " << dividend << "  <- message followed by " << m - 1 << " zeros\n";
    for (int i = 0; i + m <= n; ++i) {
        if (work[i] != '1') continue;
        cout << "   " << string(i, ' ') << string(m, '-') << "\n";
        cout << "   " << string(i, ' ') << poly << "\n";
        for (int j = 0; j < m; ++j)
            work[i + j] = (work[i + j] == poly[j]) ? '0' : '1';
        cout << "   " << string(i, ' ') << string(work.begin() + i, work.begin() + i + m) << "\n";
    }
    string rem(work.end() - (m - 1), work.end());
    cout << "   " << string(n - (m - 1), ' ') << string(m - 1, '^') << "\n";
    cout << "   remainder (FCS) = " << rem << "\n";
}

static void runDemo(const string& text, const CrcSpec& spec, bool steps) {
    vector<uint8_t> data = toBytes(text);
    uint32_t rem = crcRemainder(data, spec.width, spec.poly);
    vector<uint8_t> codeword = appendRemainder(data, rem, spec.width);

    cout << "\n-----------------------------------------------------------------\n";
    cout << " " << spec.name << "\n";
    cout << "-----------------------------------------------------------------\n";
    cout << "  message        : \"" << text << "\"  (" << data.size()
         << (data.size() == 1 ? " byte)" : " bytes)") << "\n";
    cout << "  message (hex)  : " << toHex(data) << "\n";
    cout << "  message (bits) : ";
    for (uint8_t b : data) cout << bitsOf(b, 8) << " ";
    cout << "\n";
    cout << "  FCS / remainder: " << bitsOf(rem, spec.width) << "  (" << hexOf(rem, spec.width) << ")\n";
    cout << "  transmitted    : " << toHex(codeword) << "\n";

    if (steps) {
        string dividend = bitsOf(data[0], 8) + string(spec.width, '0');
        uint32_t divisor = (1u << spec.width) | spec.poly;   // implicit leading 1
        printDivision(dividend, bitsOf(divisor, spec.width + 1));
    }

    uint32_t check = crcRemainder(codeword, spec.width, spec.poly);
    cout << "\n  receiver check : remainder = " << bitsOf(check, spec.width)
         << "  -> " << (check == 0 ? "NO ERROR DETECTED" : "ERROR") << "\n";

    cout << "\n  injecting a single-bit error in the last byte ...\n";
    vector<uint8_t> bad = codeword;
    bad.back() ^= 0x01;
    uint32_t badCheck = crcRemainder(bad, spec.width, spec.poly);
    cout << "  received       : " << toHex(bad) << "\n";
    cout << "  remainder      : " << bitsOf(badCheck, spec.width)
         << "  -> " << (badCheck == 0 ? "not detected (bad!)" : "ERROR DETECTED") << "\n";
    cout << "  note: any single-bit error is always detected; a burst shorter\n"
            "        than the polynomial degree is detected as well.\n";
}

static int selfTest() {
    int checks = 0, failures = 0;
    const vector<string> messages = { "A", "CN", "HELLO", "Computer Networks Lab" };

    for (const CrcSpec& spec : SPECS) {
        for (const string& msg : messages) {
            vector<uint8_t> data = toBytes(msg);
            uint32_t rem = crcRemainder(data, spec.width, spec.poly);
            vector<uint8_t> cw = appendRemainder(data, rem, spec.width);

            ++checks;
            if (crcRemainder(cw, spec.width, spec.poly) != 0) ++failures;

            // Every single-bit error must be detected.
            for (size_t byte = 0; byte < cw.size(); ++byte) {
                for (int bit = 0; bit < 8; ++bit) {
                    vector<uint8_t> bad = cw;
                    bad[byte] ^= (uint8_t)(1u << bit);
                    ++checks;
                    if (crcRemainder(bad, spec.width, spec.poly) == 0) ++failures;
                }
            }
        }
    }
    cout << "  " << checks << " checks, " << failures << " failure(s) -> "
         << (failures == 0 ? "PASS" : "FAIL") << "\n";
    cout << "  (every code word verifies to 0; every 1-bit error is detected)\n";
    return failures == 0 ? 0 : 1;
}

int main(int argc, char** argv) {
    cout << "=================================================================\n";
    cout << "  EXPERIMENT 4 : CRC ERROR DETECTION\n";
    cout << "=================================================================\n";

    string text = "Computer Networks Lab";
    string specName = "crc32";
    bool steps = false;

    for (int i = 1; i < argc; ++i) {
        string a = argv[i];
        if (a == "--selftest") return selfTest();
        else if (a == "--steps") steps = true;
        else if (a == "--spec" && i + 1 < argc) specName = argv[++i];
        else if (!a.empty() && a[0] != '-') text = a;
    }

    if (text.empty()) text = "Computer Networks Lab";

    cout << "  generator polynomials available:\n";
    for (size_t i = 0; i < SPECS.size(); ++i)
        cout << "    " << i + 1 << ". " << SPECS[i].name << "\n";

    for (const CrcSpec& spec : SPECS) {
        string lower = specName;
        for (char& c : lower) c = (char)tolower(c);
        bool selected = false;
        if (lower == "crc8"  && spec.width == 8)  selected = true;
        if (lower == "crc16" && spec.width == 16) selected = true;
        if (lower == "crc32" && spec.width == 32) selected = true;
        if (selected) runDemo(text, spec, steps);
    }

    cout << "\n  Tip: run with --selftest to verify every poly/message combination.\n";
    return 0;
}
