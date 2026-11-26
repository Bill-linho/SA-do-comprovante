/*
 * Exemplo para ESP32 Arduino: busca um comprovante no backend Express
 * e formata os dados no Monitor Serial.
 *
 * Dependência: ArduinoJson (instale pelo Library Manager da Arduino IDE).
 * Edite Wi-Fi, IP do servidor, ID e token antes de gravar no ESP32.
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

// ID do comprovante retornado em receipt.id ao criar o pedido.
const int RECEIPT_ID = 42;

// Obtenha o JWT pelo POST /api/auth/login e cole aqui para testar.
// O token expira; em uso contínuo, implemente o login/renovação no ESP32.
const char* JWT_TOKEN = "COLE_SEU_TOKEN_JWT_AQUI";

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

bool buscarEImprimirComprovante(int receiptId) {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println(F("Erro: ESP32 sem conexao Wi-Fi."));
    return false;
  }

  HTTPClient http;
  String url = String(API_BASE_URL) + "/receipts/" + String(receiptId);
  http.begin(url);
  http.addHeader("Authorization", String("Bearer ") + JWT_TOKEN);
  http.addHeader("Accept", "application/json");

  int statusCode = http.GET();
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

  imprimirComprovante(doc);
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

  buscarEImprimirComprovante(RECEIPT_ID);
}

void loop() {
  // Executa uma vez no boot. Chame buscarEImprimirComprovante(id)
  // quando o ESP32 receber o ID de um novo pedido.
}
