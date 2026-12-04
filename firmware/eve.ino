#include <Arduino.h>
#include <Wire.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// Robot cingolato 4WD + Wi-Fi + 10 espressioni stile EVE.
// Pinout Seeed XIAO ESP32-S3, Arduino-ESP32 core 3.x.
// PWM ripristinato dai valori del test automatico funzionante.

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_ADDRESS 0x3C
#define OLED_SDA 5   // D4 (GPIO5)
#define OLED_SCL 6   // D5 (GPIO6)

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);
bool eyesReady = false;
unsigned long lastExpression = 0;
unsigned long lastEyeFrame = 0;
int expression = 0;

// L293D destro: porta A = posteriore, porta B = anteriore
#define RR_IN1 1  // D0 (GPIO1)
#define RR_IN2 2  // D1 (GPIO2)
#define RF_IN1 3  // D2 (GPIO3)
#define RF_IN2 4  // D3 (GPIO4)

// L293D sinistro: porta A = posteriore, porta B = anteriore
#define LR_IN1 9  // D10 (GPIO9) - sinistro posteriore
#define LR_IN2 8  // D9  (GPIO8)
#define LF_IN1 7  // D8  (GPIO7) - sinistro anteriore
#define LF_IN2 44 // D7  (GPIO44)

// Valori di partenza da calibrare; NON garantiscono RPM uguali.
// ATTENZIONE: motori nominali 6V, alimentazione batteria 9V.
// Preferibile ridurre l'alimentazione motori a 6V con regolatore adeguato.
uint8_t FRONT_PWM = 140; // valore identico al test funzionante (anteriori)
uint8_t REAR_PWM  = 20;  // valore identico al test funzionante (posteriori)

const bool INVERT_RF = false; // anteriore destro: verso corretto
const bool INVERT_RR = true;
const bool INVERT_LF = true;
const bool INVERT_LR = false;  // posteriore sinistro: verso corretto

const uint32_t PWM_FREQUENCY = 1000;
const uint8_t PWM_RESOLUTION = 8;

struct Motor {
  uint8_t in1;
  uint8_t in2;
  uint8_t channel;
  bool inverted;
};
Motor rightFront = {RF_IN1, RF_IN2, 0, INVERT_RF};
Motor rightRear  = {RR_IN1, RR_IN2, 1, INVERT_RR};
Motor leftFront  = {LF_IN1, LF_IN2, 2, INVERT_LF};
Motor leftRear   = {LR_IN1, LR_IN2, 3, INVERT_LR};

void setMotor(const Motor& motor, int direction, uint8_t duty) {
  if (motor.inverted) direction = -direction;
  // Spegne il PWM prima di cambiare direzione.
  ledcWriteChannel(motor.channel, 0);
  digitalWrite(motor.in2, LOW);
  if (direction == 0 || duty == 0) return;

  if (direction > 0) {
    // IN1 = PWM; IN2 = LOW
    ledcWriteChannel(motor.channel, duty);
  } else {
    // IN1 = PWM complementare; IN2 = HIGH.
    // Ne risulta un comando di marcia indietro con PWM.
    ledcWriteChannel(motor.channel, 255);
    digitalWrite(motor.in2, HIGH);
    ledcWriteChannel(motor.channel, 255 - duty);
  }
}

void driveWheels(int lf, int lr, int rf, int rr) {
  setMotor(leftFront, lf, FRONT_PWM);
  setMotor(leftRear, lr, REAR_PWM);
  setMotor(rightFront, rf, FRONT_PWM);
  setMotor(rightRear, rr, REAR_PWM);
}
void stopMotors() { driveWheels(0, 0, 0, 0); }

bool initializeMotor(const Motor& motor) {
  digitalWrite(motor.in2, LOW);
  pinMode(motor.in2, OUTPUT);
  if (!ledcAttachChannel(motor.in1, PWM_FREQUENCY,
                         PWM_RESOLUTION, motor.channel)) return false;
  ledcWriteChannel(motor.channel, 0);
  return true;
}


// =====================================
// TRACK CONTROL + WIFI
// =====================================
// All four wheels are commanded for every movement.
// Front/rear PWM remains as in the previously working motor test.
const uint8_t GENTLE_PERCENT = 75;
const unsigned long COMMAND_TIMEOUT = 650;
const char* WIFI_NAME = "RoboEyes-Robot";
const char* WIFI_PASSWORD = "roboteyes123";
WebServer server(80);
unsigned long lastMotorCommand = 0;
char activeCommand = 's';

void driveTracks(int leftSign, int rightSign,
                 uint8_t leftPercent = 100, uint8_t rightPercent = 100) {
  uint8_t lf = (uint16_t)FRONT_PWM * leftPercent / 100;
  uint8_t lr = (uint16_t)REAR_PWM * leftPercent / 100;
  uint8_t rf = (uint16_t)FRONT_PWM * rightPercent / 100;
  uint8_t rr = (uint16_t)REAR_PWM * rightPercent / 100;
  // Same four-channel PWM method as the working automatic test.
  setMotor(leftFront, leftSign, lf);
  setMotor(leftRear, leftSign, lr);
  setMotor(rightFront, rightSign, rf);
  setMotor(rightRear, rightSign, rr);
}

void applyCommand(char cmd) {
  if (cmd == activeCommand) return; // Prevent repeated PWM reconfiguration
  stopMotors();
  switch (cmd) {
    case 'f': driveTracks( 1,  1); break;
    case 'b': driveTracks(-1, -1); break;
    case 'q': driveTracks( 1,  1, GENTLE_PERCENT, 100); break;
    case 'e': driveTracks( 1,  1, 100, GENTLE_PERCENT); break;
    case 'z': driveTracks(-1, -1, GENTLE_PERCENT, 100); break;
    case 'c': driveTracks(-1, -1, 100, GENTLE_PERCENT); break;
    case 'l': driveTracks(-1,  1); break;
    case 'r': driveTracks( 1, -1); break;
    default: cmd='s'; stopMotors(); break;
  }
  activeCommand = cmd;
  Serial.print("Command: "); Serial.println(cmd);
}

const char WEB_PAGE[] PROGMEM = R"WEBHTML(
<!doctype html><html lang="it"><head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no">
<title>Robot cingolato EVE</title>
<style>
*{box-sizing:border-box}body{background:#111827;color:#fff;font-family:Arial,sans-serif;text-align:center;margin:0;padding:20px 12px}
main{max-width:380px;margin:auto}p{color:#a9b6c9}
.grid{display:grid;grid-template-columns:repeat(3,1fr);gap:10px;margin:25px 0}
button{height:76px;border:0;border-radius:14px;background:#28446f;color:white;font-size:15px;font-weight:bold;touch-action:none;user-select:none}
button.pressed{background:#2983d2}button.stop{background:#c03751}
</style></head><body><main><h2>Robot cingolato EVE</h2>
<p>Tieni premuto un pulsante per muoverti</p><div class="grid">
<button data-dir="q">↖ Curva SX</button><button data-dir="f">↑ Avanti</button><button data-dir="e">↗ Curva DX</button>
<button data-dir="l">↶ Ruota SX</button><button data-dir="s" class="stop">STOP</button><button data-dir="r">↷ Ruota DX</button>
<button data-dir="z">↙ Retro SX</button><button data-dir="b">↓ Indietro</button><button data-dir="c">↘ Retro DX</button>
</div><div id="status">Fermo</div></main>
<script>
let active='s',timer=null,pointer=null;
// A single request at a time prevents old movement packets from arriving
// after a STOP packet. No accumulating command queue.
let busy=false, pending=null;
async function flush(){
 if(busy) return;
 busy=true;
 while(pending!==null){
  const cmd=pending;pending=null;
  try { await fetch('/cmd?dir='+cmd,{cache:'no-store'}); } catch(e){}
 }
 busy=false;
}
function send(dir){ pending=dir; flush(); }
function release(){
 if(timer!==null){clearInterval(timer);timer=null;}
 active='s';pointer=null;
 document.querySelectorAll('button').forEach(b=>b.classList.remove('pressed'));
 document.getElementById('status').textContent='Fermo';
 send('s');
}
function start(btn,id){
 release();
 pointer=id;active=btn.dataset.dir;
 btn.classList.add('pressed');
 document.getElementById('status').textContent=active==='s'?'Fermo':btn.textContent;
 send(active);
 if(active!=='s')timer=setInterval(()=>send(active),180);
}
document.querySelectorAll('button').forEach(btn=>{
 btn.addEventListener('pointerdown',e=>{e.preventDefault();btn.setPointerCapture(e.pointerId);start(btn,e.pointerId)});
 btn.addEventListener('pointerup',e=>{if(pointer===e.pointerId)release()});
 btn.addEventListener('pointercancel',e=>{if(pointer===e.pointerId)release()});
 btn.addEventListener('lostpointercapture',e=>{if(pointer===e.pointerId)release()});
});
window.addEventListener('blur',release);
document.addEventListener('visibilitychange',()=>{if(document.hidden)release()});
</script></body></html>
)WEBHTML";

void handleCommand(){
 String arg=server.arg("dir");
 if(arg.length()!=1 || String("fbqezclrs").indexOf(arg[0])<0){
  applyCommand('s');
  server.send(400,"text/plain","Invalid command"); return;
 }
 lastMotorCommand=millis();
 applyCommand(arg[0]);
 server.send(200,"text/plain","OK");
}

// =====================================
// OCCHI STILE EVE - DIECI ESPRESSIONI
// =====================================
// 0 NORMALE, 1 FELICE, 2 TRISTE, 3 ARRABBIATO,
// 4 OCCHIOLINO, 5 INNAMORATO, 6 MERAVIGLIATO (DIAMANTI),
// 7 PIANGE, 8 SCHIFATO, 9 ANNOIATO (SGUARDO IN ALTO).
// Niente bocca, ciglia o sopracciglia.
// I simboli e le pupille appaiono solo nelle espressioni speciali richieste.

void drawSoftEye(int cx, int cy, int w, int h) {
  display.fillRoundRect(cx - w / 2, cy - h / 2,
                        w, h, h / 2, SSD1306_WHITE);
}

void coverTop(int cx, int cy, int w, int h, int yLeft, int yRight) {
  int left = cx - w / 2;
  int top = cy - h / 2 - 2;
  for (int x = 0; x < w; ++x) {
    int yCut = yLeft + (yRight - yLeft) * x / (w - 1);
    if (yCut > top) display.drawFastVLine(left + x, top, yCut - top, SSD1306_BLACK);
  }
}

void coverBottom(int cx, int cy, int w, int h, int yLeft, int yRight) {
  int left = cx - w / 2;
  int bottom = cy + h / 2 + 2;
  for (int x = 0; x < w; ++x) {
    int yCut = yLeft + (yRight - yLeft) * x / (w - 1);
    if (bottom > yCut) display.drawFastVLine(left + x, yCut, bottom - yCut + 1, SSD1306_BLACK);
  }
}

// Cuoricini bianchi su sfondo nero, come i diamantini del meravigliato.
// Ogni occhio mostra un cuore grande e uno piccolo, senza pupille.
void drawWhiteHeart(int cx, int cy, int r) {
  display.fillCircle(cx - r, cy - r / 2, r, SSD1306_WHITE);
  display.fillCircle(cx + r, cy - r / 2, r, SSD1306_WHITE);
  display.fillTriangle(cx - 2 * r - 1, cy - r / 2,
                       cx + 2 * r + 1, cy - r / 2,
                       cx, cy + 2 * r + 2, SSD1306_WHITE);
}

void drawHeartPupil(int cx, int cy) {
  // Riquadro nero interno all'occhio bianco, come per il meravigliato.
  display.fillRoundRect(cx - 15, cy - 14, 30, 28, 8, SSD1306_BLACK);
  drawWhiteHeart(cx + 4, cy - 4, 4);
  drawWhiteHeart(cx - 8, cy + 5, 2);
}

// Stelline a quattro punte, ispirate al riferimento inviato.
// Il fondo nero fa risaltare le scintille bianche sull'OLED.
void drawFourPointSparkle(int x, int y, int radius) {
  display.fillTriangle(x, y - radius, x - radius / 2, y,
                       x + radius / 2, y, SSD1306_WHITE);
  display.fillTriangle(x, y + radius, x - radius / 2, y,
                       x + radius / 2, y, SSD1306_WHITE);
  display.fillTriangle(x - radius, y, x, y - radius / 2,
                       x, y + radius / 2, SSD1306_WHITE);
  display.fillTriangle(x + radius, y, x, y - radius / 2,
                       x, y + radius / 2, SSD1306_WHITE);
}

void drawDiamondPupil(int cx, int cy) {
  // Pupilla scura con due riflessi a stella, come nella reference.
  display.fillRoundRect(cx - 13, cy - 12, 26, 24, 8, SSD1306_BLACK);
  drawFourPointSparkle(cx + 3, cy - 3, 8);
  drawFourPointSparkle(cx - 7, cy + 6, 4);
}

// Schifato: occhi serrati a ><, senza ovali o sopracciglia.
void drawDisgustEye(int cx, int cy, bool leftEye) {
  int direction = leftEye ? 1 : -1;
  int outerX = cx - direction * 12;
  int tipX = cx + direction * 9;
  for (int thickness = -2; thickness <= 2; ++thickness) {
    display.drawLine(outerX, cy - 10 + thickness,
                     tipX, cy + thickness, SSD1306_WHITE);
    display.drawLine(tipX, cy + thickness,
                     outerX, cy + 10 + thickness, SSD1306_WHITE);
  }
}

// Occhio chiuso a curva, per battito e occhiolino.
void drawClosedEye(int cx, int cy, int w, bool happy) {
  int halfW = (w - 10) / 2;
  for (int dx = -halfW; dx < halfW; ++dx) {
    int bend = (halfW * halfW - dx * dx) / (halfW * 3);
    int y = happy ? cy + bend : cy - bend;
    display.drawFastVLine(cx + dx, y, 2, SSD1306_WHITE);
  }
}

void drawTear(int x, int y, int scale) {
  display.fillTriangle(x, y, x - scale, y + scale + 4,
                       x + scale, y + scale + 4, SSD1306_WHITE);
  display.fillCircle(x, y + scale + 4, scale, SSD1306_WHITE);
}

void drawEveEye(int cx, int cy, int w, int h,
                int mood, bool leftEye, int blink) {
  // SCHIFATO: solo due segni ><, niente ovali sottostanti.
  if (mood == 8) {
    drawDisgustEye(cx, cy, leftEye);
    return;
  }
  // OCCHIOLINO: occhio sinistro chiuso, destro aperto.
  if (mood == 4 && leftEye) {
    drawClosedEye(cx, cy, w, true);
    return;
  }
  if (blink == 2) {
    drawClosedEye(cx, cy, w, mood == 1 || mood == 4);
    return;
  }

  drawSoftEye(cx, cy, w, h);
  int top = cy - h / 2;
  int bottom = cy + h / 2;

  switch (mood) {
    case 0: // NORMALE
      coverTop(cx, cy, w, h, top + 2, top + 2);
      break;
    case 1: // FELICE: occhi più sottili e incurvati
      coverTop(cx, cy, w, h, top + 7, top + 7);
      coverBottom(cx, cy, w, h, bottom - 6, bottom - 6);
      break;
    case 2: // TRISTE: inclinazione verso l'esterno
      if (leftEye) coverTop(cx, cy, w, h, top + 11, top + 2);
      else coverTop(cx, cy, w, h, top + 2, top + 11);
      coverBottom(cx, cy, w, h, bottom - 3, bottom - 3);
      break;
    case 3: // ARRABBIATO: inclinazione verso il centro
      if (leftEye) coverTop(cx, cy, w, h, top + 2, top + 12);
      else coverTop(cx, cy, w, h, top + 12, top + 2);
      coverBottom(cx, cy, w, h, bottom - 4, bottom - 4);
      break;
    case 4: // OCCHIOLINO: l'altro occhio resta grande
      coverTop(cx, cy, w, h, top + 1, top + 1);
      break;
    case 5: // INNAMORATO: cuoricini bianchi, come i diamantini
      coverTop(cx, cy, w, h, top + 1, top + 1);
      drawHeartPupil(cx, cy);
      break;
    case 6: // MERAVIGLIATO: stelline a quattro punte
      coverTop(cx, cy, w, h, top + 1, top + 1);
      drawDiamondPupil(cx, cy);
      break;
    case 7: // PIANGE: occhi tristi e lacrime sotto
      if (leftEye) coverTop(cx, cy, w, h, top + 9, top + 2);
      else coverTop(cx, cy, w, h, top + 2, top + 9);
      drawTear(cx + (leftEye ? -8 : 8), bottom + 2, 3);
      break;
    case 9: // ANNOIATO: palpebre mezze chiuse e pupille verso l'alto
      coverTop(cx, cy, w, h, top + 8, top + 8);
      display.fillCircle(cx, cy - 2, 6, SSD1306_BLACK);
      break;
  }

  if (blink == 1) coverTop(cx, cy, w, h, cy - 1, cy - 1);
}

void drawEveEyes() {
  unsigned long now = millis();
  int mood = expression;
  int leftX = 36;
  int rightX = 92;
  int cy = 32;
  int w = 38;
  int h = 24;

  switch (mood) {
    case 1: w = 40; h = 22; break;              // felice
    case 2: w = 36; h = 23; cy = 34; break;     // triste
    case 3: w = 38; h = 23; cy = 31; break;     // arrabbiato
    case 4: w = 40; h = 24; break;              // occhiolino
    case 5: w = 42; h = 30; break;              // innamorato
    case 6: w = 42; h = 30; break;              // meravigliato
    case 7: w = 36; h = 22; cy = 27; break;     // piange: spazio sotto per lacrime
    case 8: w = 38; h = 21; break;              // schifato: ><
    case 9: w = 39; h = 24; break;              // annoiato
  }

  // Battito ogni 3,6 s. Saltato per occhiolino, lacrime e ><
  // per rendere più leggibili queste espressioni.
  int blink = 0;
  if (mood != 4 && mood != 7 && mood != 8) {
    unsigned long phase = now % 3600UL;
    if (phase < 70UL || (phase >= 130UL && phase < 200UL)) blink = 1;
    else if (phase < 130UL) blink = 2;
  }

  display.clearDisplay();
  drawEveEye(leftX, cy, w, h, mood, true, blink);
  drawEveEye(rightX, cy, w, h, mood, false, blink);
  display.display();
}


// =====================================
// SETUP / LOOP
// =====================================
void setup(){
 Serial.begin(115200);
 bool ok=true;
 ok &= initializeMotor(rightFront);
 ok &= initializeMotor(rightRear);
 ok &= initializeMotor(leftFront);
 ok &= initializeMotor(leftRear);
 if(!ok){
  stopMotors();
  Serial.println("ERROR: 4-channel PWM initialization failed");
  while(true)delay(1000);
 }
 stopMotors();
 Wire.begin(OLED_SDA,OLED_SCL);
 Wire.setClock(100000);
 eyesReady=display.begin(SSD1306_SWITCHCAPVCC,OLED_ADDRESS,true,false);
 if(eyesReady){
  drawEveEyes();
  Serial.println("OLED ready: ten EVE expressions");
 } else Serial.println("OLED not found: check SDA D4, SCL D5, 3.3V, GND");
 WiFi.mode(WIFI_AP);
 if(WiFi.softAP(WIFI_NAME,WIFI_PASSWORD)){
  Serial.print("WiFi IP: ");Serial.println(WiFi.softAPIP());
 } else Serial.println("ERROR: WiFi access point failed");
 server.on("/",HTTP_GET,[](){server.send_P(200,"text/html",WEB_PAGE);});
 server.on("/cmd",HTTP_GET,handleCommand);
 server.begin();
 lastExpression=millis();
 lastEyeFrame=millis();
 Serial.println("Ready: motors stopped; open http://192.168.4.1");
}
void loop(){
 server.handleClient();
 unsigned long now=millis();
 if(eyesReady){
  if(now-lastExpression>=5000UL){
   lastExpression=now;
   expression=(expression+1)%10;
  }
  if(now-lastEyeFrame>=50UL){
   lastEyeFrame=now;
   drawEveEyes();
  }
 }
 if(activeCommand!='s' && now-lastMotorCommand>COMMAND_TIMEOUT){
  applyCommand('s');
  Serial.println("Safety stop: command timeout");
 }
}