#include <Arduino.h>
#include <DNSServer.h>
#include <ESP8266WebServer.h>
#include <ESP8266WiFi.h>
#include <stdint.h>
#include <string.h>

// Projeto educacional para uma rede de laboratório isolada.
// Só registre o corpo fixo de demonstração enviado ao endpoint /lab/request.
// Não solicite nem armazene senhas, e-mail, MAC ou dados de autenticação.
// O HotSpot usa seu próprio registro interno para limitar o acesso de teste;
// o ESP recebe apenas o IP local e os cabeçalhos informados no aviso.
// No modo MikroTik, configure o SSID e a senha da rede isolada do laboratório.
// As credenciais ficam somente neste arquivo local; não as compartilhe.
enum class NetworkMode : uint8_t { StandaloneAp, MikroTikStation };
constexpr NetworkMode NETWORK_MODE = NetworkMode::MikroTikStation;
constexpr char LAB_WIFI_SSID[] = "AULA-HONEYPOT-EDU";
constexpr char LAB_WIFI_PASSWORD[] = "honeypot";

// Modo independente, útil para testar o portal sem o MikroTik.
constexpr char AP_SSID[] = "AULA-HONEYPOT-EDU";
constexpr char AP_PASSWORD[] = "TROQUE-ESTA-SENHA";
constexpr char ADMIN_USER[] = "professor";
constexpr char ADMIN_PASSWORD[] = "admin";

constexpr uint8_t DNS_PORT = 53;
constexpr uint8_t AP_CHANNEL = 6;
constexpr uint8_t MAX_STATIONS = 8;
constexpr uint8_t MAX_EVENTS = 20;
constexpr uint8_t MAX_CONSENTED_CLIENTS = 8;
constexpr char DEMO_REQUEST_BODY[] = "{\"atividade\":\"demo\",\"mensagem\":\"DADO_FICTICIO_SEM_DADOS_PESSOAIS\"}";

DNSServer dnsServer;
ESP8266WebServer server(80);

const char *CAPTURED_HEADERS[] = {
  "Authorization",
  "User-Agent",
  "Accept-Language",
  "Host",
  "Referer"
};

struct Event {
  uint32_t uptimeSeconds;
  char type[24];
  char ip[16];
  char method[8];
  char path[64];
  char userAgent[96];
  char language[32];
  char host[48];
  char referer[64];
  char body[112];
};

Event events[MAX_EVENTS];
String consentedClients[MAX_CONSENTED_CLIENTS];
uint8_t eventWriteIndex = 0;
uint8_t eventCount = 0;
bool stationConnectedPreviously = false;

static const char PORTAL_HTML[] PROGMEM = R"rawliteral(
<!doctype html>
<html lang="pt-BR">
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width,initial-scale=1">
  <meta name="theme-color" content="#123047">
  <title>Laboratório de redes</title>
  <style>
    :root{color-scheme:light dark;font-family:system-ui,sans-serif}body{max-width:720px;margin:3rem auto;padding:0 1rem;line-height:1.55}
    main{border:1px solid #8798a5;border-radius:14px;padding:1.5rem}h1{font-size:1.65rem}.tag{font-weight:700;color:#087f5b}
    button{border:0;border-radius:8px;padding:.8rem 1rem;margin:.5rem .5rem .5rem 0;font:inherit;cursor:pointer;background:#126782;color:white}
    button:disabled{opacity:.6;cursor:wait}.notice{background:#fff3cd;color:#332701;padding:1rem;border-radius:8px}
    a{color:#087ea4}#participation{display:none;margin-top:1.2rem}#message{min-height:1.5rem}
  </style>
</head>
<body>
<main>
  <p class="tag">EXPERIMENTO EDUCACIONAL · REDE CONTROLADA</p>
  <h1>Portal de conscientização em segurança</h1>
  <p>Este portal é uma simulação educativa hospedada no NodeMCU. A internet, se estiver disponível, é fornecida pelo roteador do laboratório; use somente dispositivos e dados de teste.</p>
  <section class="notice" aria-label="Aviso sobre dados">
    <strong>O que será registrado se você participar:</strong>
    o IP local, navegador, idioma, Host e Referer das ações do exercício. Requisições automáticas de outros caminhos são ignoradas.
    O corpo HTTP só é guardado em <code>/lab/request</code>, e esse botão envia um JSON fixo de demonstração, sem dados pessoais.
    Os dados ficam somente na memória do NodeMCU e são apagados ao reiniciar a placa ou quando o professor limpa o painel.
    O MikroTik usa o identificador Wi-Fi do dispositivo somente para limitar a sessão de teste; esse identificador não é enviado ao ESP.
    <strong>Não informe senhas, nomes, e-mails ou dados pessoais.</strong> O exercício não pede credenciais.
  </section>
  <p>Ao participar, você autoriza o registro temporário desses metadados para a atividade da aula.</p>
  <button id="consent" type="button">Li o aviso e aceito participar</button>
  <section id="participation">
    <h2>Faça a simulação</h2>
    <p>O botão abaixo registra uma tentativa fictícia. Nenhuma senha ou campo de login é enviado.</p>
    <button id="simulate" type="button">Simular tentativa de acesso</button>
    <p>Este segundo botão envia um corpo JSON fictício para vermos a estrutura de um POST.</p>
    <button id="send-demo" type="button">Enviar exemplo de requisição HTTP</button>
    <p><a href="/admin">Painel do professor</a> (requer autenticação).</p>
  </section>
  <p id="message" role="status" aria-live="polite"></p>
</main>
<script>
const message=document.getElementById('message');
document.getElementById('consent').addEventListener('click',async()=>{
  const button=document.getElementById('consent');button.disabled=true;
  try{const r=await fetch('/consent',{method:'POST'});if(!r.ok)throw new Error();
    if(window.parent!==window){
      button.textContent='Aceite registrado';message.textContent='Consentimento registrado. Liberando a sessão de teste…';
      window.parent.postMessage({type:'honeypot-consent'},'http://192.168.88.1');
    }else{
      document.getElementById('participation').style.display='block';
      button.textContent='Participação iniciada';message.textContent='Consentimento registrado nesta sessão.';
    }
  }catch(e){button.disabled=false;message.textContent='Não foi possível iniciar. Recarregue a página e tente novamente.';}
});
document.getElementById('simulate').addEventListener('click',async()=>{
  const button=document.getElementById('simulate');button.disabled=true;
  try{const r=await fetch('/simulate',{method:'POST'});if(!r.ok)throw new Error();message.textContent='Tentativa fictícia registrada. Nenhuma credencial foi coletada.';}
  catch(e){message.textContent='Não foi possível registrar a simulação.';}
  finally{button.disabled=false;}
});
document.getElementById('send-demo').addEventListener('click',async()=>{
  const button=document.getElementById('send-demo');button.disabled=true;
  try{const r=await fetch('/lab/request',{method:'POST',headers:{'Content-Type':'application/json'},body:'{"atividade":"demo","mensagem":"DADO_FICTICIO_SEM_DADOS_PESSOAIS"}'});
    if(!r.ok)throw new Error();message.textContent='JSON fictício enviado. O painel mostra o corpo deste endpoint de demonstração.';}
  catch(e){message.textContent='Não foi possível enviar o exemplo.';}
  finally{button.disabled=false;}
});
</script>
</body>
</html>
)rawliteral";

static const char ADMIN_HTML[] PROGMEM = R"rawliteral(
<!doctype html>
<html lang="pt-BR">
<head>
  <meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
  <title>Painel do laboratório</title>
  <style>
    body{font:16px system-ui,sans-serif;max-width:1100px;margin:2rem auto;padding:0 1rem}header{display:flex;gap:1rem;align-items:center;justify-content:space-between;flex-wrap:wrap}
    button{padding:.65rem .9rem;font:inherit;cursor:pointer}table{border-collapse:collapse;width:100%;margin-top:1rem}th,td{border:1px solid #9aa8b2;padding:.55rem;text-align:left;vertical-align:top;overflow-wrap:anywhere}th{background:#eaf0f3}
    .scroll{overflow-x:auto}.muted{color:#52616b}#status{min-height:1.5rem}
  </style>
</head>
<body>
<header><div><h1>Painel do laboratório</h1><p class="muted">Registros em RAM · tempo desde a inicialização · atualização automática</p></div>
  <button id="clear" type="button">Apagar registros</button></header>
<p id="status" role="status" aria-live="polite"></p>
<div class="scroll"><table><thead><tr><th>Tempo (s)</th><th>Evento</th><th>IP local</th><th>Método / caminho</th><th>User-Agent</th><th>Idioma</th><th>Host</th><th>Referer</th><th>Corpo de demonstração</th></tr></thead><tbody id="events"></tbody></table></div>
<script>
const body=document.getElementById('events'),status=document.getElementById('status');
function cell(row,value){const td=document.createElement('td');td.textContent=value||'—';row.appendChild(td);}
async function refresh(){try{const r=await fetch('/api/events',{cache:'no-store'});if(!r.ok)throw new Error();const data=await r.json();body.replaceChildren();
  for(const e of data.events){const row=document.createElement('tr');cell(row,e.seconds);cell(row,e.type);cell(row,e.ip);cell(row,e.method+' '+e.path);cell(row,e.ua);cell(row,e.language);cell(row,e.host);cell(row,e.referer);cell(row,e.body);body.appendChild(row);}
  status.textContent=data.total+' registro(s) em memória. Os mais antigos são substituídos ao atingir o limite.';
}catch(e){status.textContent='Falha ao carregar os registros. Verifique a conexão com a rede do laboratório.';}}
document.getElementById('clear').addEventListener('click',async()=>{if(!confirm('Apagar os registros mantidos nesta sessão?'))return;
  const r=await fetch('/api/clear',{method:'POST'});status.textContent=r.ok?'Registros apagados.':'Falha ao apagar os registros.';refresh();});
refresh();setInterval(refresh,3000);
</script>
</body>
</html>
)rawliteral";

void copyField(char *destination, size_t capacity, const String &source) {
  if (capacity == 0) return;
  source.toCharArray(destination, capacity);
}

const char *requestMethodName(HTTPMethod method) {
  switch (method) {
    case HTTP_GET: return "GET";
    case HTTP_POST: return "POST";
    case HTTP_PUT: return "PUT";
    case HTTP_PATCH: return "PATCH";
    case HTTP_DELETE: return "DELETE";
    case HTTP_OPTIONS: return "OPTIONS";
    case HTTP_HEAD: return "HEAD";
    default: return "OTHER";
  }
}

String clientIp() {
  return server.client().remoteIP().toString();
}

bool hasConsent(const String &ip) {
  for (uint8_t i = 0; i < MAX_CONSENTED_CLIENTS; ++i) {
    if (consentedClients[i] == ip) return true;
  }
  return false;
}

void grantConsent(const String &ip) {
  for (uint8_t i = 0; i < MAX_CONSENTED_CLIENTS; ++i) {
    if (consentedClients[i].length() == 0 || consentedClients[i] == ip) {
      consentedClients[i] = ip;
      return;
    }
  }
  // A tabela de consentimento tem oito vagas; reutilize a primeira se um
  // cliente trocar de endereço durante a aula.
  consentedClients[0] = ip;
}

void addEvent(const char *type, const char *requestBody = "") {
  const String ip = clientIp();
  if (!hasConsent(ip)) return;

  Event &event = events[eventWriteIndex];
  event.uptimeSeconds = millis() / 1000UL;
  copyField(event.type, sizeof(event.type), String(type));
  copyField(event.ip, sizeof(event.ip), ip);
  copyField(event.method, sizeof(event.method), String(requestMethodName(server.method())));
  copyField(event.path, sizeof(event.path), server.uri());
  copyField(event.userAgent, sizeof(event.userAgent), server.header("User-Agent"));
  copyField(event.language, sizeof(event.language), server.header("Accept-Language"));
  copyField(event.host, sizeof(event.host), server.header("Host"));
  copyField(event.referer, sizeof(event.referer), server.header("Referer"));
  copyField(event.body, sizeof(event.body), String(requestBody));

  eventWriteIndex = (eventWriteIndex + 1) % MAX_EVENTS;
  if (eventCount < MAX_EVENTS) ++eventCount;

  Serial.printf("[evento] t=%lus tipo=%s ip=%s metodo=%s caminho=%s ua=%s idioma=%s\n",
                static_cast<unsigned long>(event.uptimeSeconds), event.type,
                event.ip, event.method, event.path, event.userAgent, event.language);
}

void appendJsonString(String &json, const char *value) {
  json += '"';
  for (const char *p = value; *p; ++p) {
    const uint8_t c = static_cast<uint8_t>(*p);
    if (c == '"' || c == '\\') {
      json += '\\';
      json += static_cast<char>(c);
    } else if (c == '\n') {
      json += F("\\n");
    } else if (c == '\r') {
      json += F("\\r");
    } else if (c == '\t') {
      json += F("\\t");
    } else if (c >= 0x20) {
      json += static_cast<char>(c);
    }
  }
  json += '"';
}

void handlePortal() {
  server.send_P(200, "text/html; charset=utf-8", PORTAL_HTML);
}

void handleConsent() {
  const String ip = clientIp();
  grantConsent(ip);
  addEvent("consent_granted");
  server.send(204, "text/plain", "");
}

void handleSimulation() {
  if (!hasConsent(clientIp())) {
    server.send(403, "text/plain; charset=utf-8", "Aceite o aviso antes da simulação.");
    return;
  }
  addEvent("simulated_login_attempt");
  server.send(200, "text/plain; charset=utf-8", "Tentativa fictícia registrada. Nenhuma credencial foi recebida.");
}

void handleDemoRequest() {
  if (!hasConsent(clientIp())) {
    server.send(403, "text/plain; charset=utf-8", "Aceite o aviso antes da demonstração.");
    return;
  }

  const String body = server.arg("plain");
  if (body != DEMO_REQUEST_BODY) {
    server.send(400, "text/plain; charset=utf-8", "Este endpoint aceita somente o exemplo fictício exibido no portal.");
    return;
  }

  addEvent("demo_request_body", body.c_str());
  server.send(200, "text/plain; charset=utf-8", "Corpo JSON fictício registrado.");
}

void handleAdmin() {
  if (!server.authenticate(ADMIN_USER, ADMIN_PASSWORD)) {
    server.requestAuthentication(BASIC_AUTH, "Painel do professor");
    return;
  }
  server.send_P(200, "text/html; charset=utf-8", ADMIN_HTML);
}

void handleEvents() {
  if (!server.authenticate(ADMIN_USER, ADMIN_PASSWORD)) {
    server.requestAuthentication(BASIC_AUTH, "Painel do professor");
    return;
  }

  String json;
  json.reserve(9000);
  json = F("{\"total\":");
  json += String(static_cast<unsigned int>(eventCount));
  json += F(",\"events\":[");

  const uint8_t first = (eventWriteIndex + MAX_EVENTS - eventCount) % MAX_EVENTS;
  for (uint8_t i = 0; i < eventCount; ++i) {
    const Event &event = events[(first + i) % MAX_EVENTS];
    if (i > 0) json += ',';
    json += F("{\"seconds\":");
    json += event.uptimeSeconds;
    json += F(",\"type\":");
    appendJsonString(json, event.type);
    json += F(",\"ip\":");
    appendJsonString(json, event.ip);
    json += F(",\"method\":");
    appendJsonString(json, event.method);
    json += F(",\"path\":");
    appendJsonString(json, event.path);
    json += F(",\"ua\":");
    appendJsonString(json, event.userAgent);
    json += F(",\"language\":");
    appendJsonString(json, event.language);
    json += F(",\"host\":");
    appendJsonString(json, event.host);
    json += F(",\"referer\":");
    appendJsonString(json, event.referer);
    json += F(",\"body\":");
    appendJsonString(json, event.body);
    json += '}';
  }
  json += F("]}");
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json; charset=utf-8", json);
}

void handleClearEvents() {
  if (!server.authenticate(ADMIN_USER, ADMIN_PASSWORD)) {
    server.requestAuthentication(BASIC_AUTH, "Painel do professor");
    return;
  }
  eventWriteIndex = 0;
  eventCount = 0;
  memset(events, 0, sizeof(events));
  server.send(204, "text/plain", "");
}

void handleNotFound() {
  // No modo AP independente, o DNS aponta para este dispositivo. No modo
  // MikroTik, esta página aparece quando o cliente abre diretamente o IP do ESP.
  // Rotas desconhecidas não são registradas.
  server.send_P(200, "text/html; charset=utf-8", PORTAL_HTML);
}

void startNetwork() {
  WiFi.persistent(false);
  WiFi.setSleepMode(WIFI_NONE_SLEEP);

  if (NETWORK_MODE == NetworkMode::StandaloneAp) {
    WiFi.mode(WIFI_AP);
    const bool apStarted = WiFi.softAP(AP_SSID, AP_PASSWORD, AP_CHANNEL, false, MAX_STATIONS);
    if (!apStarted) {
      Serial.println(F("Falha ao iniciar o ponto de acesso independente."));
      return;
    }

    const IPAddress apIp = WiFi.softAPIP();
    dnsServer.start(DNS_PORT, "*", apIp);
    Serial.printf("AP iniciado. Portal: http://%s/\n", apIp.toString().c_str());
    Serial.printf("Painel do professor: http://%s/admin\n", apIp.toString().c_str());
    return;
  }

  WiFi.mode(WIFI_STA);
  WiFi.hostname("honeypot-esp8266");
  WiFi.setAutoReconnect(true);
  WiFi.begin(LAB_WIFI_SSID, LAB_WIFI_PASSWORD);

  Serial.println(F("Conectando o ESP à rede do laboratório..."));
  const uint32_t startedAt = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - startedAt < 20000) {
    delay(250);
    yield();
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println(F("ESP conectado à rede do laboratório."));
  } else {
    Serial.println(F("ESP ainda sem conexão. Confira SSID e senha; o servidor iniciará e o Wi-Fi tentará reconectar."));
  }
}

void setup() {
  Serial.begin(115200);
  Serial.println();
  Serial.println(F("Honeypot educacional: sem coleta de credenciais."));
  startNetwork();

  server.collectHeaders(CAPTURED_HEADERS, sizeof(CAPTURED_HEADERS) / sizeof(CAPTURED_HEADERS[0]));
  server.on("/", HTTP_GET, handlePortal);
  server.on("/consent", HTTP_POST, handleConsent);
  server.on("/simulate", HTTP_POST, handleSimulation);
  server.on("/lab/request", HTTP_POST, handleDemoRequest);
  server.on("/admin", HTTP_GET, handleAdmin);
  server.on("/api/events", HTTP_GET, handleEvents);
  server.on("/api/clear", HTTP_POST, handleClearEvents);
  server.onNotFound(handleNotFound);
  server.begin();
  Serial.println(F("Servidor HTTP iniciado."));
}

void loop() {
  if (NETWORK_MODE == NetworkMode::StandaloneAp) dnsServer.processNextRequest();
  if (NETWORK_MODE == NetworkMode::MikroTikStation) {
    const bool connected = WiFi.status() == WL_CONNECTED;
    if (connected && !stationConnectedPreviously) {
      const IPAddress espIp = WiFi.localIP();
      Serial.printf("Portal: http://%s/\n", espIp.toString().c_str());
      Serial.printf("Painel do professor: http://%s/admin\n", espIp.toString().c_str());
    }
    stationConnectedPreviously = connected;
  }
  server.handleClient();
  yield();
}
