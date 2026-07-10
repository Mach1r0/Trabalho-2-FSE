/**
 * Philips Hue Motion Sensor — Reprodução com ESP32
 * Disciplina: Fundamentos de Sistemas Embarcados — UnB
 *
 * Lógica completa (sem buzzer e sem Wi-Fi/MQTT por enquanto):
 *   - PIR:    detecção de movimento (GPIO25)
 *   - LDR:    nível de luminosidade (GPIO34/ADC) — estrutura pronta, sensor ainda não conectado
 *   - LED RGB: indica estado do sistema (ânodo comum — LOW acende)
 *   - Botão:  alterna modo segurança armar/desarmar (GPIO27)
 *
 * Estados do LED:
 *   Verde       — standby, sem movimento
 *   Branco      — movimento detectado no escuro (simula luz Hue acesa)
 *   Azul        — movimento detectado com luz ambiente (dia)
 *   Vermelho    — modo segurança ativo (arma o sistema)
 *   Vermelho piscando — modo segurança + movimento detectado (alerta)
 */

#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_BMP280.h>

// ---------------------------------------------------------------------------
// Pinagem
// ---------------------------------------------------------------------------
static constexpr uint8_t  PIN_PIR    = 25;
static constexpr uint8_t  PIN_LED_R  = 18;
static constexpr uint8_t  PIN_LED_G  = 19;
static constexpr uint8_t  PIN_LED_B  =  5;
static constexpr uint8_t  PIN_BUTTON = 27;   // botão modo segurança (pull-up interno, ativo em LOW)
static constexpr uint8_t  PIN_LDR    = 34;   // ADC1 canal 6
static constexpr uint8_t  PIN_BUZZER = 32;

// ---------------------------------------------------------------------------
// Thresholds
// ---------------------------------------------------------------------------
// Valor ADC abaixo deste número = ambiente escuro (0–4095).
// Com LDR não conectado o pino flutua — ajuste após conectar o sensor.
static constexpr uint16_t LDR_ESCURO_THRESHOLD = 2000;

// Tempo sem movimento para apagar o LED "luz acesa" (ms)
static constexpr uint32_t TIMEOUT_LUZ_MS = 60000UL;   // 60 s

// Intervalo do heartbeat no Serial (ms)
static constexpr uint32_t HEARTBEAT_MS = 30000UL;      // 30 s

// ---------------------------------------------------------------------------
// BMP280
// ---------------------------------------------------------------------------
static Adafruit_BMP280 bmp;
static bool            bmpDisponivel = false;

static float lerTemperatura() {
    if (!bmpDisponivel) return 0.0f;
    return bmp.readTemperature();
}

// ---------------------------------------------------------------------------
// Estado global
// ---------------------------------------------------------------------------
static bool     modoSeguranca       = false;
static bool     movimentoAtivo      = false;   // true enquanto PIR HIGH
static uint32_t ultimoMovimentoMs   = 0;       // millis() da última detecção
static uint32_t ultimoHeartbeatMs   = 0;
static bool     ledAlertar          = false;   // pisca o LED no alerta de segurança

// ---------------------------------------------------------------------------
// LED RGB — ânodo comum: LOW acende, HIGH apaga
// ---------------------------------------------------------------------------
static void ledSet(bool r, bool g, bool b) {
    digitalWrite(PIN_LED_R, r ? LOW : HIGH);
    digitalWrite(PIN_LED_G, g ? LOW : HIGH);
    digitalWrite(PIN_LED_B, b ? LOW : HIGH);
}

static void ledOff()     { ledSet(false, false, false); }
static void ledVerde()   { ledSet(false, true,  false); }
static void ledBranco()  { ledSet(true,  true,  true);  }
static void ledAzul()    { ledSet(false, false, true);  }
static void ledVermelho(){ ledSet(true,  false, false); }

// ---------------------------------------------------------------------------
// Leitura do LDR
// Retorna true se o ambiente estiver escuro (ADC < threshold).
// Com o sensor não conectado, o pino flutua — substitua por leitura real
// quando conectar o LDR.
// ---------------------------------------------------------------------------
static bool ambienteEscuro() {
    // TODO: remover simulação e descomentar leitura real quando LDR estiver conectado
    // uint16_t ldrVal = analogRead(PIN_LDR);
    // Serial.printf("  LDR ADC: %d\n", ldrVal);
    // return ldrVal < LDR_ESCURO_THRESHOLD;

    return true;   // simula "sempre escuro" até o LDR ser conectado
}

// ---------------------------------------------------------------------------
// Botão com debounce por software
// Retorna true no flanco de descida (pressionado), uma vez por toque.
// ---------------------------------------------------------------------------
static bool botaoPressionado() {
    static bool     estadoAnterior  = HIGH;
    static uint32_t ultimoDebounce  = 0;
    static bool     estadoEstavel   = HIGH;
    static constexpr uint32_t DEBOUNCE_MS = 50;

    bool leitura = digitalRead(PIN_BUTTON);

    if (leitura != estadoAnterior) {
        ultimoDebounce = millis();
    }
    estadoAnterior = leitura;

    if ((millis() - ultimoDebounce) >= DEBOUNCE_MS) {
        bool flancoDescida = (estadoEstavel == HIGH) && (leitura == LOW);
        estadoEstavel = leitura;
        return flancoDescida;
    }
    return false;
}

// ---------------------------------------------------------------------------
// Atualiza o LED de acordo com o estado atual do sistema
// ---------------------------------------------------------------------------
static void atualizaLed() {
    if (modoSeguranca && movimentoAtivo) {
        // Alerta de segurança: vermelho piscando a cada 300 ms
        static uint32_t ultimoPisca = 0;
        if (millis() - ultimoPisca >= 300) {
            ultimoPisca = millis();
            ledAlertar = !ledAlertar;
            ledAlertar ? ledVermelho() : ledOff();
        }
        return;
    }

    if (modoSeguranca && !movimentoAtivo) {
        ledVermelho();   // modo segurança armado, sem movimento
        return;
    }

    if (movimentoAtivo) {
        ambienteEscuro() ? ledBranco() : ledAzul();
        return;
    }

    // Verifica timeout da "luz acesa"
    if ((millis() - ultimoMovimentoMs) >= TIMEOUT_LUZ_MS) {
        ledVerde();      // standby
    }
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
    Serial.println("\n=== Hue Motion Sensor — Lógica Completa ===");

    pinMode(PIN_LED_R,  OUTPUT);
    pinMode(PIN_LED_G,  OUTPUT);
    pinMode(PIN_LED_B,  OUTPUT);
    pinMode(PIN_PIR,    INPUT_PULLDOWN);
    pinMode(PIN_BUTTON, INPUT_PULLUP);   // botão liga GND ao pino quando pressionado
    pinMode(PIN_BUZZER, OUTPUT);
    digitalWrite(PIN_BUZZER, LOW);

    // Inicializa BMP280 (endereço padrão 0x76; tente 0x77 se não encontrar)
    bmpDisponivel = bmp.begin(0x76);
    if (!bmpDisponivel) {
        Serial.println("[BMP280] Sensor não encontrado — temperatura ficará em 0.00 °C.");
        Serial.println("         Verifique a conexão I2C (SDA=GPIO21, SCL=GPIO22).");
    } else {
        Serial.println("[BMP280] Sensor encontrado e inicializado.");
    }

    ledVerde();   // standby inicial

    ultimoHeartbeatMs = millis();
    Serial.println("Aguardando aquecimento do PIR (~30 s)...\n");
}

// ---------------------------------------------------------------------------
// Loop principal — roda a cada ~50 ms
// ---------------------------------------------------------------------------
void loop() {
    // --- 0. Botão modo segurança ---
    if (botaoPressionado()) {
        modoSeguranca = !modoSeguranca;
        Serial.printf("[BTN] Modo segurança: %s\n", modoSeguranca ? "ARMADO" : "DESARMADO");
    }

    // --- 1. Leitura do PIR ---
    bool pirAtual = digitalRead(PIN_PIR) == HIGH;

    if (pirAtual && !movimentoAtivo) {
        // Flanco de subida: novo evento de movimento
        movimentoAtivo    = true;
        ultimoMovimentoMs = millis();

        float temp = lerTemperatura();
        if (modoSeguranca) {
            Serial.printf("[ALERTA] Modo segurança + movimento! Temp: %.1f °C\n", temp);
        } else {
            Serial.printf("[PIR] Movimento detectado! Temp: %.1f °C | Escuro: %s\n",
                          temp, ambienteEscuro() ? "sim → luz acesa" : "não → dia");
        }
    }

    if (!pirAtual && movimentoAtivo) {
        // Flanco de descida: fim do movimento detectado pelo PIR
        movimentoAtivo = false;
        Serial.println("[PIR] Sem movimento.");
    }

    // --- 2. Atualiza LED ---
    atualizaLed();

    // --- 2b. Atualiza Buzzer ---
    atualizaBuzzer();

    // --- 3. Heartbeat no Serial (a cada 30 s) ---
    if (millis() - ultimoHeartbeatMs >= HEARTBEAT_MS) {
        ultimoHeartbeatMs = millis();
        float temp = lerTemperatura();
        // uint16_t ldrVal = analogRead(PIN_LDR);   // descomentar quando LDR estiver conectado
        Serial.printf("[STATUS] temp=%.1f °C | movimento=%s | seguranca=%s | escuro=%s\n",
                      temp,
                      movimentoAtivo   ? "sim" : "não",
                      modoSeguranca    ? "sim" : "não",
                      ambienteEscuro() ? "sim" : "não");
    }

    delay(50);
}
