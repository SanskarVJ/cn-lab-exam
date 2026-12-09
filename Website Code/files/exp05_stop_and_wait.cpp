// ============================================================================
//  Experiment 05 - One-bit (Stop-and-Wait) ARQ of the sliding window protocol
//
//  Sender keeps one outstanding frame.  Frames carry a 1-bit sequence number
//  (0/1), so the receiver can recognise a duplicate.  If the frame, its ACK,
//  or the ACK path fails, the sender times out and retransmits.
//
//  Build : g++ -std=c++17 -O2 exp05_stop_and_wait.cpp -o exp05
//  Run   : exp05 [frames] [frame-loss] [corruption] [ack-loss] [seed]
//          exp05 8 0.20 0.10 0.15 42
// ============================================================================
#include <iostream>
#include <iomanip>
#include <random>
#include <string>
#include <cstdlib>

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
    int    frames    = (argc > 1) ? atoi(argv[1]) : 8;
    double frameLoss = (argc > 2) ? atof(argv[2]) : 0.20;
    double corrupt   = (argc > 3) ? atof(argv[3]) : 0.10;
    double ackLoss   = (argc > 4) ? atof(argv[4]) : 0.15;
    unsigned seed    = (argc > 5) ? (unsigned)strtoul(argv[5], nullptr, 10) : 42u;

    if (frames <= 0) { cerr << "frames must be > 0\n"; return 1; }

    Rng rng(seed);
    int delivered = 0;          // frames accepted by the receiver
    int transmissions = 0;      // every time a frame leaves the sender
    int retransmissions = 0;
    int lastAcceptedSeq = -1;
    int rounds = 0;

    cout << "=================================================================\n";
    cout << "  EXPERIMENT 5 : ONE-BIT (STOP-AND-WAIT) ARQ\n";
    cout << "=================================================================\n";
    cout << "  frames=" << frames << "  frame-loss=" << frameLoss
         << "  corruption=" << corrupt << "  ack-loss=" << ackLoss
         << "  seed=" << seed << "\n\n";

    while (delivered < frames && rounds < 10000) {
        ++rounds;
        int seq = delivered % 2;
        cout << "[" << setw(2) << rounds << "] SENDER  TX frame " << delivered
             << "  seq=" << seq << "\n";
        ++transmissions;

        if (rng.chance(frameLoss)) {
            cout << "       channel : frame lost\n";
            cout << "       sender  : timeout -> retransmit seq=" << seq << "\n\n";
            ++retransmissions;
            continue;
        }
        if (rng.chance(corrupt)) {
            cout << "       channel : frame corrupted, CRC fails\n";
            cout << "       receiver: discards frame, NAK/duplicate ACK\n";
            cout << "       sender  : timeout -> retransmit seq=" << seq << "\n\n";
            ++retransmissions;
            continue;
        }

        if (seq == lastAcceptedSeq) {
            cout << "       receiver: duplicate seq=" << seq << " -> discard, ACK repeated\n";
        } else {
            cout << "       receiver: frame " << delivered << " accepted, passed to upper layer\n";
            lastAcceptedSeq = seq;
        }

        cout << "       receiver: send ACK" << seq << "\n";
        if (rng.chance(ackLoss)) {
            cout << "       channel : ACK lost\n";
            cout << "       sender  : timeout -> retransmit frame " << delivered << "\n\n";
            ++retransmissions;
            continue;
        }

        cout << "       sender  : ACK" << seq << " received, window slides\n\n";
        if (seq != lastAcceptedSeq) lastAcceptedSeq = seq;
        ++delivered;
    }

    double efficiency = (transmissions > 0) ? 100.0 * frames / transmissions : 0.0;

    cout << "-----------------------------------------------------------------\n";
    cout << "  RESULT\n";
    cout << "-----------------------------------------------------------------\n";
    cout << "  frames delivered      : " << delivered << " / " << frames << "\n";
    cout << "  total transmissions   : " << transmissions << "\n";
    cout << "  retransmissions       : " << retransmissions << "\n";
    cout << "  avg. sends per frame  : " << fixed << setprecision(2)
         << (double)transmissions / frames << "\n";
    cout << "  link efficiency       : " << efficiency << " %  (useful frames / all frames)\n";
    cout << "\n  Stop-and-wait sends one frame per RTT, so efficiency falls as the\n";
    cout << "  bandwidth-delay product grows. Go-Back-N / Selective Repeat fix that.\n";
    return 0;
}
