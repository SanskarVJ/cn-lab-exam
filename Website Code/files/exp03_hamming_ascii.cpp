// ============================================================================
//  Experiment 03 - Error detection and correction with Hamming codes
//                  for 7-bit / 8-bit ASCII characters
//
//  A data word of k bits gets p parity bits, where p is the smallest integer
//  with 2^p >= k + p + 1.  For 8-bit ASCII  -> 12-bit code word
//  For 7-bit ASCII  -> 11-bit code word.
//  A single-bit error is located by the syndrome (XOR of all set positions)
//  and corrected by flipping the bit at that position.
//
//  Build : g++ -std=c++17 -O2 exp03_hamming_ascii.cpp -o exp03
//  Run   : exp03                 (interactive)
//          exp03 A               (encode 'A' with 8 data bits)
//          exp03 A 5             (encode 'A', flip code-word bit 5, correct)
//          exp03 -7 A            (use 7-bit ASCII)
//          exp03 --selftest      (exhaustive self test, 7 and 8 bits)
// ============================================================================
#include <iostream>
#include <iomanip>
#include <string>
#include <vector>
#include <cstdlib>

using namespace std;

struct HammingCode {
    int dataBits  = 8;
    int parityBits = 4;
    int totalBits  = 12;
    vector<int> cw;              // 1-based code word, cw[0] unused
    vector<int> dataPositions;   // positions holding data, MSB .. LSB
};

static bool isPowerOfTwo(int x) { return x > 0 && (x & (x - 1)) == 0; }

static int parityBitsFor(int dataBits) {
    int p = 0;
    while ((1 << p) < dataBits + p + 1) ++p;
    return p;
}

static HammingCode encode(int value, int dataBits) {
    HammingCode h;
    h.dataBits   = dataBits;
    h.parityBits = parityBitsFor(dataBits);
    h.totalBits  = dataBits + h.parityBits;
    h.cw.assign(h.totalBits + 1, 0);

    // Data fills the non-power-of-two positions, most significant bit first.
    int bit = dataBits - 1;
    for (int pos = h.totalBits; pos >= 1; --pos) {
        if (!isPowerOfTwo(pos)) {
            h.cw[pos] = (value >> bit) & 1;
            h.dataPositions.push_back(pos);
            --bit;
        }
    }

    // Even parity over every position whose index contains the parity bit.
    for (int i = 0; i < h.parityBits; ++i) {
        int p = 1 << i, par = 0;
        for (int pos = 1; pos <= h.totalBits; ++pos)
            if (pos != p && (pos & p)) par ^= h.cw[pos];
        h.cw[p] = par;
    }
    return h;
}

static int syndromeOf(const vector<int>& cw, int totalBits) {
    int s = 0;
    for (int pos = 1; pos <= totalBits; ++pos)
        if (cw[pos]) s ^= pos;
    return s;
}

static int extractData(const HammingCode& h) {
    int value = 0;
    for (int pos : h.dataPositions) value = (value << 1) | h.cw[pos];
    return value;
}

static void printCodeWord(const HammingCode& h) {
    cout << "  position :";
    for (int pos = 1; pos <= h.totalBits; ++pos) cout << setw(3) << pos;
    cout << "\n  bit      :";
    for (int pos = 1; pos <= h.totalBits; ++pos) cout << setw(3) << h.cw[pos];
    cout << "\n  type     :";
    for (int pos = 1; pos <= h.totalBits; ++pos) cout << setw(3) << (isPowerOfTwo(pos) ? "P" : "D");
    cout << "\n";
}

static string printable(int ch) {
    if (ch >= 32 && ch < 127) return string("'") + char(ch) + "'";
    return "?";
}

static void demoChar(unsigned char ch, int dataBits, int errorPos) {
    HammingCode h = encode(ch, dataBits);

    cout << "\n-----------------------------------------------------------------\n";
    cout << " Character " << printable(ch) << "   decimal " << (int)ch;
    cout << "   " << dataBits << "-bit ASCII = ";
    for (int i = dataBits - 1; i >= 0; --i) cout << ((ch >> i) & 1);
    cout << "\n";
    printCodeWord(h);
    cout << "  transmitted code word : ";
    for (int pos = 1; pos <= h.totalBits; ++pos) cout << h.cw[pos];
    cout << "\n";

    int s = syndromeOf(h.cw, h.totalBits);
    cout << "  syndrome at receiver  : " << s << (s == 0 ? "  -> no error" : "  -> error") << "\n";

    if (errorPos >= 1 && errorPos <= h.totalBits) {
        h.cw[errorPos] ^= 1;
        cout << "\n  injected single-bit error at position " << errorPos << "\n";
        cout << "  received code word    : ";
        for (int pos = 1; pos <= h.totalBits; ++pos) cout << h.cw[pos];
        cout << "\n";

        s = syndromeOf(h.cw, h.totalBits);
        cout << "  syndrome              : " << s << "\n";
        if (s >= 1 && s <= h.totalBits) {
            cout << "  syndrome points to bit " << s << " -> flipping it\n";
            h.cw[s] ^= 1;
            cout << "  corrected code word   : ";
            for (int pos = 1; pos <= h.totalBits; ++pos) cout << h.cw[pos];
            cout << "\n  recovered character   : " << printable(extractData(h))
                 << " (" << extractData(h) << ")"
                 << (extractData(h) == ch ? "   CORRECT" : "   WRONG") << "\n";
        } else {
            cout << "  uncorrectable error\n";
        }
    }
}

static int selfTest() {
    int failures = 0, checks = 0;
    for (int dataBits : {7, 8}) {
        int limit = 1 << dataBits;
        HammingCode probe = encode(0, dataBits);
        cout << "  " << dataBits << "-bit ASCII : " << probe.totalBits
             << "-bit code word (" << dataBits << " data + " << probe.parityBits
             << " parity), " << limit << " characters\n";
        for (int v = 0; v < limit; ++v) {
            HammingCode h = encode(v, dataBits);
            ++checks;
            if (syndromeOf(h.cw, h.totalBits) != 0) { ++failures; continue; }
            for (int pos = 1; pos <= h.totalBits; ++pos) {
                vector<int> rx = h.cw;
                rx[pos] ^= 1;
                ++checks;
                int s = syndromeOf(rx, h.totalBits);
                if (s != pos) { ++failures; continue; }
                rx[s] ^= 1;
                HammingCode fixed = h;
                fixed.cw = rx;
                if (extractData(fixed) != v) ++failures;
            }
        }
    }
    cout << "\n  " << checks << " checks, " << failures << " failure(s) -> "
         << (failures == 0 ? "PASS" : "FAIL") << "\n";
    return failures == 0 ? 0 : 1;
}

static void usage() {
    cout << "Usage:\n"
            "  exp03 [ -7 | --ascii7 ] [text] [error-position]\n"
            "  exp03 --selftest\n"
            "Examples:\n"
            "  exp03 A            encode 'A' (8-bit) and verify\n"
            "  exp03 A 5          flip bit 5 and correct it\n"
            "  exp03 -7 C 3       7-bit ASCII, flip bit 3\n";
}

int main(int argc, char** argv) {
    cout << "=================================================================\n";
    cout << "  EXPERIMENT 3 : HAMMING CODE (7 / 8-bit ASCII)\n";
    cout << "=================================================================\n";

    int dataBits = 8, argi = 1;
    if (argc > 1 && (string(argv[1]) == "-7" || string(argv[1]) == "--ascii7")) {
        dataBits = 7;
        argi = 2;
    }
    if (argc > argi && string(argv[argi]) == "--selftest") return selfTest();

    if (argc > argi) {
        string text = argv[argi];
        int errPos = (argc > argi + 1) ? atoi(argv[argi + 1]) : 0;
        for (unsigned char ch : text) demoChar(ch, dataBits, errPos);
        return 0;
    }

    usage();
    cout << "\nEnter text (blank line quits). Optional error position inside [brackets],\n"
            "for example:  HELLO [4]   -> flips bit 4 of every character\n";
    string line;
    while (true) {
        cout << "\ntext> ";
        if (!getline(cin, line)) break;
        if (line.empty() || line == "exit" || line == "quit") break;

        int errPos = 0;
        size_t open = line.find('['), close = line.find(']');
        if (open != string::npos && close != string::npos && close > open) {
            errPos = atoi(line.substr(open + 1, close - open - 1).c_str());
            line = line.substr(0, open) + line.substr(close + 1);
        }
        for (unsigned char ch : line) demoChar(ch, dataBits, errPos);
    }
    return 0;
}
