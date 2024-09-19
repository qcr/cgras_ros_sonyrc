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
    // redirect parent's cli::tout
    cli::set_ostream(tout_stream);
    // create the liveview data block
    liveview_data_block = new SCRSDK::CrImageDataBlock();
    // initialise the size
    liveview_data_block->SetSize(0);
    // initialise the liveview buffer
    liveview_buffer = nullptr;
}

// destructor
slr_driver::~slr_driver(void) {
    // delete the liveview data block
    delete liveview_data_block;
    // if the liveview buffer is not null
    if (liveview_buffer != nullptr) {
        // delete the buffer
        delete [] liveview_buffer;
    }
}

/**
 * @brief update_liveview_image - updates the internal liveview image frame.
 *
 * @return bool - success if true, fail otherwise
 */
bool slr_driver::update_liveview_image(void) {
    // set the error check
    error_check = false;
    error_msg = "";
    // Attempt first to get camera properties
    CrInt32 num = 0;
    SCRSDK::CrLiveViewProperty * property = NULL;
    auto err = SCRSDK::GetLiveViewProperties(m_device_handle, &property, &num);
    // if that fails
    if (CR_FAILED(err)) {
        error_check = true;
        error_msg = "Get liveview FAILED at the get camera properties call \n";
        return false;
    }
    // Attempt to get liveview image info
    SCRSDK::CrImageInfo inf;
    err = SCRSDK::GetLiveViewImageInfo(m_device_handle, &inf);
    if (CR_FAILED(err)) {
        error_check = true;
        error_msg = "Get liveview FAILED at the get liveview image info call \n";
        return false;
    }
    // get the image buffer size
    CrInt32u bufSize = inf.GetBufferSize();
    // if the image data block needs a new or resized buffer
    if (liveview_buffer == nullptr || liveview_data_block->GetSize() < bufSize) {
        // if the liveview buffer is not null
        if (liveview_buffer != nullptr) {
            // delete the buffer
            delete [] liveview_buffer;
        }
        // create a new larger buffer
        liveview_buffer = new CrInt8u[bufSize];
        // update the image data block
        liveview_data_block->SetSize(bufSize);
        liveview_data_block->SetData(liveview_buffer);
    }
    // get the liveview image
    err = SCRSDK::GetLiveViewImage(m_device_handle, liveview_data_block);
    // if the get image failed
    if (CR_FAILED(err)) {
        // signal error
        error_check = true;
        // if no frame update warning
        if (err == SCRSDK::CrWarning_Frame_NotUpdated) {
            error_msg = "Get liveview frame did not update \n";
        }
        else if (err == SCRSDK::CrError_Memory_Insufficient) {
            error_msg = "Get liveview memory was insufficient\n";
        }
        return false;
    }
    // all successful
    return true;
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
        // clear any previously used password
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

