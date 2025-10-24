from flask import Flask, request, jsonify, send_file, abort, Response
from flask_cors import CORS
from flask_sqlalchemy import SQLAlchemy
from datetime import datetime
import pandas as pd
import os
from sqlalchemy.exc import SQLAlchemyError
import time
import json

app = Flask(__name__)
CORS(app)

# Configuración de la base de datos con reintentos
def get_database_url():
    host = os.getenv('DB_HOST', 'arquitectura_db')
    user = os.getenv('DB_USER', 'root')
    password = os.getenv('DB_PASSWORD', 'root')
    database = os.getenv('DB_NAME', 'invernadero')
    return f'mysql://{user}:{password}@{host}/{database}'

app.config['SQLALCHEMY_DATABASE_URI'] = get_database_url()
app.config['SQLALCHEMY_TRACK_MODIFICATIONS'] = False
app.config['SQLALCHEMY_ENGINE_OPTIONS'] = {
    'pool_size': 10,
    'pool_recycle': 3600,
    'pool_pre_ping': True
}

db = SQLAlchemy(app)

# Función para reintentar la conexión a la base de datos
def wait_for_db(retries=5, delay=2):
    for attempt in range(retries):
        try:
            db.session.execute('SELECT 1')
            return True
        except SQLAlchemyError as e:
            if attempt == retries - 1:
                raise e
            time.sleep(delay)
    return False

# Modelos
class RegistroAmbiente(db.Model):
    __tablename__ = 'registros_ambiente'
    id = db.Column(db.Integer, primary_key=True)
    fecha = db.Column(db.DateTime, default=datetime.utcnow)
    temperatura = db.Column(db.Float)
    humedad = db.Column(db.Float)
    estado_bomba = db.Column(db.String(15))
    alerta = db.Column(db.String(50))

class RegistroSeguridad(db.Model):
    __tablename__ = 'registros_seguridad'
    id = db.Column(db.Integer, primary_key=True)
    fecha = db.Column(db.DateTime, default=datetime.utcnow)
    tipo_sensor = db.Column(db.String(20))
    valor_sensor = db.Column(db.Float)
    descripcion = db.Column(db.Text)
    nivel_alerta = db.Column(db.String(10))

class RegistroAcceso(db.Model):
    __tablename__ = 'registros_acceso'
    id = db.Column(db.Integer, primary_key=True)
    fecha = db.Column(db.DateTime, default=datetime.utcnow)
    id_tarjeta = db.Column(db.String(50))
    persona = db.Column(db.String(100))
    estado_bomba = db.Column(db.String(15))
    temperatura = db.Column(db.Float)
    humedad = db.Column(db.Float)
    acceso_autorizado = db.Column(db.Boolean)
    observacion = db.Column(db.Text)

class LogSensores(db.Model):
    __tablename__ = 'log_sensores'
    id = db.Column(db.Integer, primary_key=True)
    fecha = db.Column(db.DateTime, default=datetime.utcnow)
    tipo_sensor = db.Column(db.String(20))
    valor = db.Column(db.Float)
    estado = db.Column(db.String(20))
    duracion_activacion = db.Column(db.Integer)

# Rutas API
@app.route('/api/sensores/ambiente', methods=['GET', 'POST'])
def sensores_ambiente():
    if request.method == 'POST':
        try:
            data = request.get_json(silent=True) or request.form
            # Comprobar campos
            if not data:
                return jsonify({'error': 'Sin cuerpo en la petición'}), 400

            # los nombres esperados (coincidir con lo que envía el ESP)
            # temperatura, humedad, humo, movimiento, bomba, ventilador
            try:
                temperatura = float(data.get('temperatura', 0))
                humedad = float(data.get('humedad', 0))
                humo = float(data.get('humo', 0))
                movimiento = int(data.get('movimiento', 0))
                bomba = str(data.get('bomba', '0'))
                ventilador = str(data.get('ventilador', '0'))
            except (ValueError, TypeError):
                return jsonify({'error': 'Valores inválidos'}), 400

            registro = RegistroAmbiente(
                temperatura=temperatura,
                humedad=humedad,
                estado_bomba=('ON' if bomba in ['1', 'True', 'ON', 'on'] else 'OFF'),
                alerta='normal'
            )
            # set alerta según reglas
            if temperatura > 35:
                registro.alerta = 'temperatura_alta'
            elif humedad < 30:
                registro.alerta = 'humedad_baja'

            db.session.add(registro)
            db.session.commit()
            # También crear un log de seguridad si hubo humo o movimiento (opcional)
            return jsonify({'status': 'success'}), 201
        except SQLAlchemyError as e:
            db.session.rollback()
            app.logger.error(f"Error de base de datos: {str(e)}")
            return jsonify({'error': 'Error interno del servidor'}), 500
        except Exception as e:
            app.logger.error(f"Error inesperado: {str(e)}")
            return jsonify({'error': 'Error interno del servidor'}), 500
    else:
        # GET: devolver la última entrada
        ultimo = RegistroAmbiente.query.order_by(RegistroAmbiente.fecha.desc()).first()
        if not ultimo:
            return jsonify({'temperatura': None, 'humedad': None, 'estado_bomba': None, 'alerta': None}), 200
        return jsonify({
            'fecha': ultimo.fecha.strftime('%Y-%m-%d %H:%M:%S'),
            'temperatura': ultimo.temperatura,
            'humedad': ultimo.humedad,
            'estado_bomba': ultimo.estado_bomba,
            'alerta': ultimo.alerta
        })

@app.route('/api/alertas', methods=['POST'])
def registrar_alerta():
    try:
        data = request.form
        if not all(k in data for k in ['tipo', 'valor']):
            return jsonify({'error': 'Faltan datos requeridos'}), 400
            
        tipo = data['tipo']
        try:
            valor = float(data['valor'])
        except ValueError:
            return jsonify({'error': 'Valor del sensor inválido'}), 400
    
        if tipo == 'humo':
            nivel = 'critico' if valor > 700 else 'advertencia'
            desc = f'Detección de humo: {valor}'
        elif tipo == 'movimiento':
            nivel = 'advertencia'
            desc = 'Movimiento detectado'
        else:
            nivel = 'normal'
            desc = 'Evento registrado'
        
        registro = RegistroSeguridad(
            tipo_sensor=tipo,
            valor_sensor=valor,
            descripcion=desc,
            nivel_alerta=nivel
        )
        
        log = LogSensores(
            tipo_sensor=tipo,
            valor=valor,
            estado='activado'
        )
        
        db.session.add(registro)
        db.session.add(log)
        db.session.commit()
        
        return jsonify({
            'status': 'success',
            'nivel': nivel,
            'descripcion': desc
        })
    except SQLAlchemyError as e:
        db.session.rollback()
        app.logger.error(f"Error de base de datos: {str(e)}")
        return jsonify({'error': 'Error interno del servidor'}), 500
    except Exception as e:
        app.logger.error(f"Error inesperado: {str(e)}")
        return jsonify({'error': 'Error interno del servidor'}), 500

@app.route('/api/acceso', methods=['POST'])
def registrar_acceso():
    data = request.form
    tarjeta = data['tarjeta']
    
    # Lista de tarjetas autorizadas (en producción debería estar en la base de datos)
    tarjetas_autorizadas = {
        'a1b2c3d4': 'Juan Pérez',
        'e5f6g7h8': 'María García'
    }
    
    autorizado = tarjeta in tarjetas_autorizadas
    
    registro = RegistroAcceso(
        id_tarjeta=tarjeta,
        persona=tarjetas_autorizadas.get(tarjeta, 'Desconocido'),
        acceso_autorizado=autorizado,
        observacion='Acceso normal' if autorizado else 'Acceso denegado'
    )
    
    db.session.add(registro)
    db.session.commit()
    
    return jsonify({
        'status': 'success',
        'autorizado': autorizado
    })

@app.route('/api/datos', methods=['GET'])
def obtener_datos():
    fecha_inicio = request.args.get('fechaInicio')
    fecha_fin = request.args.get('fechaFin')
    tipo_sensor = request.args.get('tipoSensor')
    nivel_alerta = request.args.get('nivelAlerta')
    
    # Construir query base
    query = db.session.query(RegistroSeguridad)
    
    # Aplicar filtros
    if fecha_inicio:
        query = query.filter(RegistroSeguridad.fecha >= fecha_inicio)
    if fecha_fin:
        query = query.filter(RegistroSeguridad.fecha <= fecha_fin)
    if tipo_sensor:
        query = query.filter(RegistroSeguridad.tipo_sensor == tipo_sensor)
    if nivel_alerta:
        query = query.filter(RegistroSeguridad.nivel_alerta == nivel_alerta)
    
    registros = query.all()
    
    return jsonify([{
        'fecha': r.fecha.strftime('%Y-%m-%d %H:%M:%S'),
        'tipo': r.tipo_sensor,
        'valor': r.valor_sensor,
        'descripcion': r.descripcion,
        'nivel': r.nivel_alerta
    } for r in registros])

@app.route('/api/exportar')
def exportar_datos():
    # Obtener datos filtrados
    fecha_inicio = request.args.get('fechaInicio')
    fecha_fin = request.args.get('fechaFin')
    tipo_sensor = request.args.get('tipoSensor')
    nivel_alerta = request.args.get('nivelAlert')

