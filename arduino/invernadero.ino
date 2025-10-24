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

// Configuración de objetos
MFRC522 rfid(SS_PIN, RST_PIN);
DHT dht(DHT_PIN, DHT_TYPE);
LiquidCrystal_I2C lcd(0x27, 16, 2);  // Dirección I2C 0x27, 16 columnas y 2 filas
SoftwareSerial esp8266(2, 3); // RX, TX para ESP8266

// Variables globales
float temperatura = 0;
float humedad = 0;
float humo = 0;
bool movimiento = false;
bool bombaActiva = false;
bool ventiladorActivo = false;
bool luces = false;

void setup() {
  // Inicialización de comunicación serial
  Serial.begin(9600);
  esp8266.begin(9600);
  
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
  // 1. Lectura de sensores ambientales
  leerDHT();
  leerMQ2();
  leerPIR();
  leerNivelAgua();
  
  // 2. Control automático
  controlarBomba();
  controlarVentilador();
  controlarLuces();
  
  // 3. Control de acceso RFID
  verificarRFID();
  
  // 4. Actualización de LCD
  actualizarLCD();
  
  // 5. Envío de datos al servidor
  enviarDatosServidor();
  
  delay(1000); // Esperar 1 segundo entre lecturas
}

void leerDHT() {
  temperatura = dht.readTemperature();
  humedad = dht.readHumidity();
  
  if (isnan(temperatura) || isnan(humedad)) {
    Serial.println("Error leyendo DHT22");
    return;
  }
}

void leerMQ2() {
  humo = analogRead(MQ2_PIN);
  if (humo > 500) { // Umbral de detección de humo
    alertaHumo();
  }
}

void leerPIR() {
  movimiento = digitalRead(PIR_PIN);
  if (movimiento) {
    registrarMovimiento();
  }
}

void leerNivelAgua() {
  bool hayAgua = !digitalRead(WATER_LEVEL_PIN); // LOW = hay agua
  if (!hayAgua) {
    alertaNivelAgua();
  }
}

void controlarBomba() {
  int humedadSuelo = analogRead(HUMIDITY_SENSOR_PIN);
  if (humedadSuelo > 800) { // Suelo seco
    digitalWrite(PUMP_RELAY_PIN, LOW); // Activar bomba
    bombaActiva = true;
  } else if (humedadSuelo < 400) { // Suelo húmedo
    digitalWrite(PUMP_RELAY_PIN, HIGH); // Desactivar bomba
    bombaActiva = false;
  }
}

void controlarVentilador() {
  if (temperatura > 30) {
    digitalWrite(FAN_RELAY_PIN, LOW); // Activar ventilador
    ventiladorActivo = true;
  } else if (temperatura < 25) {
    digitalWrite(FAN_RELAY_PIN, HIGH); // Desactivar ventilador
    ventiladorActivo = false;
  }
}

void controlarLuces() {
  // Control de luces basado en hora del día (requiere RTC)
  // Por ahora solo manual mediante servidor
}

void verificarRFID() {
  if (!rfid.PICC_IsNewCardPresent() || !rfid.PICC_ReadCardSerial())
    return;

  String tarjeta = "";
  for (byte i = 0; i < rfid.uid.size; i++) {
    tarjeta += String(rfid.uid.uidByte[i], HEX);
  }
  
  enviarRFID(tarjeta);
  rfid.PICC_HaltA();
  rfid.PCD_StopCrypto1();
}

void alertaHumo() {
  digitalWrite(BUZZER_PIN, HIGH);
  delay(1000);
  digitalWrite(BUZZER_PIN, LOW);
  // Enviar alerta al servidor
  String datos = "tipo=humo&valor=" + String(humo);
  enviarAlerta(datos);
}

void registrarMovimiento() {
  // Enviar detección de movimiento al servidor
  String datos = "tipo=movimiento&valor=1";
  enviarAlerta(datos);
}

void alertaNivelAgua() {
  // Enviar alerta de nivel bajo de agua
  String datos = "tipo=agua&valor=0";
  enviarAlerta(datos);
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

void enviarDatosServidor() {
  String datos = "temperatura=" + String(temperatura) +
                 "&humedad=" + String(humedad) +
                 "&humo=" + String(humo) +
                 "&movimiento=" + String(movimiento) +
                 "&bomba=" + String(bombaActiva) +
                 "&ventilador=" + String(ventiladorActivo);
                 
  enviarDatos(datos);
}

void enviarDatos(String datos) {
  esp8266.println("AT+CIPSTART=\"TCP\",\"192.168.1.100\",8000");
  delay(1000);
  
  String cmd = "POST /api/sensores HTTP/1.1\\r\\n";
  cmd += "Host: 192.168.1.100\\r\\n";
  cmd += "Content-Type: application/x-www-form-urlencoded\\r\\n";
  cmd += "Content-Length: " + String(datos.length()) + "\\r\\n";
  cmd += "\\r\\n";
  cmd += datos;
  
  esp8266.println("AT+CIPSEND=" + String(cmd.length()));
  delay(100);
  esp8266.println(cmd);
}

void enviarAlerta(String datos) {
  esp8266.println("AT+CIPSTART=\"TCP\",\"192.168.1.100\",8000");
  delay(1000);
  
  String cmd = "POST /api/alertas HTTP/1.1\\r\\n";
  cmd += "Host: 192.168.1.100\\r\\n";
  cmd += "Content-Type: application/x-www-form-urlencoded\\r\\n";
  cmd += "Content-Length: " + String(datos.length()) + "\\r\\n";
  cmd += "\\r\\n";
  cmd += datos;
  
  esp8266.println("AT+CIPSEND=" + String(cmd.length()));
  delay(100);
  esp8266.println(cmd);
}

void enviarRFID(String tarjeta) {
  esp8266.println("AT+CIPSTART=\"TCP\",\"192.168.1.100\",8000");
  delay(1000);
  
  String datos = "tarjeta=" + tarjeta;
  String cmd = "POST /api/acceso HTTP/1.1\\r\\n";
  cmd += "Host: 192.168.1.100\\r\\n";
  cmd += "Content-Type: application/x-www-form-urlencoded\\r\\n";
  cmd += "Content-Length: " + String(datos.length()) + "\\r\\n";
  cmd += "\\r\\n";
  cmd += datos;
  
  esp8266.println("AT+CIPSEND=" + String(cmd.length()));
  delay(100);
  esp8266.println(cmd);
}