#include <dds/DdsDcpsInfrastructureC.h>
#include <dds/DdsDcpsPublicationC.h>
#include <dds/DCPS/Marked_Default_Qos.h>
#include <dds/DCPS/Service_Participant.h>

#include "NavegacionBuqueTypeSupportImpl.h"

#include <iostream>
#include <random>
#include <thread>
#include <chrono>

int main(int argc, char *argv[]) {
    try {
        DDS::DomainParticipantFactory_var dpf = TheParticipantFactoryWithArgs(argc, argv);
        DDS::DomainParticipant_var participant = dpf->create_participant(
            0, PARTICIPANT_QOS_DEFAULT, 0, OpenDDS::DCPS::DEFAULT_STATUS_MASK);

        NavegacionBuque::PosicionGPSTypeSupport_var gps_servant = new NavegacionBuque::PosicionGPSTypeSupportImpl();
        gps_servant->register_type(participant, "");
        
        NavegacionBuque::PistaRadarTypeSupport_var radar_servant = new NavegacionBuque::PistaRadarTypeSupportImpl();
        radar_servant->register_type(participant, "");

        DDS::Topic_var topico_gps = participant->create_topic(
            "Topico_Posicion_GPS", gps_servant->get_type_name(), 
            TOPIC_QOS_DEFAULT, 0, OpenDDS::DCPS::DEFAULT_STATUS_MASK);

        DDS::Topic_var topico_radar = participant->create_topic(
            "Topico_Pistas_Radar", radar_servant->get_type_name(), 
            TOPIC_QOS_DEFAULT, 0, OpenDDS::DCPS::DEFAULT_STATUS_MASK);

        DDS::Publisher_var publisher = participant->create_publisher(
            PUBLISHER_QOS_DEFAULT, 0, OpenDDS::DCPS::DEFAULT_STATUS_MASK);

        DDS::DataWriter_var dw_gps = publisher->create_datawriter(
            topico_gps, DATAWRITER_QOS_DEFAULT, 0, OpenDDS::DCPS::DEFAULT_STATUS_MASK);
        NavegacionBuque::PosicionGPSDataWriter_var escritor_gps = 
            NavegacionBuque::PosicionGPSDataWriter::_narrow(dw_gps);

        DDS::DataWriter_var dw_radar = publisher->create_datawriter(
            topico_radar, DATAWRITER_QOS_DEFAULT, 0, OpenDDS::DCPS::DEFAULT_STATUS_MASK);
        NavegacionBuque::PistaRadarDataWriter_var escritor_radar = 
            NavegacionBuque::PistaRadarDataWriter::_narrow(dw_radar);

        std::mt19937 rng(std::random_device{}());
        std::uniform_real_distribution<double> dist_lat(-38.85, -38.80);
        std::uniform_real_distribution<double> dist_lon(-62.15, -62.05);
        std::uniform_real_distribution<float> dist_rumbo(0.0, 360.0);
        std::uniform_real_distribution<float> dist_vel(0.0, 35.0);
        std::uniform_int_distribution<int> dist_id_blanco(100, 105);

        std::cout << "🚢 Generador de sensores iniciado. Publicando en la red DDS..." << std::endl;

        while (true) {
            NavegacionBuque::PosicionGPS gps_dato;
            gps_dato.id_sensor = CORBA::string_dup("GPS_PRINCIPAL");
            gps_dato.latitud = dist_lat(rng);
            gps_dato.longitud = dist_lon(rng);
            gps_dato.estado = NavegacionBuque::ESTADO_OK;

            escritor_gps->write(gps_dato, DDS::HANDLE_NIL);
            std::cout << "[ENVIADO] GPS: Lat " << gps_dato.latitud << " | Lon " << gps_dato.longitud << std::endl;

            NavegacionBuque::PistaRadar radar_dato;
            radar_dato.id_sensor = CORBA::string_dup("RADAR_TACTICO");
            radar_dato.id_blanco = dist_id_blanco(rng);
            radar_dato.latitud = dist_lat(rng) + 0.02;
            radar_dato.longitud = dist_lon(rng) - 0.01;
            radar_dato.rumbo = dist_rumbo(rng);
            radar_dato.velocidad = dist_vel(rng);

            escritor_radar->write(radar_dato, DDS::HANDLE_NIL);
            std::cout << "[ENVIADO] RADAR: Blanco #" << radar_dato.id_blanco << " a " << radar_dato.velocidad << " nudos." << std::endl;

            std::this_thread::sleep_for(std::chrono::seconds(2));
        }

    } catch (const CORBA::Exception& e) {
        e._tao_print_exception("Excepción atrapada en el Publicador:");
        return 1;
    }

    return 0;
}
