// Archivo: SuscriptorNavegacion.cpp

#include <sqlite3.h>
#include <iostream>
#include <dds/DdsDcpsInfrastructureC.h>
#include <dds/DdsDcpsSubscriptionC.h>
#include <dds/DCPS/Marked_Default_Qos.h>
#include <dds/DCPS/Service_Participant.h>
#include <dds/DCPS/WaitSet.h>

// Incluimos los soportes generados por el IDL
#include "NavegacionBuqueTypeSupportImpl.h"

// Incluimos nuestros dos Listeners personalizados
#include "NavegacionListener.h"
#include "RadarListener.h"

int main(int argc, char* argv[]) {
    // ==========================================
    // 1. INICIALIZACIÓN DE LA BASE DE DATOS
    // ==========================================
    sqlite3* db;
    if (sqlite3_open("registro_buque.db", &db) != SQLITE_OK) {
        std::cerr << "Error al abrir la base de datos: " << sqlite3_errmsg(db) << std::endl;
        return 1;
    }

    // Crear la tabla para el GPS (si no existe)
    const char* sql_tabla_gps = "CREATE TABLE IF NOT EXISTS historial_navegacion ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT, "
        "sensor TEXT, latitud REAL, longitud REAL, estado INTEGER, "
        "timestamp DATETIME DEFAULT CURRENT_TIMESTAMP);";

    sqlite3_exec(db, sql_tabla_gps, nullptr, nullptr, nullptr);

    // Crear la tabla para los Radares (si no existe)
    const char* sql_tabla_radar = "CREATE TABLE IF NOT EXISTS historial_radares ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT, "
        "sensor TEXT, id_blanco INTEGER, latitud REAL, longitud REAL, "
        "rumbo REAL, velocidad REAL, timestamp DATETIME DEFAULT CURRENT_TIMESTAMP);";

    sqlite3_exec(db, sql_tabla_radar, nullptr, nullptr, nullptr);

    // ==========================================
    // 2. INICIALIZACIÓN DE OPENDDS
    // ==========================================
    try {
        // Inicializar el Participante en el Dominio 0
        DDS::DomainParticipantFactory_var dpf = TheParticipantFactoryWithArgs(argc, argv);
        DDS::DomainParticipant_var participant = dpf->create_participant(
            0, PARTICIPANT_QOS_DEFAULT, 0, OpenDDS::DCPS::DEFAULT_STATUS_MASK);

        // Crear el Suscriptor general
        DDS::Subscriber_var subscriber = participant->create_subscriber(
            SUBSCRIBER_QOS_DEFAULT, 0, OpenDDS::DCPS::DEFAULT_STATUS_MASK);

        // --- CONFIGURACIÓN DEL GPS ---
        NavegacionBuque::PosicionGPSTypeSupport_var gps_servant = new NavegacionBuque::PosicionGPSTypeSupportImpl();
        gps_servant->register_type(participant, "");

        DDS::Topic_var topico_gps = participant->create_topic(
            "Topico_Posicion_GPS", gps_servant->get_type_name(),
            TOPIC_QOS_DEFAULT, 0, OpenDDS::DCPS::DEFAULT_STATUS_MASK);

        // Instanciar el Listener del GPS pasándole la conexión SQLite
        DDS::DataReaderListener_var listener_gps(new NavegacionListener(db));
        DDS::DataReader_var reader_gps = subscriber->create_datareader(
            topico_gps, DATAREADER_QOS_DEFAULT, listener_gps, OpenDDS::DCPS::DEFAULT_STATUS_MASK);

        // --- CONFIGURACIÓN DEL RADAR ---
        NavegacionBuque::PistaRadarTypeSupport_var radar_servant = new NavegacionBuque::PistaRadarTypeSupportImpl();
        radar_servant->register_type(participant, "");

        DDS::Topic_var topico_radar = participant->create_topic(
            "Topico_Pistas_Radar", radar_servant->get_type_name(),
            TOPIC_QOS_DEFAULT, 0, OpenDDS::DCPS::DEFAULT_STATUS_MASK);

        // Instanciar el Listener del Radar pasándole la misma conexión SQLite
        DDS::DataReaderListener_var listener_radar(new RadarListener(db));
        DDS::DataReader_var reader_radar = subscriber->create_datareader(
            topico_radar, DATAREADER_QOS_DEFAULT, listener_radar, OpenDDS::DCPS::DEFAULT_STATUS_MASK);

        // ==========================================
        // 3. BUCLE DE EJECUCIÓN PRINCIPAL
        // ==========================================
        std::cout << "🚢 Consola del SITREP iniciada." << std::endl;
        std::cout << "💾 Registrador VDR activo. Guardando datos GPS y Radar en registro_buque.db..." << std::endl;

        // Mantener el programa vivo escuchando la red
        while (true) {
            ACE_OS::sleep(1);
        }

        // Limpieza de DDS (si el programa sale del bucle infinito)
        participant->delete_contained_entities();
        dpf->delete_participant(participant);
        TheServiceParticipant->shutdown();

    }
    catch (const CORBA::Exception& e) {
        e._tao_print_exception("Excepción atrapada en OpenDDS:");
    }

    // ==========================================
    // 4. LIMPIEZA FINAL
    // ==========================================
    // Aseguramos cerrar la base de datos al salir
    sqlite3_close(db);
    return 0;
}