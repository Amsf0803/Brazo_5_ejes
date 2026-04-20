#include <WiFi.h>
#include <WebServer.h>
#include <ESP32Servo.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// --- 1. CONFIGURACIÓN ---
const char* ssid = "Brazo_LIA";      
const char* password = "password123"; 

const int servoPins[5] = {13, 12, 14, 27, 26}; 
const int pinIman = 2; 
bool estadoIman = false; 

Servo myServos[5];
WebServer server(80);
WiFiServer tcpServer(8080);

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET    -1
#define SCREEN_ADDRESS 0x3C
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// Variables para el control de los ojos
unsigned long tiempoRegresoOjos = 0;
bool ojosMirandoLado = false;

// --- 2. CONTENIDO HTML ---
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE HTML>
<html>
<head>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>Control Brazo Robotico ESP32</title>
  <style>
    body { font-family: 'Segoe UI', Arial, sans-serif; text-align: center; margin:0 auto; padding-top: 20px; background-color: #f4f4f4; max-width: 800px;}
    .control-group { background: white; padding: 15px; margin: 10px; border-radius: 8px; box-shadow: 0 2px 5px rgba(0,0,0,0.1); display: flex; flex-wrap: wrap; justify-content: center; align-items: center;}
    .slider-section { width: 100%; max-width: 400px; }
    .manual-section { margin-left: 20px; display: flex; align-items: center; }
    label { font-weight: bold; margin-right: 10px; color: #333; }
    input[type=range] { -webkit-appearance: none; width: 100%; background: transparent; }
    input[type=range]::-webkit-slider-runnable-track { width: 100%; height: 8px; cursor: pointer; background: #6c1d45; border-radius: 5px; }
    input[type=range]::-webkit-slider-thumb { height: 20px; width: 20px; border-radius: 50%; background: white; cursor: pointer; -webkit-appearance: none; margin-top: -6px; box-shadow: 0px 1px 3px rgba(0,0,0,0.5); }
    input[type=number] { width: 60px; padding: 5px; border: 1px solid #ccc; border-radius: 4px; text-align: center; font-size: 16px; }
    button { padding: 10px 20px; margin: 5px; font-size: 14px; cursor: pointer; background-color: #6c1d45; color: white; border: none; border-radius: 5px; transition: 0.3s; }
    button:hover { background-color: #521332; }
    .btn-manual { padding: 6px 15px; margin-left: 5px; background-color: #2196F3; }
    .reset-btn { background-color: #f44336; }
    .btn-iman { background-color: #ff9800; font-weight: bold; font-size: 16px; padding: 15px 30px;}
    .btn-iman.active { background-color: #4CAF50; }
    h2 { color: #6c1d45; }
    .val-display { display: inline-block; width: 40px; text-align: right; font-weight: bold; color: #6c1d45;}
  </style>
</head>
<body>
  <h2>Control Brazo Robotico</h2>
  <div id="controls-container"></div>
  <hr>
  <h3>Control de Efector Final</h3>
  <button id="btnIman" class="btn-iman" onclick="toggleIman()">IMÁN: OFF</button>
  <hr>
  <h3>Rutinas Automáticas</h3>
  <button class="reset-btn" onclick="sendAction(1)">RESET (0&deg;)</button><br>
  <button onclick="sendAction(2)">1. Saludo</button>
  <button onclick="sendAction(3)">2. Izquierda / Derecha</button>
  <button onclick="sendAction(4)">3. Arriba / Abajo</button><br>
  <button onclick="sendAction(5)">4. Escaneo de Área</button>
  <button onclick="sendAction(6)">5. Tomar y Dejar (Imán)</button>

<script>
  const container = document.getElementById('controls-container');
  for(let i=0; i<5; i++) {
    container.innerHTML += `
      <div class="control-group">
        <label>M${i}</label>
        <div class="slider-section">
          <input type="range" min="-90" max="90" value="0" id="range${i}" oninput="syncInputs(${i}, this.value)" onchange="sendData(${i}, this.value)">
        </div>
        <span id="display${i}" class="val-display">0</span>&deg;
        <div class="manual-section">
          <input type="number" id="text${i}" value="0" min="-90" max="90">
          <button class="btn-manual" onclick="manualConfirm(${i})">OK</button>
        </div>
      </div>`;
  }
  function syncInputs(id, val) {
    document.getElementById('range'+id).value = val;
    document.getElementById('text'+id).value = val;
    document.getElementById('display'+id).innerText = val;
  }
  function sendData(id, val) {
    var xhr = new XMLHttpRequest();
    xhr.open("GET", "/set?id=" + id + "&val=" + val, true);
    xhr.send();
  }
  function manualConfirm(id) {
    let val = parseInt(document.getElementById('text'+id).value);
    if(isNaN(val)) val = 0;
    syncInputs(id, val);
    sendData(id, val);
  }
  let imanOn = false;
  function toggleIman() {
    imanOn = !imanOn;
    let btn = document.getElementById('btnIman');
    var xhr = new XMLHttpRequest();
    xhr.open("GET", "/magnet?state=" + (imanOn ? 1 : 0), true);
    xhr.send();
    if(imanOn) { btn.innerText = "IMÁN: ON"; btn.classList.add("active"); }
    else { btn.innerText = "IMÁN: OFF"; btn.classList.remove("active"); }
  }
  function sendAction(actionId) {
    var xhr = new XMLHttpRequest();
    xhr.open("GET", "/action?id=" + actionId, true);
    xhr.send();
    if(actionId == 1) {
      for(let i=0; i<5; i++) syncInputs(i, 0);
      imanOn = false;
      let btn = document.getElementById('btnIman');
      btn.innerText = "IMÁN: OFF";
      btn.classList.remove("active");
    }
  }
</script>
</body>
</html>
)rawliteral";

// --- 3. FUNCIONES DE DIBUJO OLED ---

void dibujarOjos(int offsetX = 0, int offsetY = 0, bool cerrado = false) {
  display.clearDisplay();
  if (cerrado) {
    // Dibujar dos líneas horizontales para ojos cerrados
    display.fillRect(30, 30, 25, 5, SSD1306_WHITE);
    display.fillRect(75, 30, 25, 5, SSD1306_WHITE);
  } else {
    // Ojo Izquierdo
    display.fillRoundRect(30 + offsetX, 20 + offsetY, 25, 30, 8, SSD1306_WHITE);
    display.fillCircle(42 + offsetX, 35 + offsetY, 5, SSD1306_BLACK); // Pupila
    // Ojo Derecho
    display.fillRoundRect(75 + offsetX, 20 + offsetY, 25, 30, 8, SSD1306_WHITE);
    display.fillCircle(87 + offsetX, 35 + offsetY, 5, SSD1306_BLACK); // Pupila
  }
  display.display();
}

void animacionRayo() {
  display.clearDisplay();
  display.setTextSize(2);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(20, 10);
  display.println("MAGNET");
  // Dibujar rayos simples
  display.drawLine(60, 35, 50, 50, SSD1306_WHITE);
  display.drawLine(50, 50, 70, 50, SSD1306_WHITE);
  display.drawLine(70, 50, 60, 64, SSD1306_WHITE);
  display.display();
}

void animacionGrua() {
  display.clearDisplay();
  display.drawRect(40, 10, 50, 10, SSD1306_WHITE); // Brazo grúa
  display.fillRect(80, 20, 5, 20, SSD1306_WHITE);  // Cable
  display.fillCircle(82, 45, 10, SSD1306_WHITE);   // Carga
  display.display();
}

void animacionSaludo() {
  display.clearDisplay();
  // Dibujar una mano simple
  display.fillRoundRect(50, 30, 30, 30, 5, SSD1306_WHITE);
  display.fillRect(45, 35, 5, 15, SSD1306_WHITE); // Pulgar
  display.setCursor(45, 5);
  display.setTextSize(2);
  display.println("HOLA!");
  display.display();
}

// --- 4. LÓGICA DE MOVIMIENTO ---

void moveServo(int id, int angle) {
  if (id >= 0 && id < 5) {
    int mappedAngle = map(angle, -90, 90, 0, 180);
    myServos[id].write(mappedAngle);

    // Lógica de mirada según el movimiento
    if (id == 0) { // Base -> Izquierda/Derecha
       if (angle > 20) dibujarOjos(-15, 0);
       else if (angle < -20) dibujarOjos(15, 0);
    } 
    else if (id == 1 || id == 2) { // Elevación -> Arriba/Abajo
       if (angle > 20) dibujarOjos(0, -10);
       else if (angle < -20) dibujarOjos(0, 10);
    }
    
    tiempoRegresoOjos = millis() + 2000; // Regresar en 2 seg
    ojosMirandoLado = true;
  }
}

void setIman(bool estado) {
  estadoIman = estado;
  digitalWrite(pinIman, estado ? HIGH : LOW);
  if (estado) animacionRayo();
  else dibujarOjos();
}

void ejecutarAccion(int actionId) {
  switch(actionId) {
    case 1: // RESET
      dibujarOjos(0, 0, true); // Ojos cerrados
      for(int i=0; i<5; i++) {
        int mappedAngle = map(0, -90, 90, 0, 180);
        myServos[i].write(mappedAngle);
      }
      setIman(false);
      delay(1000);
      dibujarOjos(); // Abrir ojos
      break;

    case 2: // Saludo
      animacionSaludo();
      moveServo(1, 30); delay(500);
      moveServo(1, 0);
      delay(1000);
      dibujarOjos();
      break;

    case 3: // Izquierda / Derecha
      dibujarOjos(-15, 0); delay(800);
      dibujarOjos(15, 0);  delay(800);
      dibujarOjos();
      break;

    case 4: // Arriba / Abajo
      dibujarOjos(0, -10); delay(800);
      dibujarOjos(0, 10);  delay(800);
      dibujarOjos();
      break;

    case 6: // Tomar (Grúa)
      animacionGrua();
      delay(2000);
      dibujarOjos();
      break;
  }
}

// --- 5. HANDLERS HTTP ---

void handleRoot() { server.send(200, "text/html", index_html); }
void handleSet() {
  if (server.hasArg("id") && server.hasArg("val")) {
    moveServo(server.arg("id").toInt(), server.arg("val").toInt());
    server.send(200, "text/plain", "OK");
  }
}
void handleMagnet() {
  setIman(server.arg("state").toInt() == 1);
  server.send(200, "text/plain", "OK");
}
void handleAction() {
  ejecutarAccion(server.arg("id").toInt());
  server.send(200, "text/plain", "OK");
}

// --- 6. SETUP Y LOOP ---

void setup() {
  Serial.begin(115200);
  Wire.begin();
  if(display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    dibujarOjos();
  }

  pinMode(pinIman, OUTPUT);
  for (int i = 0; i < 5; i++) myServos[i].attach(servoPins[i]);

  WiFi.softAP(ssid, password);
  server.on("/", handleRoot);
  server.on("/set", handleSet);
  server.on("/magnet", handleMagnet);
  server.on("/action", handleAction);
  server.begin();
  tcpServer.begin();
}

void loop() {
  server.handleClient();
  
  // Regresar ojos al centro después de un tiempo
  if (ojosMirandoLado && millis() > tiempoRegresoOjos) {
    dibujarOjos();
    ojosMirandoLado = false;
  }
}

