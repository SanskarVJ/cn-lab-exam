// Exp 4: CRC error detection, and correction of a single-bit error
#include <iostream>
#include <string>
using namespace std;

// Modulo-2 division: returns the remainder (generator length - 1 bits)
string divide(string bits, string gen) {
    int g = gen.size();
    for (size_t i = 0; i + g <= bits.size(); i++)
        if (bits[i] == '1')
            for (int j = 0; j < g; j++)
                bits[i + j] = (bits[i + j] == gen[j]) ? '0' : '1';   // XOR
    return bits.substr(bits.size() - (g - 1));
}

bool isZero(string s) { return s.find('1') == string::npos; }

int main() {
    string data, gen; int e;
    cout << "Enter data bits  : ";  cin >> data;
    cout << "Enter generator  : ";  cin >> gen;          // e.g. 10011 = x^4 + x + 1
    int r = gen.size() - 1;
    if (r < 1 || gen[0] != '1') { cout << "Generator must start with 1\n"; return 1; }

    string crc = divide(data + string(r, '0'), gen);     // append r zeros and divide
    string frame = data + crc;
    cout << "\nSENDER\nAfter adding " << r << " zeros : " << data + string(r, '0')
         << "\nRemainder (CRC)     : " << crc
         << "\nTransmitted frame   : " << frame << "\n";

    cout << "\nPosition to corrupt (1-" << frame.size() << ", 0 = no error): ";
    cin >> e;
    if (e >= 1 && e <= (int)frame.size()) frame[e-1] = (frame[e-1] == '0') ? '1' : '0';

    string rem = divide(frame, gen);
    cout << "\nRECEIVER\nReceived frame      : " << frame
         << "\nRemainder           : " << rem << "\n";
    if (isZero(rem)) {
        cout << "Remainder is zero, frame accepted\nData = " << frame.substr(0, data.size()) << "\n";
        return 0;
    }
    cout << "Remainder is not zero, ERROR DETECTED\n";

    // Correction: flip one bit at a time, the right flip makes the remainder zero
    int count = 0, pos = 0;
    for (size_t i = 0; i < frame.size(); i++) {
        string t = frame;
        t[i] = (t[i] == '0') ? '1' : '0';
        if (isZero(divide(t, gen))) { count++; pos = i + 1; }
    }
    if (count == 1) {
        frame[pos-1] = (frame[pos-1] == '0') ? '1' : '0';
        cout << "Single-bit error at position " << pos << " corrected\nCorrected frame     : "
             << frame << "\nData = " << frame.substr(0, data.size()) << "\n";
    } else cout << "Cannot locate the bit, ask the sender to retransmit\n";
    return 0;
}
