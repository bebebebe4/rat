// C++20, Windows x64, ixwebsocket + wss://, MSVC
// cmake -S agent -B agent/build && cmake --build agent/build --config Release
#include <winsock2.h>
#include <windows.h>
#include <ixwebsocket/IXWebSocket.h>
#include <ixwebsocket/IXNetSystem.h>
#include <string>
#include <sstream>
#include <atomic>
#include <thread>
#include <vector>
#include <cstdio>

static const std::string WSS_URL = "wss://rcosmos.onrender.com/ws?role=client";
static std::atomic<bool> running{true};
static ix::WebSocket webSocket;

static std::string run_cmd(const std::string& cmd) {
    FILE* f = _popen(("cmd.exe /c " + cmd + " 2>&1").c_str(), "r");
    if (!f) return "popen failed";
    std::string out; char buf[4096];
    while (fgets(buf, sizeof(buf), f)) out += buf;
    _pclose(f);
    return out;
}

static std::string esc(const std::string& s) {
    std::string o;
    for (char c : s) {
        if (c == '"' || c == '\\') o.push_back('\\');
        if (c == '\n') o += "\\n";
        else if (c == '\r') o += "\\r";
        else if (c == '\t') o += "\\t";
        else o.push_back(c);
    }
    return o;
}

static std::string find_val(const std::string& json, const std::string& key) {
    size_t p = json.find("\"" + key + "\"");
    if (p == std::string::npos) return "";
    p = json.find(':', p); if (p == std::string::npos) return "";
    p = json.find('"', p); if (p == std::string::npos) return "";
    size_t e = json.find('"', p + 1);
    if (e == std::string::npos) return "";
    return json.substr(p + 1, e - p - 1);
}

static void click(int x, int y) {
    SetCursorPos(x, y);
    mouse_event(MOUSEEVENTF_LEFTDOWN, 0, 0, 0, 0);
    mouse_event(MOUSEEVENTF_LEFTUP, 0, 0, 0, 0);
}

static void press_key(const std::string& key) {
    if (key == "Enter") keybd_event(VK_RETURN, 0, 0, 0), keybd_event(VK_RETURN, 0, KEYEVENTF_KEYUP, 0);
    else if (key == "Backspace") keybd_event(VK_BACK, 0, 0, 0), keybd_event(VK_BACK, 0, KEYEVENTF_KEYUP, 0);
    else if (key == "Tab") keybd_event(VK_TAB, 0, 0, 0), keybd_event(VK_TAB, 0, KEYEVENTF_KEYUP, 0);
    else if (key == "Escape") keybd_event(VK_ESCAPE, 0, 0, 0), keybd_event(VK_ESCAPE, 0, KEYEVENTF_KEYUP, 0);
    else if (key.size() == 1) {
        SHORT vk = VkKeyScanA(key[0]);
        if (vk != -1) {
            keybd_event((BYTE)vk, 0, 0, 0);
            keybd_event((BYTE)vk, 0, KEYEVENTF_KEYUP, 0);
        }
    }
}

static void handle_cmd(const std::string& json) {
    std::string op = find_val(json, "op");
    std::string result;
    bool ok = true;

    if (op == "exec") {
        result = run_cmd(find_val(json, "cmd"));
    } else if (op == "sysinfo") {
        char host[256]; DWORD sz = sizeof(host); GetComputerNameA(host, &sz);
        char user[256]; DWORD usz = sizeof(user); GetUserNameA(user, &usz);
        result = std::string("host=") + host + " user=" + user;
    } else if (op == "open_url") {
        ShellExecuteA(nullptr, "open", find_val(json, "url").c_str(), nullptr, nullptr, SW_SHOWNORMAL);
        result = "ok";
    } else if (op == "lock") {
        LockWorkStation();
        result = "locked";
    } else if (op == "msg") {
        MessageBoxA(nullptr, find_val(json, "text").c_str(), "notice", MB_OK);
        result = "shown";
    } else if (op == "mouse") {
        int x = atoi(find_val(json, "x").c_str());
        int y = atoi(find_val(json, "y").c_str());
        click(x, y);
        result = "clicked";
    } else if (op == "key") {
        press_key(find_val(json, "key"));
        result = "sent";
    } else {
        ok = false;
        result = "unknown_op";
    }

    std::string reply = "{\"type\":\"result\",\"op\":\"" + esc(op) +
                        "\",\"ok\":" + (ok ? "true" : "false") +
                        ",\"data\":\"" + esc(result) + "\"}";
    webSocket.send(reply);
}

int main() {
    ix::initNetSystem();

    webSocket.setUrl(WSS_URL);
    webSocket.setOnMessageCallback([](const ix::WebSocketMessagePtr& msg) {
        if (msg->type == ix::WebSocketMessageType::Open) {
            webSocket.send("{\"type\":\"hello\",\"role\":\"client\",\"ua\":\"agent-win\",\"host\":\"win\"}");
        } else if (msg->type == ix::WebSocketMessageType::Message) {
            if (msg->str.find("\"type\":\"cmd\"") != std::string::npos) {
                handle_cmd(msg->str);
            }
        }
    });

    webSocket.start();
    while (running) {
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }
    webSocket.stop();
    ix::uninitNetSystem();
    return 0;
}
