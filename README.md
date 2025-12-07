# Lift Daemon - Motor de Física de Aeronaves

Motor de dinámica de vuelo 3DOF de punto masa para aeronaves de ala fija, expuesto como servicio daemon Unix usando Unix Domain Sockets.

## Compilación

```bash
make all
```

Esto genera:
- `bin/lift_daemon` - El daemon del servicio
- `bin/lift_client` - Cliente CLI de prueba

## Ejecución del Daemon

### En modo daemon (background):
```bash
bin/lift_daemon -c config/config.json
```

### En modo foreground (para debugging):
```bash
bin/lift_daemon -c config/config.json -f
```

## Uso del Cliente

El cliente `lift_client` permite enviar comandos al daemon:

### Ping:
```bash
bin/lift_client ping
```

### Estado:
```bash
bin/lift_client status
```

### Simulación C152:
```bash
bin/lift_client simulate-c152
```

### Simulación B738:
```bash
bin/lift_client simulate-b738
```

### Especificar socket personalizado:
```bash
bin/lift_client ping /tmp/custom_socket.sock
```

## Protocolo

El daemon escucha en un Unix Domain Socket (por defecto `/tmp/lift_daemon.sock`) y procesa mensajes JSON línea por línea.

### Comandos de Control

**PING:**
```json
{"type":"control","command":"PING"}
```

**STATUS:**
```json
{"type":"control","command":"STATUS"}
```

**SHUTDOWN:**
```json
{"type":"control","command":"SHUTDOWN"}
```

### Solicitudes de Simulación

```json
{
  "type": "simulate",
  "aircraft_icao": "C152",
  "rho": 1.225,
  "thrust_N": 2000.0,
  "alpha_deg": 5.0,
  "dt": 0.01,
  "total_time": 5.0,
  "initial_state": {
    "x": 0.0,
    "z": 0.0,
    "vx": 60.0,
    "vz": 0.0
  }
}
```

## Limpieza

```bash
make clean
```

## Requisitos

- Compilador GCC compatible con C99
- Sistema operativo: macOS, Linux o BSD
- Sin dependencias externas (solo biblioteca estándar de C)

