"""
Sistema de Monitoramento da Qualidade do Ar
Simulação em Python — substitui o ESP32 físico
Universidade Presbiteriana Mackenzie - 2026
Autores: Raphael Satomi Gomes de Andrade, Andre Luis de Oliveira

Instalar dependência:
    pip install paho-mqtt
"""

import time
import random
import json
import paho.mqtt.client as mqtt

# ── Configurações MQTT ──────────────────────────
BROKER   = "broker.hivemq.com"
PORT     = 1883
TOPIC    = "/qualidade-ar/sensor1/ppm"
CLIENT_ID = "esp32-mackenzie-simulado"

LIMIAR_CRITICO = 1000  # ppm

# ── Callbacks MQTT ──────────────────────────────
def on_connect(client, userdata, flags, rc):
    if rc == 0:
        print("[MQTT] Conectado ao broker!", flush=True)
    else:
        print(f"[MQTT] Falha na conexão, código: {rc}", flush=True)

def on_publish(client, userdata, mid):
    print(f"[MQTT] Mensagem publicada com sucesso (id={mid})", flush=True)

# ── Simulação do sensor MQ-135 ──────────────────
def simular_leitura(ciclo):
    """
    Simula leituras variadas:
    - Ciclos 1-5:   ar normal (300-600 ppm)
    - Ciclos 6-8:   poluição crescente (700-900 ppm)
    - Ciclos 9-11:  nível crítico (1100-1400 ppm) → buzzer liga
    - Ciclos 12+:   volta ao normal
    """
    if ciclo <= 5:
        ppm = random.uniform(300, 600)
    elif ciclo <= 8:
        ppm = random.uniform(700, 950)
    elif ciclo <= 11:
        ppm = random.uniform(1100, 1400)
    else:
        ppm = random.uniform(300, 600)
    return round(ppm, 1)

# ── Main ────────────────────────────────────────
def main():
    print("=" * 50)
    print(" Monitor de Qualidade do Ar - Mackenzie")
    print(" Simulação Python (substitui ESP32)")
    print("=" * 50)
    print()

    # Configura cliente MQTT
    client = mqtt.Client(client_id=CLIENT_ID)
    client.on_connect = on_connect
    client.on_publish = on_publish

    print(f"[MQTT] Conectando ao broker {BROKER}...")
    try:
        client.connect(BROKER, PORT, keepalive=60)
        client.loop_start()
        time.sleep(2)
    except Exception as e:
        print(f"[MQTT] Erro de conexão: {e}")
        print("[MQTT] Continuando só com o Monitor Serial...")

    ciclo = 1
    print("[SISTEMA] Monitoramento iniciado!\n")

    try:
        while True:
            ppm = simular_leitura(ciclo)
            status = "critico" if ppm > LIMIAR_CRITICO else "normal"
            buzzer = "** ALERTA! Nivel critico - BUZZER LIGADO **" if ppm > LIMIAR_CRITICO else "Normal"

            # Exibe no terminal (equivale ao Monitor Serial)
            print(f"[SENSOR] Ciclo {ciclo:02d} | CO2: {ppm} ppm | {buzzer}")

            # Payload JSON (igual ao ESP32 enviaria via MQTT)
            payload = json.dumps({"ppm": ppm, "status": status})
            print(f"[MQTT]   Publicando → {payload}")
            print()

            # Publica no broker
            try:
                client.publish(TOPIC, payload)
            except Exception:
                pass

            ciclo += 1
            if ciclo > 15:
                ciclo = 1  # reinicia o ciclo

            time.sleep(2)

    except KeyboardInterrupt:
        print("\n[SISTEMA] Monitoramento encerrado.")
        client.loop_stop()
        client.disconnect()

if __name__ == "__main__":
    main()
