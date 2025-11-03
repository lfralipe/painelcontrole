#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <DNSServer.h>

// Substitua pelo seu Wi-Fi
const char* ssid = "NOME_DA_REDE";
const char* password = "SENHA_DA_REDE";

// Variáveis globais do controle
int inicio = 1;
int fim = 10;
int numeroAtual = 0;
String salaAtual = "Sala 1";
String historico[5]; // últimos 5 números

ESP8266WebServer server(80);

// HTML do controle
String controleHTML = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
<meta charset="UTF-8">
<title>Controle de Atendimento</title>
<style>
body { font-family: Arial; text-align: center; background: #f9f9f9; color: #333; margin-top: 40px; }
input { font-size: 18px; padding: 6px; margin: 8px; width: 100px; border:1px solid #ccc; border-radius:5px;}
button { font-size:20px; padding:12px 25px; margin:8px; border:none; border-radius:8px; cursor:pointer; color:white; transition:0.3s;}
#btnChamar{background:#6c757d;} #btnChamar:hover{background:#5a6268;}
#btnConfig{background:#5a9bd4;} #btnConfig:hover{background:#4a88c0;}
#btnReset{background:#d9534f;} #btnReset:hover{background:#c9302c;}
#btnRepetir{background:#f0ad4e;} #btnRepetir:hover{background:#ec971f;}
#btnSala{background:#8fbc8f;} #btnSala:hover{background:#7aa87a;}
#status{font-size:18px; color:#333; margin-top:15px;}
footer{ text-align:center; padding:10px; background:#e6e6e6; color:#333; font-size:16px; margin-top:20px; border-top:1px solid #ccc;}
</style>
</head>
<body>
<h1>Controle de Atendimento</h1>
<div>
<input type="number" id="inicio" placeholder="Início">
<input type="number" id="fim" placeholder="Fim">
<button id="btnConfig" onclick="configurar()">Configurar Intervalo</button>
</div>
<div>
<input type="text" id="sala" placeholder="Sala">
<button id="btnSala" onclick="alterarSala()">Alterar Sala</button>
</div>
<div>
<button id="btnChamar" onclick="chamar()">Chamar Próximo</button>
<button id="btnRepetir" onclick="repetir()">Repetir Número</button>
<button id="btnReset" onclick="resetar()">Resetar</button>
</div>
<div id="status"></div>
<footer id="rodape">Data e Hora</footer>

<script>
function configurar(){
  let inicio = document.getElementById("inicio").value;
  let fim = document.getElementById("fim").value;
  fetch(`/config?inicio=${inicio}&fim=${fim}`)
  .then(r=>r.text()).then(txt=>document.getElementById("status").innerText=txt);
}

function alterarSala(){
  let sala = document.getElementById("sala").value;
  fetch(`/sala?sala=${sala}`)
  .then(r=>r.text()).then(txt=>document.getElementById("status").innerText=txt);
}

function chamar(){
  fetch("/chamar").then(r=>r.text()).then(txt=>document.getElementById("status").innerText=txt);
}

function repetir(){
  fetch("/repetir").then(r=>r.text()).then(txt=>document.getElementById("status").innerText=txt);
}

function resetar(){
  fetch("/reset").then(r=>r.text()).then(txt=>document.getElementById("status").innerText=txt);
}

// Atualiza data/hora
function atualizarDataHora(){
  document.getElementById("rodape").innerText="Data: "+new Date().toLocaleDateString()+" | Hora: "+new Date().toLocaleTimeString();
}
setInterval(atualizarDataHora,1000);
atualizarDataHora();
</script>
</body>
</html>
)rawliteral";

// HTML do painel
String painelHTML = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
<meta charset="UTF-8">
<title>Painel de Chamada</title>
<style>
body { margin:0; font-family:Arial; display:flex; flex-direction:column; height:100vh; background:#f9f9f9; color:#333; }
.container { display:flex; flex:1; width:100%; }
.atual { flex:7; display:flex; flex-direction:column; justify-content:center; align-items:center; border-right:2px solid #ccc; }
.atual h1 { font-size:150px; margin:0; font-family:'Courier New', monospace;}
.atual h2 { font-size:40px; margin:10px 0; }
.flash { color:#888; transform:scale(1.2); transition:all 0.5s; }
.ultimos { flex:3; display:flex; flex-direction:column; align-items:center; justify-content:center; }
.ultimos h2 { font-size:30px; color:#555; margin-bottom:15px; }
#lista { display:flex; flex-direction:column; gap:12px; }
.numero-anterior { font-size:40px; background:#e6e6e6; padding:10px 25px; border-radius:12px; box-shadow:0 0 8px #ccc; text-align:center; font-family:'Courier New', monospace; color:#333;}
footer{ text-align:center; padding:10px; background:#ddd; color:#333; font-size:16px; }
</style>
</head>
<body>
<div class="container">
  <div class="atual">
    <h1 id="numero">0</h1>
    <h2 id="salaPainel">Sala: -</h2>
  </div>
  <div class="ultimos">
    <h2>Últimos Chamados</h2>
    <div id="lista"></div>
  </div>
</div>
<footer id="rodape">Data e Hora</footer>

<script>
function atualizarPainel(){
  fetch("/dados").then(r=>r.json()).then(d=>{
    document.getElementById("numero").innerText=d.numeroAtual;
    document.getElementById("salaPainel").innerText="Sala: "+d.salaAtual;
    const listaDiv=document.getElementById("lista");
    listaDiv.innerHTML="";
    d.historico.forEach(item=>{
      let div=document.createElement('div');
      div.className='numero-anterior';
      div.textContent=`Senha ${item.numero} - Sala: ${item.sala}`;
      listaDiv.appendChild(div);
    });
  });
  document.getElementById("rodape").innerText="Data: "+new Date().toLocaleDateString()+" | Hora: "+new Date().toLocaleTimeString();
}

setInterval(atualizarPainel,500);
atualizarPainel();
</script>
</body>
</html>
)rawliteral";

// Funções do servidor
void handleControle() { server.send(200, "text/html", controleHTML); }
void handlePainel() { server.send(200, "text/html", painelHTML); }

void handleDados() {
  String json = "{";
  json += "\"numeroAtual\":" + String(numeroAtual) + ",";
  json += "\"salaAtual\":\"" + salaAtual + "\",";
  json += "\"historico\":[";
  for(int i=0;i<5;i++){
    if(historico[i]!=""){
      json += "{\"numero\":" + String(historico[i].toInt()) + ",\"sala\":\"" + salaAtual + "\"},";
    }
  }
  if(json.endsWith(",")) json.remove(json.length()-1);
  json += "]}";
  server.send(200,"application/json",json);
}

void handleConfig() {
  if(server.hasArg("inicio") && server.hasArg("fim")){
    inicio = server.arg("inicio").toInt();
    fim = server.arg("fim").toInt();
    numeroAtual = inicio-1;
    for(int i=0;i<5;i++) historico[i]="";
    server.send(200,"text/plain","Intervalo configurado: "+String(inicio)+"-"+String(fim));
  }
}

void handleSala() {
  if(server.hasArg("sala")){
    salaAtual = server.arg("sala");
    server.send(200,"text/plain","Sala alterada para: "+salaAtual);
  }
}

void handleChamar() {
  if(numeroAtual < fim){
    numeroAtual++;
    for(int i=4;i>0;i--) historico[i]=historico[i-1];
    historico[0]=String(numeroAtual);
    server.send(200,"text/plain","Chamando senha: "+String(numeroAtual)+", Sala: "+salaAtual);
  } else server.send(200,"text/plain","Fim do intervalo!");
}

void handleRepetir() {
  server.send(200,"text/plain","Repetindo senha: "+String(numeroAtual)+", Sala: "+salaAtual);
}

void handleReset() {
  numeroAtual=0; inicio=1; fim=10;
  for(int i=0;i<5;i++) historico[i]="";
  server.send(200,"text/plain","Intervalo resetado!");
}

void setup() {
  Serial.begin(115200);
  WiFi.begin(ssid, password);
  Serial.print("Conectando-se à rede Wi-Fi");
  while(WiFi.status()!=WL_CONNECTED){ delay(500); Serial.print("."); }
  Serial.println("\nConectado! IP: "+WiFi.localIP().toString());

  server.on("/", handleControle);
  server.on("/painel", handlePainel);
  server.on("/dados", handleDados);
  server.on("/config", handleConfig);
  server.on("/sala", handleSala);
  server.on("/chamar", handleChamar);
  server.on("/repetir", handleRepetir);
  server.on("/reset", handleReset);
  server.begin();
  Serial.println("Servidor iniciado!");
}

void loop() {
  server.handleClient();
}
