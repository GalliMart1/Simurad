// Archivo: RadarListener.cpp
#include "RadarListener.h"
#include "NavegacionBuqueTypeSupportImpl.h"
#include <iostream>
#include <string>

// Inicializamos el puntero en el constructor
RadarListener::RadarListener(sqlite3* db) : db_(db) {}

void RadarListener::on_data_available(DDS::DataReader_ptr reader) {
    // 1. Convertimos el lector genérico al tipo específico del Radar
    NavegacionBuque::PistaRadarDataReader_var radar_reader =
        NavegacionBuque::PistaRadarDataReader::_narrow(reader);

    if (!radar_reader) {
        std::cerr << "Error: _narrow falló para PistaRadarDataReader." << std::endl;
        return;
    }

    NavegacionBuque::PistaRadar pista;
    DDS::SampleInfo info;

    // 2. Extraemos el mensaje de la cola
    DDS::ReturnCode_t status = radar_reader->take_next_sample(pista, info);

    if (status == DDS::RETCODE_OK && info.valid_data) {
        // 3. Mostrar en la consola táctica
        std::cout << "\n=== NUEVA PISTA DE RADAR ===" << std::endl;
        std::cout << "Sensor:    " << pista.id_sensor.in() << std::endl;
        std::cout << "Blanco ID: #" << pista.id_blanco << std::endl;
        std::cout << "Lat/Lon:   " << pista.latitud << " / " << pista.longitud << std::endl;
        std::cout << "Rumbo/Vel: " << pista.rumbo << "° a " << pista.velocidad << " nudos" << std::endl;
        std::cout << "============================" << std::endl;

        // 4. Guardar en SQLite
        std::string sql = "INSERT INTO historial_radares (sensor, id_blanco, latitud, longitud, rumbo, velocidad) VALUES (?, ?, ?, ?, ?, ?);";
        sqlite3_stmt* stmt;

        if (sqlite3_prepare_v2(db_, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
            // Unimos las variables C++ con los signos de interrogación (?) de la consulta SQL
            sqlite3_bind_text(stmt, 1, pista.id_sensor.in(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_int(stmt, 2, pista.id_blanco);
            sqlite3_bind_double(stmt, 3, pista.latitud);
            sqlite3_bind_double(stmt, 4, pista.longitud);
            sqlite3_bind_double(stmt, 5, pista.rumbo);
            sqlite3_bind_double(stmt, 6, pista.velocidad);

            // Ejecutamos la consulta
            if (sqlite3_step(stmt) != SQLITE_DONE) {
                std::cerr << "Error SQL: No se pudo insertar la pista del radar." << std::endl;
            }
            
            // Liberamos la memoria de la consulta
            sqlite3_finalize(stmt);
        } else {
            std::cerr << "Error preparando la consulta SQL del radar." << std::endl;
        }
    } else if (status != DDS::RETCODE_NO_DATA) {
        std::cerr << "Error al intentar leer la muestra de radar desde DDS." << std::endl;
    }
}
