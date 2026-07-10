/**
 * Philips Hue Motion Sensor — Reprodução com ESP32
 * Disciplina: Fundamentos de Sistemas Embarcados — UnB
 *
 * ⚠️  Credenciais de Wi-Fi/MQTT ficam em include/secrets.h (não versionado).
 *     Copie include/secrets.h.example para include/secrets.h e preencha.
 */

#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_BMP280.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include "secrets.h"

// ---------------------------------------------------------------------------
// ★ CONFIGURAÇÕES
// ---------------------------------------------------------------------------
static constexpr uint16_t MQTT_PORT = 1883;
static constexpr char MQTT_TOPIC[]     = "fse/hue_sensor/events";
static constexpr char MQTT_CMD_TOPIC[] = "fse/hue_sensor/command";
static constexpr char MQTT_CLIENT[]    = "esp32-hue-sensor-fga2026";

// ---------------------------------------------------------------------------
// Pinagem
// ---------------------------------------------------------------------------
static constexpr uint8_t  PIN_PIR    = 25;
static constexpr uint8_t  PIN_LED_R  = 18;
static constexpr uint8_t  PIN_LED_G  = 19;
static constexpr uint8_t  PIN_LED_B  =  5;
static constexpr uint8_t  PIN_BUTTON = 27;
static constexpr uint8_t  PIN_LDR    = 34;
static constexpr uint8_t  PIN_BUZZER = 32;

// ---------------------------------------------------------------------------
// Thresholds e timers
// ---------------------------------------------------------------------------
static constexpr uint16_t LDR_ESCURO_THRESHOLD = 2000;
static constexpr uint32_t TIMEOUT_LUZ_MS       = 60000UL;
static constexpr uint32_t HEARTBEAT_MS         = 30000UL;
static constexpr uint32_t MQTT_RECONNECT_MS    = 5000UL;

// ---------------------------------------------------------------------------
// Objetos globais
// ---------------------------------------------------------------------------
static WiFiClient     wifiClient;
static PubSubClient   mqtt(wifiClient);
static Adafruit_BMP280 bmp;
static bool           bmpDisponivel = false;

// ---------------------------------------------------------------------------
// Estado global
// ---------------------------------------------------------------------------
static bool     modoSeguranca     = false;
static bool     movimentoAtivo    = false;
static uint32_t ultimoMovimentoMs = 0;
static uint32_t ultimoHeartbeatMs = 0;
static uint32_t ultimoReconectMs  = 0;
static bool     ledAlertar        = false;

// ---------------------------------------------------------------------------
// MQTT — comando remoto para alternar o modo segurança
// Publique qualquer payload no tópico fse/hue_sensor/command para
// ligar/desligar o modo segurança (ARMADO/DESARMADO).
// ---------------------------------------------------------------------------
static void mqttCallback(char* topic, byte* payload, unsigned int length) {
    (void)topic;
    (void)payload;
    (void)length;
    modoSeguranca = !modoSeguranca;
    Serial.printf("[MQTT] Comando recebido. Modo segurança: %s\n",
                  modoSeguranca ? "ARMADO" : "DESARMADO");
}

// ---------------------------------------------------------------------------
// LED RGB — ânodo comum: LOW acende, HIGH apaga
// ---------------------------------------------------------------------------
static void ledSet(bool r, bool g, bool b) {
    digitalWrite(PIN_LED_R, r ? LOW : HIGH);
    digitalWrite(PIN_LED_G, g ? LOW : HIGH);
    digitalWrite(PIN_LED_B, b ? LOW : HIGH);
}
static void ledOff()      { ledSet(false, false, false); }
static void ledVerde()    { ledSet(false, true,  false); }
static void ledBranco()   { ledSet(true,  true,  true);  }
static void ledAzul()     { ledSet(false, false, true);  }
static void ledVermelho() { ledSet(true,  false, false); }

// ---------------------------------------------------------------------------
// Sensores
// ---------------------------------------------------------------------------
static float lerTemperatura() {
    return bmpDisponivel ? bmp.readTemperature() : 0.0f;
}

static bool ambienteEscuro() {
    // Descomente quando o LDR estiver conectado:
    // return analogRead(PIN_LDR) < LDR_ESCURO_THRESHOLD;
    return true;   // simulado até o LDR ser conectado
}

// ---------------------------------------------------------------------------
// Botão com debounce
// ---------------------------------------------------------------------------
static bool botaoPressionado() {
    static bool     estadoAnterior = HIGH;
    static bool     estadoEstavel  = HIGH;
    static uint32_t ultimoDebounce = 0;
    static constexpr uint32_t DEBOUNCE_MS = 50;

    bool leitura = digitalRead(PIN_BUTTON);
    if (leitura != estadoAnterior) ultimoDebounce = millis();
    estadoAnterior = leitura;

    if ((millis() - ultimoDebounce) >= DEBOUNCE_MS) {
        bool flanco = (estadoEstavel == HIGH) && (leitura == LOW);
        estadoEstavel = leitura;
        return flanco;
    }
    return false;
}

// ---------------------------------------------------------------------------
// Wi-Fi
// ---------------------------------------------------------------------------
static void wifiConecta() {
    Serial.printf("[WiFi] Conectando em '%s'", WIFI_SSID);
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_SENHA);

    uint8_t tentativas = 0;
    while (WiFi.status() != WL_CONNECTED && tentativas < 20) {
        delay(500);
        Serial.print(".");
        tentativas++;
    }

    if (WiFi.status() == WL_CONNECTED) {
        Serial.printf("\n[WiFi] Conectado! IP: %s\n", WiFi.localIP().toString().c_str());
    } else {
        Serial.println("\n[WiFi] Falha na conexão — continuando offline.");
    }
}

// ---------------------------------------------------------------------------
// MQTT — publica e reconecta de forma não bloqueante
// ---------------------------------------------------------------------------
static void mqttPublica(const char* payload) {
    if (!mqtt.connected()) return;
    mqtt.publish(MQTT_TOPIC, payload);
    Serial.printf("[MQTT] → %s\n", payload);
}

static void mqttReconecta() {
    if (WiFi.status() != WL_CONNECTED) return;
    if (mqtt.connected()) return;
    if (millis() - ultimoReconectMs < MQTT_RECONNECT_MS) return;

    ultimoReconectMs = millis();
    Serial.printf("[MQTT] Conectando em %s:%d... ", MQTT_BROKER, MQTT_PORT);

    if (mqtt.connect(MQTT_CLIENT)) {
        Serial.println("OK");
        mqtt.subscribe(MQTT_CMD_TOPIC);
        Serial.printf("[MQTT] Inscrito em %s\n", MQTT_CMD_TOPIC);
    } else {
        Serial.printf("falhou (rc=%d), tentando em 5 s\n", mqtt.state());
    }
}

// ---------------------------------------------------------------------------
// LED — atualiza conforme estado
// ---------------------------------------------------------------------------
static void atualizaLed() {
    if (modoSeguranca && movimentoAtivo) {
        static uint32_t ultimoPisca = 0;
        if (millis() - ultimoPisca >= 300) {
            ultimoPisca = millis();
            ledAlertar = !ledAlertar;
            ledAlertar ? ledVermelho() : ledOff();
        }
        return;
    }
    if (modoSeguranca)  { ledVermelho(); return; }
    if (movimentoAtivo) { ambienteEscuro() ? ledBranco() : ledAzul(); return; }
    if ((millis() - ultimoMovimentoMs) >= TIMEOUT_LUZ_MS) ledVerde();
}

// ---------------------------------------------------------------------------
// Buzzer — ativo somente em modo segurança com movimento detectado
// ---------------------------------------------------------------------------
static void atualizaBuzzer() {
    digitalWrite(PIN_BUZZER, (modoSeguranca && movimentoAtivo) ? HIGH : LOW);
}

// ---------------------------------------------------------------------------
// Setup
// ---------------------------------------------------------------------------
void setup() {
    Serial.begin(115200);
    Serial.println("\n=== Hue Motion Sensor — ESP32 ===");

    pinMode(PIN_LED_R,  OUTPUT);
    pinMode(PIN_LED_G,  OUTPUT);
    pinMode(PIN_LED_B,  OUTPUT);
    pinMode(PIN_PIR,    INPUT_PULLDOWN);
    pinMode(PIN_BUTTON, INPUT_PULLUP);
    pinMode(PIN_BUZZER, OUTPUT);
    digitalWrite(PIN_BUZZER, LOW);

    ledVerde();

    bmpDisponivel = bmp.begin(0x76);
    Serial.println(bmpDisponivel ? "[BMP280] OK" : "[BMP280] Não encontrado — temp = 0.0 °C");

    wifiConecta();

    mqtt.setServer(MQTT_BROKER, MQTT_PORT);
    mqtt.setCallback(mqttCallback);
    mqttReconecta();

    ultimoHeartbeatMs = millis();
    Serial.println("Aguardando aquecimento do PIR (~30 s)...\n");
}

// ---------------------------------------------------------------------------
// Loop
// ---------------------------------------------------------------------------
void loop() {
    // Mantém conexões ativas
    mqttReconecta();
    mqtt.loop();

    // --- Botão modo segurança ---
    if (botaoPressionado()) {
        modoSeguranca = !modoSeguranca;
        Serial.printf("[BTN] Modo segurança: %s\n", modoSeguranca ? "ARMADO" : "DESARMADO");

        char payload[64];
        snprintf(payload, sizeof(payload),
                 "{\"event\":\"mode\",\"seguranca\":%s}",
                 modoSeguranca ? "true" : "false");
        mqttPublica(payload);
    }

    // --- PIR ---
    bool pirAtual = digitalRead(PIN_PIR) == HIGH;

    if (pirAtual && !movimentoAtivo) {
        movimentoAtivo    = true;
        ultimoMovimentoMs = millis();

        float temp    = lerTemperatura();
        bool  escuro  = ambienteEscuro();
        bool  luzAcesa = escuro && !modoSeguranca;

        char payload[128];

        if (modoSeguranca) {
            Serial.printf("[ALERTA] Movimento! Temp: %.1f °C\n", temp);
            snprintf(payload, sizeof(payload),
                     "{\"event\":\"security_alert\",\"temp\":%.1f}",
                     temp);
        } else {
            Serial.printf("[PIR] Movimento! Temp: %.1f °C | %s\n",
                          temp, escuro ? "escuro → luz acesa" : "dia → luz não acende");
            snprintf(payload, sizeof(payload),
                     "{\"event\":\"motion\",\"temp\":%.1f,\"escuro\":%s,\"luz_acesa\":%s}",
                     temp,
                     escuro    ? "true" : "false",
                     luzAcesa  ? "true" : "false");
        }
        mqttPublica(payload);
    }

    if (!pirAtual && movimentoAtivo) {
        movimentoAtivo = false;
        Serial.println("[PIR] Sem movimento.");
    }

    // --- LED ---
    atualizaLed();

    // --- Buzzer ---
    atualizaBuzzer();

    // --- Heartbeat a cada 30 s ---
    if (millis() - ultimoHeartbeatMs >= HEARTBEAT_MS) {
        ultimoHeartbeatMs = millis();
        float temp = lerTemperatura();

        Serial.printf("[STATUS] temp=%.1f °C | movimento=%s | seguranca=%s | wifi=%s | mqtt=%s\n",
                      temp,
                      movimentoAtivo        ? "sim" : "não",
                      modoSeguranca         ? "sim" : "não",
                      WiFi.isConnected()    ? "OK"  : "offline",
                      mqtt.connected()      ? "OK"  : "offline");

        char payload[128];
        snprintf(payload, sizeof(payload),
                 "{\"event\":\"status\",\"temp\":%.1f,\"movimento\":%s,\"seguranca\":%s}",
                 temp,
                 movimentoAtivo ? "true" : "false",
                 modoSeguranca  ? "true" : "false");
        mqttPublica(payload);
    }

    delay(50);
}
