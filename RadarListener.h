#ifndef RADAR_LISTENER_H
#define RADAR_LISTENER_H

#include <dds/DdsDcpsSubscriptionC.h>
#include <dds/DCPS/LocalObject.h> // <-- LA LÍNEA MÁGICA AQUÍ TAMBIÉN
#include <sqlite3.h>

class RadarListener : public virtual OpenDDS::DCPS::LocalObject<DDS::DataReaderListener> {
private:
    sqlite3* db_; 

public:
    RadarListener(sqlite3* db);
    virtual void on_data_available(DDS::DataReader_ptr reader);

    // Métodos obligatorios vacíos
    virtual void on_requested_deadline_missed(DDS::DataReader_ptr reader, const DDS::RequestedDeadlineMissedStatus& status) {}
    virtual void on_requested_incompatible_qos(DDS::DataReader_ptr reader, const DDS::RequestedIncompatibleQosStatus& status) {}
    virtual void on_sample_rejected(DDS::DataReader_ptr reader, const DDS::SampleRejectedStatus& status) {}
    virtual void on_liveliness_changed(DDS::DataReader_ptr reader, const DDS::LivelinessChangedStatus& status) {}
    virtual void on_sample_lost(DDS::DataReader_ptr reader, const DDS::SampleLostStatus& status) {}
    virtual void on_subscription_matched(DDS::DataReader_ptr reader, const DDS::SubscriptionMatchedStatus& status) {}
};

#endif
