#include "NavegacionListener.h"
#include "NavegacionBuqueTypeSupportImpl.h"
#include <iostream>
#include <string>

// Inicializamos el puntero en el constructor
NavegacionListener::NavegacionListener(sqlite3* db) : db_(db) {}

void NavegacionListener::on_data_available(DDS::DataReader_ptr reader)
{
    NavegacionBuque::PosicionGPSDataReader_var gps_reader =
        NavegacionBuque::PosicionGPSDataReader::_narrow(reader);

    if (!gps_reader) return;

    NavegacionBuque::PosicionGPS mensaje_gps;
    DDS::SampleInfo info;
    DDS::ReturnCode_t status = gps_reader->take_next_sample(mensaje_gps, info);

    if (status == DDS::RETCODE_OK && info.valid_data) {
        // 1. Mostrar en pantalla
        std::cout << "Recibido GPS [" << mensaje_gps.id_sensor.in() 
                  << "] -> Guardando en base de datos..." << std::endl;

        // 2. Preparar la consulta de inserción (INSERT)
        std::string sql = "INSERT INTO historial_navegacion (sensor, latitud, longitud, estado) VALUES (?, ?, ?, ?);";
        sqlite3_stmt* stmt;

        if (sqlite3_prepare_v2(db_, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
            // 3. Unir (bind) los datos del mensaje DDS a la consulta SQL
            sqlite3_bind_text(stmt, 1, mensaje_gps.id_sensor.in(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_double(stmt, 2, mensaje_gps.latitud);
            sqlite3_bind_double(stmt, 3, mensaje_gps.longitud);
            sqlite3_bind_int(stmt, 4, mensaje_gps.estado);

            // 4. Ejecutar la consulta
            if (sqlite3_step(stmt) != SQLITE_DONE) {
                std::cerr << "Error SQL: No se pudo insertar el registro." << std::endl;
            }
            
            // 5. Limpiar la memoria del statement
            sqlite3_finalize(stmt);
        } else {
            std::cerr << "Error preparando la consulta SQL." << std::endl;
        }
    }
}
