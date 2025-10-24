#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include <SoftwareSerial.h>

// Configuración WiFi
const char* ssid = "TU_WIFI_SSID";
const char* password = "TU_WIFI_PASSWORD";

// Configuración del servidor
const char* serverUrl = "http://192.168.1.100:8000/api";  // Cambiar por tu IP

// Pines para comunicación con Arduino
#define ARD_RX D1  // Conectar al TX del Arduino
#define ARD_TX D2  // Conectar al RX del Arduino

// Objeto SoftwareSerial para comunicación con Arduino
SoftwareSerial arduinoSerial(ARD_RX, ARD_TX);

// Variables para almacenar datos
String inputString = "";
bool stringComplete = false;

void setup() {
  // Iniciar Serial para debug
  Serial.begin(9600);
  
  // Iniciar comunicación con Arduino
  arduinoSerial.begin(9600);
  
  // Conectar a WiFi
  WiFi.begin(ssid, password);
  Serial.print("Conectando a WiFi");
  
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  
  Serial.println("\nConectado a WiFi!");
  Serial.print("IP: ");
  Serial.println(WiFi.localIP());
}

void loop() {
  // Leer datos del Arduino
  while (arduinoSerial.available()) {
    char inChar = (char)arduinoSerial.read();
    inputString += inChar;
    if (inChar == '\n') {
      stringComplete = true;
    }
  }
  
  // Procesar datos completos
  if (stringComplete) {
    procesarDatos(inputString);
    inputString = "";
    stringComplete = false;
  }
}

void procesarDatos(String datos) {
  if (datos.startsWith("DATA:")) {
    // Procesar datos de sensores
    datos = datos.substring(5); // Remover "DATA:"
    enviarDatosSensores(datos);
  }
  else if (datos.startsWith("RFID:")) {
    // Procesar dato RFID
    String tarjeta = datos.substring(5); // Remover "RFID:"
    tarjeta.trim();
    enviarDatoRFID(tarjeta);
  }
}

void enviarDatosSensores(String datos) {
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    WiFiClient client;
    
    // Separar datos
    int index1 = datos.indexOf(',');
    int index2 = datos.indexOf(',', index1 + 1);
    int index3 = datos.indexOf(',', index2 + 1);
    int index4 = datos.indexOf(',', index3 + 1);
    int index5 = datos.indexOf(',', index4 + 1);
    
    String temperatura = datos.substring(0, index1);
    String humedad = datos.substring(index1 + 1, index2);
    String humo = datos.substring(index2 + 1, index3);
    String movimiento = datos.substring(index3 + 1, index4);
    String bomba = datos.substring(index4 + 1, index5);
    String ventilador = datos.substring(index5 + 1);
    
    // Preparar datos para envío
    String postData = "temperatura=" + temperatura +
                     "&humedad=" + humedad +
                     "&humo=" + humo +
                     "&movimiento=" + movimiento +
                     "&bomba=" + bomba +
                     "&ventilador=" + ventilador;
    
    http.begin(client, String(serverUrl) + "/sensores/ambiente");
    http.addHeader("Content-Type", "application/x-www-form-urlencoded");
    
    int httpCode = http.POST(postData);
    
    if (httpCode > 0) {
      String response = http.getString();
      Serial.println("Respuesta del servidor: " + response);
    } else {
      Serial.println("Error en la petición HTTP");
    }
    
    http.end();
  }
}

void enviarDatoRFID(String tarjeta) {
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    WiFiClient client;
    
    String postData = "tarjeta=" + tarjeta;
    
    http.begin(client, String(serverUrl) + "/acceso");
    http.addHeader("Content-Type", "application/x-www-form-urlencoded");
    
    int httpCode = http.POST(postData);
    
    if (httpCode > 0) {
      String response = http.getString();
      Serial.println("Respuesta del servidor: " + response);
    } else {
      Serial.println("Error en la petición HTTP");
    }
    
    http.end();
  }
}