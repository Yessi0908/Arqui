// Configuración
const API_URL = '/api';
const INTERVALO_ACTUALIZACION = 5000; // 5 segundos

// Variables globales
let graficoAmbiental;
const datosAmbientales = {
    labels: [],
    temperaturas: [],
    humedades: []
};

// Inicialización
document.addEventListener('DOMContentLoaded', () => {
    inicializarGrafico();
    actualizarDatos();
    // Actualización periódica
    setInterval(actualizarDatos, INTERVALO_ACTUALIZACION);
    
    // Event listeners para filtros
    document.querySelectorAll('.filtros select, .filtros input').forEach(elemento => {
        elemento.addEventListener('change', cargarRegistros);
    });
});

function inicializarGrafico() {
    const ctx = document.getElementById('graficoAmbiental').getContext('2d');
    graficoAmbiental = new Chart(ctx, {
        type: 'line',
        data: {
            labels: [],
            datasets: [
                {
                    label: 'Temperatura (°C)',
                    borderColor: 'rgb(255, 99, 132)',
                    data: []
                },
                {
                    label: 'Humedad (%)',
                    borderColor: 'rgb(54, 162, 235)',
                    data: []
                }
            ]
        },
        options: {
            responsive: true,
            scales: {
                y: {
                    beginAtZero: true
                }
            }
        }
    });
}

async function actualizarDatos() {
    try {
        // Obtener datos ambientales actuales
        const respAmbiental = await fetch(`${API_URL}/sensores/ambiente`);
        const dataAmbiental = await respAmbiental.json();
        
        actualizarTarjetaAmbiental(dataAmbiental);
        actualizarGraficoAmbiental(dataAmbiental);
        
        // Obtener últimas alertas
        const respAlertas = await fetch(`${API_URL}/alertas`);
        const dataAlertas = await respAlertas.json();
        
        actualizarTarjetaSeguridad(dataAlertas);
        
        // Obtener último acceso
        const respAcceso = await fetch(`${API_URL}/acceso`);
        const dataAcceso = await respAcceso.json();
        
        actualizarTarjetaAcceso(dataAcceso);
        
        // Cargar registros con filtros actuales
        await cargarRegistros();
        
    } catch (error) {
        console.error('Error al actualizar datos:', error);
    }
}

function actualizarTarjetaAmbiental(data) {
    document.getElementById('temperatura').textContent = `${data.temperatura}°C`;
    document.getElementById('humedad').textContent = `${data.humedad}%`;
    
    const estadoBomba = document.getElementById('estadoBomba');
    estadoBomba.textContent = data.estado_bomba ? 'Activada' : 'Apagada';
    estadoBomba.className = `badge ${data.estado_bomba ? 'bg-primary' : 'bg-success'}`;
}

function actualizarGraficoAmbiental(data) {
    const ahora = new Date().toLocaleTimeString();
    
    // Mantener solo los últimos 10 datos
    if (datosAmbientales.labels.length > 10) {
        datosAmbientales.labels.shift();
        datosAmbientales.temperaturas.shift();
        datosAmbientales.humedades.shift();
    }
    
    datosAmbientales.labels.push(ahora);
    datosAmbientales.temperaturas.push(data.temperatura);
    datosAmbientales.humedades.push(data.humedad);
    
    graficoAmbiental.data.labels = datosAmbientales.labels;
    graficoAmbiental.data.datasets[0].data = datosAmbientales.temperaturas;
    graficoAmbiental.data.datasets[1].data = datosAmbientales.humedades;
    graficoAmbiental.update();
}

function actualizarTarjetaSeguridad(data) {
    const movimiento = document.getElementById('movimiento');
    const humo = document.getElementById('humo');
    const alerta = document.getElementById('alerta');
    
    // Actualizar estado de movimiento
    if (data.movimiento) {
        movimiento.textContent = 'Detectado';
        movimiento.className = 'text-warning alerta-activa';
    } else {
        movimiento.textContent = 'No detectado';
        movimiento.className = 'text-success';
    }
    
    // Actualizar nivel de humo
    if (data.humo > 700) {
        humo.textContent = 'PELIGRO';
        humo.className = 'text-danger alerta-activa';
    } else if (data.humo > 500) {
        humo.textContent = 'Advertencia';
        humo.className = 'text-warning';
    } else {
        humo.textContent = 'Normal';
        humo.className = 'text-success';
    }
    
    // Actualizar badge de alerta general
    let nivelAlerta = 'normal';
    if (data.humo > 700 || data.temperatura > 35) {
        nivelAlerta = 'critico';
    } else if (data.humo > 500 || data.movimiento || data.temperatura > 30) {
        nivelAlerta = 'advertencia';
    }
    
    alerta.className = `badge bg-${nivelAlerta === 'critico' ? 'danger' : nivelAlerta === 'advertencia' ? 'warning' : 'success'}`;
    alerta.textContent = nivelAlerta.toUpperCase();
}

function actualizarTarjetaAcceso(data) {
    document.getElementById('ultimoAcceso').textContent = new Date(data.fecha).toLocaleTimeString();
    document.getElementById('usuario').textContent = data.persona;
    
    const estadoAcceso = document.getElementById('estadoAcceso');
    estadoAcceso.textContent = data.acceso_autorizado ? 'Autorizado' : 'Denegado';
    estadoAcceso.className = `badge ${data.acceso_autorizado ? 'bg-success' : 'bg-danger'}`;
}

async function cargarRegistros() {
    const fechaInicio = document.getElementById('fechaInicio').value;
    const fechaFin = document.getElementById('fechaFin').value;
    const tipoSensor = document.getElementById('tipoSensor').value;
    const nivelAlerta = document.getElementById('nivelAlerta').value;
    
    try {
        const url = new URL(`${API_URL}/datos`);
        if (fechaInicio) url.searchParams.append('fechaInicio', fechaInicio);
        if (fechaFin) url.searchParams.append('fechaFin', fechaFin);
        if (tipoSensor) url.searchParams.append('tipoSensor', tipoSensor);
        if (nivelAlerta) url.searchParams.append('nivelAlerta', nivelAlerta);
        
        const response = await fetch(url);
        const registros = await response.json();
        
        actualizarTablaRegistros(registros);
    } catch (error) {
        console.error('Error al cargar registros:', error);
    }
}

function actualizarTablaRegistros(registros) {
    const tbody = document.getElementById('tablaEventos');
    tbody.innerHTML = '';
    
    registros.forEach(registro => {
        const tr = document.createElement('tr');
        tr.innerHTML = `
            <td>${new Date(registro.fecha).toLocaleString()}</td>
            <td>${registro.tipo}</td>
            <td>${registro.valor}</td>
            <td>${registro.descripcion}</td>
            <td><span class="badge bg-${registro.nivel === 'critico' ? 'danger' : registro.nivel === 'advertencia' ? 'warning' : 'success'}">${registro.nivel}</span></td>
        `;
        tbody.appendChild(tr);
    });
}

function exportarDatos() {
    const fechaInicio = document.getElementById('fechaInicio').value;
    const fechaFin = document.getElementById('fechaFin').value;
    const tipoSensor = document.getElementById('tipoSensor').value;
    const nivelAlerta = document.getElementById('nivelAlerta').value;
    
    const url = new URL(`${API_URL}/exportar`);
    if (fechaInicio) url.searchParams.append('fechaInicio', fechaInicio);
    if (fechaFin) url.searchParams.append('fechaFin', fechaFin);
    if (tipoSensor) url.searchParams.append('tipoSensor', tipoSensor);
    if (nivelAlerta) url.searchParams.append('nivelAlerta', nivelAlerta);
    
    window.location.href = url.toString();
}