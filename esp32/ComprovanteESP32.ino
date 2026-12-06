/*
 * Exemplo para ESP32 Arduino: busca novos comprovantes no backend Express
 * e formata os dados no Monitor Serial.
 *
 * Dependência: ArduinoJson (instale pelo Library Manager da Arduino IDE).
 * Edite Wi-Fi, IP do servidor e chave do dispositivo antes de gravar no ESP32.
 */

#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <cstring>

const char* WIFI_SSID = "NOME_DA_REDE";
const char* WIFI_PASSWORD = "SENHA_DA_REDE";

// Use o IP do computador que executa o backend, na mesma rede do ESP32.
// Exemplo: http://192.168.1.20:3000/api
const char* API_BASE_URL = "http://192.168.1.20:3000/api";

// Copie aqui a mesma chave configurada como ESP32_API_KEY no backend.
const char* ESP32_DEVICE_KEY = "TROQUE_POR_UMA_CHAVE_ALEATORIA_LONGA";

void imprimirComprovante(JsonDocument& doc) {
  Serial.println();
  Serial.println(F("========== COMPROVANTE =========="));
  Serial.println(doc["restaurant"] | "Restaurante");
  Serial.print(F("Codigo: "));
  Serial.println(doc["code"] | "");
  Serial.print(F("Mesa: "));
  serializeJson(doc["table"], Serial);
  Serial.println();
  Serial.print(F("Cliente: "));
  Serial.println(doc["customer"] | "");
  Serial.println(F("---------------------------------"));

  JsonArrayConst items = doc["items"].as<JsonArrayConst>();
  for (JsonObjectConst item : items) {
    Serial.print(item["quantity"] | 0);
    Serial.print(F("x "));
    Serial.println(item["name"] | "Item");
    Serial.printf("   R$ %.2f\n", item["subtotal"].as<double>());
    const char* notes = item["notes"] | "";
    if (notes[0] != '\0') {
      Serial.print(F("   Obs.: "));
      Serial.println(notes);
    }
  }

  Serial.println(F("---------------------------------"));
  Serial.printf("TOTAL: R$ %.2f\n", doc["total"].as<double>());
  Serial.println(F("Comprovante nao fiscal"));
  Serial.println(F("================================="));
}

bool confirmarRecebimento(int receiptId) {
  HTTPClient http;
  String url = String(API_BASE_URL) + "/device/receipts/" + String(receiptId) + "/ack";
  http.begin(url);
  http.addHeader("x-device-key", ESP32_DEVICE_KEY);
  http.addHeader("Accept", "application/json");

  int statusCode = http.POST("");
  String response = http.getString();
  http.end();

  if (statusCode != HTTP_CODE_OK) {
    Serial.printf("Erro ao confirmar comprovante: %d\n", statusCode);
    Serial.println(response);
    return false;
  }
  return true;
}

bool buscarProximoComprovante() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println(F("Erro: ESP32 sem conexao Wi-Fi."));
    return false;
  }

  HTTPClient http;
  String url = String(API_BASE_URL) + "/device/receipts/next";
  http.begin(url);
  http.addHeader("x-device-key", ESP32_DEVICE_KEY);
  http.addHeader("Accept", "application/json");

  int statusCode = http.GET();
  if (statusCode == HTTP_CODE_NO_CONTENT) {
    http.end();
    return false;
  }
  if (statusCode != HTTP_CODE_OK) {
    Serial.printf("Erro HTTP ao buscar comprovante: %d\n", statusCode);
    Serial.println(http.getString());
    http.end();
    return false;
  }

  String response = http.getString();
  http.end();

  JsonDocument doc;
  DeserializationError error = deserializeJson(doc, response);
  if (error) {
    Serial.print(F("JSON invalido: "));
    Serial.println(error.c_str());
    return false;
  }

  const char* type = doc["type"] | "";
  if (std::strcmp(type, "receipt") != 0) {
    Serial.println(F("A resposta nao parece ser um comprovante."));
    return false;
  }

  int receiptId = doc["id"] | 0;
  if (!receiptId) {
    Serial.println(F("O JSON nao contem um ID de comprovante valido."));
    return false;
  }

  imprimirComprovante(doc);
  Serial.flush();
  if (!confirmarRecebimento(receiptId)) return false;
  Serial.println(F("Comprovante recebido pelo ESP32."));
  return true;
}

void setup() {
  Serial.begin(115200);
  delay(300);

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print(F("Conectando ao Wi-Fi"));
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print('.');
  }
  Serial.println();
  Serial.print(F("Conectado. IP do ESP32: "));
  Serial.println(WiFi.localIP());

  Serial.println(F("ESP32 conectado; aguardando comprovantes novos."));
}

void loop() {
  // Consulta o backend a cada 5 segundos. O comprovante fica na fila
  // até o ESP32 confirmar que recebeu os dados.
  static unsigned long ultimaConsulta = 0;
  const unsigned long intervalo = 5000;
  if (millis() - ultimaConsulta >= intervalo) {
    ultimaConsulta = millis();
    buscarProximoComprovante();
  }
}
