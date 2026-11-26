/*
 * Carrinho ESP32 + Ponte H L298N + 4 motores DC
 * Controle pelo celular via Wi-Fi (sem app: abre no navegador).
 *
 * Como usar:
 *  1. Grave este código no ESP32 (Arduino IDE, placa "ESP32 Dev Module").
 *  2. No celular, conecte na rede Wi-Fi "Carrinho-ESP32" (senha 12345678).
 *  3. Abra o navegador em http://192.168.4.1
 *  4. Segure os botões para andar; soltou, o carrinho para.
 *
 * Segurança: se o ESP32 ficar 500 ms sem receber comando (celular
 * desconectou, saiu do alcance...), os motores param sozinhos.
 */

#include <WiFi.h>
#include <WebServer.h>

// ---------- Wi-Fi (Access Point próprio do carrinho) ----------
const char* WIFI_NOME  = "Carrinho-ESP32";
const char* WIFI_SENHA = "12345678";   // mínimo 8 caracteres

// ---------- Pinos (iguais ao diagrama) ----------
const int ENA = 14;  // PWM lado esquerdo  (M1 + M2)
const int IN1 = 27;
const int IN2 = 26;
const int IN3 = 25;
const int IN4 = 33;
const int ENB = 32;  // PWM lado direito   (M3 + M4)

// ---------- PWM ----------
const int PWM_FREQ = 1000;  // Hz
const int PWM_RES  = 8;     // 8 bits -> 0..255

// Limite de PWM para proteger os motores.
// Fonte de 12 V - ~2 V de queda no L298N = ~10 V nos motores em 100%.
// Motores amarelos (TT) são de 3-6 V, então limitamos a ~60% (≈ 6 V).
// Se usar bateria de 7,4 V, pode subir para 255.
const int PWM_MAX = 150;
#if ESP_ARDUINO_VERSION_MAJOR < 3
const int CANAL_A = 0;
const int CANAL_B = 1;
#endif

int velocidade = 200;                 // 0..255 (ajustável pelo celular)
unsigned long ultimoComando = 0;
const unsigned long TIMEOUT_MS = 500;

WebServer server(80);

// ---------- Controle dos motores ----------
void escreverPWM(bool ladoA, int valor) {
  valor = valor * PWM_MAX / 255;   // aplica o limite
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(ladoA ? ENA : ENB, valor);
#else
  ledcWrite(ladoA ? CANAL_A : CANAL_B, valor);
#endif
}

// v de -255 (ré) a 255 (frente)
void ladoEsquerdo(int v) {
  digitalWrite(IN1, v > 0 ? HIGH : LOW);
  digitalWrite(IN2, v < 0 ? HIGH : LOW);
  escreverPWM(true, abs(v));
}

void ladoDireito(int v) {
  digitalWrite(IN3, v > 0 ? HIGH : LOW);
  digitalWrite(IN4, v < 0 ? HIGH : LOW);
  escreverPWM(false, abs(v));
}

void parar() {
  ladoEsquerdo(0);
  ladoDireito(0);
}

void mover(char d) {
  int v = velocidade;
  switch (d) {
    case 'F': ladoEsquerdo(v);      ladoDireito(v);      break; // frente
    case 'B': ladoEsquerdo(-v);     ladoDireito(-v);     break; // ré
    case 'L': ladoEsquerdo(-v);     ladoDireito(v);      break; // gira p/ esquerda
    case 'R': ladoEsquerdo(v);      ladoDireito(-v);     break; // gira p/ direita
    case 'Q': ladoEsquerdo(v / 3);  ladoDireito(v);      break; // curva frente-esq.
    case 'E': ladoEsquerdo(v);      ladoDireito(v / 3);  break; // curva frente-dir.
    default:  parar();                                   break; // 'S' ou desconhecido
  }
}

// ---------- Página do controle (HTML/JS) ----------
const char PAGINA[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html lang="pt-br"><head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,user-scalable=no">
<title>Carrinho ESP32</title>
<style>
  body{margin:0;font-family:sans-serif;background:#1e272e;color:#fff;text-align:center;
       user-select:none;-webkit-user-select:none;touch-action:none}
  h2{margin:16px 0 4px}
  .grid{display:grid;grid-template-columns:repeat(3,90px);grid-gap:12px;justify-content:center;margin:20px auto}
  button{height:90px;font-size:32px;border:0;border-radius:16px;background:#0984e3;color:#fff}
  button:active,button.on{background:#00b894}
  #stop{background:#d63031}
  .vel{margin:10px 24px}
  input[type=range]{width:100%;height:40px}
  #st{font-size:13px;color:#b2bec3}
</style></head><body>
<h2>Carrinho ESP32</h2>
<div id="st">conectado</div>
<div class="grid">
  <button data-d="Q">&#8598;</button><button data-d="F">&#9650;</button><button data-d="E">&#8599;</button>
  <button data-d="L">&#9664;</button><button id="stop" data-d="S">&#9632;</button><button data-d="R">&#9654;</button>
  <span></span><button data-d="B">&#9660;</button><span></span>
</div>
<div class="vel">Velocidade: <b id="vv">200</b>
  <input id="vel" type="range" min="120" max="255" value="200"></div>
<script>
let atual='S', timer=null;
const vel=document.getElementById('vel'), vv=document.getElementById('vv'), st=document.getElementById('st');
vel.oninput=()=>vv.textContent=vel.value;
function enviar(d){
  fetch('/cmd?d='+d+'&v='+vel.value).then(()=>st.textContent='conectado')
    .catch(()=>st.textContent='sem conexão!');
}
function iniciar(d,btn){
  atual=d; btn.classList.add('on'); enviar(d);
  clearInterval(timer);
  if(d!=='S') timer=setInterval(()=>enviar(atual),150); // mantém vivo
}
function soltar(btn){
  btn.classList.remove('on'); clearInterval(timer); atual='S'; enviar('S');
}
document.querySelectorAll('button').forEach(b=>{
  b.addEventListener('pointerdown',e=>{e.preventDefault();iniciar(b.dataset.d,b)});
  ['pointerup','pointerleave','pointercancel'].forEach(ev=>b.addEventListener(ev,()=>soltar(b)));
  b.addEventListener('contextmenu',e=>e.preventDefault());
});
</script></body></html>
)rawliteral";

// ---------- Rotas ----------
void rotaRaiz() {
  server.send_P(200, "text/html", PAGINA);
}

void rotaComando() {
  if (server.hasArg("v")) {
    velocidade = constrain(server.arg("v").toInt(), 0, 255);
  }
  char d = server.hasArg("d") ? server.arg("d")[0] : 'S';
  mover(d);
  ultimoComando = millis();
  server.send(200, "text/plain", "ok");
}

// ---------- Setup / Loop ----------
void setup() {
  Serial.begin(115200);

  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);

#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttach(ENA, PWM_FREQ, PWM_RES);
  ledcAttach(ENB, PWM_FREQ, PWM_RES);
#else
  ledcSetup(CANAL_A, PWM_FREQ, PWM_RES);
  ledcSetup(CANAL_B, PWM_FREQ, PWM_RES);
  ledcAttachPin(ENA, CANAL_A);
  ledcAttachPin(ENB, CANAL_B);
#endif
  parar();

  WiFi.mode(WIFI_AP);
  WiFi.softAP(WIFI_NOME, WIFI_SENHA);
  Serial.print("Rede: ");
  Serial.println(WIFI_NOME);
  Serial.print("Abra no celular: http://");
  Serial.println(WiFi.softAPIP());   // normalmente 192.168.4.1

  server.on("/", rotaRaiz);
  server.on("/cmd", rotaComando);
  server.begin();
}

void loop() {
  server.handleClient();

  // Failsafe: sem comando recente -> para
  if (millis() - ultimoComando > TIMEOUT_MS) {
    parar();
  }
}
