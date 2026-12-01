#include <Arduino.h>
#include <SPI.h>
#include <SD.h>

// Pino chip select padrão
const uint8_t SD_CS_PIN = 10;
const uint8_t NUM_QUESTOES = 5;

const uint8_t LED_PINS[NUM_QUESTOES] = {2, 3, 4, 5, 6};
// ============================================================================

// Array hexadecimal para substituir a captura da câmera
const uint8_t PROVA_JPEG_HEX[] PROGMEM = {
  0xFF, 0xD8, 0xFF, 0xE0, 0x00, 0x10, 0x4A, 0x46,
  0x49, 0x46, 0x00, 0x01, 0x01, 0x00, 0x00, 0x01,
  0x00, 0x01, 0x00, 0x00, 0xFF, 0xFE, 0x00, 0x1A,
  0x57, 0x4F, 0x4B, 0x57, 0x49, 0x5F, 0x50, 0x52,
  0x4F, 0x56, 0x41, 0x5F, 0x41, 0x5F, 0x45, 0x5F,
  0x4D, 0x41, 0x52, 0x43, 0x41, 0x43, 0x41, 0x4F,
  0xFF, 0xD9
};
const size_t PROVA_JPEG_LEN = sizeof(PROVA_JPEG_HEX);

// Bolinhas marcadas de A-E
struct RespostaCatalogada {
  uint8_t questao;
  char marcada;
  uint8_t pinturaPct;
};

// Gabarito (usado pelo agente remoto em casa)
const char GABARITO_OFICIAL[NUM_QUESTOES] = {'C', 'A', 'E', 'B', 'D'};

// Função para Fortunato implementar o MQTT
void enviarCatalogoMQTT(const char* topico, const char* payloadJson) {
  // TODO: implementar conexão de rede e publicação MQTT do catálogo gerado pelo agente da escola.
  (void)topico;
  (void)payloadJson;
}

//Função para Kleber implementar o padrão dos LEDS piscarem
void sinalizarResultadoLEDs(const uint8_t* pinosLeds, const bool* acertosQuestoes, uint8_t qtd) {
  (void)pinosLeds;
  (void)acertosQuestoes;
  (void)qtd;
}

// Catalogação das bolinhas (A-E)
void catalogarBolinhas(const uint8_t* imgHex, size_t len, RespostaCatalogada* saida, size_t qtd) {
  const char opcoes[5] = {'A', 'B', 'C', 'D', 'E'};
  const char respostasLidas[NUM_QUESTOES] = {'C', 'A', 'E', 'D', 'D'};

  uint16_t somaBytes = 0;
  for (size_t i = 0; i < len; i++) {
    somaBytes += pgm_read_byte(imgHex + i);
  }

  for (size_t q = 0; q < qtd; q++) {
    saida[q].questao = q + 1;
    saida[q].marcada = respostasLidas[q];

    uint8_t idx = 0;
    for (uint8_t k = 0; k < 5; k++) {
      if (opcoes[k] == saida[q].marcada) {
        idx = k;
        break;
      }
    }
    saida[q].pinturaPct = 75 + ((somaBytes + q * 5 + idx * 4) % 23);
  }
}

// Rotinas do cartão MicroSD (Gravação/Leitura)
bool iniciarSD() {
  if (!SD.begin(SD_CS_PIN)) {
    Serial.println(F("[Erro] Falha ao iniciar MicroSD. Confira CS=10, SCK=13, MOSI=11, MISO=12."));
    return false;
  }
  Serial.println(F("[SD] Cartão MicroSD pronto."));
  return true;
}

bool gravarImagemNoSD(const char* nomeArquivo, const uint8_t* imgHex, size_t len) {
  File arq = SD.open(nomeArquivo, FILE_WRITE);
  if (!arq) {
    Serial.print(F("[Erro] Não foi possível abrir "));
    Serial.println(nomeArquivo);
    return false;
  }

  for (size_t i = 0; i < len; i++) {
    uint8_t b = pgm_read_byte(imgHex + i);
    arq.write(b);
  }
  arq.close();

  Serial.print(F("[SD] Imagem gravada em "));
  Serial.print(nomeArquivo);
  Serial.print(F(" ("));
  Serial.print(len);
  Serial.println(F(" bytes)."));
  return true;
}

bool gravarCatalogoNoSD(const char* nomeCatalogo, const RespostaCatalogada* respostas, size_t qtd) {
  File arq = SD.open(nomeCatalogo, FILE_WRITE);
  if (!arq) {
    Serial.print(F("[Erro] Não foi possível abrir "));
    Serial.println(nomeCatalogo);
    return false;
  }

  arq.println(F("questao,marcada,pintura_pct"));
  for (size_t i = 0; i < qtd; i++) {
    arq.print(respostas[i].questao);
    arq.print(F(","));
    arq.print(respostas[i].marcada);
    arq.print(F(","));
    arq.println(respostas[i].pinturaPct);
  }
  arq.close();

  Serial.print(F("[SD] Catalogo salvo em "));
  Serial.println(nomeCatalogo);
  return true;
}

void imprimirArquivoSD(const char* nomeArquivo) {
  File arq = SD.open(nomeArquivo, FILE_READ);
  if (!arq) {
    Serial.print(F("[Erro] Não foi possível ler "));
    Serial.println(nomeArquivo);
    return;
  }

  Serial.println(F("---"));
  while (arq.available()) {
    Serial.write(arq.read());
  }
  Serial.println(F("-------------------------"));
  arq.close();
}

// Simulação do agente remoto (correção do gabarito)
void corrigirProvaAgenteRemoto(const RespostaCatalogada* respostas, const char* gabarito, bool* acertosQuestoes, size_t qtd) {
  uint8_t acertos = 0;
  Serial.println(F("\n[Agente Remoto - Casa] Corrigindo prova:"));

  for (size_t i = 0; i < qtd; i++) {
    bool ok = (respostas[i].marcada == gabarito[i]);
    acertosQuestoes[i] = ok;
    if (ok) {
      acertos++;
    }
    Serial.print(F("Q"));
    Serial.print(respostas[i].questao);
    Serial.print(F(": Marcada="));
    Serial.print(respostas[i].marcada);
    Serial.print(F(" | Gabarito="));
    Serial.print(gabarito[i]);
    Serial.print(F(" -> "));
    Serial.println(ok ? F("ACERTOU") : F("ERROU"));
  }

  Serial.print(F("[Agente Remoto - Casa] Acertos: "));
  Serial.print(acertos);
  Serial.print(F("/"));
  Serial.println(qtd);
}

void setup() {
  Serial.begin(9600);
  while (!Serial) { ; }

  // Configura os pinos reservados para os 5 LEDs de Kleber
  for (uint8_t i = 0; i < NUM_QUESTOES; i++) {
    pinMode(LED_PINS[i], OUTPUT);
    digitalWrite(LED_PINS[i], LOW);
  }

  Serial.println(F("=== Corretor de Provas Arduino ==="));

  if (!iniciarSD()) {
    return;
  }

  gravarImagemNoSD("prova01.jpg", PROVA_JPEG_HEX, PROVA_JPEG_LEN);

  // Cataloga as bolinhas pintadas no gabarito
  RespostaCatalogada catalogo[NUM_QUESTOES];
  catalogarBolinhas(PROVA_JPEG_HEX, PROVA_JPEG_LEN, catalogo, NUM_QUESTOES);
  gravarCatalogoNoSD("cat01.csv", catalogo, NUM_QUESTOES);

  // Confere o arquivo salvo no SD
  imprimirArquivoSD("cat01.csv");

  // Monta o payload e chama o MQTT
  char payload[128];
  snprintf(payload, sizeof(payload),
           "{\"id\":\"prova01\",\"ans\":[\"%c\",\"%c\",\"%c\",\"%c\",\"%c\"]}",
           catalogo[0].marcada, catalogo[1].marcada, catalogo[2].marcada,
           catalogo[3].marcada, catalogo[4].marcada);

  Serial.print(F("[AGENTE ESCOLA] Payload MQTT: "));
  Serial.println(payload);
  enviarCatalogoMQTT("escola/provas/catalogo", payload);

  // Agente a distancia corrige a prova com base no gabarito A-E
  bool acertosQuestoes[NUM_QUESTOES] = {false};
  corrigirProvaAgenteRemoto(catalogo, GABARITO_OFICIAL, acertosQuestoes, NUM_QUESTOES);

  // [KLEBER - LEDS] Chamada da funcao de sinalizacao dos 5 LEDs
  sinalizarResultadoLEDs(LED_PINS, acertosQuestoes, NUM_QUESTOES);
}

void loop() {
  delay(2000);
}