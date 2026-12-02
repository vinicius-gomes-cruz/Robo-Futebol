
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>

// =================================
// PINOS DO JOYSTICK
// =================================

#define JOY_X 34
#define JOY_Y 35
#define JOY_SW 32

// =================================
// MAC DO ESP32 DO ROBO
// =================================

uint8_t roboMAC[] = {
  0x24, 0x6F, 0x28,
  0xAA, 0xBB, 0xCC
};

// =================================
// ESTRUTURA DE DADOS
// =================================

typedef struct {
  int16_t velocidade;
  int16_t direcao;
  bool habilitado;
} DadosControle;

DadosControle dados;

// =================================
// CONFIGURACOES
// =================================

const int DEADZONE = 180;

const int CENTRO_X = 2048;
const int CENTRO_Y = 2048;

unsigned long ultimoEnvio = 0;

// =================================
// LEITURA DO JOYSTICK
// =================================

int16_t leituraJoystick(int pino, int centro) {

  int valor = analogRead(pino);

  int resultado = valor - centro;

  if (abs(resultado) < DEADZONE) {
    resultado = 0;
  }

  resultado = constrain(resultado, -2048, 2047);

  return map(resultado, -2048, 2047, -255, 255);
}

// =================================
// CONFIGURACAO INICIAL
// =================================

void setup() {

  Serial.begin(115200);

  pinMode(JOY_SW, INPUT_PULLUP);

  analogReadResolution(12);

  WiFi.mode(WIFI_STA);

  // Canal ESP-NOW
  esp_wifi_set_channel(1, WIFI_SECOND_CHAN_NONE);

  Serial.print("MAC do controle: ");
  Serial.println(WiFi.macAddress());

  if (esp_now_init() != ESP_OK) {

    Serial.println("Erro ao iniciar ESP-NOW");
    return;
  }

  esp_now_peer_info_t peerInfo = {};

  memcpy(peerInfo.peer_addr, roboMAC, 6);

  peerInfo.channel = 1;
  peerInfo.encrypt = false;

  if (esp_now_add_peer(&peerInfo) != ESP_OK) {

    Serial.println("Erro ao adicionar robo");
    return;
  }

  Serial.println("Controle iniciado!");
}

// =================================
// LOOP PRINCIPAL
// =================================

void loop() {

  if (millis() - ultimoEnvio >= 20) {

    ultimoEnvio = millis();

    // Leitura dos eixos
    int eixoX = leituraJoystick(JOY_X, CENTRO_X);

    int eixoY = leituraJoystick(JOY_Y, CENTRO_Y);

    // Velocidade
    dados.velocidade = -eixoY;

    // Direcao
    dados.direcao = eixoX;

    // Botao de habilitacao
    dados.habilitado =
        (digitalRead(JOY_SW) == LOW);

    // Envio ESP-NOW
    esp_err_t resultado = esp_now_send(
      roboMAC,
      (uint8_t *)&dados,
      sizeof(dados)
    );

    // Monitor serial
    Serial.print("X: ");
    Serial.print(eixoX);

    Serial.print(" | Y: ");
    Serial.print(eixoY);

    Serial.print(" | Velocidade: ");
    Serial.print(dados.velocidade);

    Serial.print(" | Direcao: ");
    Serial.print(dados.direcao);

    Serial.print(" | Habilitado: ");
    Serial.print(dados.habilitado);

    Serial.print(" | Envio: ");

    Serial.println(resultado == ESP_OK ? "OK" : "ERRO");
  }
}
