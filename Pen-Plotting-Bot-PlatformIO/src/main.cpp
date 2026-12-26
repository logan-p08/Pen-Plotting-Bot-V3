#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include "motion.h"
#include "drawing.h"
#include "network_config.h"

extern const char page[] asm("_binary_web_interface_html_start");
WebServer server(80);
enum Job { None, Drawing, Circle };
Job job = None;
size_t pointIndex;
bool lowerAtStart;
const char* message = "Ready";
constexpr size_t pathSize = sizeof(drawing::points) / sizeof(drawing::points[0]);

void advanceJob() {
    using namespace motion;
    if (*fault) {
        job = None;
        message = fault;
    }
    if (!enabled || mode != Idle || job == None) return;
    if (lowerAtStart) {
        setPen(true);
        lowerAtStart = false;
    }
    size_t count = job == Circle ? 51 : pathSize;
    if (pointIndex == count) {
        setPen(false);
        if (job == Drawing) move(0, 0);
        job = None;
        message = "Path finished";
        return;
    }
    int x, y;
    bool start;
    if (job == Circle) {
        double angle = 2 * PI * pointIndex / 50;
        x = lround((100 + 50 * cos(angle)) * 40);
        y = lround((100 + 50 * sin(angle)) * 40);
        start = pointIndex == 0;
    } else {
        auto p = drawing::points[pointIndex];
        x = (p.x100 * 2 + 2) / 5;
        y = (p.y100 * 2 + 2) / 5;
        start = p.start;
    }
    setPen(!start);
    lowerAtStart = start;
    move(x, y);
    ++pointIndex;
}

void reply(int code, const char* body) { server.send(code, "text/plain", body); }

void command() {
    using namespace motion;
    String cmd = server.arg("cmd");
    if (cmd == "stop" || cmd == "enable") {
        enable(cmd == "enable");
        return reply(200, enabled ? "Motors enabled" : "Paused. Enable Motors resumes motion.");
    }
    if (!enabled) return reply(409, "Enable motors first.");
    if (cmd == "pen-up" || cmd == "pen-down") {
        setPen(cmd == "pen-down");
        return reply(200, penDown ? "Pen down" : "Pen up");
    }
    if (mode != Idle || job != None) return reply(409, "Robot busy");
    if (cmd == "auto-home") {
        home();
        message = "Homing";
        return reply(202, message);
    }
    if (*fault) return reply(409, fault);
    if (cmd == "start" || cmd == "circle") {
        job = cmd == "start" ? Drawing : Circle;
        if (job == Drawing) {
            for (auto p : drawing::points) {
                if (p.x100 > 16500 || p.y100 > 29210) {
                    job = None;
                    return reply(400, "Drawing exceeds the robot travel.");
                }
            }
        }
        pointIndex = 0;
        lowerAtStart = false;
        setPen(false);
        if (!known[0] || !known[1] || position[0] || position[1]) home();
        message = "Running";
        return reply(202, message);
    }
    if (cmd == "move") {
        String direction = server.arg("dir"), amount = server.arg("steps");
        if (direction.length() != 1 || direction[0] < '0' || direction[0] > '3' ||
            !amount.length() || amount.length() > 4) return reply(400, "Invalid jog");
        for (unsigned i = 0; i < amount.length(); ++i)
            if (!isDigit(amount[i])) return reply(400, "Invalid step count");
        int steps = amount.toInt(), dir = direction[0] - '0';
        if (steps < 1 || steps > 2000) return reply(400, "Use 1 to 2000 steps.");
        jog(dir < 2 ? 1 : 0, steps * 8 * (dir == 1 || dir == 2 ? -1 : 1));
        message = "Jog";
        return reply(202, "Jog accepted");
    }
    reply(400, "Unknown command");
}

void status() {
    using namespace motion;
    String body = "[";
    for (int i = 0; i < 2; ++i) {
        body += "\"";
        body += known[i] ? String(position[i] / 40.0, 3) + " mm" : String("Unhomed");
        body += "\",";
    }
    body += penDown ? "\"Down\"," : "\"Up\",";
    body += enabled ? "\"Enabled\"," : "\"Paused\",";
    body += "\"";
    body += *fault ? fault : mode == HomeX || mode == HomeY ? "Homing" :
            job != None ? "Running" : mode == Line ? "Moving" : "Idle";
    body += "\"]";
    server.send(200, "application/json", body);
}

void setup() {
    Serial.begin(115200);
    motion::begin();
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.begin(wifiSsid, wifiPassword[0] ? wifiPassword : nullptr);
    server.on("/", HTTP_GET, [] { server.send_P(200, "text/html", page); });
    server.on("/status", HTTP_GET, status);
    server.on("/command", HTTP_POST, command);
    server.begin();
}

void loop() {
    static bool online;
    bool connected = WiFi.status() == WL_CONNECTED;
    if (connected && !online) {
        Serial.print("Open http://");
        Serial.println(WiFi.localIP());
    }
    online = connected;
    if (online) server.handleClient();
    motion::tick();
    advanceJob();
}
