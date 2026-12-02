
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>

// PINOS DOS MOTORES
#define IN1 14
#define IN2 27
#define IN3 26
#define IN4 25

// TEMPO DE SEGURANCA
const unsigned long TIMEOUT = 300;

// Estrutura recebida do controle
typedef struct {
  int16_t velocidade;
  int16_t direcao;
  bool habilitado;
} DadosControle;

DadosControle dados;

unsigned long ultimoRecebimento = 0;

bool recebeuDados = false;

// ======================================
// RECEBIMENTO ESP-NOW
// ======================================

void receberDados(
  const esp_now_recv_info_t *info,
  const uint8_t *incomingData,
  int len
) {

  if (len != sizeof(DadosControle)) {
    return;
  }

  memcpy(&dados, incomingData, sizeof(dados));

  ultimoRecebimento = millis();
  recebeuDados = true;
}

// ======================================
// PARAR MOTORES
// ======================================

void pararRobo() {

  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);

  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
}

// ======================================
// MOTOR ESQUERDO
// ======================================

void motorEsquerdo(int velocidade) {

  if (velocidade > 0) {

    digitalWrite(IN1, HIGH);
    digitalWrite(IN2, LOW);

  }
  else if (velocidade < 0) {

    digitalWrite(IN1, LOW);
    digitalWrite(IN2, HIGH);

  }
  else {

    digitalWrite(IN1, LOW);
    digitalWrite(IN2, LOW);

  }
}

// ======================================
// MOTOR DIREITO
// ======================================

void motorDireito(int velocidade) {

  if (velocidade > 0) {

    digitalWrite(IN3, HIGH);
    digitalWrite(IN4, LOW);

  }
  else if (velocidade < 0) {

    digitalWrite(IN3, LOW);
    digitalWrite(IN4, HIGH);

  }
  else {

    digitalWrite(IN3, LOW);
    digitalWrite(IN4, LOW);

  }
}

// ======================================
// CONFIGURACAO
// ======================================

void setup() {

  Serial.begin(115200);

  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);

  pararRobo();

  WiFi.mode(WIFI_STA);

  esp_wifi_set_channel(1, WIFI_SECOND_CHAN_NONE);

  Serial.print("MAC do robo: ");
  Serial.println(WiFi.macAddress());

  if (esp_now_init() != ESP_OK) {

    Serial.println("Erro ao iniciar ESP-NOW");

    pararRobo();

    return;
  }

  esp_now_register_recv_cb(receberDados);

  Serial.println("Robo iniciado!");
}

// ======================================
// LOOP PRINCIPAL
// ======================================

void loop() {

  // SEGURANCA: PERDA DE COMUNICACAO

  if (!recebeuDados ||
      millis() - ultimoRecebimento > TIMEOUT) {

    pararRobo();

    return;
  }

  // HABILITACAO PELO JOYSTICK

  if (!dados.habilitado) {

    pararRobo();

    return;
  }

  int velocidade = dados.velocidade;
  int direcao = dados.direcao;

  // MISTURA DIFERENCIAL

  int motorE = velocidade + direcao;
  int motorD = velocidade - direcao;

  // LIMITAR VALORES

  motorE = constrain(motorE, -255, 255);
  motorD = constrain(motorD, -255, 255);

  // CONTROLE DIGITAL DOS MOTORES

  motorEsquerdo(motorE);
  motorDireito(motorD);

  // MONITOR SERIAL

  Serial.print("Motor esquerdo: ");
  Serial.print(motorE);

  Serial.print(" | Motor direito: ");
  Serial.println(motorD);
}
