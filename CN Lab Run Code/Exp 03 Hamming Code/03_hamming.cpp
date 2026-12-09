// Exp 3: Hamming code for a 7-bit or 8-bit ASCII character (even parity)
#include <iostream>
#include <string>
using namespace std;

// character -> binary string of n bits
string toBits(char c, int n) {
    string s;
    for (int i = n - 1; i >= 0; i--) s += ((c >> i) & 1) ? '1' : '0';
    return s;
}

// XOR of all positions that contain a 1. Result 0 = no error, else = error position
int syndrome(string code) {            // code[1] is position 1, code[0] is unused
    int x = 0;
    for (size_t i = 1; i < code.size(); i++)
        if (code[i] == '1') x ^= i;
    return x;
}

string encode(string data) {
    int m = data.size(), r = 0;
    while ((1 << r) < m + r + 1) r++;          // 2^r >= m + r + 1
    string code(m + r + 1, '0');
    int j = 0;
    for (int i = 1; i <= m + r; i++)
        if ((i & (i - 1)) != 0) code[i] = data[j++];   // not a power of 2 -> data bit
    int x = syndrome(code);                    // tells which parity bits must be 1
    for (int k = 0; k < r; k++)
        if (x & (1 << k)) code[1 << k] = '1';
    return code;
}

string decode(string code) {                   // remove positions 1, 2, 4, 8 ...
    string d;
    for (size_t i = 1; i < code.size(); i++)
        if ((i & (i - 1)) != 0) d += code[i];
    return d;
}

int main() {
    char c; int n, e;
    cout << "Enter a character: ";           cin >> c;
    cout << "7-bit or 8-bit ASCII (7/8): ";  cin >> n;

    string data = toBits(c, n);
    string code = encode(data);
    cout << "\nSENDER\nASCII value of '" << c << "' = " << (int)c
         << "\nData bits     : " << data
         << "\nHamming code  : " << code.substr(1) << "  (" << code.size() - 1 << " bits)\n";

    cout << "\nPosition to corrupt (1-" << code.size() - 1 << ", 0 = no error): ";
    cin >> e;
    if (e >= 1 && e < (int)code.size()) code[e] = (code[e] == '0') ? '1' : '0';

    cout << "\nRECEIVER\nReceived code : " << code.substr(1) << "\n";
    int pos = syndrome(code);
    if (pos == 0) cout << "Syndrome = 0, no error\n";
    else if (pos < (int)code.size()) {
        cout << "Syndrome = " << pos << ", error at position " << pos << "\n";
        code[pos] = (code[pos] == '0') ? '1' : '0';
        cout << "Corrected code: " << code.substr(1) << "\n";
    } else { cout << "More than one bit in error, cannot correct\n"; return 0; }

    string d = decode(code);
    cout << "Data bits     : " << d << "\nCharacter     : " << (char)stoi(d, 0, 2) << "\n";
    return 0;
}
