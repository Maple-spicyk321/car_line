#include <WiFi.h>
#include <WebServer.h>

const char* ssid = "L5-01";
const char* password = "20202020";
WebServer server(80);

const int ENA = 18; const int IN1 = 25; const int IN2 = 26; 
const int ENB = 19; const int IN3 = 27; const int IN4 = 14; 
const int SENSOR_LEFT = 32;
const int SENSOR_RIGHT = 33;

int speedManual = 250; 
int speedAuto = 200;
int speedWobble = 100;
bool isAutoMode = false; 
int currentState = 0; 

#define LEFT_MOTOR_F1 LOW
#define LEFT_MOTOR_F2 HIGH
#define RIGHT_MOTOR_F3 HIGH
#define RIGHT_MOTOR_F4 LOW

const char* htmlPage = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0, maximum-scale=1.0, user-scalable=no">
  <title>Điều Khiển Xe ESP32</title>
  <style>
    body { text-align: center; font-family: Arial, sans-serif; background-color: #222; color: white; margin-top: 20px; user-select: none; }
    h1 { color: #00ffcc; }
    .pad { display: grid; grid-template-columns: repeat(3, 80px); gap: 15px; justify-content: center; margin-top: 20px; }
    .btn { width: 80px; height: 80px; font-size: 20px; font-weight: bold; border-radius: 15px; background: #333; color: white; border: 2px solid #555; cursor: pointer; }
    .btn:active { background: #00ffcc; color: black; }
    .empty { background: transparent; border: none; }
    .btn-auto { margin-top: 30px; width: 270px; height: 60px; font-size: 18px; border-radius: 10px; background: #ff4444; color: white; font-weight: bold; border: none; cursor: pointer; }
    .btn-auto.active { background: #00cc00; }
  </style>
</head>
<body>
  <h1>XE ESP32 - ZIGZAG MẠNH</h1>
  <button id="autoBtn" class="btn-auto" onclick="toggleAuto()">Chế Độ Dò Line: ĐANG TẮT</button>
  <div class="pad">
    <div class="empty"></div>
    <button class="btn" ontouchstart="cmd('F')" ontouchend="cmd('S')" onmousedown="cmd('F')" onmouseup="cmd('S')">Tiến</button>
    <div class="empty"></div>
    <button class="btn" ontouchstart="cmd('L')" ontouchend="cmd('S')" onmousedown="cmd('L')" onmouseup="cmd('S')">Trái</button>
    <button class="btn" onmousedown="cmd('S')" ontouchstart="cmd('S')">Dừng</button>
    <button class="btn" ontouchstart="cmd('R')" ontouchend="cmd('S')" onmousedown="cmd('R')" onmouseup="cmd('S')">Phải</button>
    <div class="empty"></div>
    <button class="btn" ontouchstart="cmd('B')" ontouchend="cmd('S')" onmousedown="cmd('B')" onmouseup="cmd('S')">Lùi</button>
    <div class="empty"></div>
  </div>
  <script>
    let autoMode = false;
    function cmd(action) { if(!autoMode) fetch('/' + action); }
    function toggleAuto() {
      autoMode = !autoMode;
      let btn = document.getElementById("autoBtn");
      if(autoMode) {
        btn.innerHTML = "Chế Độ Dò Line: ĐANG BẬT";
        btn.classList.add("active");
        fetch('/AUTO_ON');
      } else {
        btn.innerHTML = "Chế Độ Dò Line: ĐANG TẮT";
        btn.classList.remove("active");
        fetch('/AUTO_OFF');
      }
    }
  </script>
</body>
</html>
)rawliteral";

void moveMotors(int stateIN1, int stateIN2, int stateIN3, int stateIN4, int speedA, int speedB) {
  digitalWrite(IN1, stateIN1); digitalWrite(IN2, stateIN2);
  digitalWrite(IN3, stateIN3); digitalWrite(IN4, stateIN4);
  ledcWrite(ENA, speedA); ledcWrite(ENB, speedB);
}

void stopMotors() { moveMotors(LOW, LOW, LOW, LOW, 0, 0); }
void moveForward(int s)  { moveMotors(LEFT_MOTOR_F1, LEFT_MOTOR_F2, RIGHT_MOTOR_F3, RIGHT_MOTOR_F4, s, s); }
void moveBackward(int s) { moveMotors(!LEFT_MOTOR_F1, !LEFT_MOTOR_F2, !RIGHT_MOTOR_F3, !RIGHT_MOTOR_F4, s, s); }
void turnLeft(int s)     { moveMotors(!LEFT_MOTOR_F1, !LEFT_MOTOR_F2, RIGHT_MOTOR_F3, RIGHT_MOTOR_F4, s, s); } 
void turnRight(int s)    { moveMotors(LEFT_MOTOR_F1, LEFT_MOTOR_F2, !RIGHT_MOTOR_F3, !RIGHT_MOTOR_F4, s, s); }

void zigzagLeft(int sForward, int sReverse) {
  moveMotors(!LEFT_MOTOR_F1, !LEFT_MOTOR_F2, RIGHT_MOTOR_F3, RIGHT_MOTOR_F4, sReverse, sForward); 
}

void zigzagRight(int sForward, int sReverse) {
  moveMotors(LEFT_MOTOR_F1, LEFT_MOTOR_F2, !RIGHT_MOTOR_F3, !RIGHT_MOTOR_F4, sForward, sReverse); 
}

void lineTrackingLogic() {
  int leftVal = digitalRead(SENSOR_LEFT);
  int rightVal = digitalRead(SENSOR_RIGHT);
  if (currentState == 0) {
    zigzagLeft(speedAuto, speedWobble);
    if (rightVal == 1) currentState = 1;
  } else if (currentState == 1) {
    zigzagRight(speedAuto, speedWobble);
    if (leftVal == 1) currentState = 0;
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT);
  pinMode(SENSOR_LEFT, INPUT); pinMode(SENSOR_RIGHT, INPUT);
  ledcAttach(ENA, 5000, 8); ledcAttach(ENB, 5000, 8);
  stopMotors();
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) delay(500);
  Serial.println(WiFi.localIP());
  server.on("/", []() { server.send(200, "text/html", htmlPage); });
  server.on("/F", []() { if(!isAutoMode) moveForward(speedManual); server.send(200); });
  server.on("/B", []() { if(!isAutoMode) moveBackward(speedManual); server.send(200); });
  server.on("/L", []() { if(!isAutoMode) turnLeft(speedManual); server.send(200); });
  server.on("/R", []() { if(!isAutoMode) turnRight(speedManual); server.send(200); });
  server.on("/S", []() { stopMotors(); server.send(200); });
  server.on("/AUTO_ON", []() { currentState = 0; isAutoMode = true; server.send(200); });
  server.on("/AUTO_OFF", []() { isAutoMode = false; stopMotors(); server.send(200); });
  server.begin();
}

void loop() {
  server.handleClient();
  if (isAutoMode) lineTrackingLogic();
}