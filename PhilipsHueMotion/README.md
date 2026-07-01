# Philips Hue Motion Sensor — Sensor Inteligente de Movimento e Luminosidade

## Universidade de Brasília — Fundamentos de Sistemas Embarcados

### Identificação

| Nome Completo | Matrícula |
|---|---|
| Daniel Ferreira Nunes | 211061565 |
| Felipe Guimarães Fernandes | 211041132 |

---

## 1. Descrição do Produto

### 1.1 Visão Geral

O **Philips Hue Motion Sensor** é um sensor inteligente de presença e luminosidade desenvolvido pela Signify (anteriormente Philips Lighting), lançado em 2015. Integrado ao ecossistema Philips Hue, o dispositivo detecta movimento e mede a intensidade luminosa do ambiente para acionar automaticamente lâmpadas inteligentes via protocolo ZigBee, sem necessidade de interação manual. A versão indoor (modelo SML001) é alimentada por 2 pilhas AAA com autonomia de aproximadamente 2 anos em uso normal.

![Philips Hue Motion Sensor — vista frontal](images/image.png)

> Philips Hue Motion Sensor (modelo SML001) — vista frontal com a lente de Fresnel do sensor PIR e o LED de status. Fonte: teardown de Thomas, tom-it.nl, 2017 [2].

### 1.2 Funções Principais

- Detecção de movimento por sensor PIR com alcance de 12 metros e ângulo de 100°
- Medição de luminosidade ambiente (0 a 1000 lux) para ativação contextual das luzes
- Monitoramento de temperatura ambiente (uso interno para regras de automação)
- Acionamento automático de lâmpadas Hue ao detectar presença no escuro
- Envio de notificações via protocolo ZigBee 3.0 para o Hue Bridge
- Configuração de sensibilidade, agenda de funcionamento e threshold de luminosidade via app Philips Hue
- Autoteste periódico e reporte de status de bateria ao bridge

### 1.3 Público-Alvo e Contexto de Uso

O Philips Hue Motion Sensor é destinado a residências e escritórios que utilizam o ecossistema Hue. Seu uso mais comum é em corredores, escadas e banheiros, onde a automação de iluminação por presença evita o desperdício de energia e oferece conveniência. Também é usado como gatilho de segurança em ambientes desocupados.

### 1.4 Componentes e Sensores

| Componente | Função |
|---|---|
| Sensor PIR (passivo infravermelho) | Detecção de presença humana por variação de calor corporal |
| Lente de Fresnel | Amplia o campo de detecção do PIR para 100° e 12 metros |
| Fotodiodo / sensor de lux | Mede a luminosidade ambiente para ativar automações apenas no escuro |
| Sensor de temperatura | Monitoramento térmico para uso nas regras de automação do Hue |
| MCU Atmel ATmega256RFR2 (AVR 8 bits + rádio ZigBee integrado) | Processamento central, gerenciamento de energia e lógica de detecção |
| Rádio ZigBee IEEE 802.15.4 | Comunicação de baixo consumo com o Hue Bridge |
| 2x pilhas AAA | Alimentação com autonomia de ~2 anos em standby de baixo consumo |

![Philips Hue Motion Sensor — compartimento de baterias](images/image%20copy.png)

> Compartimento de baterias aberto, exibindo as 2 pilhas AAA Philips Alkaline e o mecanismo de fixação magnética da tampa traseira. Fonte: teardown de Thomas, tom-it.nl, 2017 [2].

![Philips Hue Motion Sensor — desmontagem completa](images/image%20copy%202.png)

> Componentes separados: corpo principal, anel de vedação plástico, tampa traseira com suporte de parede e as 2 pilhas AAA removidas. Fonte: teardown de Thomas, tom-it.nl, 2017 [2].

### 1.5 Tecnologias de Comunicação e Controle

- **ZigBee 3.0 (IEEE 802.15.4)**: protocolo mesh de baixo consumo para comunicação com o Hue Bridge; o sensor opera como *End Device* (não repassa mensagens de terceiros, economizando energia)
- **ZigBee Light Link (ZLL)**: perfil ZigBee específico para dispositivos de iluminação inteligente, compatível com versões anteriores do ecossistema Hue
- **Hue Bridge**: centraliza as mensagens ZigBee dos sensores e publica eventos para o app e integrações externas (Alexa, Google Home, Apple HomeKit) via HTTP/HTTPS local e nuvem Signify

---

## 2. Análise Técnica do Funcionamento

### 2.1 Principais Módulos do Sistema

```
┌──────────────────────────────────────────────────────┐
│              Philips Hue Motion Sensor               │
│                                                      │
│  ┌─────────────────┐       ┌──────────────────────┐  │
│  │   Sensoriamento │       │    Conectividade     │  │
│  │                 │       │                      │  │
│  │  PIR + Fresnel  │       │  ZigBee 3.0          │  │
│  │  Sensor de Lux  │──────►│  (IEEE 802.15.4)     │──│──► Hue Bridge → App
│  │  Temperatura    │  MCU  │  End Device          │  │
│  └─────────────────┘  AVR  └──────────────────────┘  │
│                       8bit  ┌──────────────────────┐  │
│                            │  Gerenciamento de    │  │
│                            │  Energia             │  │
│                            │  2x AAA (~2 anos)    │  │
│                            │  Deep sleep / wake   │  │
│                            └──────────────────────┘  │
└──────────────────────────────────────────────────────┘
```

![PCB interna do Philips Hue Motion Sensor](images/image%20copy%203.png)

> PCB principal exposta dentro da carcaça após remoção da tampa frontal, exibindo o layout dos componentes e os conectores das baterias. Fonte: teardown de Thomas, tom-it.nl, 2017 [2].

**Módulo de Sensoriamento:**

O sensor PIR é o núcleo do dispositivo. Ele detecta a variação de radiação infravermelha emitida pelo corpo humano ao se movimentar no campo de visão. A lente de Fresnel posicionada à frente divide o campo em múltiplas zonas de detecção, aumentando a sensibilidade e a área de cobertura para 100° e 12 metros. A detecção ocorre apenas quando há diferença de sinal entre as metades do elemento pirelétrico — objetos estáticos não disparam o sensor.

O sensor de luminosidade (fotodiodo) mede a intensidade de luz ambiente em lux. Essa leitura permite que o sistema só acione as lâmpadas quando o ambiente estiver efetivamente escuro, evitando acionamentos desnecessários durante o dia.

![PCB com test points identificados](images/image%20copy%204.png)

> PCB principal com test points identificados na serigrafia: **TP_ALS_SDA** e **TP_ALS_SCL** (barramento I2C do sensor de luminosidade), **TP_PIR_INT** (interrupção do PIR), **TP_PIR_COVP_IN** (entrada de compensação do PIR), **TP_LED_N** (controle do LED de status) e **TP_VBAT** (tensão de bateria). Fonte: teardown de Thomas, tom-it.nl, 2017 [2].

**Módulo de Processamento:**

O MCU Atmel ATmega256RFR2 — um AVR de 8 bits com rádio ZigBee 802.15.4 integrado no mesmo chip [2] — permanece em modo *deep sleep* a maior parte do tempo, acordando apenas por interrupção do PIR ou por temporização periódica para enviar heartbeat de status ao bridge. Esse ciclo de trabalho ultrabaixo é responsável pela autonomia de 2 anos com 2 pilhas AAA.

![PCB removida da carcaça — MCU e sensor PIR visíveis](images/image%20copy%205.png)

> PCB removida da carcaça: ao centro, a lente do sensor PIR (domo branco); à esquerda, o MCU Atmel ATmega256RFR2 (SoC com rádio ZigBee 802.15.4 integrado) e um flash serial de 4MB (25FU406C); à direita, circuitos auxiliares de gerenciamento de energia. Fonte: teardown de Thomas, tom-it.nl, 2017 [2].

**Módulo de Conectividade:**

O rádio ZigBee opera na faixa de 2,4 GHz (IEEE 802.15.4) com potência de transmissão baixa. O sensor atua como *End Device* — conecta-se ao Hue Bridge (ZigBee Coordinator) e não participa do roteamento de mensagens de outros dispositivos. Ao detectar movimento, o MCU acorda, transmite o evento ao bridge e retorna ao modo *sleep* em milissegundos.

### 2.2 Tecnologias Críticas

| Tecnologia | Relevância para o produto |
|---|---|
| Sensor PIR com lente de Fresnel | Detecção confiável de presença em área ampla com baixo consumo |
| Sensor de lux (fotodiodo) | Ativação contextual das luzes somente quando necessário |
| ZigBee End Device (802.15.4) | Comunicação de baixo consumo que viabiliza autonomia de 2 anos em bateria |
| Deep sleep / wake-on-interrupt | Gestão de energia que mantém o MCU desligado entre detecções |
| Hue Bridge como coordenador ZigBee | Centraliza a lógica de automação, liberando o sensor de processamento complexo |

---

## 3. Proposta de Reprodução com ESP32

### 3.1 Descrição Conceitual

A reprodução das funcionalidades principais do Philips Hue Motion Sensor com ESP32 é viável com os sensores disponíveis no laboratório. As funções core — detecção de movimento, medição de luminosidade, monitoramento de temperatura e notificação remota — são totalmente reproduzíveis. O protocolo ZigBee será substituído por Wi-Fi + MQTT, que é nativamente suportado pelo ESP32, embora com consumo energético maior.

Diferente do movimento simples, o alerta sonoro (buzzer) só é disparado quando o sistema está em **modo segurança**, um estado alternado por um botão físico — reproduzindo o modo "Casa" (luz automática, sem alarme) e o modo "Ausente" (movimento = alarme) que o app Hue permite configurar.

**Mapeamento de funcionalidades:**

| Funcionalidade Hue Motion Sensor | Componente no ESP32 | Status |
|---|---|---|
| Detecção de movimento (PIR) | Sensor de Movimento (PIR) | ✅ Equivalente |
| Medição de luminosidade | Sensor LDR (Analógico) | ✅ Equivalente |
| Monitoramento de temperatura | BMP280 (I2C) | ✅ Equivalente |
| Notificação remota (ZigBee → Bridge) | Wi-Fi ESP32 + MQTT/HTTP | ✅ Conceitual |
| Indicação de status | LED RGB | ✅ Adicional |
| Alerta sonoro (modo segurança) | Buzzer Ativo + botão de armar/desarmar | ✅ Adicional |
| Mesh ZigBee | — | ❌ Sem rádio ZigBee dedicado |
| Autonomia em bateria (~2 anos) | — | ❌ Requer alimentação USB/5V |
| Configuração dinâmica via app | — | ❌ Thresholds fixos no firmware |

### 3.2 Diagrama de Blocos

```
  Sensores                    ESP32                    Saídas
  ─────────                  ───────                  ───────

┌──────────┐  GPIO       ┌────────────────┐         ┌─────────────┐
│   PIR    │────────────►│                │────────►│  LED RGB    │
└──────────┘             │                │         └─────────────┘
┌──────────┐  ADC        │  Lógica de     │
│   LDR    │────────────►│  Detecção      │         ┌─────────────┐
└──────────┘             │  +             │────────►│  Buzzer     │
┌──────────┐  I2C        │  Automação     │         └─────────────┘
│  BMP280  │────────────►│                │
└──────────┘             │                │
┌──────────┐  GPIO       │                │
│Botão Seg.│────────────►│                │
└──────────┘             └───────┬────────┘
                                 │ Wi-Fi
                                 ▼
                         ┌─────────────┐
                         │  MQTT/HTTP  │──► Notificação Remota
                         └─────────────┘
```

### 3.3 Lógica de Funcionamento

```
Estado global:
  modo_seguranca = false   // alternado pelo botão (like o modo "Ausente" do app Hue)

Inicialização:
  - Configura pinos GPIO
  - Inicializa I2C (BMP280)
  - Conecta ao Wi-Fi (não bloqueante)

Loop principal (a cada 500ms):
  0. Lê botão de modo segurança (com debounce) → alterna modo_seguranca
  1. Lê PIR → estado digital (movimento / sem movimento)
  2. Lê LDR → valor ADC → nível de luminosidade
  3. Lê BMP280 → temperatura

  Se movimento detectado E luminosidade < threshold_escuro:
    → LED RGB → Branco (simula ativação da luz Hue)
    → Envia MQTT: {event: "motion", lux: X, temp: Y, light_on: true}
    → Timer 60s: sem novo movimento → apaga LED

  Se movimento detectado E luminosidade >= threshold_escuro:
    → LED RGB → Azul pulsante
    → Envia MQTT: {event: "motion", lux: X, temp: Y, light_on: false}

  Senão (sem movimento):
    → LED RGB → Verde baixo (standby)

  Se modo_seguranca == true E movimento detectado:
    → Buzzer → dispara alarme sonoro (independente do threshold de luz)
    → Envia MQTT: {event: "security_alert", lux: X, temp: Y}

  Heartbeat a cada 30s:
    → Envia MQTT: {event: "status", lux: X, temp: Y, motion: false, modo_seguranca: Z}
```

### 3.4 Pinagem ESP32

| Componente | Pino ESP32 |
|---|---|
| Sensor de Movimento (PIR) | GPIO25 |
| LDR — analógico | GPIO34 (ADC) |
| BMP280 SDA | GPIO21 (I2C) |
| BMP280 SCL | GPIO22 (I2C) |
| LED RGB — R / G / B | GPIO18 / GPIO19 / GPIO5 |
| Buzzer Ativo | GPIO32 |
| Botão Modo Segurança (armar/desarmar) | GPIO27 |

### 3.5 Limitações e Desafios Esperados

| Limitação | Descrição |
|---|---|
| LDR vs fotodiodo calibrado | O LDR tem resposta não-linear; o original mede 0–1000 lux com calibração de fábrica |
| Wi-Fi vs ZigBee | Wi-Fi consome muito mais energia; autonomia em bateria seria horas, não 2 anos |
| Sem mesh ZigBee | O original integra toda a rede de dispositivos Hue; a proposta cobre apenas um ponto |
| Sem configuração dinâmica | Thresholds e schedules são fixos no firmware; o original é configurável via app |
| Latência de notificação | ZigBee acorda e transmite em milissegundos; Wi-Fi tem overhead maior de conexão |

---

## 4. Pesquisa Bibliográfica e Tecnológica

### 4.1 Artigos sobre Tecnologias Habilitadoras

#### Artigo T1 — Sensor PIR para Detecção de Ocupação
> **An Energy-Efficient Smart Comfort Sensing System Based on the IEEE 1451 Standard for Green Buildings**
> Anuj Kumar; Gerhard P. Hancke
> *IEEE Sensors Journal*, Vol. 14, Issue 12, 2014
> DOI: [10.1109/JSEN.2014.2352601](https://doi.org/10.1109/JSEN.2014.2352601)
> PDF: [IEEE Xplore](https://ieeexplore.ieee.org/document/6882498)

**Resumo:** O artigo propõe um sistema de sensoriamento inteligente para edificações utilizando sensores PIR para detecção de ocupação de ambientes — o mesmo princípio fundamental do Philips Hue Motion Sensor. Demonstra como sensores PIR integrados a microcontroladores permitem automação de baixo consumo com resposta rápida à presença humana, diretamente análogo à função principal do produto estudado.

#### Artigo T2 — Sensor de Luminosidade para Controle de Iluminação
> **Light-Harvesting Wireless Sensors for Indoor Lighting Control**
> Ashish Pandharipande; Shuai Li
> *IEEE Sensors Journal*, Vol. 13, Issue 12, pp. 4599–4606, Dec. 2013
> DOI: [10.1109/JSEN.2013.2272073](https://doi.org/10.1109/JSEN.2013.2272073)
> PDF: [IEEE Xplore](https://doi.org/10.1109/JSEN.2013.2272073)

**Resumo:** O artigo apresenta sensores sem fio que captam energia da luz ambiente para se auto-alimentarem e, simultaneamente, medem e controlam a iluminação interior. A tecnologia de sensoriamento luminoso proposta é análoga ao fotodiodo de lux integrado no Philips Hue Motion Sensor, que mede a intensidade de luz para determinar quando ativar automaticamente as lâmpadas Hue — evitando acionamentos desnecessários durante o dia.

#### Artigo T3 — Protocolo ZigBee / IEEE 802.15.4 para Automação Residencial
> **Smart Home Energy Management System Using IEEE 802.15.4 and ZigBee**
> Dae-man Han; Jae-hyun Lim
> *IEEE Transactions on Consumer Electronics*, Vol. 56, Issue 3, 2010, pp. 1403–1410
> DOI: [10.1109/TCE.2010.5606276](https://doi.org/10.1109/TCE.2010.5606276)
> PDF: [IEEE Xplore](https://ieeexplore.ieee.org/document/5606276)

**Resumo:** O artigo apresenta o design de um sistema de gerenciamento de energia residencial baseado em IEEE 802.15.4 e ZigBee, incluindo controle de iluminação e condicionamento de ar via rede de sensores sem fio. O protocolo ZigBee descrito é exatamente o mesmo utilizado pelo Philips Hue Motion Sensor para comunicação com o Hue Bridge, demonstrando sua aplicação prática em automação residencial e controle de dispositivos inteligentes.

#### Artigo T4 — Sensor PIR de Baixo Consumo para Detecção de Presença
> **SLEEPIR: Synchronized Low-Energy Electronically Chopped PIR Sensor for True Presence Detection**
> Libo Wu; Fangwang Gou; Shin-Tson Wu; Ya Wang
> *IEEE Sensors Letters*, Vol. 4, Issue 3, pp. 1–4, March 2020, Art no. 2500204
> DOI: [10.1109/LSENS.2020.2976801](https://doi.org/10.1109/LSENS.2020.2976801)
> PDF: [IEEE Xplore](https://doi.org/10.1109/LSENS.2020.2976801)

**Resumo:** O artigo propõe um sensor PIR de baixíssimo consumo baseado em modulação eletrônica sincronizada para detecção real de presença, superando limitações de sensores PIR convencionais em consumo de energia. A técnica é diretamente relevante ao Philips Hue Motion Sensor, cujo design ultrabaixo consumo permite autonomia de 2 anos com 2 pilhas AAA operando em modo *deep sleep* entre detecções.

---

### 4.2 Artigos sobre Aplicação/Uso do Produto

#### Artigo A1 — Estimativa de Ocupação por Sensor de Luz
> **Light Sensor Based Occupancy Estimation via Bayes Filter With Neural Networks**
> Zhenghua Chen; Yanbing Yang; Chaoyang Jiang; Jie Hao; Le Zhang
> *IEEE Transactions on Industrial Electronics*, Vol. 67, Issue 7, pp. 5787–5797, July 2020
> DOI: [10.1109/TIE.2019.2934028](https://doi.org/10.1109/TIE.2019.2934028)
> PDF: [IEEE Xplore](https://doi.org/10.1109/TIE.2019.2934028)

**Resumo:** O artigo propõe um sistema de estimativa de ocupação baseado em sensor de luz utilizando filtro de Bayes com redes neurais, permitindo controle automático de iluminação com base na presença detectada. Demonstra aplicação direta do sensor de luminosidade para automação de iluminação — exatamente o caso de uso do Philips Hue Motion Sensor, que combina PIR e sensor de lux para decidir quando acionar as lâmpadas Hue.

#### Artigo A2 — Iluminação Inteligente em Edificações com Sensores
> **Sensor-Based Predictive Modeling for Smart Lighting in Grid-Integrated Buildings**
> Chandrayee Basu; Julien J. Caubel; Kyunam Kim; Elizabeth Cheng; Aparna Dhinakaran; Alice M. Agogino; Rodney A. Martin
> *IEEE Sensors Journal*, Vol. 14, Issue 12, pp. 4216–4229, Dec. 2014
> DOI: [10.1109/JSEN.2014.2352331](https://doi.org/10.1109/JSEN.2014.2352331)
> PDF: [IEEE Xplore](https://doi.org/10.1109/JSEN.2014.2352331)

**Resumo:** O artigo desenvolve modelos preditivos baseados em sensores para controle inteligente de iluminação em edificações, utilizando dados de luminosidade e ocupação para otimizar o consumo energético. Demonstra como a combinação de sensores ambientais pode reduzir significativamente o desperdício energético através de automação — princípio central do Philips Hue Motion Sensor em ambientes residenciais e comerciais.

#### Artigo A3 — Controle Residencial Inteligente com Redes de Sensores Sem Fio
> **Design and Implementation of Smart Home Control Systems Based on Wireless Sensor Networks and Power Line Communications**
> Mingfu Li; Hung-Ju Lin
> *IEEE Transactions on Industrial Electronics*, Vol. 62, Issue 7, pp. 4430–4442, July 2015
> DOI: [10.1109/TIE.2014.2379586](https://doi.org/10.1109/TIE.2014.2379586)
> PDF: [IEEE Xplore](https://doi.org/10.1109/TIE.2014.2379586)

**Resumo:** O artigo apresenta implementação completa de sistema de controle residencial inteligente com redes de sensores sem fio, integrando sensores de presença e ambientais para automação de dispositivos domésticos. Demonstra a arquitetura IoT para automação residencial onde sensores de movimento e ambiente controlam equipamentos da casa — contexto direto de aplicação do Philips Hue Motion Sensor no ecossistema Hue.

#### Artigo A4 — Eficiência Energética com Controle de Iluminação por Presença
> **Energy-Efficient Intelligent Street Lighting System Using Traffic-Adaptive Control**
> Gul Shahzad; Heekwon Yang; Arbab Waheed Ahmad; Chankil Lee
> *IEEE Sensors Journal*, Vol. 16, Issue 13, pp. 5397–5405, July 2016
> DOI: [10.1109/JSEN.2016.2557345](https://doi.org/10.1109/JSEN.2016.2557345)
> PDF: [IEEE Xplore](https://doi.org/10.1109/JSEN.2016.2557345)

**Resumo:** O artigo propõe sistema de iluminação inteligente com controle adaptativo baseado em detecção de presença por sensores, demonstrando redução de até 50% no consumo energético. Embora aplicado em vias públicas, o princípio de ativar iluminação somente na detecção de presença é exatamente o mesmo do Philips Hue Motion Sensor — ligar as lâmpadas apenas quando há ocupação detectada pelo PIR, evitando desperdício energético.

---

## 5. Comparativo com Produtos Similares

| Característica | **Philips Hue Motion** | Aqara Motion Sensor P1 | IKEA TRÅDFRI Motion | Samsung SmartThings Motion | Eve Motion | Ring Motion Detector |
|---|---|---|---|---|---|---|
| Sensor de movimento | PIR 12m / 100° | PIR 7m / 170° | PIR 8m / 100° | PIR 8m / 110° | PIR 9m / 100° | PIR 9,1m / 110° |
| Sensor de lux | Sim | Sim | Sim | Não | Sim | Não |
| Sensor de temperatura | Sim | Não | Não | Sim | Não | Não |
| Protocolo | ZigBee 3.0 | ZigBee 3.0 | ZigBee | ZigBee | Bluetooth / Matter | Z-Wave / Ring Network |
| Hub necessário | Hue Bridge | Aqara Hub | IKEA Hub | SmartThings Hub | Não (BT direto) | Ring Base Station |
| App | Philips Hue | Aqara Home | IKEA Home Smart | SmartThings | Eve | Ring |
| Autonomia (bateria) | ~2 anos (2x AAA) | ~2 anos (CR2450) | ~2 anos (CR2032) | ~1 ano (CR2450) | ~2 anos (CR2430) | ~3 anos (CR123A) |
| Preço aprox. (USD) | ~$30 | ~$20 | ~$12 | ~$20 | ~$40 | ~$30 |

---

## Referências Bibliográficas

1. Signify. **Hue Motion Sensor Specifications**. Disponível em: https://www.philips-hue.com/en-us/p/hue-motion-sensor/046677473389

2. THOMAS. **Philips Hue motion sensor Teardown**. tom-it.nl, 20 jun. 2017. Disponível em: https://www.tom-it.nl/philips-hue-motion-sensor-teardown/ — fonte de todas as fotos de desmontagem (vista frontal, compartimento de baterias, componentes separados e PCB) utilizadas na Seção 1.

3. Signify. **Philips Hue Developer Program — Sensor API**. Disponível em: https://developers.meethue.com/develop/hue-api/

4. Kumar, A.; Hancke, G. P. **An Energy-Efficient Smart Comfort Sensing System Based on the IEEE 1451 Standard for Green Buildings**. *IEEE Sensors Journal*, v. 14, n. 12, p. 4245–4252, 2014. DOI: 10.1109/JSEN.2014.2352601

5. Pandharipande, A.; Li, S. **Light-Harvesting Wireless Sensors for Indoor Lighting Control**. *IEEE Sensors Journal*, v. 13, n. 12, p. 4599–4606, 2013. DOI: 10.1109/JSEN.2013.2272073

6. Han, D.; Lim, J. **Smart Home Energy Management System Using IEEE 802.15.4 and ZigBee**. *IEEE Transactions on Consumer Electronics*, v. 56, n. 3, p. 1403–1410, 2010. DOI: 10.1109/TCE.2010.5606276

7. Wu, L.; Gou, F.; Wu, S.-T.; Wang, Y. **SLEEPIR: Synchronized Low-Energy Electronically Chopped PIR Sensor for True Presence Detection**. *IEEE Sensors Letters*, v. 4, n. 3, pp. 1–4, 2020. DOI: 10.1109/LSENS.2020.2976801

8. Chen, Z.; Yang, Y.; Jiang, C.; Hao, J.; Zhang, L. **Light Sensor Based Occupancy Estimation via Bayes Filter With Neural Networks**. *IEEE Transactions on Industrial Electronics*, v. 67, n. 7, p. 5787–5797, 2020. DOI: 10.1109/TIE.2019.2934028

9. Basu, C. et al. **Sensor-Based Predictive Modeling for Smart Lighting in Grid-Integrated Buildings**. *IEEE Sensors Journal*, v. 14, n. 12, p. 4216–4229, 2014. DOI: 10.1109/JSEN.2014.2352331

10. Li, M.; Lin, H.-J. **Design and Implementation of Smart Home Control Systems Based on Wireless Sensor Networks and Power Line Communications**. *IEEE Transactions on Industrial Electronics*, v. 62, n. 7, p. 4430–4442, 2015. DOI: 10.1109/TIE.2014.2379586

11. Shahzad, G.; Yang, H.; Ahmad, A. W.; Lee, C. **Energy-Efficient Intelligent Street Lighting System Using Traffic-Adaptive Control**. *IEEE Sensors Journal*, v. 16, n. 13, p. 5397–5405, 2016. DOI: 10.1109/JSEN.2016.2557345
