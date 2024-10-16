#include "slr_driver.h"

/**
 * @brief test_camera_pid - executes the lsusb command and tests if a devices pid exists
 * @param pid : device pid
 * @return bool : true if the device pid is active, otherwise false
 */
bool test_camera_pid(std::string pid) {
    // the read buffer for fgets
    char buffer[128];
    // the line-by-line result from libusb
    std::string result = "";
    // open a console pipe as a file
    FILE * pipe = popen("lsusb", "r");
    // if the piep fails assume false
    if (!pipe) return false;
    // for each line
    while (fgets(buffer, sizeof buffer, pipe) != NULL) {
        // convert to std::string
        result = buffer;
        // check if the pid is a substring
        if (result.find(pid) != std::string::npos) {
            // found the device
            pclose(pipe);
            return true;
        }
    }
    pclose(pipe);
    return false;
}

json propertyToJson(const Property& property) {
    return {
        {"name", property.name},
        {"writable", property.writable},
        {"value", property.value},
        {"value_readable", property.value_readable},
        {"possible_values", property.possible_values},
        {"possible_values_readable", property.possible_values_readable}
    };
}

/**
 * @brief camera_connection_manager - contructs a class for detecting and managing connected cameras
 */
camera_connection_manager::camera_connection_manager(void) {
    // set the current error check
    error_check = false;
    // set the current error message
    error_msg = "";
    // redirect parent's cli::tout
    cli::set_ostream(tout_stream);
    // initialise the camera list
    camera_list = nullptr;
    // set the selected default camera id
    camera_pid = "";
    // initialise the camera
    the_camera = nullptr;
    // the camera is not yet initialised
    is_SDK_initialiased = false;
    // the initial live-view image
    live_view_image = new cv::Mat(cv::Mat::zeros(480, 640, CV_8UC3));
    // the initial live view in grayscale
    live_view_image_gray = new cv::Mat(cv::Mat::zeros(480, 640, CV_8UC1));
}

// destructor
camera_connection_manager::~camera_connection_manager(void) {
    // delete the live-view image
    delete live_view_image;
    // deletethe grayscale image
    delete live_view_image_gray;
}

/**
 * @brief initialise_sdk - attempts to initialise the Sony Remote Camera SDK
 * @return bool : true if the initialisation was successful, otherwise false
 */
bool camera_connection_manager::initialise_sdk(void) {
    // set the current error check
    error_check = false;
    // set the current error message
    error_msg = "";
    // initialise the sdk
    is_SDK_initialiased = SCRSDK::Init();
    // ifthe initialisation failed
    if (!is_SDK_initialiased) {
        // set the error check
        error_check = true;
        // set the error message
        error_msg = "Failed to initialize Remote SDK.";
        // ensure release
        SCRSDK::Release();
    }
    // return the result
    return is_SDK_initialiased;
}

/**
 * @brief is_camera_usb_listed - performs an lsusb command and checks the camera is
 * still active.
 */
bool camera_connection_manager::is_camera_usb_listed(void) {
    // set the current error check
    error_check = false;
    // set the current error message
    error_msg = "";
    // if the usb pid is not listed
    if (!test_camera_pid(camera_pid)) {
        cli::tout << camera_pid << "\n";
        // set the error check
        error_check = false;
        // set the error message
        error_msg = "Failed to locate the camera PID in the USB listing.";
        // return false
        return false;
    }
    // return success
    return true;
}

/**
 * @brief is_camera_connected - performs a test to verify the camera connection
 * @return bool : true if the camera is connected, false otherwise
 */
bool camera_connection_manager::is_camera_connected(void) {
    // if the SDK is not initialised
    if (!is_SDK_initialiased) return false;
    // if the camera is a null pointer
    if (the_camera == nullptr) return false;
    // if the camera is not connected
    if (!the_camera->is_connected()) return false;
    // otherwise success
    return true;
}

/**
 * @brief release_sdk - releases the SDK initialisation iff the SDK has been initialised.
 * @pre this->is_sdk_initialised() == true
 * @post this->is_sdk_initialised() == false
 */
void camera_connection_manager::release_sdk(void) {
    // if sdk initialised
    if (is_SDK_initialiased) {
        // if the camera was connected
        if (the_camera != nullptr && the_camera->is_connected()) {
            // disconnect the camera
            the_camera->disconnect();
        }
        // ensure release
        SCRSDK::Release();
        // set the initialisation state
        is_SDK_initialiased = false;
    }
}

/**
 * @brief enumerate_cameras - attempts to get an enumberation of connected cameras.
 * @return bool : true if successful, false otherwise
 */
bool camera_connection_manager::enumerate_cameras(void) {
    // set the current error check
    error_check = false;
    // set the current error message
    error_msg = "";
    // attempt to enumerate connecte cameras
    SCRSDK::CrError enum_status = SCRSDK::EnumCameraObjects(&camera_list);
    // if the enumeration failed
    if (CR_FAILED(enum_status) || camera_list == nullptr) {
        // set the error check
        error_check = true;
        // set the error message
        error_msg = "Camera enumeration failed: No cameras detected";
        // make sure camera list is null
        camera_list = nullptr;
        return false;
    }
    return true;
}

/**
 * @brief get_first_camera - gets the first available USB camera.
 * @return bool : true if successful, otherwise false
 * @pre this->enumerate_cameras() == true
 */
bool camera_connection_manager::get_first_camera(void) {
    // set the current error check
    error_check = false;
    // set the current error message
    error_msg = "";
    // get the number of connected cameras
    unsigned int num_cams = camera_list->GetCount();
    // for each enumera*the_camera->get_error_message()ted camera
    for (unsigned int i = 0; i < num_cams; i++) {
        // get the info
        auto * cam_inf = camera_list->GetCameraObjectInfo(i);
        // get the camera type
        cli::text cam_type(cam_inf->GetConnectionTypeName());
        // if the camera is USB
        if (TEXT("USB") == cam_type) {
            // create the camera
            the_camera.reset(new slr_driver(i+1, cam_inf));
            // define a string stream
            std::stringstream stream;
            // get the camera pid to hex
            stream << std::setfill ('0') << std::setw(sizeof(short) << 1) <<
                std::hex << cam_inf->GetUsbPid();
            // convert to string
            camera_pid = std::string(stream.str());
            // cli::tout << "PID from device " << camera_pid << "\n";
            // return the camera creation state
            return true;
        }
    }
    // set the error check
    error_check = true;
    // set the error message
    error_msg = "Camera creation failed: No USB cameras detected";
    return false;
}

/**
 * @brief connect_selected_camera - connects the camera for imaging and data transfers.
 * @return bool : true if successful, otherwise false
 * @pre this->get_first_camera(void) && this->is_camera_usb_listed(void)
 */
bool camera_connection_manager::connect_selected_camera(void) {
    // set the current error check
    error_check = false;
    // set the current error message
    error_msg = "";
    // connect the camera
    if (!the_camera->connect(SCRSDK::CrSdkControlMode_Remote, SCRSDK::CrReconnecting_ON) ) {
        // set the current error check
        error_check = true;
        // set the current error message
        error_msg = *the_camera->get_error_message();
        return false;
    }
    // return success
    return true;
}

/**
 * @brief update_live_view_image - get the latest live-view image from the camera
 * @return bool : true is successful and false otherwise.
 * @pre this->connect_selected_camera(void)
 */
bool camera_connection_manager::update_live_view_image(void) {
    // set the current error check
    error_check = false;
    // set the current error message
    error_msg = "";
    // get update the liveview
    if (!the_camera->update_liveview_image()) {
        // get the error message
        error_msg = *the_camera->get_error_message();
        // signal the error
        error_check = true;
        return false;
    }
    // get the liveview image pointer
    // set the live image data block pointer
    SCRSDK::CrImageDataBlock * liveview_db = the_camera->get_image_data_block_ptr();
    // the image data pointer
    CrInt8u * img_data = liveview_db->GetImageData();
    // the image size
    CrInt32u img_size = liveview_db->GetImageSize();
    // get the live-view image
    std::vector<uint8_t> jpeg_data(img_data, img_data + img_size);
    // get the image decoded
    cv::Mat decoded_img = cv::imdecode(jpeg_data, cv::IMREAD_COLOR);
    // if the image is empty
    if (decoded_img.empty()) {
        // get the error message
        error_msg = "The Open CV decoded image was empty.";
        // signal the error
        error_check = true;
        return false;
    }
    // if the new image is different from the local image
    if (live_view_image->empty() || live_view_image->size() != decoded_img.size()) {
        // change the size and type to match
        live_view_image->create(decoded_img.size(), decoded_img.type());
        // change the size
        live_view_image_gray->create(decoded_img.size(), CV_8UC1);
    }
    // copy the image data to the local live-view image
    decoded_img.copyTo(*live_view_image);
    // copy to grayscale
    cv::cvtColor(decoded_img, *live_view_image_gray, cv::COLOR_BGR2GRAY);
    // return success
    return true;
}

// applies Variance of the Laplacian method to compute focus performance
double camera_connection_manager::measure_focus_performance(void) {
    // define the laplacian
    cv::Mat laplacian;
    // Calculate the Laplacian
    cv::Laplacian(*live_view_image_gray, laplacian, CV_64F);
    // Calculate the variance
    cv::Scalar mean, stddev;
    cv::meanStdDev(laplacian, mean, stddev);
    // Variance is the square of the standard deviation
    double variance = stddev[0] * stddev[0];
    // return the variance focus measure
    return variance;
}

/**
 * @brief set_connection_state_callbacks - sets the callback functions that respond
 * whenever the camera device diconnects and then reconnects.
 * @param on_discon : The callback conveys diconnection state
 * @param on_conn : the callback that conveys the reconnection state
 */
void camera_connection_manager::set_connection_state_callbacks(CallbackType on_discon, CallbackType on_conn) {
    // if the camera has been created
    if (the_camera != nullptr) {
        // set the disconnection callback
        the_camera->on_disconnected_callback(on_discon);
        // set the reconnection callback
        the_camera->on_reconnected_callback(on_conn);
    }
}

/**
 * @brief get_camera_properties_json - gets the camera properties as a JSON string
 * dump.
 * @return std::string - the properties JSON string dump
 */
std::string camera_connection_manager::get_camera_properties_json(void) {
    // get the property map
    PropertyMap * props = the_camera->get_selected_properties_as_json();
    // define a json object
    json j_ob;
    // Populate the JSON object with the properties
    for (const auto& [title, property] : (*props)) {
        j_ob["properties"][title] = propertyToJson(property);
    }
    // return the JSON string
    return j_ob.dump();
}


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
    // the camera did not just disconnect
    did_disconnect = false;
    // initialise the on-disconnect callback
    on_disconnect_callback = nullptr;
    // initialise the on reconnect callback
    on_reconnect_callback = nullptr;
    // initialise the available settings json
    available_settings = new PropertyMap();
}

// destructor
slr_driver::~slr_driver(void) {
    // delete the json property converter
    delete available_settings;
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
        // if no frame update warning
        if (err == SCRSDK::CrWarning_Frame_NotUpdated) {
            // not really an error, just a warning
            error_msg = "Get liveview frame did not update \n";
        }
        else if (err == SCRSDK::CrError_Memory_Insufficient) {
            // signal error in this case
            error_check = true;
            error_msg = "Get liveview memory was insufficient\n";
        }
        return !error_check;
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

/**
 * @brief get_selected_properties_as_json - returns a property list of selected properties
 * according to the JSON schema at (./uml/camera_properties_json_schema.png), and for the
 * properties:
 *  Shutter Speed
 *  ISO
 *  F-Number
 *  Exposure (Compensation)
 *  Aspect Ratio
 *  White Balance (Mode)
 *  Color Temperature
 *  Image Quality
 *  Image Size
 *  Exp Program
 *  Focus Mode
 *
 * @return std::string : the JSON properties list
 */
PropertyMap * slr_driver::get_selected_properties_as_json(void) {
    // clear the JSON map
    available_settings->clear();
    // load the properties
    load_properties();
    // create a shutter speed property and set name
    (*available_settings)["shutter_speed"].name = "Shutter Speed";
    (*available_settings)["shutter_speed"].writable = m_prop.shutter_speed.writable;
    (*available_settings)["shutter_speed"].value = m_prop.shutter_speed.current;
    // get iterator
    std::vector<std::uint32_t>::iterator it = m_prop.shutter_speed.possible.begin();
    for (;it != m_prop.shutter_speed.possible.end(); it++) {
        (*available_settings)["shutter_speed"].possible_values.push_back(*it);
        std::string read_val = cli::format_shutter_speed((std::uint32_t)*it);
        (*available_settings)["shutter_speed"].possible_values_readable.push_back(read_val);
    }

    return available_settings;
}

void slr_driver::OnConnected(SCRSDK::DeviceConnectionVersioin version)
{
    m_connected.store(true);
    // call the reconnect callback if not null
    if (did_disconnect && on_reconnect_callback != nullptr) on_reconnect_callback();
    // reset the did disconnect variable
    did_disconnect = false;
    cli::text id(this->get_id());
    cli::tout << "Connected to " << m_info->GetModel() << " (" << id.data() << ")\n";
}

void slr_driver::OnDisconnected(CrInt32u error) {
    cli::tout << "Camera disconnected \n";
    // update the device connection state
    m_connected.store(false);
    // get this camera id
    cli::text id(this->get_id());

    error_check = false;
    if (!m_spontaneous_disconnection &&
        (SCRSDK::CrSdkControlMode_ContentsTransfer == m_modeSDK)) {
        error_check = true;
        error_msg = "Camera failed to disconnect \n";
    }
}

void slr_driver::OnWarning(CrInt32u warning) {
    cli::text id(this->get_id());
    if (SCRSDK::CrWarning_Connect_Reconnecting == warning) {
        // set the did disconnect variable
        did_disconnect = true;
        // call the on disconnect callback
        if (on_disconnect_callback != nullptr) on_disconnect_callback();
        cli::tout << "Device Disconnected. Reconnecting... " << m_info->GetModel() << " (" << id.data() << ")\n";
        return;
    }
    switch (warning) {
        case SCRSDK::CrWarning_ContentsTransferMode_Invalid:
        case SCRSDK::CrWarning_ContentsTransferMode_DeviceBusy:
        case SCRSDK::CrWarning_ContentsTransferMode_StatusError:
            cli::tout << "\nThe camera is in a condition where it cannot transfer content.\n\n";
            cli::tout << "Please input '0' to return to the TOP-MENU and connect again.\n";
            break;
        case SCRSDK::CrWarning_ContentsTransferMode_CanceledFromCamera:
            cli::tout << "\nContent transfer mode canceled.\n";
            cli::tout << "If you want to continue content transfer, input '0' to return to the TOP-MENU and connect again.\n\n";
            break;
        case SCRSDK::CrWarning_CameraSettings_Read_Result_OK:
            cli::tout << "\nConfiguration file read successfully.\n\n";
            break;
        case SCRSDK::CrWarning_CameraSettings_Read_Result_NG:
            cli::tout << "\nFailed to load configuration file\n\n";
            break;
        case SCRSDK::CrWarning_CameraSettings_Save_Result_NG:
            cli::tout << "\nConfiguration file save request failed.\n\n";
            break;
        case SCRSDK::CrWarning_RequestDisplayStringList_Success:
            cli::tout << "\nRequest for DisplayStringList  successfully\n\n";
            break;
        case SCRSDK::CrWarning_RequestDisplayStringList_Error:
            cli::tout << "\nFailed to Request for DisplayStringList\n\n";
            break;
        case SCRSDK::CrWarning_CustomWBCapture_Result_OK:
            cli::tout << "\nCustom WB capture successful.\n\n";
            break;
        case SCRSDK::CrWarning_CustomWBCapture_Result_Invalid:
        case SCRSDK::CrWarning_CustomWBCapture_Result_NG:
            cli::tout << "\nCustom WB capture failure.\n\n";
            break;
        case SCRSDK::CrWarning_FocusPosition_Result_Invalid:
            cli::tout << "\nFocus Position Result Invalid.\n\n";
            break;
        case SCRSDK::CrWarning_FocusPosition_Result_OK:
            cli::tout << "\nFocus Position Result OK.\n\n";
            break;
        case SCRSDK::CrWarning_FocusPosition_Result_NG:
            cli::tout << "\nFocus Position Result NG.\n\n";
            break;
        case SCRSDK::CrWarning_ControlMonitoring_Result_Start_Failed:
            cli::tout << "\nMonitoring Start Failed.\n\n";
            break;
        case SCRSDK::CrWarning_ControlMonitoring_Result_Stop_Failed:
            cli::tout << "\nMonitoring Stop Failed.\n\n";
            break;
        case SCRSDK::CrWarning_ControlMonitoring_Result_Invalid:
        case SCRSDK::CrWarning_ControlMonitoring_Result_SystemError:
        case SCRSDK::CrWarning_ControlMonitoring_Result_MaximumNumberSimultaneousDeliveries:
        case SCRSDK::CrWarning_ControlMonitoring_Result_ExclusiveError:
        case SCRSDK::CrWarning_ControlMonitoring_Result_AlreadyStartedInDifferentType:
        case SCRSDK::CrWarning_ControlMonitoring_Result_MonitoringStopped:
        case SCRSDK::CrWarning_ControlMonitoring_Result_InvalidParameter:
            cli::tout << "\nMonitoring Result NG.\n\n"; cli::tout << warning;
            break;
        case SCRSDK::CrWarning_ControlMonitoring_LostReceiving:
            cli::tout << "\nMonitoring Lost Receiving.\n\n";
            break;
        case SCRSDK::CrWarning_RequestZoomAndFocusPreset_Result_Success:
            cli::tout << "\nRequest for ZoomAndFocusPreset successfully\n\n";
            break;
        case SCRSDK::CrWarning_RequestZoomAndFocusPreset_Result_DeviceBusy:
        case SCRSDK::CrWarning_RequestZoomAndFocusPreset_Result_Error:
            cli::tout << "\nFailed to Request for ZoomAndFocusPreset\n\n";
            break;
        case SCRSDK::CrWarning_Format_Failed:
            m_media_formatComplete = true;
            cli::tout << std::endl << "Format failed \n\n";
            break;
        case SCRSDK::CrWarning_Format_Invalid:
            m_media_formatComplete = true;
            cli::tout << std::endl << "Format invalid \n\n";
            break;
        case SCRSDK::CrWarning_Format_Complete:
            m_media_formatComplete = true;
            cli::tout << std::endl << "Format completed \n\n";
            break;
        case SCRSDK::CrWarning_Format_Canceled:
            m_media_formatComplete = true;
            cli::tout << std::endl << "Format canceled \n\n";
            break;
        default:
            return;
    }
}

