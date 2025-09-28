#include <WiFi.h>
#include <WebServer.h>
#include <WebSocketsServer.h>

#define LEFT_FORWARD 26
#define RIGHT_FORWARD 33
#define LEFT_BACK 25
#define RIGHT_BACK 32

// Wi-Fi налаштування
const char* ssid = "ESP32-Joystick";
const char* password = "12345678";

WebServer server(80);
WebSocketsServer webSocket = WebSocketsServer(81);

const char MAIN_page[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta charset="utf-8">
  <title>ESP32 Joysticks</title>
  <meta name="viewport" content="width=device-width, initial-scale=1.0, user-scalable=no">
  <style>
    body { 
      margin:0; 
      height:100vh; 
      width:100vw;
      display:flex; 
      flex-direction:column; 
      justify-content:space-between; 
      align-items:flex-start; 
      background:#111; 
      color:#eee; 
      font-family:sans-serif; 
      overflow:hidden;
    }
    .joystick { 
      width:200px; height:200px; 
      background:#333; 
      border-radius:50%; 
      position:relative; 
      touch-action:none; 
      margin:20px;
      box-shadow:0 0 15px #000 inset;
      display:flex;
      flex-direction:column;
      justify-content:center;
      align-items:center;
    }
    .stick { 
      width:70px; height:70px; 
      background:#666; 
      border-radius:50%; 
      position:absolute; 
      left:65px; top:65px; 
      transition:0.05s; 
    }
    .bottom { 
      margin-bottom:35px; /* піднятий трохи вище */
    }
    h3 { 
      font-size:20px; 
      margin:0 0 5px 20px; 
    }
    .values {
      position:absolute;
      bottom:5px;
      left:0;
      width:100%;
      text-align:center;
      font-size:14px;
      color:#0f0;
      font-family:monospace;
    }
  </style>
</head>
<body>
  <div>
    <h3>Top Joystick</h3>
    <div class="joystick" id="joy1">
      <div class="stick"></div>
      <div class="values" id="joy1val">X:0 Y:0</div>
    </div>
  </div>
  <div class="bottom">
    <h3>Bottom Joystick</h3>
    <div class="joystick" id="joy2">
      <div class="stick"></div>
      <div class="values" id="joy2val">X:0 Y:0</div>
    </div>
  </div>

<script>
let ws = new WebSocket("ws://" + location.hostname + ":81/");

function joystick(elem, id){
  let stick = elem.querySelector(".stick");
  let valueLabel = document.getElementById(id.toLowerCase()+"val");
  let cx = elem.offsetWidth/2, cy = elem.offsetHeight/2;
  let max = elem.offsetWidth/2 - stick.offsetWidth/2;

  function send(x,y){
    let nx = Math.round((x/max)*256);
    let ny = Math.round((y/max)*256);
    ws.send(id+":"+nx+","+ny);
    valueLabel.textContent = "X:"+nx+" Y:"+ny; // показуємо значення
  }

  elem.addEventListener("pointerdown", e=>{
    elem.setPointerCapture(e.pointerId);
  });

  elem.addEventListener("pointermove", e=>{
    if(e.pressure===0) return;
    let r = elem.getBoundingClientRect();
    let dx = e.clientX - r.left - cx;
    let dy = e.clientY - r.top - cy;
    let dist = Math.sqrt(dx*dx+dy*dy);
    if(dist>max){ dx=dx/dist*max; dy=dy/dist*max; }
    stick.style.left = (cx+dx-stick.offsetWidth/2)+"px";
    stick.style.top  = (cy+dy-stick.offsetHeight/2)+"px";
    send(dx, dy);
  });

  elem.addEventListener("pointerup", e=>{
    stick.style.left = (cx-stick.offsetWidth/2)+"px";
    stick.style.top  = (cy-stick.offsetHeight/2)+"px";
    send(0,0);
  });
}

joystick(document.getElementById("joy1"),"J1");
joystick(document.getElementById("joy2"),"J2");

</script>
</body>
</html>
)rawliteral";

void handleRoot() {
  server.send_P(200, "text/html", MAIN_page);
}

void onWebSocketEvent(uint8_t num, WStype_t type, uint8_t * payload, size_t length) {
  if(type == WStype_TEXT){
    String msg = String((char*)payload); 

    char joystik_id[3];
    int x, y;
    sscanf((char*)payload, "%2[^:]:%d,%d", joystik_id, &x, &y);
 
    if (String(joystik_id) == "J1") {
        int leftSpeed  = x - y;  
        int rightSpeed = x + y;   

  		leftSpeed  = constrain(leftSpeed, -255, 255);
  		rightSpeed = constrain(rightSpeed, -255, 255);
		
		// --- left track ---
  		if (leftSpeed > 0) {
  		  analogWrite(LEFT_FORWARD, leftSpeed);
  		  analogWrite(LEFT_BACK, 0);
  		} else {
  		  analogWrite(LEFT_FORWARD, 0);
  		  analogWrite(LEFT_BACK, -leftSpeed);
  		}
	
  		// --- right track ---
  		if (rightSpeed > 0) {
  		  analogWrite(RIGHT_FORWARD, rightSpeed);
  		  analogWrite(RIGHT_BACK, 0);
  		} else {
  		  analogWrite(RIGHT_FORWARD, 0);
  		  analogWrite(RIGHT_BACK, -rightSpeed);
  		}
    }
    }
}


void setup() {
  Serial.begin(115200);

  pinMode(LEFT_BACK, OUTPUT);
  pinMode(LEFT_FORWARD, OUTPUT);
  pinMode(RIGHT_BACK, OUTPUT);
  pinMode(RIGHT_FORWARD, OUTPUT);

  WiFi.softAP(ssid, password);
  Serial.println("AP запущено. Підключайтесь до Wi-Fi: " + String(ssid));

  server.on("/", handleRoot);
  server.begin();

  webSocket.begin();
  webSocket.onEvent(onWebSocketEvent);

  Serial.println("Web server запущений!");
}

void loop() {
  server.handleClient();
  webSocket.loop();
}
