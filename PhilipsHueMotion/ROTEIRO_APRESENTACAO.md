# Roteiro de Apresentação — Philips Hue Motion Sensor

Roteiro de ~10–12 min, organizado pelos critérios de avaliação (peso entre parênteses). Tempo é guia, não regra fixa.

## 1. Abertura (0:30)
- Nome do produto, integrantes e matrículas.
- Uma frase: "sensor de presença e luminosidade da Signify, integrado ao Hue, que liga lâmpadas automaticamente."

## 2. Descrição geral do produto — 10% (1 min)
- O que é, quem fabrica, ano de lançamento (Signify, 2015).
- Funções principais: detecção de movimento (PIR), medição de lux, monitoramento de temperatura, acionamento automático via ZigBee.
- Público-alvo: residências/escritórios — corredores, escadas, banheiros.
- Mostrar a foto do sensor (slide com a imagem frontal).

## 3. Descrição detalhada + referências — 25% (2:30 min)
- Componentes físicos: PIR + lente de Fresnel (100°/12m), fotodiodo de lux, sensor de temperatura, MCU Atmel ATmega256RFR2 (AVR 8 bits + rádio ZigBee integrado), 2x AAA.
- Mostrar foto da desmontagem / PCB com test points (TP_ALS_SDA/SCL, TP_PIR_INT etc.) — deixar claro que as fotos são de um teardown de terceiros (tom-it.nl, 2017), citado na referência [2], não uma desmontagem feita pelo grupo.
- Tecnologias de comunicação: ZigBee 3.0 / ZLL, papel do Hue Bridge como coordenador.
- Mencionar rapidamente que cada característica tem link de referência no README (não precisa ler os links em voz alta).

## 4. Proposta de implementação com ESP32 — 25% (2:30 min)
- Mapeamento direto: PIR → PIR; lux → LDR; temperatura → BMP280; ZigBee→Bridge → Wi-Fi+MQTT.
- Mostrar o diagrama de blocos (sensores → ESP32 → saídas) e a lógica do loop principal (threshold de escuro, LED RGB, OLED, buzzer).
- Citar 2–3 limitações de forma direta: autonomia (bateria vs. USB), Wi-Fi vs. ZigBee (consumo), ausência de mesh e de configuração dinâmica via app.
- Não entrar em código — ficar no nível conceitual/diagrama.

## 5. Artigos acadêmicos — 30% (3 min)
Este é o item de maior peso — não liste os 8 artigos em sequência monótona. Agrupe por ideia e cite 1 frase de contribuição + 1 frase de conexão com o produto (veja seção "Como usar os artigos" abaixo). Sugestão de fala:
- "Pesquisamos 4 artigos sobre as tecnologias que viabilizam o produto e 4 sobre aplicações de sensoriamento de presença/luz."
- Para cada um: nome curto do artigo + o que ele prova + por que isso valida uma escolha de design do Hue Motion (ex.: T4 explica por que dá pra ter PIR com 2 anos de bateria).

## 6. Produtos similares — 10% (1 min)
- Mostrar a tabela comparativa (Aqara, IKEA, SmartThings, Eve, Ring).
- Destacar 1 diferencial do Hue (ex.: único com lux + temperatura) e 1 desvantagem (ex.: depende do Hue Bridge, preço mais alto).

## 7. Encerramento (0:30)
- Recapitular em 1 frase: produto bem documentado, reprodução viável em ESP32 com trade-offs claros de energia e protocolo.
- Abrir para perguntas.

---

## Como usar os artigos no trabalho/apresentação

Não cite os artigos isolados — amarre cada um a uma afirmação técnica que você já faz no README. Isso evita que pareçam "decoração bibliográfica" e mostra que sustentam a análise.

| Artigo | Onde encaixar | Frase-gancho sugerida |
|---|---|---|
| T1 — PIR para ocupação (Kumar & Hancke) | Seção de sensoriamento/PIR | "O princípio de detecção por PIR de baixo consumo usado no Hue é o mesmo validado por Kumar & Hancke para sensoriamento de ocupação em edifícios." |
| T2 — Sensor de luz para iluminação (Pandharipande & Li) | Seção do fotodiodo de lux | "A ideia de medir luz ambiente para decidir quando acionar iluminação, que o Hue usa via fotodiodo, é a mesma de Pandharipande & Li." |
| T3 — ZigBee/802.15.4 (Han & Lim) | Seção de conectividade ZigBee | "O protocolo ZigBee que conecta o sensor ao Hue Bridge é exatamente o padrão estudado por Han & Lim para automação residencial." |
| T4 — SLEEPIR PIR baixo consumo (Wu et al.) | Justificar autonomia de 2 anos | "A autonomia de 2 anos com 2 pilhas AAA só é possível com técnicas de PIR de baixíssimo consumo como as descritas por Wu et al." |
| A1 — Ocupação via sensor de luz + Bayes/NN (Chen et al.) | Proposta/uso combinado PIR+lux | "Chen et al. mostram que combinar luz e presença melhora a estimativa de ocupação — é exatamente a lógica do Hue (só liga luz se estiver escuro E houver movimento)." |
| A2 — Modelagem preditiva para iluminação (Basu et al.) | Contexto de uso / economia de energia | "Basu et al. quantificam a economia de energia de iluminação controlada por sensores, justificando o caso de uso do produto." |
| A3 — Smart home com WSN (Li & Lin) | Contexto de uso / ecossistema Hue | "A arquitetura de automação residencial com rede de sensores sem fio descrita por Li & Lin é o mesmo modelo do ecossistema Hue (sensor → bridge → app)." |
| A4 — Iluminação por presença (Shahzad et al.) | Encerramento da seção de aplicação | "O mesmo princípio de só acender luz quando há presença, usado em iluminação pública por Shahzad et al., é o que o Hue aplica em escala residencial." |

Regra prática para a fala: 1 frase de "o que o artigo prova" + 1 frase de "por que isso explica uma decisão de design do produto". Não precisa citar DOI nem autores completos em voz alta — isso fica só no slide/README.

---

## Falas Sugeridas (texto para ensaiar)

Texto corrido, ponto de partida — ajustem para o próprio jeito de falar de cada um. Dividam as seções entre os dois integrantes.

**1. Abertura**
> "Boa tarde. Somos Daniel Ferreira Nunes, matrícula 211061565, e Felipe Guimarães Fernandes, matrícula 211041132. Nosso trabalho é sobre o Philips Hue Motion Sensor, um sensor de presença e luminosidade da Signify que liga lâmpadas automaticamente dentro do ecossistema Hue."

**2. Descrição geral do produto**
> "O Hue Motion Sensor foi lançado pela Signify, antiga Philips Lighting, em 2015. Ele detecta movimento através de um sensor PIR, mede a luminosidade do ambiente em lux e monitora a temperatura — tudo isso para decidir, de forma automática, quando acender as lâmpadas Hue via ZigBee, sem precisar de nenhuma interação manual. É voltado para uso residencial e comercial, principalmente em corredores, escadas e banheiros, onde ligar a luz manualmente é um incômodo e deixá-la acesa o tempo todo é desperdício de energia."

**3. Descrição detalhada + referências**
> "Por dentro, o sensor tem um PIR com lente de Fresnel, que amplia o campo de detecção para 100 graus e 12 metros de alcance. Ao lado dele, um fotodiodo mede a luminosidade ambiente entre 0 e 1000 lux, e há também um sensor de temperatura embutido. Todo o processamento é feito por um microcontrolador Atmel ATmega256RFR2, um AVR de 8 bits com o rádio ZigBee já integrado no mesmo chip, que se comunica com o Hue Bridge via ZigBee 3.0 funcionando como *end device* — ou seja, ele não retransmite mensagens de outros dispositivos, só as suas próprias, o que economiza energia. A alimentação é por duas pilhas AAA, com autonomia de cerca de 2 anos. Para confirmar essa arquitetura, usamos um teardown documentado do sensor — publicado por Thomas em 2017 — que mostra a PCB real com os test points de cada subsistema: o do barramento I2C do sensor de luz, o da interrupção do PIR e o de tensão de bateria."

**4. Proposta de implementação com ESP32**
> "Para reproduzir isso com ESP32, mapeamos cada função para um componente equivalente disponível no laboratório: o PIR continua sendo um PIR, o fotodiodo de lux vira um LDR analógico, a temperatura fica a cargo de um BMP280 via I2C, e o ZigBee para o Hue Bridge é substituído por Wi-Fi com MQTT, nativo do ESP32. Também adicionamos um LED RGB, um display OLED e um buzzer para dar feedback que o produto original não tem. A lógica é simples: a cada 500 milissegundos o ESP32 lê os três sensores; se detectar movimento e estiver escuro, ele simula o acionamento da luz Hue ligando o LED branco e publicando um evento via MQTT. As principais limitações são o consumo de energia — Wi-Fi consome muito mais que ZigBee, então a autonomia cairia de dois anos para poucas horas — e a ausência de rede mesh e de configuração dinâmica via aplicativo, que no original é feita pelo app Philips Hue."

**5. Artigos acadêmicos**
> "Na pesquisa bibliográfica, levantamos 4 artigos sobre as tecnologias que viabilizam o produto e 4 sobre aplicações desse tipo de sensoriamento. Do lado das tecnologias: Kumar e Hancke validam o uso de PIR para detecção de ocupação em edifícios; Pandharipande e Li mostram sensores de luz aplicados ao controle de iluminação; Han e Lim descrevem o próprio protocolo ZigBee usado pelo Hue Bridge; e Wu et al. propõem uma técnica de PIR de baixíssimo consumo que explica como o sensor dura dois anos com duas pilhas AAA. Do lado da aplicação: Chen et al. mostram que combinar luz e presença melhora a estimativa de ocupação — exatamente a lógica do Hue de só ligar a luz se estiver escuro e houver movimento. Basu et al. quantificam a economia de energia gerada por esse tipo de automação. Li e Lin descrevem uma arquitetura de casa inteligente com sensores e um hub central, o mesmo modelo do ecossistema Hue. E Shahzad et al. aplicam esse mesmo princípio de acionamento por presença em iluminação pública, mostrando que a ideia escala de uma lâmpada residencial a um poste de rua."

**6. Produtos similares**
> "Comparamos o Hue Motion com cinco concorrentes diretos: Aqara Motion Sensor P1, IKEA TRÅDFRI, Samsung SmartThings, Eve Motion e Ring Motion Detector. O Hue se destaca por ser o único que tem, ao mesmo tempo, sensor de luz e sensor de temperatura — os outros normalmente têm só um dos dois, ou nenhum. Por outro lado, ele depende obrigatoriamente do Hue Bridge para funcionar, enquanto o Eve, por exemplo, conecta direto por Bluetooth, e o preço do Hue é um dos mais altos da categoria."

**7. Encerramento**
> "Resumindo: o Hue Motion Sensor é um produto bem documentado, com uma arquitetura de sensoriamento e comunicação de baixo consumo bem estabelecida na literatura, e a reprodução das suas funções principais com ESP32 é totalmente viável — com a ressalva de que trocar ZigBee por Wi-Fi tem um custo real em consumo de energia. Ficamos à disposição para perguntas."
