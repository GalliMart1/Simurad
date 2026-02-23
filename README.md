# Simurad: Sistema de Monitoreo Naval Distribuido

Este proyecto implementa una arquitectura orientada a datos (Data-Centric) para los sistemas de un buque utilizando **C++**, el middleware **OpenDDS** y **SQLite**. 

El sistema simula la generación de datos críticos de navegación (GPS) y tácticos (Radares), distribuyéndolos en tiempo real a través de una red descentralizada mediante RTPS. Estos datos son recibidos por un nodo suscriptor que actúa como Cuadro de Situación (SITREP) y Registrador de Datos de la Travesía (VDR), almacenando el historial de forma permanente en una base de datos relacional.

## Arquitectura del Proyecto

* **`NavegacionBuque.idl`**: El diccionario de datos. Define los tópicos estrictos de comunicación (`PosicionGPS` y `PistaRadar`).
* **Publicador Simulado (`PublicadorSimulado.cpp`)**: Simula el movimiento del barco y la detección de múltiples blancos de radar, inyectando los datos en el bus DDS.
* **Suscriptor VDR (`SuscriptorNavegacion.cpp`)**: Escucha activamente la red utilizando Listeners (`NavegacionListener` y `RadarListener`) y persiste cada paquete en SQLite.
* **Descubrimiento RTPS (`rtps.ini`)**: Configuración para que los nodos se encuentren automáticamente en la red local (Peer-to-Peer) sin depender de un servidor central (`DCPSInfoRepo`).

## Requisitos Previos

Este proyecto fue diseñado y testeado en un entorno Linux (Ubuntu en WSL sobre Windows 11). Asegúrate de tener instalado:

1. **OpenDDS** y sus variables de entorno configuradas (`$DDS_ROOT`, `$TAO_ROOT`, `$ACE_ROOT`).
2. **MPC** (MakeProjectCreator) de OpenDDS.
3. **Librerías de SQLite3 para C++**:
   ```bash
   sudo apt-get update
   sudo apt-get install libsqlite3-dev
   ```
   
## Compilación
El proyecto utiliza MPC para generar automáticamente los Makefiles vinculando OpenDDS y la base de datos. Para compilar desde cero:

### Clona este repositorio:

```Bash
git clone [https://github.com/GalliMart1/Simurad.git](https://github.com/GalliMart1/Simurad.git)
cd Simurad
```

### Genera los archivos de construcción (Makefiles):

``` Bash
mwc.pl -type gnuace SistemaNaval.mpc
```

### Compila los ejecutables:

```Bash
make
```

## Ejecución del Sistema
Para simular la red del buque, necesitarás abrir dos terminales simultáneas. Es crucial pasarles el archivo de configuración RTPS para el descubrimiento descentralizado.

##### Terminal 1 (El Registrador / Consola de Mando):
Inicia el suscriptor. Este creará automáticamente la base de datos registro_buque.db y las tablas correspondientes si no existen.
```Bash
./SuscriptorNavegacion -DCPSConfigFile rtps.ini
```

##### Terminal 2 (Los Sensores del Buque):
Inicia el publicador para comenzar a emitir telemetría.

```Bash
./PublicadorSimulado -DCPSConfigFile rtps.ini
```

### Visualización de Datos (Base de Datos)
Toda la travesía queda registrada en registro_buque.db. Puedes explorarla directamente desde la terminal:

```Bash
sqlite3 registro_buque.db
sqlite> .headers on
sqlite> .mode column
sqlite> SELECT * FROM historial_navegacion LIMIT 10;
sqlite> .quit
```
*Tip: Para una visualización más cómoda, puedes abrir la carpeta en Windows (explorer.exe .) y cargar el archivo .db en herramientas visuales como DB Browser for SQLite.*
