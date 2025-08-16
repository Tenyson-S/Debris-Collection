#include <WiFi.h>
#include <WebSocketsServer.h>

// Wi-Fi Credentials
const char* ssid = "no internet";
const char* password = "********";

// WebSocket Server
WebSocketsServer webSocket = WebSocketsServer(81);

// Motor Pins
const int motor1A = 12; // Left motor forward
const int motor1B = 13; // Left motor backward
const int motor2A = 14; // Right motor forward
const int motor2B = 27; // Right motor backward
const int conveyorA = 26; // Conveyor forward
const int conveyorB = 25; // Conveyor backward

// State Variables
bool moving = false;
bool conveyorActive = false;
unsigned long moveStartTime = 0;
const unsigned long timeoutDuration = 1000; // 1 second timeout

// Function to control motors
void setMotorState(int pinA, int pinB, bool forward) {
  digitalWrite(pinA, forward ? HIGH : LOW);
  digitalWrite(pinB, forward ? LOW : HIGH);
}

// Function to stop all motors
void stopMotors() {
  digitalWrite(motor1A, LOW);
  digitalWrite(motor1B, LOW);
  digitalWrite(motor2A, LOW);
  digitalWrite(motor2B, LOW);
  conveyorActive = false; // Stop conveyor as well
}

// Motor Movement Functions
void moveForward() {
  setMotorState(motor1A, motor1B, true);
  setMotorState(motor2A, motor2B, true);
  Serial.println("Moving forward");
}

void moveBackward() {
  setMotorState(motor1A, motor1B, false);
  setMotorState(motor2A, motor2B, false);
  Serial.println("Moving backward");
}

void moveRight() {
  setMotorState(motor1A, motor1B, true);
  setMotorState(motor2A, motor2B, false);
  Serial.println("Moving right");
}

void moveLeft() {
  setMotorState(motor1A, motor1B, false);
  setMotorState(motor2A, motor2B, true);
  Serial.println("Moving left");
}

// Function to activate conveyor
void activateConveyor() {
  conveyorActive = true;
  digitalWrite(conveyorA, HIGH);
  digitalWrite(conveyorB, LOW);
  Serial.println("Conveyor activated");
}

// WebSocket Event Handler
void onWebSocketEvent(uint8_t num, WStype_t type, uint8_t* payload, size_t length) {
  if (type == WStype_TEXT) {
    String command = String((char*)payload);
    Serial.printf("Command received: %s\n", command.c_str());

    if (command == "FORWARD") {
      moveForward();
    } else if (command == "BACKWARD") {
      moveBackward();
    } else if (command == "RIGHT") {
      moveRight();
    } else if (command == "LEFT") {
      moveLeft();
    } else if (command == "ACTIVATE_CONVEYOR") {
      activateConveyor();
    }

    moving = true;
    moveStartTime = millis(); // Reset the timeout
  }
}

void setup() {
  // Initialize Serial
  Serial.begin(115200);
  delay(1000);

  // Connect to Wi-Fi
  Serial.println("Connecting to WiFi...");
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected");
  Serial.printf("IP Address: %s\n", WiFi.localIP().toString().c_str());

  // Initialize WebSocket Server
  webSocket.begin();
  webSocket.onEvent(onWebSocketEvent);
  Serial.println("WebSocket server started");

  // Set Motor Pins as Output
  pinMode(motor1A, OUTPUT);
  pinMode(motor1B, OUTPUT);
  pinMode(motor2A, OUTPUT);
  pinMode(motor2B, OUTPUT);
  pinMode(conveyorA, OUTPUT);
  pinMode(conveyorB, OUTPUT);
}

void loop() {
  // Handle WebSocket Communication
  webSocket.loop();

  // Check for timeout to stop motors
  if (moving && millis() - moveStartTime >= timeoutDuration) {
    stopMotors();
    moving = false;
    Serial.println("Timeout: Motors stopped");
  }

  // Ensure conveyor stops when not active
  if (!conveyorActive) {
    digitalWrite(conveyorA, LOW);
    digitalWrite(conveyorB, LOW);
  }
}
