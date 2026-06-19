// ============================================================
//  P3 — Sistema Inteligente de Economia de Água
//  ODS 6: Água Potável e Saneamento
// ============================================================
//  ENTRADAS:
//    - Sensor ultrassônico HC-SR04 (D9/D10) — presença da mão
//    - Potenciômetro (A0)                   — calibração da distância
//    - Botão (D6)                            — liga/desliga torneira
//
//  SAÍDAS:
//    - LED verde  (D2) — uso normal (mão detectada)
//    - LED amarelo(D3) — aguardando (sem mão, dentro do prazo)
//    - LED vermelho(D4)— alerta de desperdício
//    - Buzzer     (D5) — alerta sonoro
//    - Servo      (D7) — simula fechar a torneira
//
//  FILTRO: média móvel de N=5 amostras no HC-SR04
//  CALIBRAÇÃO: potenciômetro ajusta limite de distância (5–30 cm)
//  TESTE: digitar 't' no Serial Monitor executa rotina de teste
// ============================================================

#include <Servo.h>

// ── Pinos ──────────────────────────────────────────────────
#define TRIG         9
#define ECHO         10
#define LED_VERDE    2
#define LED_AMARELO  3
#define LED_VERMELHO 4
#define BUZZER       5
#define BOTAO        6
#define SERVO_PIN    7
#define POT          A0

// ── Constantes ─────────────────────────────────────────────
#define N            5       // tamanho do filtro de média móvel
#define LIMITE_TEMPO 5000    // ms sem mão → aciona alerta
#define FREQ_BUZZER  1000    // Hz do buzzer de alerta
#define DIST_MAXIMA  400.0   // cm — leitura ignorada acima disso

// ── Estados ────────────────────────────────────────────────
#define DESLIGADO   0
#define USO_NORMAL  1
#define AGUARDANDO  2
#define ALERTA      3

// ── Objetos e variáveis globais ────────────────────────────
Servo torneira;

float leituras[N];
int   idx         = 0;
long  tempoSemUso = 0;
int   estadoAtual = DESLIGADO;
bool  botaoAntes  = false;   // detecta borda de subida do botão

// ============================================================
//  FILTRO DE MÉDIA MÓVEL
// ============================================================
float mediaMovel(float novaLeitura) {
  leituras[idx] = novaLeitura;
  idx = (idx + 1) % N;
  float soma = 0;
  for (int i = 0; i < N; i++) soma += leituras[i];
  return soma / N;
}

// ============================================================
//  LEITURA DO SENSOR ULTRASSÔNICO
//  Retorna DIST_MAXIMA se não detectar nada (pulseIn timeout)
// ============================================================
float lerDistancia() {
  digitalWrite(TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG, LOW);

  // timeout de 30ms (~500cm) — evita travar o loop
  long duracao = pulseIn(ECHO, HIGH, 30000);

  // FIX: se retornou 0 (timeout/sem objeto), usa distância máxima
  float distanciaCm;
  if (duracao == 0) {
    distanciaCm = DIST_MAXIMA;
  } else {
    distanciaCm = duracao * 0.034 / 2.0;
  }

  return mediaMovel(distanciaCm);
}

// ============================================================
//  CALIBRAÇÃO VIA POTENCIÔMETRO
//  Mapeia 0–1023 para 5–30 cm
// ============================================================
int lerLimiteCalibracao() {
  return map(analogRead(POT), 0, 1023, 5, 30);
}

// ============================================================
//  CONTROLE DOS LEDs — apaga todos e acende só o pedido
// ============================================================
void setLED(int pino) {
  digitalWrite(LED_VERDE,    LOW);
  digitalWrite(LED_AMARELO,  LOW);
  digitalWrite(LED_VERMELHO, LOW);
  if (pino != -1) digitalWrite(pino, HIGH);
}

// ============================================================
//  ATUALIZA SAÍDAS conforme estado
// ============================================================
void atualizarSaidas(int estado) {
  if (estado == DESLIGADO) {
    setLED(-1);
    noTone(BUZZER);
    torneira.write(90);

  } else if (estado == USO_NORMAL) {
    setLED(LED_VERDE);      // FIX: verde acende quando mão detectada
    noTone(BUZZER);
    torneira.write(90);

  } else if (estado == AGUARDANDO) {
    setLED(LED_AMARELO);
    noTone(BUZZER);
    torneira.write(90);

  } else if (estado == ALERTA) {
    setLED(LED_VERMELHO);
    tone(BUZZER, FREQ_BUZZER);
    torneira.write(0);      // fecha torneira
  }
}

// ============================================================
//  ROTINA DE TESTE — digitar 't' no Serial Monitor
// ============================================================
void rotinaTeste() {
  Serial.println("=============================");
  Serial.println("   ROTINA DE TESTE INICIADA  ");
  Serial.println("=============================");

  Serial.println("[1] Testando LEDs...");
  Serial.println("    LED VERDE ON");
  digitalWrite(LED_VERDE, HIGH);   delay(600);
  digitalWrite(LED_VERDE, LOW);

  Serial.println("    LED AMARELO ON");
  digitalWrite(LED_AMARELO, HIGH); delay(600);
  digitalWrite(LED_AMARELO, LOW);

  Serial.println("    LED VERMELHO ON");
  digitalWrite(LED_VERMELHO, HIGH); delay(600);
  digitalWrite(LED_VERMELHO, LOW);
  Serial.println("    LEDs OK");

  Serial.println("[2] Testando Buzzer...");
  tone(BUZZER, FREQ_BUZZER); delay(600); noTone(BUZZER);
  Serial.println("    Buzzer OK");

  Serial.println("[3] Testando Servo...");
  Serial.println("    Fechando (0 graus)");
  torneira.write(0);  delay(900);
  Serial.println("    Abrindo (90 graus)");
  torneira.write(90); delay(900);
  Serial.println("    Servo OK");

  Serial.println("[4] Lendo sensores...");
  float dist    = lerDistancia();
  int   limCal  = lerLimiteCalibracao();
  int   valPot  = analogRead(POT);
  bool  botao   = (digitalRead(BOTAO) == LOW);

  Serial.print("    Distancia (media movel): "); Serial.print(dist);   Serial.println(" cm");
  Serial.print("    Pot raw: ");                 Serial.print(valPot); Serial.print(" -> limite: "); Serial.print(limCal); Serial.println(" cm");
  Serial.print("    Botao: ");                   Serial.println(botao ? "PRESSIONADO" : "SOLTO");

  Serial.println("=============================");
  Serial.println("   TESTE CONCLUIDO — OK!     ");
  Serial.println("=============================\n");

  // FIX: reseta timer após o teste para não entrar em ALERTA logo em seguida
  tempoSemUso = millis();
}

// ============================================================
//  SETUP
// ============================================================
void setup() {
  pinMode(LED_VERDE,    OUTPUT);
  pinMode(LED_AMARELO,  OUTPUT);
  pinMode(LED_VERMELHO, OUTPUT);
  pinMode(BUZZER,       OUTPUT);
  pinMode(TRIG,         OUTPUT);
  pinMode(ECHO,         INPUT);
  pinMode(BOTAO,        INPUT_PULLUP);

  torneira.attach(SERVO_PIN);
  torneira.write(90);
  Serial.begin(9600);

  // FIX: buffer zerado — lerDistancia() retorna DIST_MAXIMA quando sem objeto
  for (int i = 0; i < N; i++) leituras[i] = DIST_MAXIMA;

  // FIX: inicializa tempoSemUso com millis() para evitar ALERTA imediato
  tempoSemUso = millis();

  Serial.println("Sistema de Economia de Agua — ODS 6");
  Serial.println("Digite 't' para rotina de teste.");
  Serial.println("Pressione o botao para ligar a torneira.\n");
}

// ============================================================
//  LOOP PRINCIPAL
// ============================================================
void loop() {

  // — Teste via Serial —
  if (Serial.available()) {
    char c = Serial.read();
    if (c == 't') rotinaTeste();
  }

  // — Lê entradas —
  float distancia  = lerDistancia();
  int   limiteDist = lerLimiteCalibracao();
  bool  ligado     = (digitalRead(BOTAO) == LOW);

  // FIX: detecta momento em que o botão é pressionado (borda de subida)
  // e reseta o timer — evita entrar em ALERTA logo ao ligar
  if (ligado && !botaoAntes) {
    tempoSemUso = millis();
  }
  botaoAntes = ligado;

  // — Máquina de estados —
  if (!ligado) {
    estadoAtual = DESLIGADO;

  } else if (distancia < limiteDist) {
    // mão detectada — uso normal
    estadoAtual = USO_NORMAL;
    tempoSemUso = millis();   // reinicia contagem

  } else {
    // torneira ligada mas sem mão — verifica tempo
    if (millis() - tempoSemUso < LIMITE_TEMPO) {
      estadoAtual = AGUARDANDO;
    } else {
      estadoAtual = ALERTA;
    }
  }

  // — Atualiza saídas —
  atualizarSaidas(estadoAtual);

  // — Log Serial —
  Serial.print("dist=");    Serial.print(distancia, 1);
  Serial.print("cm | lim="); Serial.print(limiteDist);
  Serial.print("cm | ");
  if      (estadoAtual == DESLIGADO)  Serial.println("DESLIGADO");
  else if (estadoAtual == USO_NORMAL) Serial.println("USO_NORMAL");
  else if (estadoAtual == AGUARDANDO) Serial.println("AGUARDANDO");
  else if (estadoAtual == ALERTA)     Serial.println("ALERTA");

  delay(200);
}
