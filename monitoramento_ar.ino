/*
 * ============================================================
 *  Sistema Inteligente de Monitoramento da Qualidade do Ar
 *  Universidade Presbiteriana Mackenzie - 2026
 *  Autores: Raphael Satomi Gomes de Andrade, Andre Luis de Oliveira
 * ============================================================
 *
 *  Hardware:
 *    - Microcontrolador: ESP32
 *    - Sensor de gás:    MQ-135 (pino analógico GPIO34/VP)
 *    - Atuador:          Buzzer  (pino digital  GPIO26)
 *
 *  Comunicação:
 *    - Protocolo: MQTT (publish/subscribe)
 *    - Broker:    Mosquitto (local ou HiveMQ público)
 *    - Tópico:    /qualidade-ar/sensor1/ppm
 *
 *  Bibliotecas necessárias (instalar via Arduino IDE > Gerenciador):
 *    - PubSubClient  (Nick O'Leary)  versão >= 2.8
 *    - WiFi.h        (built-in ESP32)
 *
 *  Fluxo:
 *    1. Leitura analógica do MQ-135
 *    2. Conversão ADC → ppm (fórmula de calibração)
 *    3. Se ppm > LIMIAR_CRITICO → aciona buzzer
 *    4. Publica ppm no broker MQTT a cada INTERVALO_MS
 * ============================================================
 */

#include <WiFi.h>
#include <PubSubClient.h>

// ──────────────────────────────────────────────
//  CONFIGURAÇÕES — edite aqui antes de compilar
// ──────────────────────────────────────────────

// Wi-Fi
const char* WIFI_SSID     = "SEU_WIFI_AQUI";
const char* WIFI_PASSWORD = "SUA_SENHA_AQUI";

// Broker MQTT
// Opção 1 – broker local Mosquitto: use o IP da sua máquina, ex: "192.168.1.100"
// Opção 2 – broker público HiveMQ: "broker.hivemq.com"
const char* MQTT_BROKER   = "broker.hivemq.com";
const int   MQTT_PORT     = 1883;
const char* MQTT_CLIENT_ID = "esp32-ar-mackenzie";
const char* MQTT_TOPIC    = "/qualidade-ar/sensor1/ppm";

// Pinos
const int PINO_MQ135 = 34;   // GPIO34 (VP) – entrada analógica
const int PINO_BUZZER = 26;  // GPIO26      – saída digital

// Parâmetros do sensor
const int LIMIAR_CRITICO = 1000;  // ppm – acima disso o buzzer é acionado
const int INTERVALO_MS   = 2000;  // intervalo entre leituras (ms)

// Calibração MQ-135 (valores aproximados para CO₂ em ar limpo)
// Ajuste RL_VALUE e RO_CLEAN_AIR_FACTOR conforme datasheet e ambiente
const float RL_VALUE          = 10.0;   // Resistência de carga (kΩ)
const float RO_CLEAN_AIR_FACTOR = 3.6;  // Fator Rs/Ro em ar limpo
float Ro = 10.0;                         // Resistência base (calibrada no setup)

// ──────────────────────────────────────────────
//  OBJETOS GLOBAIS
// ──────────────────────────────────────────────
WiFiClient   espClient;
PubSubClient mqttClient(espClient);

unsigned long ultimaLeitura = 0;

// ──────────────────────────────────────────────
//  FUNÇÕES AUXILIARES
// ──────────────────────────────────────────────

/**
 * Converte a leitura ADC bruta do MQ-135 para resistência do sensor (Rs).
 */
float calcularResistencia(int valorADC) {
  // Tensão no pino (ESP32 ADC: 0–4095 → 0–3.3V)
  float tensao = (float)valorADC / 4095.0 * 3.3;
  // Rs = RL * (Vcc - Vsensor) / Vsensor
  float rs = (3.3 - tensao) / tensao * RL_VALUE;
  return rs;
}

/**
 * Converte Rs para ppm de CO₂ usando curva logarítmica do datasheet MQ-135.
 * Equação: ppm = a * (Rs/Ro)^b
 * Coeficientes para CO₂: a = 116,6020682, b = -2,769034857
 */
float calcularPPM(float rs) {
  float ratio = rs / Ro;
  float ppm = 116.6020682 * pow(ratio, -2.769034857);
  return ppm;
}

/**
 * Calibra o sensor lendo N amostras em ar limpo e calcula Ro.
 * Execute em ambiente externo ou bem ventilado.
 */
void calibrarSensor() {
  Serial.println("[CALIBRAÇÃO] Aguarde... lendo 50 amostras em ar limpo.");
  float somaRs = 0.0;
  for (int i = 0; i < 50; i++) {
    somaRs += calcularResistencia(analogRead(PINO_MQ135));
    delay(500);
  }
  Ro = (somaRs / 50.0) / RO_CLEAN_AIR_FACTOR;
  Serial.print("[CALIBRAÇÃO] Ro calculado: ");
  Serial.print(Ro);
  Serial.println(" kΩ");
}

// ──────────────────────────────────────────────
//  WI-FI
// ──────────────────────────────────────────────
void conectarWiFi() {
  Serial.print("[WiFi] Conectando a ");
  Serial.print(WIFI_SSID);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  int tentativas = 0;
  while (WiFi.status() != WL_CONNECTED && tentativas < 30) {
    delay(500);
    Serial.print(".");
    tentativas++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\n[WiFi] Conectado!");
    Serial.print("[WiFi] IP: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("\n[WiFi] FALHA na conexão. Reiniciando...");
    ESP.restart();
  }
}

// ──────────────────────────────────────────────
//  MQTT
// ──────────────────────────────────────────────

/**
 * Callback chamado quando o broker envia uma mensagem (subscribe).
 * Pode ser usado para receber comandos remotos.
 */
void callbackMQTT(char* topico, byte* payload, unsigned int tamanho) {
  Serial.print("[MQTT] Mensagem recebida no tópico: ");
  Serial.println(topico);
  String mensagem = "";
  for (unsigned int i = 0; i < tamanho; i++) {
    mensagem += (char)payload[i];
  }
  Serial.print("[MQTT] Conteúdo: ");
  Serial.println(mensagem);
}

void conectarMQTT() {
  mqttClient.setServer(MQTT_BROKER, MQTT_PORT);
  mqttClient.setCallback(callbackMQTT);

  while (!mqttClient.connected()) {
    Serial.print("[MQTT] Conectando ao broker...");
    if (mqttClient.connect(MQTT_CLIENT_ID)) {
      Serial.println(" conectado!");
      // Subscreve em tópico de comandos (opcional)
      mqttClient.subscribe("/qualidade-ar/sensor1/cmd");
    } else {
      Serial.print(" falhou, rc=");
      Serial.print(mqttClient.state());
      Serial.println(" — tentando novamente em 3s");
      delay(3000);
    }
  }
}

void garantirConexoes() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("[WiFi] Conexão perdida. Reconectando...");
    conectarWiFi();
  }
  if (!mqttClient.connected()) {
    Serial.println("[MQTT] Conexão perdida. Reconectando...");
    conectarMQTT();
  }
}

// ──────────────────────────────────────────────
//  SETUP
// ──────────────────────────────────────────────
void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println("========================================");
  Serial.println(" Monitor de Qualidade do Ar - Mackenzie");
  Serial.println("========================================");

  // Configura pinos
  pinMode(PINO_BUZZER, OUTPUT);
  digitalWrite(PINO_BUZZER, LOW);

  // Configura ADC do ESP32
  analogReadResolution(12);        // 12 bits → 0 a 4095
  analogSetAttenuation(ADC_11db);  // faixa 0–3.3V

  // Aquecimento do sensor (recomendado: 20 segundos)
  Serial.println("[SENSOR] Aquecendo MQ-135 por 20 segundos...");
  for (int i = 20; i > 0; i--) {
    Serial.print(i);
    Serial.print("s ");
    delay(1000);
  }
  Serial.println("\n[SENSOR] Pronto.");

  // Calibração (comente se já tiver Ro ajustado manualmente)
  // calibrarSensor();

  // Conexões
  conectarWiFi();
  conectarMQTT();

  Serial.println("[SISTEMA] Monitoramento iniciado.");
}

// ──────────────────────────────────────────────
//  LOOP PRINCIPAL
// ──────────────────────────────────────────────
void loop() {
  // Mantém conexões ativas
  garantirConexoes();
  mqttClient.loop();

  unsigned long agora = millis();

  if (agora - ultimaLeitura >= INTERVALO_MS) {
    ultimaLeitura = agora;

    // ── 1. Leitura do sensor ──
    int valorADC = analogRead(PINO_MQ135);
    float rs     = calcularResistencia(valorADC);
    float ppm    = calcularPPM(rs);

    // Limita o valor mínimo (ruído do sensor)
    if (ppm < 0) ppm = 0;

    // ── 2. Exibe no Monitor Serial ──
    Serial.print("[SENSOR] ADC: ");
    Serial.print(valorADC);
    Serial.print(" | Rs: ");
    Serial.print(rs, 2);
    Serial.print(" kΩ | CO₂: ");
    Serial.print(ppm, 1);
    Serial.print(" ppm");

    // ── 3. Aciona buzzer se acima do limiar ──
    if (ppm > LIMIAR_CRITICO) {
      digitalWrite(PINO_BUZZER, HIGH);
      Serial.print(" | ⚠ ALERTA! Nível crítico");
    } else {
      digitalWrite(PINO_BUZZER, LOW);
      Serial.print(" | ✓ Normal");
    }
    Serial.println();

    // ── 4. Publica no broker MQTT ──
    // Formata JSON: {"ppm": 412.5, "status": "normal"}
    String status = (ppm > LIMIAR_CRITICO) ? "critico" : "normal";
    String payload = "{\"ppm\":" + String(ppm, 1) + ",\"status\":\"" + status + "\"}";

    if (mqttClient.publish(MQTT_TOPIC, payload.c_str())) {
      Serial.print("[MQTT] Publicado → ");
      Serial.println(payload);
    } else {
      Serial.println("[MQTT] Falha ao publicar.");
    }
  }
}
