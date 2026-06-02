# 🌿 Sistema Inteligente de Monitoramento da Qualidade do Ar (IoT)

> Trabalho Final — Disciplina: Objetos Inteligentes Conectados  
> Universidade Presbiteriana Mackenzie — 2026  
> Autores: Raphael Satomi Gomes de Andrade, Andre Luis de Oliveira

---

## 📋 Descrição

Sistema de monitoramento da qualidade do ar em ambientes urbanos baseado em **Internet das Coisas (IoT)**. O protótipo coleta dados de concentração de gases (CO₂/ppm) em tempo real, emite alertas sonoros quando os níveis são críticos e transmite os dados via protocolo **MQTT** para visualização remota em um dashboard.

Alinhado ao **ODS 11 – Cidades e Comunidades Sustentáveis** (ONU, 2015).

---

## 🔧 Hardware Utilizado

| Componente | Descrição | Pino ESP32 |
|---|---|---|
| ESP32 | Microcontrolador principal (Wi-Fi + BT) | — |
| MQ-135 | Sensor de gás (CO₂, NH₃, benzeno) | GPIO34 (VP) |
| Buzzer | Atuador sonoro de alerta | GPIO26 |
| Resistor 100Ω | Limitador de corrente do buzzer | — |

### Diagrama de montagem
![Fritzing](docs/fritzing.png)

---

## 💻 Software

- **Linguagem:** C/C++
- **IDE:** Arduino IDE 2.x
- **Bibliotecas:**
  - `WiFi.h` — conexão sem fio (built-in ESP32)
  - `PubSubClient` — comunicação MQTT (Nick O'Leary, v2.8+)

### Instalação das bibliotecas
1. Abra o Arduino IDE
2. Vá em **Sketch > Incluir Biblioteca > Gerenciar Bibliotecas**
3. Pesquise e instale: `PubSubClient`

---

## 🚀 Como reproduzir

### 1. Clonar o repositório
```bash
git clone https://github.com/SEU_USUARIO/monitoramento-ar-iot.git
cd monitoramento-ar-iot
```

### 2. Configurar o código
Edite o arquivo `monitoramento_ar.ino` e preencha:

```cpp
const char* WIFI_SSID     = "SEU_WIFI_AQUI";
const char* WIFI_PASSWORD = "SUA_SENHA_AQUI";
const char* MQTT_BROKER   = "broker.hivemq.com"; // ou IP local do Mosquitto
```

### 3. Instalar o suporte ao ESP32 no Arduino IDE
- Arquivo > Preferências > URLs adicionais:
  ```
  https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
  ```
- Ferramentas > Placa > Gerenciador de Placas > instale **esp32 by Espressif**
- Selecione: **ESP32 Dev Module**

### 4. Fazer upload
- Conecte o ESP32 via USB
- Selecione a porta correta em **Ferramentas > Porta**
- Clique em **Upload**

### 5. Monitorar os dados
Abra o **Monitor Serial** (115200 baud) para ver as leituras em tempo real.

Para o dashboard MQTT, use:
- **HiveMQ WebSocket Client:** https://www.hivemq.com/demos/websocket-client/
- Broker: `broker.hivemq.com` | Porta: `8884`
- Tópico para subscrever: `/qualidade-ar/sensor1/ppm`

---

## 📡 Protocolo MQTT

| Parâmetro | Valor |
|---|---|
| Broker | `broker.hivemq.com` |
| Porta | `1883` |
| Tópico publish | `/qualidade-ar/sensor1/ppm` |
| Tópico subscribe | `/qualidade-ar/sensor1/cmd` |
| Formato payload | JSON: `{"ppm": 412.5, "status": "normal"}` |
| Intervalo | 2 segundos |

### Exemplo de payload publicado
```json
{"ppm": 412.5, "status": "normal"}
{"ppm": 1245.3, "status": "critico"}
```

---

## ⚙️ Lógica de funcionamento

```
INÍCIO
  Inicializa ESP32 + WiFi + MQTT
  ENQUANTO verdadeiro:
    leitura_ADC ← ler GPIO34
    ppm ← converter_para_ppm(leitura_ADC)
    SE ppm > 1000 ENTÃO
      ligar_buzzer(GPIO26)
    SENÃO
      desligar_buzzer(GPIO26)
    publicar_mqtt("/qualidade-ar/sensor1/ppm", ppm)
    aguardar(2000 ms)
FIM
```

---

## 📊 Resultados de testes

| Núm. medida | Sensor/Atuador | Tempo de resposta |
|---|---|---|
| 1 | MQ-135 (sensor) | 142 ms |
| 2 | MQ-135 (sensor) | 138 ms |
| 3 | Buzzer (atuador) | 87 ms |
| 4 | Buzzer (atuador) | 91 ms |

---

## 📁 Estrutura do repositório

```
monitoramento-ar-iot/
├── monitoramento_ar.ino   # Código principal do ESP32
├── README.md              # Este arquivo
└── docs/
    └── fritzing.png       # Diagrama de montagem
```

---

## 📚 Referências

- ATZORI, L.; IERA, A.; MORABITO, G. The Internet of Things: A survey. *Computer Networks*, v. 54, n. 15, 2010.
- AL-FUQAHA, A. et al. Internet of Things: A survey on enabling technologies, protocols, and applications. *IEEE Communications Surveys & Tutorials*, v. 17, n. 4, 2015.
- IBM. Why MQTT is a good protocol for the Internet of Things. 2017.
- MQTT.ORG. MQTT: The Standard for IoT Messaging. http://mqtt.org
- UNITED NATIONS. Transforming our world: the 2030 Agenda for Sustainable Development. 2015.

---

## 📄 Licença

Projeto acadêmico — Universidade Presbiteriana Mackenzie, 2026.
