// ============================================================================
//  Experiment 07 - Selective Repeat sliding window protocol (simulation)
//
//  The receiver keeps a buffer per window slot.  Frames that arrive out of
//  order are buffered and acknowledged individually, so the sender only
//  retransmits the frame that was actually lost.  Each frame has its own
//  timeout (modelled as "still unacknowledged at the next round").
//
//  Build : g++ -std=c++17 -O2 exp07_selective_repeat.cpp -o exp07
//  Run   : exp07 [frames] [window] [loss] [corruption] [ack-loss] [seed]
//          exp07 10 4 0.20 0.05 0.10 7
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
    int    total   = (argc > 1) ? atoi(argv[1]) : 10;
    int    window  = (argc > 2) ? atoi(argv[2]) : 4;
    double loss    = (argc > 3) ? atof(argv[3]) : 0.20;
    double corrupt = (argc > 4) ? atof(argv[4]) : 0.05;
    double ackLoss = (argc > 5) ? atof(argv[5]) : 0.10;
    unsigned seed  = (argc > 6) ? (unsigned)strtoul(argv[6], nullptr, 10) : 7u;

    if (total <= 0 || window <= 0) { cerr << "frames and window must be > 0\n"; return 1; }

    Rng rng(seed);
    int base = 0;                 // oldest unacknowledged frame
    int receiverNext = 0;         // next in-order frame expected
    int transmissions = 0, retransmissions = 0;
    int buffered = 0;             // out-of-order frames held by the receiver
    int round = 0;

    vector<int>  lastSent(total, -1);
    vector<bool> acked(total, false);
    vector<bool> bufferedAtReceiver(total, false);

    cout << "=================================================================\n";
    cout << "  EXPERIMENT 7 : SELECTIVE REPEAT SIMULATION  (window = " << window << ")\n";
    cout << "=================================================================\n";
    cout << "  frames=" << total << "  loss=" << loss << "  corruption=" << corrupt
         << "  ack-loss=" << ackLoss << "  seed=" << seed << "\n\n";

    while (base < total && round < 10000) {
        ++round;
        int end = min(total, base + window);

        cout << "Round " << setw(2) << round << "   base=" << base
             << "   window=[" << base << ".." << end - 1 << "]\n";

        for (int i = base; i < end; ++i) {
            if (acked[i]) continue;              // already acknowledged, do not resend
            bool retx = lastSent[i] >= 0;
            ++transmissions;
            if (retx) ++retransmissions;
            lastSent[i] = round;

            cout << "   S->R " << (retx ? "RETX" : "TX  ") << " frame " << i << " ... ";
            if (rng.chance(loss)) {
                cout << "LOST\n";
                continue;
            }
            if (rng.chance(corrupt)) {
                cout << "CORRUPTED, discarded\n";
                continue;
            }
            cout << "received\n";

            // ---- receiver side ----
            if (i < receiverNext) {
                cout << "   R    frame " << i << " duplicate -> re-send ACK" << i << "\n";
            } else if (i == receiverNext) {
                cout << "   R    frame " << i << " in order, delivered\n";
                ++receiverNext;
                while (receiverNext < total && bufferedAtReceiver[receiverNext]) {
                    cout << "   R    buffered frame " << receiverNext << " delivered\n";
                    bufferedAtReceiver[receiverNext] = false;
                    --buffered;
                    ++receiverNext;
                }
            } else {
                if (!bufferedAtReceiver[i]) {
                    bufferedAtReceiver[i] = true;
                    ++buffered;
                    cout << "   R    frame " << i << " out of order -> buffered (buffer=" << buffered << ")\n";
                } else {
                    cout << "   R    frame " << i << " duplicate in buffer -> re-send ACK" << i << "\n";
                }
            }

            // ---- individual ACK (may be lost) ----
            if (rng.chance(ackLoss)) {
                cout << "   R->S ACK " << i << " LOST\n";
            } else if (!acked[i]) {
                acked[i] = true;
                cout << "   R->S ACK " << i << " received by sender\n";
                while (base < total && acked[base]) ++base;
                cout << "   S    base slides to " << base << "\n";
            }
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
    cout << "  receiver buffer     : " << buffered << " frame(s) still held\n";
    cout << "\n  Selective Repeat needs sorting/buffering logic at the receiver but\n";
    cout << "  never retransmits a frame that already arrived correctly.\n";
    return 0;
}
