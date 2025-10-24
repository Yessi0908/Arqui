# 🌿 Invernadero Automatizado IoT con Control de Acceso y Seguridad  
### 🧠 Proyecto completo con Arduino, Flask, MySQL y Dashboard Web

## 🏗️ Descripción general

Este proyecto implementa un **invernadero automatizado y seguro**, con monitoreo ambiental, detección de movimiento, detección de humo y control de acceso RFID.  
Toda la información es enviada desde **Arduino/ESP32** hacia una **API Flask** y almacenada en una **base de datos MySQL** dentro de un contenedor **Docker**.  

Los datos se muestran en una **interfaz web moderna** tipo dashboard, con íconos, tarjetas de estado y alertas visuales.

## 🚀 Funcionalidades principales

### 🌡️ Módulo Ambiental
- Monitoreo en tiempo real de **temperatura** y **humedad**.
- Activación automática de **bombas de agua** si los valores están fuera de rango.
- Alertas visuales cuando la temperatura o humedad alcanzan niveles críticos.

### 🚨 Módulo de Seguridad
- **Detector de movimiento (PIR)**: 
  - Registra actividad dentro del invernadero con timestamp
  - Almacena registro detallado de cada activación
  - Notifica en tiempo real con alerta visual
- **Sensor de humo (MQ-2)**: 
  - Activa alertas sonoras y visuales inmediatas
  - Registra el evento en base de datos con nivel de concentración
  - Envía notificación de alerta en tiempo real
  - Mantiene historial completo de activaciones
- Alertas visuales y sonoras (en el dashboard) cuando se detectan condiciones peligrosas
- Sistema de registro histórico detallado para todos los eventos

### 🪪 Módulo de Acceso RFID
- Registro de **entrada de personas mediante tarjeta RFID**.
- Guarda la **hora exacta de acceso**, el **nombre del usuario**, y el **estado del sistema** (bombas, temperatura, humedad) al momento del ingreso.
- Muestra accesos no autorizados con alerta roja.

### 🖥️ Interfaz Web Moderna
- Dashboard con **tarjetas de información** y **gráficos dinámicos**.
- **Filtros por fecha, tipo de evento o nivel de alerta.**
- **Exportación de registros en PDF.**
- Íconos para representar cada módulo (🌡️ ambiente, 🚨 seguridad, 🪪 acceso).
- Alertas visuales en tiempo real (verde = normal, amarillo = advertencia, rojo = crítico).

## 🔌 Conexiones Arduino

### 🏷️ RC522 (RFID) + Buzzer
| RC522 Pin | Arduino UNO | Descripción |
|-----------|-------------|-------------|
| 3.3V | 3.3V | Alimentación (¡NO usar 5V!) |
| GND | GND | Tierra común |
| SDA (SS) | D10 | Chip select |
| SCK | D13 | Clock |
| MOSI | D11 | Data out |
| MISO | D12 | Data in |
| RST | D9 | Reset |
| Buzzer (+) | D8 | Pin positivo buzzer |
| Buzzer (–) | GND | Pin negativo buzzer |

### 💨 MQ-2 (Sensor de humo)
| MQ-2 Pin | Arduino UNO | Descripción |
|----------|-------------|-------------|
| VCC | 5V | Alimentación |
| GND | GND | Tierra común |
| A0 | A0 | Lectura analógica |
| Buzzer (+) | D8 | Alarma sonora |
| Buzzer (–) | GND | Tierra común |

### 👥 PIR (Sensor de movimiento)
| PIR Pin | Arduino UNO | Descripción |
|---------|-------------|-------------|
| VCC | 5V | Alimentación |
| OUT | D7 | Señal digital (HIGH = movimiento) |
| GND | GND | Tierra común |

### 💧 Sistema de Riego
| Componente | Arduino UNO | Descripción |
|------------|-------------|-------------|
| Sensor humedad | A1 | Señal analógica (0-1023) |
| Sensor nivel | D6 | LOW = hay agua, HIGH = vacío |
| Relé (IN) | D5 | Control bomba |
| Relé VCC | 5V | Alimentación relé |
| Relé GND | GND | Tierra relé |

### 🌡️ DHT22 y Control Ambiental
| Componente | Arduino UNO | Descripción |
|------------|-------------|-------------|
| DHT22 VCC | 5V | Alimentación sensor |
| DHT22 DATA | A2 | Datos temperatura/humedad |
| DHT22 GND | GND | Tierra sensor |

### 🌪️ Ventilador
| Componente | Arduino UNO | Descripción |
|------------|-------------|-------------|
| Relé IN | D3 | Control ventilador |
| Relé VCC | 5V | Alimentación relé |
| Relé GND | GND | Tierra relé |
| Ventilador (+) | 5V fuente | Positivo ventilador |
| Ventilador (-) | NO relé | Negativo ventilador |
| COM relé | GND común | Tierra común |

### 💡 Tira LED
| Componente | Arduino UNO | Descripción |
|------------|-------------|-------------|
| Relé IN | D4 | Control LED |
| Relé VCC | 5V | Alimentación relé |
| Relé GND | GND | Tierra relé |
| LED (+) | 5V fuente | Positivo tira LED |
| LED (-) | NO relé | Negativo tira LED |
| COM relé | GND común | Tierra común |

### 📟 LCD I2C
| LCD Pin | Arduino UNO | Descripción |
|---------|-------------|-------------|
| VCC | 5V | Alimentación |
| GND | GND | Tierra |
| SDA | A4 | Datos I2C |
| SCL | A5 | Clock I2C |

## ⚙️ Tecnologías utilizadas

| Componente | Tecnología |
|-------------|-------------|
| Lenguaje backend | 🐍 Python 3 + Flask |
| Base de datos | 🐬 MySQL (contenedor Docker) |
| Frontend | 🌐 HTML5, CSS3, JavaScript (Bootstrap o Tailwind opcional) |
| Comunicación IoT | WiFi (ESP32) o Serial (Arduino UNO) |
| Contenedores | 🐳 Docker + Docker Compose |
| PDF reports | 📄 ReportLab |
| Sensores | DHT11/DHT22, MQ-2, PIR, RFID |
| Hardware | Arduino UNO o ESP32 |

## 🗃️ Estructura de la base de datos

```sql
CREATE TABLE registros_ambiente (
  id INT AUTO_INCREMENT PRIMARY KEY,
  fecha DATETIME DEFAULT CURRENT_TIMESTAMP,
  temperatura FLOAT,
  humedad FLOAT,
  estado_bomba VARCHAR(15),
  alerta VARCHAR(50)
);

CREATE TABLE registros_seguridad (
  id INT AUTO_INCREMENT PRIMARY KEY,
  fecha DATETIME DEFAULT CURRENT_TIMESTAMP,
  tipo_sensor VARCHAR(20),
  valor_sensor FLOAT,
  descripcion TEXT,
  nivel_alerta VARCHAR(10)
);

CREATE TABLE log_sensores (
  id INT AUTO_INCREMENT PRIMARY KEY,
  fecha DATETIME DEFAULT CURRENT_TIMESTAMP,
  tipo_sensor VARCHAR(20),
  valor FLOAT,
  estado VARCHAR(20),
  duracion_activacion INT
);

CREATE TABLE registros_acceso (
  id INT AUTO_INCREMENT PRIMARY KEY,
  fecha DATETIME DEFAULT CURRENT_TIMESTAMP,
  id_tarjeta VARCHAR(50),
  persona VARCHAR(100),
  estado_bomba VARCHAR(15),
  temperatura FLOAT,
  humedad FLOAT,
  acceso_autorizado BOOLEAN,
  observacion TEXT
);
```

## 🐳 Configuración de Docker

Archivo `docker-compose.yml`:

```yaml
version: '3.8'
services:
  db:
    image: mysql:8.0
    container_name: invernadero_db
    environment:
      MYSQL_ROOT_PASSWORD: root
      MYSQL_DATABASE: invernadero
    ports:
      - "3306:3306"
    volumes:
      - db_data:/var/lib/mysql

  backend:
    build: ./backend
    container_name: invernadero_backend
    ports:
      - "8000:8000"  # Cambiado a puerto 8000
    depends_on:
      - db
    environment:
      - DB_HOST=db
      - DB_USER=root
      - DB_PASSWORD=root
      - DB_NAME=invernadero

volumes:
  db_data:
```

## 🖼️ Interfaz Web (HTML/CSS/JS)

```html
<!DOCTYPE html>
<html lang="es">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>🌿 Invernadero Automatizado</title>
  <link rel="stylesheet" href="https://cdn.jsdelivr.net/npm/bootstrap@5.3.0/dist/css/bootstrap.min.css">
  <script src="https://cdn.jsdelivr.net/npm/chart.js"></script>
  <style>
    body { background-color: #d7f0d1; font-family: 'Poppins', sans-serif; }
    .card { border-radius: 20px; box-shadow: 0 4px 10px rgba(0,0,0,0.1); }
    .icon { font-size: 2rem; margin-right: 10px; }
    .alerta { font-weight: bold; }
  </style>
</head>
<body class="p-4">
  <div class="container">
    <h1 class="text-center mb-4">🌿 Panel de Control del Invernadero</h1>

    <div class="row g-4">
      <div class="col-md-4">
        <div class="card p-3 bg-light">
          <h5><span class="icon">🌡️</span>Ambiente</h5>
          <p>Temperatura: <strong id="temp">28°C</strong></p>
          <p>Humedad: <strong id="hum">52%</strong></p>
          <p>Estado bomba: <span class="alerta text-success">Apagada</span></p>
        </div>
      </div>

      <div class="col-md-4">
        <div class="card p-3 bg-light">
          <h5><span class="icon">🚨</span>Seguridad</h5>
          <p>Movimiento: <span id="mov">No detectado</span></p>
          <p>Humo: <span id="humo" class="text-success">Normal</span></p>
          <p>Alerta: <span id="alerta" class="text-success">🟢 Normal</span></p>
        </div>
      </div>

      <div class="col-md-4">
        <div class="card p-3 bg-light">
          <h5><span class="icon">🪪</span>Control de Acceso</h5>
          <p>Último acceso: <span id="horaAcceso">10:20 AM</span></p>
          <p>Usuario: <strong id="usuario">Juan Pérez</strong></p>
          <p>Acceso: <span class="text-success">Autorizado ✅</span></p>
        </div>
      </div>
    </div>

    <div class="card mt-4 p-4">
      <h5>📈 Registro de Temperatura y Humedad</h5>
      <canvas id="graficoAmbiente" height="100"></canvas>
    </div>

    <div class="card mt-4 p-4">
      <h5>🧾 Historial de eventos</h5>
      <table class="table table-hover">
        <thead class="table-success">
          <tr>
            <th>Fecha/Hora</th>
            <th>Evento</th>
            <th>Descripción</th>
            <th>Nivel</th>
          </tr>
        </thead>
        <tbody id="tablaEventos">
          <tr><td>2025-10-19 10:15</td><td>Movimiento</td><td>Zona norte</td><td>Medio</td></tr>
        </tbody>
      </table>
    </div>
  </div>

  <script>
    const ctx = document.getElementById('graficoAmbiente').getContext('2d');
    new Chart(ctx, {
      type: 'line',
      data: {
        labels: ['10:00','10:05','10:10','10:15','10:20'],
        datasets: [
          { label: 'Temperatura (°C)', data: [28,29,30,31,32], borderColor: 'red' },
          { label: 'Humedad (%)', data: [50,52,53,51,49], borderColor: 'blue' }
        ]
      }
    });
  </script>
</body>
</html>
```

## 📡 Comunicación Arduino–Servidor

### 🔌 Conexión del Arduino al Sistema

1. **Instalar Bibliotecas Necesarias**
   - Abre el Arduino IDE
   - Ve a `Herramientas > Administrar Bibliotecas`
   - Instala las siguientes bibliotecas:
     - `WiFiNINA` (para Arduino WiFi) o `ESP8266WiFi` (para ESP8266)
     - `ArduinoJson`
     - `DHT sensor library`
     - `MFRC522` (para RFID)
     - `LiquidCrystal_I2C`

2. **Configurar el WiFi**
   ```cpp
   #include <WiFiNINA.h>  // o #include <ESP8266WiFi.h>
   
   const char* ssid = "TU_WIFI";
   const char* password = "TU_PASSWORD";
   const char* serverUrl = "http://TU_IP:80/api";  // IP donde corre tu servidor
   ```

3. **Código para Enviar Datos**
   ```cpp
   #include <ArduinoJson.h>
   #include <HTTPClient.h>

   void enviarDatos(float temp, float hum, String estadoBomba) {
     if (WiFi.status() == WL_CONNECTED) {
       HTTPClient http;
       
       // Crear JSON con los datos
       StaticJsonDocument<200> doc;
       doc["temperatura"] = temp;
       doc["humedad"] = hum;
       doc["estado_bomba"] = estadoBomba;
       
       String jsonString;
       serializeJson(doc, jsonString);
       
       // Enviar al servidor
       http.begin(String(serverUrl) + "/sensores/ambiente");
       http.addHeader("Content-Type", "application/json");
       int httpCode = http.POST(jsonString);
       
       if (httpCode > 0) {
         String response = http.getString();
         Serial.println("Respuesta: " + response);
       }
       http.end();
     }
   }
   ```

4. **Verificar Conexión**
   - Abre el Monitor Serial del Arduino IDE (115200 baud)
   - Deberías ver mensajes de:
     - Conexión WiFi exitosa
     - IP asignada al Arduino
     - Confirmación de datos enviados

5. **Rutas API Disponibles**
   - `/api/sensores/ambiente` (POST) - Enviar datos de temperatura y humedad
   - `/api/alertas` (POST) - Enviar alertas de seguridad
   - `/api/acceso` (POST) - Registrar accesos RFID

6. **Formato de Datos JSON**
   ```json
   // Datos ambientales
   {
     "temperatura": 25.4,
     "humedad": 65.2,
     "estado_bomba": "OFF"
   }

   // Alertas de seguridad
   {
     "tipo_sensor": "humo",
     "valor": 450,
     "nivel_alerta": "advertencia"
   }

   // Registro de acceso
   {
     "id_tarjeta": "AB12CD34",
     "persona": "Juan Pérez",
     "acceso_autorizado": true
   }
   ```

7. **Solución de Problemas**
   - Verifica que el Arduino tenga señal WiFi estable
   - Confirma que la IP y puerto del servidor sean correctos
   - Revisa los logs del servidor para ver si recibe las peticiones
   - Usa el Monitor Serial para debug

## ⚠️ Alertas dinámicas

| Tipo | Condición | Icono | Acción |
|------|------------|-------|--------|
| 🔥 Temperatura crítica | > 35°C | 🔴 | Mostrar alerta roja |
| 💨 Humo detectado | MQ-2 > umbral | 🔴 | Aviso de humo en pantalla |
| 🚶 Movimiento | PIR HIGH | 🟡 | Notificación visual |
| 🪪 Acceso denegado | RFID inválido | 🔴 | Mensaje de “Acceso restringido” |

## 🧾 Exportar reportes
- Filtros por fecha o tipo de evento.  
- Genera PDF con resumen de temperatura, humedad y alertas del día.

## 📋 Ejecución del sistema

```bash
git clone https://github.com/tuusuario/invernadero-automatizado.git
cd invernadero-automatizado
docker-compose up --build
```

Acceder desde el navegador: `http://localhost:8000`  # Puerto actualizado
