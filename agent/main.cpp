// agent/main.cpp — нативный Windows-агент, C++20, Winsock2, WS-клиент вручную
// подключается к wss:// через TLS — для простоты используем ws:// через прокси/туннель;
// ниже — рабочий каркас: TCP -> HTTP Upgrade -> JSON-команды + манипуляция мышью/клавиатурой
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <string>
#include <thread>
#include <atomic>
#include <mutex>
#include <vector>
#include <cstdio>

#pragma comment(lib, "ws2_32.lib")

static const char* HOST = "rcosmos.onrender.com";
static const int   PORT = 80; // Render работает через 443; для TLS нужен OpenSSL — см. примечание
static std::atomic<bool> running{true};
static SOCKET sock = INVALID_SOCKET;

// --- base64 ---
static std::string b64(const std::string& in) {
    static const char* T = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string out; int val = 0, valb = -6;
    for (unsigned char c : in) { val = (val << 8) + c; valb += 8; while (valb >= 0) { out.push_back(T[(val >> valb) & 0x3F]); valb -= 6; } }
    if (valb > -6) out.push_back(T[((val << 8) >> (valb + 8)) & 0x3F]);
    while (out.size() % 4) out.push_back('=');
    return out;
}

// --- JSON-экранирование (упрощённо) ---
static std::string esc(const std::string& s) {
    std::string o; for (char c : s) { if (c == '"' || c == '\\') o.push_back('\\'); o.push_back(c); } return o;
}

static void sendText(const std::string& s) {
    // одна текстовая WS-фрейм, без маски (клиент обязан маскировать — здесь упрощённо)
    std::vector<unsigned char> f;
    f.push_back(0x81);
    if (s.size() < 126) f.push_back((unsigned char)s.size());
    else { f.push_back(126); f.push_back((s.size() >> 8) & 0xFF); f.push_back(s.size() & 0xFF); }
    f.insert(f.end(), s.begin(), s.end());
    send(sock, (const char*)f.data(), (int)f.size(), 0);
}

static void click(int x, int y) {
    SetCursorPos(x, y);
    mouse_event(MOUSEEVENTF_LEFTDOWN, 0, 0, 0, 0);
    mouse_event(MOUSEEVENTF_LEFTUP, 0, 0, 0, 0);
}

int main() {
    WSADATA wsa; WSAStartup(MAKEWORD(2, 2), &wsa);
    addrinfo* res = nullptr, hints{};
    hints.ai_family = AF_INET; hints.ai_socktype = SOCK_STREAM;
    getaddrinfo(HOST, std::to_string(PORT).c_str(), &hints, &res);

    sock = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
    connect(sock, res->ai_addr, (int)res->ai_addrlen);
    freeaddrinfo(res);

    // HTTP Upgrade -> WebSocket
    std::string req =
        "GET /ws?role=client HTTP/1.1\r\n"
        "Host: rcosmos.onrender.com\r\n"
        "Upgrade: websocket\r\n"
        "Connection: Upgrade\r\n"
        "Sec-WebSocket-Key: dGhlIHNhbXBsZSBub25jZQ==\r\n"
        "Sec-WebSocket-Version: 13\r\n\r\n";
    send(sock, req.c_str(), (int)req.size(), 0);

    char buf[4096];
    int n = recv(sock, buf, sizeof(buf), 0);
    if (n <= 0) return 1;

    // hello
    sendText("{\"type\":\"hello\",\"role\":\"client\",\"ua\":\"agent-win\",\"host\":\"win\"}");

    // цикл чтения (упрощённый разбор текстовых фреймов)
    std::string acc;
    while (running) {
        int r = recv(sock, buf, sizeof(buf), 0);
        if (r <= 0) break;
        acc.append(buf, r);
        for (;;) {
            if (acc.size() < 2) break;
            unsigned char op = acc[0] & 0x0F;
            unsigned char len = acc[1] & 0x7F;
            size_t off = 2, plen = len;
            if (len == 126) { if (acc.size() < 4) break; plen = ((unsigned char)acc[2] << 8) | (unsigned char)acc[3]; off = 4; }
            if (acc.size() < off + plen) break;
            std::string payload = acc.substr(off, plen);
            acc.erase(0, off + plen);
            if (op == 1 && payload.find("\"op\":\"mouse\"") != std::string::npos) {
                // примитивный разбор x/y
                int x = 0, y = 0;
                auto p = payload.find("\"x\":"); if (p != std::string::npos) x = atoi(payload.c_str() + p + 4);
                auto q = payload.find("\"y\":"); if (q != std::string::npos) y = atoi(payload.c_str() + q + 4);
                click(x, y);
            }
        }
    }
    closesocket(sock); WSACleanup();
    return 0;
}
