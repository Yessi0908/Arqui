# 🚀 Guía de Instalación y Ejecución

## 📋 Prerequisitos

1. **Software necesario:**
   - Docker Desktop ([Descargar aquí](https://www.docker.com/products/docker-desktop))
   - Arduino IDE ([Descargar aquí](https://www.arduino.cc/en/software))
   - Git ([Descargar aquí](https://git-scm.com/downloads))

2. **Bibliotecas Arduino requeridas:**
   ```
   Herramientas -> Administrar Bibliotecas en Arduino IDE:
   - MFRC522 (para RFID)
   - DHT sensor library (para DHT22)
   - LiquidCrystal I2C
   ```

## 🔧 Configuración Inicial

1. **Clonar el repositorio:**
   ```powershell
   git clone <tu-repositorio>
   cd Pagina-Web_Invernadero
   ```

2. **Configurar Arduino:**
   - Abrir `arduino/invernadero.ino` en Arduino IDE
   - Verificar puerto COM del Arduino en Herramientas -> Puerto
   - Seleccionar "Arduino UNO" en Herramientas -> Placa
   - Instalar las bibliotecas mencionadas en prerequisitos
   - Modificar la IP del servidor en el código (línea donde dice `192.168.1.100`)
   - Subir el código al Arduino

3. **Verificar conexiones:**
   ```
   ✅ RC522 conectado a 3.3V (¡NO 5V!)
   ✅ Todos los GND conectados
   ✅ Sensores en pines correctos
   ✅ LCD I2C en A4 y A5
   ```

## 🌐 Iniciar el Sistema

1. **Iniciar Docker Desktop**
   - Abrir Docker Desktop
   - Esperar a que el ícono muestre "Docker Desktop running"

2. **Construir y ejecutar contenedores:**
   ```powershell
   cd Pagina-Web_Invernadero
   docker-compose up --build
   ```

3. **Verificar servicios:**
   - Base de datos: `localhost:3306`
   - Backend API: `http://localhost:8000`
   - Frontend: `http://localhost`

## 🌍 Exponer la app a Internet (ngrok)

Si quieres abrir la página desde cualquier dispositivo fuera de tu red local (temporalmente) puedes usar **ngrok**. ngrok crea una URL pública segura (https) que redirige a tu servidor local.

Pasos rápidos:
1. Descarga ngrok desde https://ngrok.com/download y descomprime en una carpeta.
2. (Opcional) Regístrate y copia tu auth token desde el dashboard de ngrok.
3. Autenticar ngrok (solo la primera vez):
```powershell
.\ngrok.exe authtoken <TU_AUTHTOKEN>
```
4. Abrir túnel al frontend (puerto 80):
```powershell
.\ngrok.exe http 80
```
O al backend API (puerto 8000):
```powershell
.\ngrok.exe http 8000
```
5. ngrok mostrará una URL pública (ej. `https://abcd1234.ngrok.io`). Abre esa URL desde cualquier dispositivo.

Seguridad y recomendaciones:
- Para añadir autenticación básica en el túnel (restringir acceso) usa:
```powershell
.\ngrok.exe http --auth="usuario:contraseña" 80
```
- No dejes el túnel abierto innecesariamente. ngrok es ideal para pruebas y demos; para producción configura un dominio con HTTPS y autenticación adecuada.

## 🖥️ Acceder a la Interfaz Web

1. Abrir el navegador web
2. Ir a `http://localhost`
3. Deberías ver el dashboard con:
   - Panel de ambiente (temperatura/humedad)
   - Panel de seguridad (movimiento/humo)
   - Panel de acceso RFID
   - Gráficos en tiempo real
   - Tabla de registros

## 🔍 Usar los Filtros

1. En la sección de filtros puedes:
   - Seleccionar rango de fechas
   - Filtrar por tipo de sensor
   - Filtrar por nivel de alerta

2. Para exportar datos:
   - Aplicar los filtros deseados
   - Hacer clic en "Exportar Datos"
   - Se descargará un archivo CSV

## ❌ Solución de Problemas

Si encuentras errores:

1. **Error de conexión a la base de datos:**
   ```powershell
   docker-compose down
   docker volume rm pagina-web_invernadero_db_data
   docker-compose up --build
   ```

2. **Error en el Arduino:**
   - Verificar que el puerto COM sea el correcto
   - Comprobar que todas las bibliotecas estén instaladas
   - Verificar el voltaje del RC522 (debe ser 3.3V)

3. **No se ven los datos en tiempo real:**
   - Verificar que la IP en el código Arduino coincida con tu red
   - Comprobar que todos los contenedores estén corriendo:
     ```powershell
     docker ps
     ```

4. **Errores en el frontend:**
   - Limpiar caché del navegador
   - Verificar la consola del navegador (F12)
   - Comprobar que el backend esté respondiendo

## 📱 Probar el Sistema

1. **Probar sensores:**
   - Acercar una tarjeta RFID
   - Activar el sensor de movimiento
   - Verificar temperatura y humedad

2. **Verificar alertas:**
   - Las alertas aparecerán en tiempo real
   - El buzzer sonará según la configuración
   - Los eventos se registrarán en la base de datos

3. **Comprobar automatización:**
   - La bomba se activará con baja humedad
   - El ventilador con alta temperatura
   - Las luces según programación