// ============================================================================
//  Experiment 01 - Line Coding Schemes
//  (a) Unipolar NRZ, Polar NRZ
//  (b) NRZ-Inverted (NRZ-I), Bipolar AMI
//  (c) Manchester, Differential Manchester
//
//  Build : g++ -std=c++17 -O2 exp01_line_coding.cpp -o exp01
//  Run   : exp01                 (interactive)
//          exp01 1011001         (one-shot, all schemes)
// ============================================================================
#include <iostream>
#include <string>
#include <vector>
#include <cctype>

using namespace std;

// Keep only '0' and '1' characters from whatever the user typed.
static string cleanBits(const string& raw) {
    string bits;
    for (char c : raw)
        if (c == '0' || c == '1') bits.push_back(c);
    return bits;
}

// Every encoder returns one level per half-bit: -1 (low), 0 (zero), +1 (high).
// Two samples per bit keeps every waveform on the same time axis.

static vector<int> unipolarNRZ(const string& b) {
    vector<int> s;
    for (char c : b) {
        int lvl = (c == '1') ? 1 : 0;
        s.push_back(lvl);
        s.push_back(lvl);
    }
    return s;
}

static vector<int> polarNRZ(const string& b) {
    vector<int> s;
    for (char c : b) {
        int lvl = (c == '1') ? 1 : -1;
        s.push_back(lvl);
        s.push_back(lvl);
    }
    return s;
}

static vector<int> nrzInverted(const string& b) {
    vector<int> s;
    int level = -1;                       // start at low
    for (char c : b) {
        if (c == '1') level = -level;     // 1 => invert, 0 => hold
        s.push_back(level);
        s.push_back(level);
    }
    return s;
}

static vector<int> bipolarAMI(const string& b) {
    vector<int> s;
    int last = 1;                         // so the first 1 becomes +1
    for (char c : b) {
        int lvl;
        if (c == '1') { last = -last; lvl = last; }
        else            lvl = 0;
        s.push_back(lvl);
        s.push_back(lvl);
    }
    return s;
}

// IEEE 802.3 convention: 0 = high-to-low, 1 = low-to-high.
static vector<int> manchester(const string& b) {
    vector<int> s;
    for (char c : b) {
        if (c == '0') { s.push_back(1);  s.push_back(-1); }
        else          { s.push_back(-1); s.push_back(1);  }
    }
    return s;
}

// A transition always happens mid-bit; a transition at the bit start means 0.
static vector<int> differentialManchester(const string& b) {
    vector<int> s;
    int level = -1;
    for (char c : b) {
        if (c == '0') level = -level;     // 0 => extra transition at bit start
        s.push_back(level);
        level = -level;                   // mid-bit transition, always
        s.push_back(level);
    }
    return s;
}

static void plot(const string& title, const string& bits, const vector<int>& sig,
                 const string& rule) {
    const int CELL = 4;                   // characters per half-bit
    const string bar(bits.size() * 2 * CELL + 1, '-');

    cout << "\n" << title << "\n";
    cout << "   +" << bar << "+\n";
    for (int level : {1, 0, -1}) {
        cout << (level == 1 ? " +1" : (level == 0 ? "  0" : " -1")) << " |";
        size_t idx = 0;
        for (size_t b = 0; b < bits.size(); ++b)
            for (int half = 0; half < 2; ++half, ++idx)
                cout << string(CELL, sig[idx] == level ? '#' : ' ');
        cout << "|\n";
    }
    cout << "   +" << bar << "+\n     ";
    for (char c : bits) cout << "   " << c << "    ";
    cout << "\n   rule: " << rule << "\n";
}

static void showAll(const string& bits) {
    cout << "\n=========================================================================\n";
    cout << " Input bit stream : " << bits << "\n";
    cout << "=========================================================================\n";

    plot("(1a) UNIPOLAR NRZ", bits, unipolarNRZ(bits), "1 -> +V, 0 -> 0 V");
    plot("(1a) POLAR NRZ", bits, polarNRZ(bits), "1 -> +V, 0 -> -V");
    plot("(1b) NRZ INVERTED (NRZ-I)", bits, nrzInverted(bits), "1 -> invert, 0 -> no change");
    plot("(1b) BIPOLAR AMI", bits, bipolarAMI(bits), "1 -> alternating +V/-V, 0 -> 0 V");
    plot("(1c) MANCHESTER", bits, manchester(bits), "0 -> high-to-low, 1 -> low-to-high");
    plot("(1c) DIFFERENTIAL MANCHESTER", bits, differentialManchester(bits),
         "always a mid-bit transition; transition at bit start = 0");
}

int main(int argc, char** argv) {
    cout << "=================================================================\n";
    cout << "  EXPERIMENT 1 : LINE CODING SCHEMES\n";
    cout << "  unipolar / polar NRZ, NRZ-I, AMI, Manchester, Diff. Manchester\n";
    cout << "=================================================================\n";

    if (argc > 1) {
        string bits = cleanBits(argv[1]);
        if (bits.empty()) {
            cerr << "No bits found in '" << argv[1] << "'.\n";
            return 1;
        }
        showAll(bits);
        return 0;
    }

    cout << "Enter a binary string (e.g. 1011001), blank line or 'exit' to quit.\n";
    string line;
    while (true) {
        cout << "\nbits> ";
        if (!getline(cin, line)) break;
        if (line == "exit" || line == "quit") break;
        string bits = cleanBits(line);
        if (bits.empty()) {
            if (!line.empty()) cout << "  (no 0/1 characters found)\n";
            continue;
        }
        showAll(bits);
    }
    return 0;
}
