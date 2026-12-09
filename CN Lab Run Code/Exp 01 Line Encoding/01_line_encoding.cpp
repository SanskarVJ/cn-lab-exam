// Exp 1: Unipolar NRZ, Polar NRZ-L, NRZ-I, Bipolar AMI, Manchester, Differential Manchester
#include <iostream>
#include <string>
#include <vector>
using namespace std;

// Every bit is stored as TWO half-bit levels: +1 = +V, 0 = 0V, -1 = -V
vector<int> encode(string bits, int type) {
    vector<int> s;
    int last = -1;          // level before the first bit (for NRZ-I and Diff. Manchester)
    int ami = -1;           // polarity of the previous '1' (for AMI)
    for (char b : bits) {
        int first, second;
        if (type == 1) {                        // Unipolar NRZ: 1 = +V, 0 = 0V
            first = second = (b == '1') ? 1 : 0;
        } else if (type == 2) {                 // Polar NRZ-L: 1 = +V, 0 = -V
            first = second = (b == '1') ? 1 : -1;
        } else if (type == 3) {                 // NRZ-I: 1 = invert, 0 = no change
            if (b == '1') last = -last;
            first = second = last;
        } else if (type == 4) {                 // Bipolar AMI: 0 = 0V, 1 = +V and -V by turns
            if (b == '1') { ami = -ami; first = second = ami; }
            else first = second = 0;
        } else if (type == 5) {                 // Manchester (IEEE 802.3): 1 = low-high, 0 = high-low
            first  = (b == '1') ? -1 : 1;
            second = -first;
        } else {                                // Diff. Manchester: 0 = change at start, 1 = no change
            first  = (b == '0') ? -last : last;
            second = -first;                    // always a change in the middle
            last   = second;
        }
        s.push_back(first);
        s.push_back(second);
    }
    return s;
}

void draw(string bits, vector<int> s) {
    cout << "\n      ";
    for (char b : bits) cout << "   " << b << "    ";
    cout << "\n";
    string name[3] = {"  +V  ", "   0  ", "  -V  "};
    for (int row = 1; row >= -1; row--) {
        cout << name[1 - row];
        for (size_t i = 0; i < s.size(); i++) {
            bool change = i > 0 && s[i] != s[i-1] &&
                          row <= max(s[i], s[i-1]) && row >= min(s[i], s[i-1]);
            cout << (change ? '|' : (i > 0 && s[i] == row && s[i-1] == row ? '_' : ' '));
            cout << (s[i] == row ? "___" : "   ");
        }
        cout << "\n";
    }
}

int main() {
    string names[] = {"", "Unipolar NRZ", "Polar NRZ-L", "NRZ-I (Inverted)",
                      "Bipolar AMI", "Manchester", "Differential Manchester"};
    string bits;
    cout << "Enter binary data: ";
    cin >> bits;
    for (char b : bits)
        if (b != '0' && b != '1') { cout << "Only 0 and 1 allowed\n"; return 1; }

    int ch;
    do {
        cout << "\n";
        for (int i = 1; i <= 6; i++) cout << i << ". " << names[i] << "\n";
        cout << "7. Show all\n0. Exit\nChoice: ";
        if (!(cin >> ch)) break;
        for (int i = 1; i <= 6; i++)
            if (ch == i || ch == 7) {
                cout << "\n--- " << names[i] << " ---";
                draw(bits, encode(bits, i));
            }
    } while (ch != 0);
    return 0;
}
