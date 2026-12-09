// Exp 11: TCP calculator SERVER (arithmetic + trigonometry). Run this first.
#include <iostream>
#include <sstream>
#include <string>
#include <cmath>
#include <cstring>
#ifdef _WIN32
  #include <winsock2.h>
  #include <ws2tcpip.h>
#else
  #include <sys/socket.h>
  #include <arpa/inet.h>
  #include <unistd.h>
  #define closesocket close
#endif
using namespace std;

string calculate(string text) {
    stringstream in(text), out;
    double a, b, ans; string op;
    if (isdigit(text[0]) || text[0] == '-' || text[0] == '.') {       // like: 12 + 5
        if (!(in >> a >> op >> b)) return "Error: write like 12 + 5";
        if (op == "+") ans = a + b;
        else if (op == "-") ans = a - b;
        else if (op == "*") ans = a * b;
        else if (op == "/") { if (b == 0) return "Error: divide by zero"; ans = a / b; }
        else return "Error: operator must be + - * /";
    } else {                                                          // like: sin 30
        if (!(in >> op >> a)) return "Error: write like sin 30";
        double x = a * 3.14159265358979 / 180;                        // degree to radian
        if (op == "sin") ans = sin(x);
        else if (op == "cos") ans = cos(x);
        else if (op == "tan") {
            if (fabs(cos(x)) < 1e-9) return "Error: tan is not defined here";
            ans = tan(x);
        }
        else return "Error: use sin, cos or tan";
        if (fabs(ans) < 1e-12) ans = 0;                               // remove tiny rounding error
    }
    out << "Answer = " << ans;
    return out.str();
}

int main() {
#ifdef _WIN32
    WSADATA w; WSAStartup(MAKEWORD(2,2), &w);     // needed only on Windows
#endif
    int s = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in a = {};
    a.sin_family = AF_INET;
    a.sin_port = htons(4545);
    a.sin_addr.s_addr = INADDR_ANY;
#ifndef _WIN32
    int on = 1; setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &on, sizeof(on));   // Linux: run again at once
#endif
    if (::bind(s, (sockaddr*)&a, sizeof(a)) < 0) { cout << "Bind failed\n"; return 1; }
    listen(s, 5);
    cout << "Calculator server waiting on port 4545...\n";
    int c = accept(s, 0, 0);

    char buf[200]; int n;
    while ((n = recv(c, buf, sizeof(buf) - 1, 0)) > 0) {
        buf[n] = 0;
        string ans = calculate(buf);
        cout << buf << "  ->  " << ans << "\n";
        send(c, ans.c_str(), ans.size(), 0);
    }
    cout << "Client disconnected\n";
    closesocket(c);
    closesocket(s);
    return 0;
}
