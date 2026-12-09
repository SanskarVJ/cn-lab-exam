// ============================================================================
//  Experiment 11 - TCP calculator (arithmetic + trigonometry)
//
//  The client sends one text request per line, the server evaluates it and
//  replies with one line.  This is the classic "remote calculator" over
//  Berkeley sockets and shows the request/response nature of TCP.
//
//  Build (Windows/MinGW): g++ -std=c++17 -O2 exp11_tcp_calculator.cpp -o exp11 -lws2_32
//  Build (Linux/macOS)  : g++ -std=c++17 -O2 exp11_tcp_calculator.cpp -o exp11
//
//  Run:
//    exp11 server [port]
//    exp11 client <host> <port>                  (interactive)
//    exp11 client <host> <port> --expr "ADD 12 5"
//
//  Operations (angles in degrees):
//    ADD a b   SUB a b   MUL a b   DIV a b   MOD a b   POW a b
//    SQRT a    LOG a (base 10)   LN a   EXP a
//    SIN a  COS a  TAN a  ASIN a  ACOS a  ATAN a   (inverse -> degrees)
// ============================================================================
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>

#ifdef _WIN32
  #ifndef WIN32_LEAN_AND_MEAN
  #define WIN32_LEAN_AND_MEAN
  #endif
  #include <winsock2.h>
  #include <ws2tcpip.h>
  using socket_t = SOCKET;
  using socklen_type = int;
  constexpr socket_t BAD_SOCKET = INVALID_SOCKET;
  #define CLOSE_SOCKET closesocket
#else
  #include <arpa/inet.h>
  #include <netinet/in.h>
  #include <sys/socket.h>
  #include <unistd.h>
  using socket_t = int;
  using socklen_type = socklen_t;
  constexpr socket_t BAD_SOCKET = -1;
  #define CLOSE_SOCKET close
#endif

using namespace std;

static const uint16_t DEFAULT_PORT = 9090;
static const double PI = 3.14159265358979323846;

static bool netInit() {
#ifdef _WIN32
    WSADATA w;
    return WSAStartup(MAKEWORD(2, 2), &w) == 0;
#else
    return true;
#endif
}

static bool sendAll(socket_t s, const void* data, size_t len) {
    const char* p = static_cast<const char*>(data);
    while (len > 0) {
        int n = send(s, p, (int)len, 0);
        if (n <= 0) return false;
        p += n;
        len -= (size_t)n;
    }
    return true;
}

static bool sendLine(socket_t s, const string& line) {
    string out = line;
    out.push_back('\n');
    return sendAll(s, out.data(), out.size());
}

// Reads until '\n' (socket version of getline).
static bool recvLine(socket_t s, string& line) {
    line.clear();
    char c;
    while (true) {
        int n = recv(s, &c, 1, 0);
        if (n <= 0) return false;
        if (c == '\n') return true;
        if (c != '\r') line.push_back(c);
    }
}

static double toDegrees(double radians) { return radians * 180.0 / PI; }
static double toRadians(double degrees) { return degrees * PI / 180.0; }

static string fmt(double v) {
    if (isnan(v)) return "nan";
    if (isinf(v)) return v > 0 ? "+inf" : "-inf";
    ostringstream os;
    os << setprecision(10) << v;
    return os.str();
}

static string upper(string s) {
    for (char& c : s) c = (char)toupper((unsigned char)c);
    return s;
}

static string process(const string& request) {
    istringstream is(request);
    string op;
    if (!(is >> op)) return "ERR empty request";

    op = upper(op);
    double a = 0, b = 0;

    if (op == "HELP")
        return "OK ADD|SUB|MUL|DIV|MOD|POW a b, SQRT|LOG|LN|EXP a, SIN|COS|TAN|ASIN|ACOS|ATAN a (degrees)";

    if (op == "ADD" || op == "SUB" || op == "MUL" || op == "DIV" || op == "MOD" || op == "POW") {
        if (!(is >> a >> b)) return "ERR " + op + " needs two numbers";
        if (op == "ADD") return "OK " + fmt(a + b);
        if (op == "SUB") return "OK " + fmt(a - b);
        if (op == "MUL") return "OK " + fmt(a * b);
        if (op == "DIV") {
            if (b == 0) return "ERR division by zero";
            return "OK " + fmt(a / b);
        }
        if (op == "MOD") {
            if (b == 0) return "ERR modulo by zero";
            return "OK " + fmt(fmod(a, b));
        }
        return "OK " + fmt(pow(a, b));
    }

    if (!(is >> a)) return "ERR " + op + " needs one number";

    if (op == "SQRT") {
        if (a < 0) return "ERR sqrt of a negative number";
        return "OK " + fmt(sqrt(a));
    }
    if (op == "LOG") {
        if (a <= 0) return "ERR log of a non-positive number";
        return "OK " + fmt(log10(a));
    }
    if (op == "LN") {
        if (a <= 0) return "ERR ln of a non-positive number";
        return "OK " + fmt(log(a));
    }
    if (op == "EXP") return "OK " + fmt(exp(a));
    if (op == "SIN") return "OK " + fmt(sin(toRadians(a)));
    if (op == "COS") return "OK " + fmt(cos(toRadians(a)));
    if (op == "TAN") return "OK " + fmt(tan(toRadians(a)));
    if (op == "ASIN") {
        if (a < -1 || a > 1) return "ERR asin domain is [-1, 1]";
        return "OK " + fmt(toDegrees(asin(a)));
    }
    if (op == "ACOS") {
        if (a < -1 || a > 1) return "ERR acos domain is [-1, 1]";
        return "OK " + fmt(toDegrees(acos(a)));
    }
    if (op == "ATAN") return "OK " + fmt(toDegrees(atan(a)));

    return "ERR unknown operation '" + op + "' (send HELP)";
}

static void serveClient(socket_t c) {
    string line;
    while (recvLine(c, line)) {
        if (line.empty()) continue;
        string reply = process(line);
        cout << "  request: " << line << "\n  reply  : " << reply << "\n";
        if (!sendLine(c, reply)) break;
        if (upper(line) == "QUIT") break;
    }
    CLOSE_SOCKET(c);
}

static int runServer(int port) {
    socket_t srv = socket(AF_INET, SOCK_STREAM, 0);
    if (srv == BAD_SOCKET) { cerr << "socket() failed\n"; return 1; }
    int one = 1;
    setsockopt(srv, SOL_SOCKET, SO_REUSEADDR, (const char*)&one, sizeof(one));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons((uint16_t)port);

    if (bind(srv, (sockaddr*)&addr, sizeof(addr)) != 0) { cerr << "bind() failed\n"; return 1; }
    if (listen(srv, 5) != 0) { cerr << "listen() failed\n"; return 1; }

    cout << "TCP calculator server on 0.0.0.0:" << port
         << "  (angles in degrees, Ctrl+C to stop)\n";

    while (true) {
        sockaddr_in peer{};
        socklen_type plen = sizeof(peer);
        socket_t c = accept(srv, (sockaddr*)&peer, &plen);
        if (c == BAD_SOCKET) break;
        char ip[INET_ADDRSTRLEN] = "?";
        inet_ntop(AF_INET, &peer.sin_addr, ip, sizeof(ip));
        cout << "\n--- client " << ip << ":" << ntohs(peer.sin_port) << " ---\n";
        serveClient(c);
        cout << "--- client disconnected ---\n";
    }
    CLOSE_SOCKET(srv);
    return 0;
}

static socket_t connectTo(const string& host, int port) {
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons((uint16_t)port);

    if (inet_pton(AF_INET, host.c_str(), &addr.sin_addr) != 1) {
        addrinfo hints{}, *res = nullptr;
        hints.ai_family = AF_INET;
        hints.ai_socktype = SOCK_STREAM;
        if (getaddrinfo(host.c_str(), nullptr, &hints, &res) != 0 || !res) {
            cerr << "cannot resolve " << host << "\n";
            return BAD_SOCKET;
        }
        addr.sin_addr = ((sockaddr_in*)res->ai_addr)->sin_addr;
        freeaddrinfo(res);
    }

    socket_t s = socket(AF_INET, SOCK_STREAM, 0);
    if (s == BAD_SOCKET) return BAD_SOCKET;
    if (connect(s, (sockaddr*)&addr, sizeof(addr)) != 0) {
        cerr << "connect() failed - start the server first\n";
        CLOSE_SOCKET(s);
        return BAD_SOCKET;
    }
    return s;
}

static int runClient(const string& host, int port, const string& singleExpr) {
    socket_t s = connectTo(host, port);
    if (s == BAD_SOCKET) return 1;

    if (!singleExpr.empty()) {
        sendLine(s, singleExpr);
        string reply;
        if (recvLine(s, reply)) cout << singleExpr << "  =>  " << reply << "\n";
        CLOSE_SOCKET(s);
        return 0;
    }

    cout << "Connected. Type an expression (ADD 12 5, SIN 30, ...).\n"
            "Type HELP for the operation list, QUIT to exit.\n";
    string line;
    while (true) {
        cout << "calc> ";
        if (!getline(cin, line)) break;
        if (line.empty()) continue;
        if (!sendLine(s, line)) break;
        string reply;
        if (!recvLine(s, reply) || upper(reply) == "OK BYE") {
            cout << "server closed the connection\n";
            break;
        }
        cout << "     " << reply << "\n";
        if (upper(line) == "QUIT") break;
    }
    CLOSE_SOCKET(s);
    return 0;
}

int main(int argc, char** argv) {
    cout << "=================================================================\n";
    cout << "  EXPERIMENT 11 : TCP CALCULATOR (ARITHMETIC + TRIGONOMETRY)\n";
    cout << "=================================================================\n";

    if (!netInit()) { cerr << "Winsock init failed\n"; return 1; }
    if (argc < 2) {
        cout << "Usage:\n  exp11 server [port]\n"
                "  exp11 client <host> <port>\n"
                "  exp11 client <host> <port> --expr \"ADD 12 5\"\n";
        return 1;
    }

    string mode = argv[1];
    if (mode == "server") return runServer(argc > 2 ? atoi(argv[2]) : DEFAULT_PORT);

    if (mode == "client") {
        if (argc < 4) { cerr << "client needs <host> <port>\n"; return 1; }
        string host = argv[2];
        int port = atoi(argv[3]);
        string expr;
        if (argc > 4 && string(argv[4]) == "--expr" && argc > 5) expr = argv[5];
        return runClient(host, port, expr);
    }

    cerr << "unknown mode\n";
    return 1;
}
