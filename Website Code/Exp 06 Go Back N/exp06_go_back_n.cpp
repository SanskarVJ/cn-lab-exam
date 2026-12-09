// ============================================================================
//  Experiment 06 - Go-Back-N sliding window protocol (simulation)
//
//  Sender may keep up to N unacknowledged frames in flight.  The receiver
//  accepts frames strictly in order and sends a cumulative ACK.  When a frame
//  is lost/corrupted, the receiver discards everything that arrives after the
//  gap, and the sender retransmits the entire window from the lost frame.
//
//  Build : g++ -std=c++17 -O2 exp06_go_back_n.cpp -o exp06
//  Run   : exp06 [frames] [window] [loss] [corruption] [ack-loss] [seed]
//          exp06 10 4 0.20 0.05 0.10 7
// ============================================================================
#include <iostream>
#include <iomanip>
#include <random>
#include <string>
#include <vector>
#include <cstdlib>
#include <algorithm>

using namespace std;

struct Rng {
    mt19937 gen;
    explicit Rng(unsigned seed) : gen(seed) {}
    bool chance(double p) {
        if (p <= 0.0) return false;
        if (p >= 1.0) return true;
        return uniform_real_distribution<double>(0.0, 1.0)(gen) < p;
    }
};

int main(int argc, char** argv) {
    int    total     = (argc > 1) ? atoi(argv[1]) : 10;
    int    window    = (argc > 2) ? atoi(argv[2]) : 4;
    double loss      = (argc > 3) ? atof(argv[3]) : 0.20;
    double corrupt   = (argc > 4) ? atof(argv[4]) : 0.05;
    double ackLoss   = (argc > 5) ? atof(argv[5]) : 0.10;
    unsigned seed    = (argc > 6) ? (unsigned)strtoul(argv[6], nullptr, 10) : 7u;

    if (total <= 0 || window <= 0) { cerr << "frames and window must be > 0\n"; return 1; }

    Rng rng(seed);
    int base = 0;                 // oldest unacknowledged frame
    int receiverNext = 0;         // next frame the receiver expects
    int transmissions = 0, retransmissions = 0;
    int round = 0;

    vector<int> lastSent(total, -1);

    cout << "=================================================================\n";
    cout << "  EXPERIMENT 6 : GO-BACK-N SIMULATION  (window = " << window << ")\n";
    cout << "=================================================================\n";
    cout << "  frames=" << total << "  loss=" << loss << "  corruption=" << corrupt
         << "  ack-loss=" << ackLoss << "  seed=" << seed << "\n\n";

    while (base < total && round < 10000) {
        ++round;
        int end = min(total, base + window);

        cout << "Round " << setw(2) << round << "   base=" << base
             << "   window=[" << base << ".." << end - 1 << "]\n";

        vector<bool> arrived(total, false);

        for (int i = base; i < end; ++i) {
            bool retx = lastSent[i] >= 0;
            ++transmissions;
            if (retx) ++retransmissions;
            lastSent[i] = round;

            cout << "   S->R " << (retx ? "RETX" : "TX  ") << " frame " << i << " ... ";
            if (rng.chance(loss)) {
                cout << "LOST\n";
            } else if (rng.chance(corrupt)) {
                cout << "CORRUPTED, discarded\n";
            } else {
                cout << "received\n";
                arrived[i] = true;
            }
        }

        // ---- receiver: in-order delivery only -------------------------
        for (int i = base; i < end; ++i) {
            if (!arrived[i]) continue;
            if (i < receiverNext) {
                cout << "   R    frame " << i << " duplicate (already delivered), ignored\n";
            } else if (i == receiverNext) {
                cout << "   R    frame " << i << " accepted in order, delivered\n";
                ++receiverNext;
            } else {
                cout << "   R    frame " << i << " out of order -> discarded (GBN receiver)\n";
            }
        }
        // frames that were not transmitted this round but are buffered in order
        while (receiverNext < end && arrived[receiverNext]) {
            cout << "   R    frame " << receiverNext << " accepted in order, delivered\n";
            ++receiverNext;
        }

        // ---- cumulative ACK ------------------------------------------
        int ackNum = receiverNext - 1;
        if (ackNum >= base) {
            if (rng.chance(ackLoss)) {
                cout << "   R->S cumulative ACK " << ackNum << "  LOST\n";
                cout << "   S    timeout -> retransmit window from frame " << base << "\n";
            } else {
                cout << "   R->S cumulative ACK " << ackNum << "  -> base moves to " << receiverNext << "\n";
                base = receiverNext;
            }
        } else {
            cout << "   R->S duplicate ACK " << ackNum << " (no progress)\n";
            cout << "   S    timeout -> retransmit window from frame " << base << "\n";
        }
        cout << "\n";
    }

    double efficiency = transmissions ? 100.0 * total / transmissions : 0.0;
    cout << "-----------------------------------------------------------------\n";
    cout << "  RESULT\n";
    cout << "-----------------------------------------------------------------\n";
    cout << "  frames delivered    : " << receiverNext << " / " << total << "\n";
    cout << "  total transmissions : " << transmissions << "\n";
    cout << "  retransmissions     : " << retransmissions << "\n";
    cout << "  avg. sends per frame: " << fixed << setprecision(2)
         << (double)transmissions / total << "\n";
    cout << "  link efficiency     : " << efficiency << " %\n";
    cout << "\n  Go-Back-N wastes bandwidth: one lost frame forces N frames to be\n";
    cout << "  sent again.  Selective Repeat retransmits only the missing one.\n";
    return 0;
}
