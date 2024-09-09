#include "slr_driver.h"

/**
 * @brief slr_driver - constructs the driver class
 */
slr_driver::slr_driver(std::int32_t no, SCRSDK::ICrCameraObjectInfo const* camera_info):
                        cli::CameraDevice(no, camera_info) {
    // set the current error check
    error_check = false;
    // set the current error message
    error_msg = "";
}

// destructor
slr_driver::~slr_driver(void) {

}

bool slr_driver::connect(SCRSDK::CrSdkControlMode openMode, SCRSDK::CrReconnectingSet reconnect) {
    // initialise the error check
    error_check = false;
    // a generic user
    const char* inputId = "admin";
    m_spontaneous_disconnection = false;
    // connect to the camera via the SDK
    auto connect_status = SCRSDK::Connect(m_info, this, &m_device_handle, openMode, reconnect,
                                          inputId, m_userPassword.c_str(), m_fingerprint.c_str(),
                                          (CrInt32u)m_fingerprint.size());
    // if the connection failed
    if (CR_FAILED(connect_status)) {
        // signal the error
        error_check = true;
        cli::text id(this->get_id());
        // create a string stream
        std::stringstream stream;
        // get the error message into the stream
        stream << "Failed to connect: 0x" << std::hex << connect_status << std::dec << ". " << m_info->GetModel() << " (" << id.data() << ")\n";
        // make the error message
        error_msg = stream.str();
        m_userPassword.clear();
        return false;
    }
    set_save_info();
    return true;
}

bool slr_driver::disconnect() {
    // initialise the error check
    error_check = false;
    // m_fingerprint.clear();  // Use as needed
    // m_userPassword.clear(); // Use as needed
    m_spontaneous_disconnection = true;
    // disconnect from the SDK
    auto disconnect_status = SCRSDK::Disconnect(m_device_handle);
    // if the disconnect failes
    if (CR_FAILED(disconnect_status)) {
        // there was an error
        error_check = true;
        error_msg = "Camera failed to disconnect \n";
        return false;
    }
    return true;
}

void slr_driver::OnDisconnected(CrInt32u error) {
    m_connected.store(false);
    cli::text id(this->get_id());
    error_check = false;
    if (!m_spontaneous_disconnection &&
        (SCRSDK::CrSdkControlMode_ContentsTransfer == m_modeSDK)) {
        error_check = true;
        error_msg = "Camera failed to disconnect \n";
    }
}

