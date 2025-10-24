#include <SPI.h>
#include <MFRC522.h>
#include <DHT.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <SoftwareSerial.h>

// Definición de pines
#define SS_PIN 10
#define RST_PIN 9
#define BUZZER_PIN 8
#define MQ2_PIN A0
#define PIR_PIN 7
#define HUMIDITY_SENSOR_PIN A1
#define WATER_LEVEL_PIN 6
#define PUMP_RELAY_PIN 5
#define FAN_RELAY_PIN 3
#define LED_RELAY_PIN 4
#define DHT_PIN A2
#define DHT_TYPE DHT22

// Pines para comunicación con ESP8266
#define ESP_RX 2  // Conectar al TX del ESP8266
#define ESP_TX 3  // Conectar al RX del ESP8266

// Configuración de objetos
MFRC522 rfid(SS_PIN, RST_PIN);
DHT dht(DHT_PIN, DHT_TYPE);
LiquidCrystal_I2C lcd(0x27, 16, 2);
SoftwareSerial espSerial(ESP_RX, ESP_TX);

// Variables globales
float temperatura = 0;
float humedad = 0;
float humo = 0;
bool movimiento = false;
bool bombaActiva = false;
bool ventiladorActivo = false;
bool luces = false;
unsigned long ultimoEnvio = 0;
const unsigned long INTERVALO_ENVIO = 2000; // 2 segundos entre envíos

void setup() {
  // Inicialización de comunicación serial
  Serial.begin(9600);      // Debug
  espSerial.begin(9600);   // Comunicación con ESP8266
  
  // Inicialización de pines
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(PIR_PIN, INPUT);
  pinMode(WATER_LEVEL_PIN, INPUT);
  pinMode(PUMP_RELAY_PIN, OUTPUT);
  pinMode(FAN_RELAY_PIN, OUTPUT);
  pinMode(LED_RELAY_PIN, OUTPUT);
  
  // Inicialización de módulos
  SPI.begin();
  rfid.PCD_Init();
  dht.begin();
  lcd.init();
  lcd.backlight();
  
  // Mensaje inicial en LCD
  lcd.clear();
  lcd.setCursor(0,0);
  lcd.print("Invernadero IoT");
  lcd.setCursor(0,1);
  lcd.print("Iniciando...");
  
  // Apagar todos los relés al inicio
  digitalWrite(PUMP_RELAY_PIN, HIGH);
  digitalWrite(FAN_RELAY_PIN, HIGH);
  digitalWrite(LED_RELAY_PIN, HIGH);
}

void loop() {
  // 1. Lectura de sensores
  leerSensores();
  
  // 2. Control automático
  controlarActuadores();
  
  // 3. Actualizar LCD
  actualizarLCD();
  
  // 4. Verificar RFID
  verificarRFID();
  
  // 5. Enviar datos al ESP8266
  enviarDatosESP();
}

void leerSensores() {
  // Lectura DHT22
  temperatura = dht.readTemperature();
  humedad = dht.readHumidity();
  
  // Lectura MQ2
  humo = analogRead(MQ2_PIN);
  
  // Lectura PIR
  movimiento = digitalRead(PIR_PIN);
  
  // Si hay error en DHT
  if (isnan(temperatura) || isnan(humedad)) {
    temperatura = 0;
    humedad = 0;
  }
}

void controlarActuadores() {
  // Control de bomba basado en humedad del suelo
  int humedadSuelo = analogRead(HUMIDITY_SENSOR_PIN);
  if (humedadSuelo > 800) {
    digitalWrite(PUMP_RELAY_PIN, LOW);
    bombaActiva = true;
  } else if (humedadSuelo < 400) {
    digitalWrite(PUMP_RELAY_PIN, HIGH);
    bombaActiva = false;
  }
  
  // Control de ventilador basado en temperatura
  if (temperatura > 30) {
    digitalWrite(FAN_RELAY_PIN, LOW);
    ventiladorActivo = true;
  } else if (temperatura < 25) {
    digitalWrite(FAN_RELAY_PIN, HIGH);
    ventiladorActivo = false;
  }
}

void actualizarLCD() {
  lcd.clear();
  lcd.setCursor(0,0);
  lcd.print("T:");
  lcd.print(temperatura, 1);
  lcd.print("C H:");
  lcd.print(humedad, 1);
  lcd.print("%");
  
  lcd.setCursor(0,1);
  if (bombaActiva)
    lcd.print("Bomba:ON ");
  else
    lcd.print("Bomba:OFF");
}

void verificarRFID() {
  if (!rfid.PICC_IsNewCardPresent() || !rfid.PICC_ReadCardSerial())
    return;

  String tarjeta = "";
  for (byte i = 0; i < rfid.uid.size; i++) {
    tarjeta += String(rfid.uid.uidByte[i], HEX);
  }
  
  // Enviar ID de tarjeta al ESP8266
  espSerial.print("RFID:");
  espSerial.println(tarjeta);
  
  rfid.PICC_HaltA();
  rfid.PCD_StopCrypto1();
}

void enviarDatosESP() {
  // Enviar datos cada INTERVALO_ENVIO milisegundos
  if (millis() - ultimoEnvio >= INTERVALO_ENVIO) {
    // Formato: "DATA:temperatura,humedad,humo,movimiento,bomba,ventilador"
    espSerial.print("DATA:");
    espSerial.print(temperatura);
    espSerial.print(",");
    espSerial.print(humedad);
    espSerial.print(",");
    espSerial.print(humo);
    espSerial.print(",");
    espSerial.print(movimiento ? "1" : "0");
    espSerial.print(",");
    espSerial.print(bombaActiva ? "1" : "0");
    espSerial.print(",");
    espSerial.println(ventiladorActivo ? "1" : "0");
    
    ultimoEnvio = millis();
  }
}