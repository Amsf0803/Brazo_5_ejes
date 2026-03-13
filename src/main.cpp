#include <WiFi.h>
#include <WebServer.h>
#include <ESP32Servo.h>

// --- 1. CONFIGURACIÓN ---
const char* ssid = "Totalplay-78A3";      // CAMBIAR ESTO
const char* password = "78A3AFDBdPVb4NFU"; // CAMBIAR ESTO

// Pines GPIO para los 5 Servos
const int servoPins[5] = {13, 12, 14, 27, 26}; 

// Pin para el Electroimán (Relay o Mosfet)
const int pinIman = 2; 
bool estadoIman = false; // Guarda el estado actual del imán

// Objetos Servo
Servo myServos[5];

// Servidor Web en puerto 80
WebServer server(80);

// --- 2. CONTENIDO HTML Y JAVASCRIPT ---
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
    button:active { transform: scale(0.98); }
    
    .btn-manual { padding: 6px 15px; margin-left: 5px; background-color: #2196F3; }
    .btn-manual:hover { background-color: #0b7dda; }
    
    .reset-btn { background-color: #f44336; }
    .reset-btn:hover { background-color: #d32f2f; }

    /* Estilo especial para el botón del imán */
    .btn-iman { background-color: #ff9800; font-weight: bold; font-size: 16px; padding: 15px 30px;}
    .btn-iman:hover { background-color: #e68a00; }
    .btn-iman.active { background-color: #4CAF50; } /* Verde cuando está encendido */
    
    h2 { color: #6c1d45; }
    hr { margin: 30px 0; border: 0; border-top: 1px solid #ddd; }
    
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
    if(val < -90) { val = -90; alert("El valor mínimo es -90"); }
    if(val > 90) { val = 90; alert("El valor máximo es 90"); }
    syncInputs(id, val);
    sendData(id, val);
  }

  // Lógica para encender/apagar el imán manualmente
  let imanOn = false;
  function toggleIman() {
    imanOn = !imanOn;
    let btn = document.getElementById('btnIman');
    
    var xhr = new XMLHttpRequest();
    xhr.open("GET", "/magnet?state=" + (imanOn ? 1 : 0), true);
    xhr.send();

    if(imanOn) {
      btn.innerText = "IMÁN: ON";
      btn.classList.add("active");
    } else {
      btn.innerText = "IMÁN: OFF";
      btn.classList.remove("active");
    }
  }

  function sendAction(actionId) {
    var xhr = new XMLHttpRequest();
    xhr.open("GET", "/action?id=" + actionId, true);
    xhr.send();
    
    if(actionId == 1) { // RESET Visual
      for(let i=0; i<5; i++) syncInputs(i, 0);
      
      // Apagar imán visualmente en reset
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

// --- 3. FUNCIONES AUXILIARES ---

void moveServo(int id, int angle) {
  if (id >= 0 && id < 5) {
    int mappedAngle = map(angle, -90, 90, 0, 180);
    if(mappedAngle < 0) mappedAngle = 0;
    if(mappedAngle > 180) mappedAngle = 180;
    myServos[id].write(mappedAngle);
  }
}

void setIman(bool estado) {
  estadoIman = estado;
  digitalWrite(pinIman, estado ? HIGH : LOW);
}

// --- 4. MANEJADORES DEL SERVIDOR ---

void handleRoot() {
  server.send(200, "text/html", index_html);
}

void handleSet() {
  if (server.hasArg("id") && server.hasArg("val")) {
    int id = server.arg("id").toInt();
    int val = server.arg("val").toInt();
    moveServo(id, val); 
    server.send(200, "text/plain", "OK");
  } else {
    server.send(400, "text/plain", "Bad Request");
  }
}

void handleMagnet() {
  if (server.hasArg("state")) {
    int state = server.arg("state").toInt();
    setIman(state == 1);
    server.send(200, "text/plain", "Magnet Updated");
  } else {
    server.send(400, "text/plain", "Bad Request");
  }
}

void handleAction() {
  if (server.hasArg("id")) {
    int actionId = server.arg("id").toInt();
    
    switch(actionId) {
      case 1: // RESET TOTAL
        for(int i=0; i<5; i++) moveServo(i, 0); 
        setIman(false); // Apaga el imán por seguridad
        break;
        
      case 2: // Rutina 1: Saludo
        moveServo(1, 30); moveServo(2, -30); delay(300);
        moveServo(0, 45); delay(300); 
        moveServo(0, -45); delay(300);
        moveServo(0, 45); delay(300);
        moveServo(0, 0); delay(300);
        moveServo(1, 0); moveServo(2, 0); 
        break;
        
      case 3: // Rutina 2: Izquierda a Derecha
        moveServo(0, -60); delay(600); 
        moveServo(0, 60); delay(600);  
        moveServo(0, 0);               
        break;
        
      case 4: // Rutina 3: Arriba y Abajo
        moveServo(1, 45); moveServo(2, 30); delay(600);  
        moveServo(1, -30); moveServo(2, -20); delay(600); 
        moveServo(1, 0); moveServo(2, 0);                
        break;    

      case 5: // Rutina 4: Escaneo de área
        moveServo(1, 15); 
        moveServo(0, -50); moveServo(3, -20); delay(500); 
        moveServo(0, 0); moveServo(3, 20); delay(500);    
        moveServo(0, 50); moveServo(3, -20); delay(500);  
        moveServo(0, 0); moveServo(3, 0); moveServo(1, 0);
        break; 

      case 6: // Rutina 5: Tomar y dejar (Adaptado para Electroimán)
        moveServo(0, -45); delay(600); // Gira a la izquierda
        moveServo(1, -40); delay(600); // Baja el brazo hacia la pieza
        
        setIman(true);                 // ¡ACTIVA EL IMÁN!
        delay(500);                    // Espera medio segundo para asegurar el agarre
        
        moveServo(1, 20); delay(600);  // Sube el brazo con la pieza pegada
        moveServo(0, 45); delay(600);  // Gira a la derecha (zona de destino)
        moveServo(1, -40); delay(600); // Baja el brazo hacia la mesa
        
        setIman(false);                // ¡DESACTIVA EL IMÁN! suelta la pieza
        delay(500);                    // Espera a que la pieza caiga
        
        moveServo(1, 0); moveServo(0, 0); // Regresa a la posición inicial
        break;
    }

    server.send(200, "text/plain", "Action Executed");
  } else {
    server.send(400, "text/plain", "Bad Request");
  }
}

// --- 5. SETUP Y LOOP ---

void setup() {
  Serial.begin(115200);

  // Configurar pin del imán
  pinMode(pinIman, OUTPUT);
  setIman(false); // Asegurar que inicia apagado

  // Inicializar Servos
  for (int i = 0; i < 5; i++) {
    myServos[i].attach(servoPins[i]);
    moveServo(i, 0); // Inicia en 0 web (Centro físico a 90 grados)
  }

  // WiFi
  WiFi.begin(ssid, password);
  Serial.print("Conectando a WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());

  // Rutas
  server.on("/", handleRoot);
  server.on("/set", handleSet);
  server.on("/magnet", handleMagnet); // Nueva ruta para el imán
  server.on("/action", handleAction);

  server.begin();
  Serial.println("Servidor HTTP iniciado");
}

void loop() {
  server.handleClient();
}