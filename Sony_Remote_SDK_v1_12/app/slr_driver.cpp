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

cli::text format_aspect_ratio(uint16_t val) {
    switch(val) {
    case SCRSDK::CrAspectRatio_3_2: return "3:2";
    case SCRSDK::CrAspectRatio_16_9: return "16:9";
    case SCRSDK::CrAspectRatio_4_3: return "4:3";
    case SCRSDK::CrAspectRatio_1_1: return "1:1";
    }
    return "";
}

cli::text format_still_image_quality(uint16_t val) {
    switch(val) {
    case SCRSDK::CrImageQuality_Light: return "Light";
    case SCRSDK::CrImageQuality_Standard: return "Standard";
    case SCRSDK::CrImageQuality_Fine: return "Fine";
    case SCRSDK::CrImageQuality_ExFine: return "Extra Fine";
    }
    return "";
}

cli::text format_image_size(uint16_t val) {
    switch(val) {
    case SCRSDK::CrImageSize_L: return "Large";
    case SCRSDK::CrImageSize_M: return "Medium";
    case SCRSDK::CrImageSize_S: return "Small";
    case SCRSDK::CrImageSize_VGA: return "VGA";
    }
    return "";
}

cli::text format_exposure_bias_compensation(int16_t val) {
    // create the text stream
    cli::text_stringstream ts;
    // get the value as a real number
    double val_r = ((double)val)/1000.0;
    ts << val_r;
    return ts.str();
}

cli::text format_iso_auto_min_mode(uint8_t val) {
    switch(val) {
    case SCRSDK::CrIsoAutoMinShutterSpeedMode_Preset: return "Preset";
    case SCRSDK::CrIsoAutoMinShutterSpeedMode_Manual: return "Manual";
    }
    return "";
}

cli::text format_overheating_state(int8_t val) {
    switch(val) {
    case SCRSDK::CrDeviceOverheatingState_NotOverheating: return "NO Overheating";
    case SCRSDK::CrDeviceOverheatingState_PreOverheating: return "Pre-overheat WARNING";
    case SCRSDK::CrDeviceOverheatingState_Overheating: return "OVERHEATED!";
    }
    return "";
}

cli::text format_iso_auto_min_preset(uint8_t val) {
    switch(val) {
        case SCRSDK::CrIsoAutoMinShutterSpeedPreset_Slower: return "Slower";
        case SCRSDK::CrIsoAutoMinShutterSpeedPreset_Slow: return "Slow";
        case SCRSDK::CrIsoAutoMinShutterSpeedPreset_Standard: return "Standard";
        case SCRSDK::CrIsoAutoMinShutterSpeedPreset_Fast: return "Fast";
        case SCRSDK::CrIsoAutoMinShutterSpeedPreset_Faster: return "Faster";
    }
    return "";
}

CrInt32u create_select_property_code_list(CrInt32u ** codes) {
    // the number of codes
    CrInt32u n_codes = 19;
    // create the codes
    (*codes) = new CrInt32u[n_codes];
    (*codes)[0] = SCRSDK::CrDeviceProperty_FNumber;
    (*codes)[1] = SCRSDK::CrDeviceProperty_ShutterSpeed;
    (*codes)[2] = SCRSDK::CrDeviceProperty_ExtendedShutterSpeed;
    (*codes)[3] = SCRSDK::CrDeviceProperty_WhiteBalance;
    (*codes)[4] = SCRSDK::CrDeviceProperty_WhiteBalanceTint;
    (*codes)[5] = SCRSDK::CrDeviceProperty_IsoSensitivity;
    (*codes)[6] = SCRSDK::CrDeviceProperty_IsoAutoMinShutterSpeedMode;
    (*codes)[7] = SCRSDK::CrDeviceProperty_IsoAutoMinShutterSpeedManual;
    (*codes)[8] = SCRSDK::CrDeviceProperty_IsoAutoMinShutterSpeedPreset;
    (*codes)[9] = SCRSDK::CrDeviceProperty_ExposureProgramMode;
    (*codes)[10] = SCRSDK::CrDeviceProperty_FocusMode;
    (*codes)[11] = SCRSDK::CrDeviceProperty_FocusArea;
    (*codes)[12] = SCRSDK::CrDeviceProperty_AspectRatio;
    (*codes)[13] = SCRSDK::CrDeviceProperty_Colortemp;
    (*codes)[14] = SCRSDK::CrDeviceProperty_StillImageQuality;
    (*codes)[15] = SCRSDK::CrDeviceProperty_ImageSize;
    (*codes)[16] = SCRSDK::CrDeviceProperty_ExposureBiasCompensation;
    (*codes)[17] = SCRSDK::CrDeviceProperty_DeviceOverheatingState;
    (*codes)[18] = SCRSDK::CrDeviceProperty_FocusPositionCurrentValue;
    return n_codes;
}

CrInt32u create_snap_property_code_list(CrInt32u ** codes) {
    // the number of codes
    CrInt32u n_codes = 10;
    // create the codes
    (*codes) = new CrInt32u[n_codes];
    (*codes)[0] = SCRSDK::CrDeviceProperty_FNumber;
    (*codes)[1] = SCRSDK::CrDeviceProperty_ShutterSpeed;
    (*codes)[2] = SCRSDK::CrDeviceProperty_WhiteBalance;
    (*codes)[3] = SCRSDK::CrDeviceProperty_IsoSensitivity;
    (*codes)[4] = SCRSDK::CrDeviceProperty_ExposureProgramMode;
    (*codes)[5] = SCRSDK::CrDeviceProperty_Colortemp;
    (*codes)[6] = SCRSDK::CrDeviceProperty_StillImageQuality;
    (*codes)[7] = SCRSDK::CrDeviceProperty_ExposureBiasCompensation;
    (*codes)[8] = SCRSDK::CrDeviceProperty_DeviceOverheatingState;
    (*codes)[9] = SCRSDK::CrDeviceProperty_FocusPositionCurrentValue;
    return n_codes;
}

/**
 * @brief extract_writable_properties - extracts the properties in prop_map that are found to
 * be writable in cam_props, and moves them to writable_props.
 * @param prop_map : the unverified properties
 * @param cam_props : the set of propertied with valid writable states
 * @param writable_props : the map that receives the writable properties from prop_map
 */
void extract_writable_properties(JSONPropertyMap& prop_map, JSONPropertyMap* cam_props, JSONPropertyMap& writable_props) {
    // Iterate over prop_map
    for (auto it = prop_map.begin(); it != prop_map.end(); ) {
        const std::string& key = it->first;
        Property& prop = it->second;
        // Check if the key exists in cam_props and if it is writable
        if (cam_props->count(key) && (*cam_props)[key].writable) {
            // make sure the values are different
            if ((*cam_props)[key].value != prop.value) {
                // Move the property to writable_props
                writable_props[key] = std::move(prop);
                // set the data type
                writable_props[key].data_type = cam_props->at(key).data_type;
            }
            // Erase the entry from prop_map and update the iterator
            it = prop_map.erase(it); // erase returns the next iterator
        } else {
            ++it; // Move to the next element if not erased
        }
    }
}

json propertyToJson(const Property & property) {
    return {
        {"name", property.name},
        {"writable", property.writable},
        {"value", property.value},
        {"step", property.step},
        {"value_readable", property.value_readable},
        {"possible_values", property.possible_values},
        {"possible_values_readable", property.possible_values_readable}
    };
}

bool PropertyFromJson(Property & property, const json & j) {
    // keys to check
    std::vector<std::string> keys_to_check = {"value"};
    // check the keys
    for (const auto & key : keys_to_check) {
        if (!j.contains(key)) {
            return false; // Return false if any key is missing
        }
    }
    // set the property
    //property.name = j["name"];
    property.value = j["value"];
    //property.value_readable = j["value_readable"];
    return true;
}

/**
 * @brief string_to_key - converts property readable names to key strings.
 * @param input : the readable property name
 * @return
 */
std::string string_to_key(const std::string& input) {
    // make a copy of the string
    std::string output = input;
    // set every space to underscore
    std::replace(output.begin(), output.end(), ' ', '_');
    // set to lower case
    std::transform(output.begin(), output.end(), output.begin(), ::tolower);
    // return the result
    return output;
}

/**
 * @brief reverse_code_lookup - Given a string that is the tranform of string values in the given code map,
 * this function performs a reverse look-up for the corresponding key and returns the key.
 * @param code_map : A map where the keys are codes
 * @param val : The transformed value to find
 * @param (*transform) : The tranform function
 * @return uint32_t : the code, or zero if no code found
 */
uint32_t reverse_code_lookup(const std::map<uint32_t, std::string> & code_map, const std::string val, std::string (*transform)(const std::string &) ) {
    // for the items in the code map
    for (const auto& pair : code_map) {
        // get the key and value
        uint32_t key = pair.first;
        std::string value = transform(pair.second);
        // if the value is equal to the input
        if (value == val) {
            return key;
        }
    }
    return 0;
}

/**
 * @brief camera_connection_manager - contructs a class for detecting and managing connected cameras
 */
camera_connection_manager::camera_connection_manager(void) {
    // set the current error check
    error_check = false;
    // set the current error message
    error_msg = "";
    // initialise the camera list
    camera_list = nullptr;
    // set the selected default camera id
    camera_pid = "";
    // initialise the camera
    the_camera = nullptr;
    // the camera is not yet initialised
    is_SDK_initialiased = false;
    // initialise the focus acquisition difference threshold
    focus_acquisition_threshold = 0.1;
    // initialise the number of samples for focus acquisition
    num_acquisition_iterations = 5;
    // initialise the sample delay in seconds
    focus_acquisition_sample_time = 0.1;
    // the initial live-view image
    live_view_image = new cv::Mat(cv::Mat::zeros(480, 640, CV_8UC3));
    // the initial live view in grayscale
    // live_view_image_gray = new cv::Mat(cv::Mat::zeros(480, 640, CV_8UC1));
}

// destructor
camera_connection_manager::~camera_connection_manager(void) {
    // delete the live-view image
    delete live_view_image;
    // deletethe grayscale image
    // delete live_view_image_gray;
}

/**
 * @brief get_camera_model - If the device exists, gets the camera model string
 * @return std::string : The camera model string
 */
std::string camera_connection_manager::get_camera_model(void) {
    if (the_camera == nullptr) return "";
    return the_camera->camera_model;
}

/**
 * @brief get_camera_id - If the device exists, gets the camera id string
 * @return std::string : The camera id string
 */
std::string camera_connection_manager::get_camera_id(void) {
    if (the_camera == nullptr) return "";
    return the_camera->camera_id;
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
        // if the camera is USBselected_codes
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
            // set the focus callback
            the_camera->on_focus_warn_callback(std::bind(&camera_connection_manager::on_focus_warn_callback,
                                                         this, std::placeholders::_1));
            the_camera->on_file_download_callback(std::bind(&camera_connection_manager::on_snapshot_callback,
                                                            this, std::placeholders::_1));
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
 * @brief take_snap_shot - takes a snap-shot using timed auto-focus.
 *
 * @return bool : true if successful and false otherwise.
 */
bool camera_connection_manager::take_snap_shot(void) {
    // set the current error check
    error_check = false;
    // set the current error message
    error_msg = "";
    // test if AF mode is set
    int af_mode = the_camera->get_focus_mode();
    // if there was an error
    if (af_mode == -1) {
        // set the current error check
        error_check = true;
        // set the current error message
        error_msg = *the_camera->get_error_message();
        return false;
    }
    // if the AF mode is not AF
    if (af_mode > 4 || af_mode < 2) {
        // set the current error check
        error_check = true;
        // set the current error message
        error_msg = "Error: Camera is not in an AF mode but in (" + std::to_string(af_mode) + ") mode.";
        return false;
    }
    // set shutter to half button down
    if (!the_camera->shutter_half_press_down() ) {
        // set the current error check
        error_check = true;
        // set the current error message
        error_msg = *the_camera->get_error_message();
        // set the shutter up
        the_camera->shutter_half_press_up();
        return false;
    }

    // Wait for in-focus callback
    {
        std::unique_lock<std::mutex> lock(focus_mutex);
        is_focus_warn = false;  // Reset focus status
        focus_cv.wait(lock, [this] { return is_focus_warn; });
        if (in_focus_warn_val != SCRSDK::CrWarningExt_AFStatusParam_Focused_AF_S &&
            in_focus_warn_val != SCRSDK::CrWarningExt_AFStatusParam_Focused_AF_C) {
            // set the current error check
            error_check = true;
            // set the current error message
            error_msg = "Error: Camera did not acquire focus. Try again. ";
            // wait a moment before releasing the half-press lock
            std::this_thread::sleep_for(30ms);
            // release the half-press lock
            if (!the_camera->shutter_half_press_up() ) {
                // set the current error message
                error_msg += *the_camera->get_error_message();
            }
            return false;
        }
    }

    // set the shutter full down
    if(!the_camera->shutter_down()) {
        // set the current error check
        error_check = true;
        // set the current error message
        error_msg = *the_camera->get_error_message();
    }
    // wait for file download
    {
        // lock the snapshot mutex
        std::unique_lock<std::mutex> lock(snap_mutex);
        // Reset snap status
        is_snap_done = false;
        snapshot_filepath = "";
        // wait for notification from either the on download callback or the timer
        snap_cv.wait(lock, [this] { return is_snap_done; });
        // if the path is empty
        if (snapshot_filepath.empty()) {
            // set the current error check
            error_check = true;
            // set the current error message
            error_msg = "Error: Failed to capture snapshot path. ";
        }
    }
    // shutter up
    if (!the_camera->shutter_up() ) {
        // set the current error check
        error_check = true;
        // set the current error message
        error_msg = *the_camera->get_error_message();
    }
    // wait a moment before releasing the half-press lock
    std::this_thread::sleep_for(30ms);
    // release the half-press lock
    if (!the_camera->shutter_half_press_up() ) {
        // set the current error check
        error_check = true;
        // set the current error message
        error_msg = *the_camera->get_error_message();
    }
    // return state
    return !error_check;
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
        // live_view_image_gray->create(decoded_img.size(), CV_8UC1);
    }
    // copy the image data to the local live-view image
    decoded_img.copyTo(*live_view_image);
    // copy to grayscale
    // cv::cvtColor(decoded_img, *live_view_image_gray, cv::COLOR_BGR2GRAY);
    // return success
    return true;
}

// applies Variance of the Laplacian method to compute focus performance
double camera_connection_manager::measure_focus_performance(void) {
    /*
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
    */
    return 0.0;
}

// Function to estimate focus acquisition time using ROS
double camera_connection_manager::estimate_focus_acquisition_time(double focus_threshold,
                                                                  unsigned int max_attempts,
                                                                  double sample_delay_msecs) {
    // set the current error check
    error_check = false;
    // set the current error message
    error_msg = "";
    // the previous focus measurement
    double previous_focus = 0.0;
    double focus_change = 0.0;
    // the attempt counter
    int attempt = 0;

    while (attempt < max_attempts) {
        // update the liveview image
        if (!update_live_view_image()) {
            return -1.0;
        }
        // Measure the current focus performance
        double current_focus = measure_focus_performance();
        cli::tout << "Curr focus " << current_focus << "\n";

        // Calculate the change in focus
        focus_change = std::abs(current_focus - previous_focus);
        cli::tout << "Focus change " << focus_change << "\n";

        // Check if focus change is below the threshold, indicating stabilization
        if ((focus_change < focus_threshold) && (attempt > 0)) {
            break; // Focus achieved
        }

        // Update previous focus measure and attempt count
        previous_focus = current_focus;
        attempt++;

        // Wait for the specified delay before the next check
        std::this_thread::sleep_for(std::chrono::duration<double>(sample_delay_msecs));
    }
    // return the performance
    return focus_change;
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
 * @brief set_snap_shot_file_download_callback - ets the callback functions that respond
 * whenever the camera device takes a snap-shot and produces a file download.
 * @param on_downld : the callback that conveys the file download path
 */
void camera_connection_manager::set_snap_shot_file_download_callback(CallbackStringType on_downld) {
    // if the camera has been created
    if (the_camera != nullptr) {
        // set the callback function
        the_camera->on_file_download_callback(on_downld);
    }
}

/**
 * @brief get_camera_properties_json - gets the camera properties as a JSON string
 * dump.
 * @return std::string - the properties JSON string dump
 */
std::string camera_connection_manager::get_camera_properties_json(void) {
    // set the current error check
    error_check = false;
    // set the current error message
    error_msg = "";
    // get the property map
    JSONPropertyMap * props = the_camera->get_selected_properties_as_json();
    // if there was an error
    if (the_camera->was_there_an_error()) {
        // set the current error check
        error_check = true;
        // set the current error message
        error_msg = *the_camera->get_error_message();
        return "";
    }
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
 * @brief does_camera_have_property - checks if the given key is in the property map
 * @param prop : the property key string
 * @return bool : true if the propery key exists, otherwise false
 */
bool camera_connection_manager::does_camera_have_property(const std::string & prop) {
    // get the property map
    JSONPropertyMap * all_props = the_camera->get_properties_json_object();
    // if the key exists
    return all_props->count(prop) > 0;
}

/**
 * @brief get_camera_properties_json - given a set of property keys, gets the camera
 * properties as a JSON string dump.
 * @param props : the json object of properties to get
 * @return std::string - the properties JSON string dump
 */
std::string camera_connection_manager::get_camera_properties_json(const json & props) {
    // define a json object
    json j_ob;
    // get the property map
    JSONPropertyMap * all_props = the_camera->get_selected_properties_as_json();
    // the return properties
    JSONPropertyMap props_ret;
    // get the key value pairs
    for (auto & [key, value] : props.items()) {
        // copy over the required property
        if (all_props->count(key)) props_ret[key] = (*all_props)[key];
    }
    // Populate the JSON object with the properties
    for (const auto& [title, property] : props_ret) {
        j_ob["properties"][title] = propertyToJson(property);
    }
    // return the JSON string
    return j_ob.dump();
}

/**
 * @brief get_camera_snap_properties_json - gets the camera properties as a JSON string
 * dump for snap metadata.
 * @return std::string - the properties JSON string dump
 */
std::string camera_connection_manager::get_camera_snap_properties_json(void) {
    // set the current error check
    error_check = false;
    // set the current error message
    error_msg = "";
    // get the property map
    JSONPropertyMap * props = the_camera->get_snap_properties_as_json();
    // if there was an error
    if (the_camera->was_there_an_error()) {
        // set the current error check
        error_check = true;
        // set the current error message
        error_msg = *the_camera->get_error_message();
        return "";
    }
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
 * @brief set_camera_properties_json - given a JSON string of properties, sets the
 * camera properties
 * @param props : JSON string of properties
 * @return bool : true on success, otherwise false
 */
bool camera_connection_manager::set_camera_properties_json(json & props) {
    // set the current error check
    error_check = false;
    // set the current error message
    error_msg = "";
    // define a property map
    JSONPropertyMap prop_map;
    // for each property
    for (auto& prop : props.items()) {
        // define a property object
        Property p;
        // get the property as JSON
        json pr = prop.value();
        // get the property value
        if (!PropertyFromJson(p, pr) ) {
            // set the current error check
            error_check = true;
            // set the current error message
            error_msg = "Error: the property JSON " + pr.dump() + " is not complete. Requires: \"name\", \"value\", \"value_readable\".";
            return false;
        }
        // set in the property map
        prop_map[prop.key()] = p;
    }
    // set the properties in the camera
    if (!the_camera->set_properties(prop_map)) {
        // set the current error check
        error_check = true;
        // set the current error message
        error_msg = *the_camera->get_error_message();
        return false;
    }
    return true;
}

/**
 * @brief set_camera_properties_recursive_json - given a JSON object of properties, sets
 * the writable camera properties, and properties that become writable
 * @param props : JSON of properties
 * @return bool : true on success, otherwise false
 */
bool camera_connection_manager::set_camera_properties_recursive_json(json & props) {
    // set the current error check
    error_check = false;
    // set the current error message
    error_msg = "";
    // define a property map
    JSONPropertyMap prop_map;
    // for each property
    for (auto& prop : props.items()) {
        // define a property object
        Property p;
        // get the property as JSON
        json pr = prop.value();
        // get the property value
        if (!PropertyFromJson(p, pr) ) {
            // set the current error check
            error_check = true;
            // set the current error message
            error_msg = "Error: the property JSON " + pr.dump() + " is not complete. Requires: \"name\", \"value\", \"value_readable\".";
            return false;
        }
        // set in the property map
        prop_map[prop.key()] = p;
    }
    // get the current camera properties
    JSONPropertyMap * cam_props = the_camera->get_selected_properties_as_json();
    // define a map for writable properties
    JSONPropertyMap writable_props;
    // extract the writable properties
    extract_writable_properties(prop_map, cam_props, writable_props);
    // while the writable properties is not empty
    while (!writable_props.empty()) {
        // set these writable properties
        if (!the_camera->set_properties_simple(writable_props) ) {
            // set the current error check
            error_check = true;
            // set the current error message
            error_msg = *the_camera->get_error_message();
            return false;
        }
        // sleep for a moment
        std::this_thread::sleep_for(1s);
        // get the properties after this change
        cam_props = the_camera->get_selected_properties_as_json();
        // clear writable
        writable_props.clear();
        // extract the writable properties
        extract_writable_properties(prop_map, cam_props, writable_props);
    }
    // if the original property map is not empty
    if (!prop_map.empty()) {
        // set the current error check
        error_check = true;
        // set the current error message
        error_msg = "The following properties were not writable: ";
        // Populate the JSON object with the properties
        for (const auto& [title, property] : prop_map) {
            error_msg += property.name + " key(" + title + "), ";
        }
        return false;
    }
    //
    return true;
}


/**
 * @brief undo_properties - attempts to undo the most recent property change.
 * @return bool : true if successful, false otherwise
 */
bool camera_connection_manager::undo_properties(void) {
    // set the current error check
    error_check = false;
    // set the current error message
    error_msg = "";
    // set the properties inthe camera
    if (!the_camera->undo_last_properties_change()) {
        // set the current error check
        error_check = false;
        // set the current error message
        error_msg = *the_camera->get_error_message();
        return false;
    }
    return true;
}

/**
 * @brief on_focus_warn_callback - the callback function to capture when the camera
 * has acquired a focus state
 * @param val : the focus state
 */
void camera_connection_manager::on_focus_warn_callback(unsigned int val) {
    // lock the focus mutex
    std::lock_guard<std::mutex> lock(focus_mutex);
    // set he focus warning state
    is_focus_warn = true;
    // set the value
    in_focus_warn_val = val;
    // notify the focus
    focus_cv.notify_one();
}

/**
 * @brief on_snapshot_callback - the method called when the camera has finished
 * dowloading the snapshot image
 * @param filepath : the filepath to the image
 */
void camera_connection_manager::on_snapshot_callback(std::string filepath) {
    // lock the snap mutex
    std::lock_guard<std::mutex> lock(snap_mutex);
    // set the snap state
    is_snap_done = true;
    // set the value
    snapshot_filepath = filepath;
    // notify the snap
    snap_cv.notify_one();
}

/**
 * @brief get_debug - returns the console debug messages from the camera object.
 * @return std::string : consol messages for debug
 */
std::string camera_connection_manager::get_debug(void) {
    // if the camera exists
    if (the_camera != nullptr) {
        // return any debug
        return the_camera->get_debug();
    }
    // return empty string
    return "";
}

/**
 * @brief download_settings_file - downloads a settings file from the camera
 * @param filepath : The path to where hte file will be downloaded
 * @param file_name : the file's name
 * @return bool : true if successful and false otherwise
 */
bool camera_connection_manager::download_settings_file(std::string filepath, std::string file_name) {
    // set the current error check
    error_check = false;
    // set the current error message
    error_msg = "";
    // if the camera cannot download a settings file
    if (!the_camera->download_settings_file(filepath, file_name)) {
        // set the current error check
        error_check = true;
        // set the current error message
        error_msg = *the_camera->get_error_message();
        return false;
    }
    return true;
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
    camera_model = "";
    camera_id = "";
    // set the default file path
    cli::text path = fs::current_path().native();
    save_path = path.data();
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
    // initialise the on file download callback
    on_file_download = nullptr;
    // on focus warn callback
    on_focus_warn = nullptr;
    selected_codes = nullptr;
    // initialise the available settings json
    available_settings = new JSONPropertyMap();
    // initialise the available settings json
    prev_available_settings = new JSONPropertyMap();
    // initialise the settings json for snap metadata
    snap_settings_meta = new JSONPropertyMap();
    // can't undo any properties yet
    can_undo_properties = false;
    // get the property code to name mapping
    make_property_code_mapping();
    // create the selected code list
    num_codes = create_select_property_code_list(&selected_codes);
    // the number of selected snap codes
    num_snap_codes = create_snap_property_code_list(&selected_snap_codes);
}

// destructor
slr_driver::~slr_driver(void) {
    // delete the json property converter
    delete available_settings;
    // delete the json property converter
    delete prev_available_settings;
    // delete the settings for snap
    delete snap_settings_meta;
    // delete the liveview data block
    delete liveview_data_block;
    // if the liveview buffer is not null
    if (liveview_buffer != nullptr) {
        // delete the buffer
        delete [] liveview_buffer;
    }
    if (selected_codes != nullptr) {
        delete [] selected_codes;
    }
}

/**
 * @brief set_save_path - sets the camera save-info to download files to the given path.
 * @param path : The file path
 * @return bool : true if successful and false otherwise
 */
bool slr_driver::set_save_path(std::string & path) {
    // set the error check
    error_check = false;
    error_msg = "";
    // set the save info via the SDK
    auto save_status = SCRSDK::SetSaveInfo(m_device_handle, const_cast<cli::text_char*>(path.c_str()),
                                           const_cast<cli::text_char*>(std::string("").c_str()), -1);
    // if the setting failed
    if (CR_FAILED(save_status)) {
        error_check = false;
        error_msg = "Error: Failed to set path " + path + " to the camera save info.";
        return false;
    }
    // update the save path
    save_path = path;
    return true;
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
    error_msg = "";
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
    // set the save path for file downloads from the camera
    set_save_path(save_path);
    return true;
}

bool slr_driver::disconnect() {
    // initialise the error check
    error_check = false;
    error_msg = "";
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
 * @brief load_properties_min - loads a cut-down set fo properties
 * @return bool : true if the properties were loaded successfully, false otherwise
 */
bool slr_driver::load_properties_min(void) {
    // initialise the error check
    error_check = false;
    error_msg = "";
    // the number of properties loaded
    int32_t nprop = 0;
    // the porperty list raw
    SCRSDK::CrDeviceProperty * prop_list = nullptr;
    // get the properties
    SCRSDK::CrError status = SCRSDK::GetSelectDeviceProperties(m_device_handle, num_codes, selected_codes, &prop_list, &nprop);
    // ifthe property load failed
    if (CR_FAILED(status)) {
        // set the error state
        error_check = true;
        error_msg = "Error: Failed to get device properties.\n";
        return false;
    }
    // make sure the property list is not null
    if (prop_list == nullptr) {
        // set the error state
        error_check = true;
        error_msg = "Error: The device returned a null properties list.\n";
        return false;
    }
    // for each property in the list
    for (int32_t i = 0; i < nprop; i++) {
        // get the property
        auto prop = prop_list[i];
        // get the code
        uint32_t code = prop.GetCode();
        //cli::tout << code << "\n";
        // get the property name
        std::string prop_name = enumMap[code];
        // get the key version
        std::string prop_key = string_to_key(prop_name);
        // select based on property code
        switch (code) {
            case SCRSDK::CrDeviceProperty_FNumber: {
                // create JSON-ify property
                (*available_settings)[prop_key].name = prop_name;
                // set the property type
                (*available_settings)[prop_key].data_type = prop.GetValueType();
                // define a property entry object
                cli::PropertyValueEntry<uint16_t> prop_e;
                // set the property entry
                set_property_entry<uint16_t>(prop_e, prop);
                // copy over the entry to a JSON-ify property
                copyPropertyValueEntryToProperty<uint16_t>((*available_settings)[prop_key], prop_e, cli::format_f_number);
                // break the case
                break;
            }
            case SCRSDK::CrDeviceProperty_ShutterSpeed: {
                // create JSON-ify property
                (*available_settings)[prop_key].name = prop_name;
                // set the property type
                (*available_settings)[prop_key].data_type = prop.GetValueType();
                // define a property entry object
                cli::PropertyValueEntry<uint32_t> prop_e;
                // set the property entry
                set_property_entry<uint32_t>(prop_e, prop);
                // copy over the entry to a JSON-ify property
                copyPropertyValueEntryToProperty<uint32_t>((*available_settings)[prop_key], prop_e, cli::format_shutter_speed);
                // break the case
                break;
            }
            case SCRSDK::CrDeviceProperty_ExtendedShutterSpeed: {
                // create JSON-ify property
                (*available_settings)[prop_key].name = prop_name;
                // set the property type
                (*available_settings)[prop_key].data_type = prop.GetValueType();
                // define a property entry object
                cli::PropertyValueEntry<uint64_t> prop_e;
                // set the property entry
                set_property_entry<uint64_t>(prop_e, prop);
                // copy over the entry to a JSON-ify property
                copyPropertyValueEntryToProperty<uint64_t>((*available_settings)[prop_key], prop_e, cli::format_extended_shutter_speed);
                // break the case
                break;
            }
            case SCRSDK::CrDeviceProperty_WhiteBalance: {
                // create JSON-ify property
                (*available_settings)[prop_key].name = prop_name;
                // set the property type
                (*available_settings)[prop_key].data_type = prop.GetValueType();
                // define a property entry object
                cli::PropertyValueEntry<uint16_t> prop_e;
                // set the property entry
                set_property_entry<uint16_t>(prop_e, prop);
                // copy over the entry to a JSON-ify property
                copyPropertyValueEntryToProperty<uint16_t>((*available_settings)[prop_key], prop_e, cli::format_white_balance);
                // break the case
                break;
            }
            case SCRSDK::CrDeviceProperty_WhiteBalanceTint: {
                // create JSON-ify property
                (*available_settings)[prop_key].name = prop_name;
                // set the property type
                (*available_settings)[prop_key].data_type = prop.GetValueType();
                // define a property entry object
                cli::PropertyValueEntry<int8_t> prop_e;
                // set the property entry
                set_property_entry<int8_t>(prop_e, prop);
                // copy over the entry to a JSON-ify property
                copyPropertyValueEntryToProperty<int8_t>((*available_settings)[prop_key], prop_e, format_generic<int8_t>);
                (*available_settings)[prop_key].step = (uint64_t)(*available_settings)[prop_key].possible_values.back();
                // break the case
                break;
            }
            case SCRSDK::CrDeviceProperty_IsoSensitivity: {
                // create JSON-ify property
                (*available_settings)[prop_key].name = prop_name;
                // set the property type
                (*available_settings)[prop_key].data_type = prop.GetValueType();
                // define a property entry object
                cli::PropertyValueEntry<uint32_t> prop_e;
                // set the property entry
                set_property_entry<uint32_t>(prop_e, prop);
                // copy over the entry to a JSON-ify property
                copyPropertyValueEntryToProperty<uint32_t>((*available_settings)[prop_key], prop_e, cli::format_iso_sensitivity);
                // break the case
                break;
            }
            case SCRSDK::CrDeviceProperty_IsoAutoMinShutterSpeedMode: {
                // create JSON-ify property
                (*available_settings)[prop_key].name = prop_name;
                // set the property type
                (*available_settings)[prop_key].data_type = prop.GetValueType();
                // define a property entry object
                cli::PropertyValueEntry<uint8_t> prop_e;
                // set the property entry
                set_property_entry<uint8_t>(prop_e, prop);
                // copy over the entry to a JSON-ify property
                copyPropertyValueEntryToProperty<uint8_t>((*available_settings)[prop_key], prop_e, format_iso_auto_min_mode);
                // break the case
                break;
            }
            case SCRSDK::CrDeviceProperty_IsoAutoMinShutterSpeedManual: {
                // create JSON-ify property
                (*available_settings)[prop_key].name = prop_name;
                // set the property type
                (*available_settings)[prop_key].data_type = prop.GetValueType();
                // define a property entry object
                cli::PropertyValueEntry<uint64_t> prop_e;
                // set the property entry
                set_property_entry<uint64_t>(prop_e, prop);
                // copy over the entry to a JSON-ify property
                copyPropertyValueEntryToProperty<uint64_t>((*available_settings)[prop_key], prop_e, cli::format_extended_shutter_speed);
                // break the case
                break;
            }
            case SCRSDK::CrDeviceProperty_IsoAutoMinShutterSpeedPreset : {
                // create JSON-ify property
                (*available_settings)[prop_key].name = prop_name;
                // set the property type
                (*available_settings)[prop_key].data_type = prop.GetValueType();
                // define a property entry object
                cli::PropertyValueEntry<uint8_t> prop_e;
                // set the property entry
                set_property_entry<uint8_t>(prop_e, prop);
                // copy over the entry to a JSON-ify property
                copyPropertyValueEntryToProperty<uint8_t>((*available_settings)[prop_key], prop_e, format_iso_auto_min_preset);
                // break the case
                break;
            }
            case SCRSDK::CrDeviceProperty_ExposureProgramMode: {
                // create JSON-ify property
                (*available_settings)[prop_key].name = prop_name;
                // set the property type
                (*available_settings)[prop_key].data_type = prop.GetValueType();
                // define a property entry object
                cli::PropertyValueEntry<uint32_t> prop_e;
                // set the property entry
                set_property_entry<uint32_t>(prop_e, prop);
                // copy over the entry to a JSON-ify property
                copyPropertyValueEntryToProperty<uint32_t>((*available_settings)[prop_key], prop_e, cli::format_exposure_program_mode);
                // break the case
                break;
            }
            case SCRSDK::CrDeviceProperty_FocusMode: {
                // create JSON-ify property
                (*available_settings)[prop_key].name = prop_name;
                // set the property type
                (*available_settings)[prop_key].data_type = prop.GetValueType();
                // define a property entry object
                cli::PropertyValueEntry<uint16_t> prop_e;
                // set the property entry
                set_property_entry<uint16_t>(prop_e, prop);
                // copy over the entry to a JSON-ify property
                copyPropertyValueEntryToProperty<uint16_t>((*available_settings)[prop_key], prop_e, cli::format_focus_mode);
                // break the case
                break;
            }
            case SCRSDK::CrDeviceProperty_FocusArea: {
                // create JSON-ify property
                (*available_settings)[prop_key].name = prop_name;
                // set the property type
                (*available_settings)[prop_key].data_type = prop.GetValueType();
                // define a property entry object
                cli::PropertyValueEntry<uint16_t> prop_e;
                // set the property entry
                set_property_entry<uint16_t>(prop_e, prop);
                // copy over the entry to a JSON-ify property
                copyPropertyValueEntryToProperty<uint16_t>((*available_settings)[prop_key], prop_e, cli::format_focus_area);
                // break the case
                break;
            }
            case SCRSDK::CrDeviceProperty_AspectRatio: {
                // create JSON-ify property
                (*available_settings)[prop_key].name = prop_name;
                // set the property type
                (*available_settings)[prop_key].data_type = prop.GetValueType();
                // define a property entry object
                cli::PropertyValueEntry<uint16_t> prop_e;
                // set the property entry
                set_property_entry<uint16_t>(prop_e, prop);
                // copy over the entry to a JSON-ify property
                copyPropertyValueEntryToProperty<uint16_t>((*available_settings)[prop_key], prop_e, format_aspect_ratio);
                // break the case
                break;
            }
            case SCRSDK::CrDeviceProperty_Colortemp: {
                // create JSON-ify property
                (*available_settings)[prop_key].name = prop_name;
                // set the property type
                (*available_settings)[prop_key].data_type = prop.GetValueType();
                // define a property entry object
                cli::PropertyValueEntry<uint16_t> prop_e;
                // set the property entry
                set_property_entry<uint16_t>(prop_e, prop);
                // copy over the entry to a JSON-ify property
                copyPropertyValueEntryToProperty<uint16_t>((*available_settings)[prop_key], prop_e, format_generic<uint16_t>);
                (*available_settings)[prop_key].step = (uint64_t)(*available_settings)[prop_key].possible_values.back();
                // break the case
                break;
            }
            case SCRSDK::CrDeviceProperty_StillImageQuality: {
                // create JSON-ify property
                (*available_settings)[prop_key].name = prop_name;
                // set the property type
                (*available_settings)[prop_key].data_type = prop.GetValueType();
                // define a property entry object
                cli::PropertyValueEntry<uint16_t> prop_e;
                // set the property entry
                set_property_entry<uint16_t>(prop_e, prop);
                // copy over the entry to a JSON-ify property
                copyPropertyValueEntryToProperty<uint16_t>((*available_settings)[prop_key], prop_e, format_still_image_quality);
                // break the case
                break;
            }
            case SCRSDK::CrDeviceProperty_ImageSize: {
                // create JSON-ify property
                (*available_settings)[prop_key].name = prop_name;
                // set the property type
                (*available_settings)[prop_key].data_type = prop.GetValueType();
                // define a property entry object
                cli::PropertyValueEntry<uint16_t> prop_e;
                // set the property entry
                set_property_entry<uint16_t>(prop_e, prop);
                // copy over the entry to a JSON-ify property
                copyPropertyValueEntryToProperty<uint16_t>((*available_settings)[prop_key], prop_e, format_image_size);
                // break the case
                break;
            }
            case SCRSDK::CrDeviceProperty_ExposureBiasCompensation: {
                // create JSON-ify property
                (*available_settings)[prop_key].name = prop_name;
                // set the property type
                (*available_settings)[prop_key].data_type = prop.GetValueType();
                // define a property entry object
                cli::PropertyValueEntry<int16_t> prop_e;
                // set the property entry
                set_property_entry<int16_t>(prop_e, prop);
                // copy over the entry to a JSON-ify property
                copyPropertyValueEntryToProperty<int16_t>((*available_settings)[prop_key], prop_e, format_exposure_bias_compensation);
                // break the case
                break;
            }
            case SCRSDK::CrDeviceProperty_DeviceOverheatingState: {
                // create JSON-ify property
                (*available_settings)[prop_key].name = prop_name;
                // set the property type
                (*available_settings)[prop_key].data_type = prop.GetValueType();
                // define a property entry object
                cli::PropertyValueEntry<int8_t> prop_e;
                // set the property entry
                set_property_entry<int8_t>(prop_e, prop);
                // copy over the entry to a JSON-ify property
                copyPropertyValueEntryToProperty<int8_t>((*available_settings)[prop_key], prop_e, format_overheating_state);
                break;
            }
            case SCRSDK::CrDeviceProperty_FocusPositionCurrentValue: {
                // create JSON-ify property
                (*available_settings)[prop_key].name = prop_name;
                // set the property type
                (*available_settings)[prop_key].data_type = prop.GetValueType();
                // define a property entry object
                cli::PropertyValueEntry<uint16_t> prop_e;
                // set the property entry
                set_property_entry<uint16_t>(prop_e, prop);
                // copy over the entry to a JSON-ify property
                copyPropertyValueEntryToProperty<uint16_t>((*available_settings)[prop_key], prop_e, format_generic<uint16_t>);
                (*available_settings)[prop_key].step = (uint64_t)(*available_settings)[prop_key].possible_values.back();
                break;
            }
            default:
                break;
        }
    }
    SCRSDK::ReleaseDeviceProperties(m_device_handle, prop_list);
    // was successful
    return true;
}

/**
 * @brief get_selected_properties_as_json - returns a property list of selected properties
 * according to the JSON schema at (./uml/camera_properties_json_schema.png), and for the
 * properties:
 *      Shutter Speed
 *      ISO
 *      F-Number
 *      Exposure (Compensation)
 *      Aspect Ratio
 *      White Balance (Mode)
 *      Color Temperature
 *      Image Quality
 *      Image Size
 *      Exp Program
 *      Focus Mode
 *
 * @return std::string : the JSON properties list
 */
JSONPropertyMap * slr_driver::get_selected_properties_as_json(void) {
    // set the error state
    error_check = false;
    error_msg = "";
    // back up the current settings
    prev_available_settings->clear(); (*prev_available_settings) = (*available_settings);
    // clear the JSON map
    available_settings->clear();
    // load the required properties
    load_properties_min();
    // can undo properties from here on
    can_undo_properties = true;
    // return a pointer to the avialable settings
    return available_settings;
}

bool slr_driver::load_snap_codes(void) {
    // initialise the error check
    error_check = false;
    error_msg = "";
    // the number of properties loaded
    int32_t nprop = 0;
    // the porperty list raw
    SCRSDK::CrDeviceProperty * prop_list = nullptr;
    // get the properties
    SCRSDK::CrError status = SCRSDK::GetSelectDeviceProperties(m_device_handle, num_snap_codes, selected_snap_codes, &prop_list, &nprop);
    // ifthe property load failed
    if (CR_FAILED(status)) {
        // set the error state
        error_check = true;
        error_msg = "Error: Failed to get device properties.\n";
        return false;
    }
    // make sure the property list is not null
    if (prop_list == nullptr) {
        // set the error state
        error_check = true;
        error_msg = "Error: The device returned a null properties list.\n";
        return false;
    }
    // for each property in the list
    for (int32_t i = 0; i < nprop; i++) {
        // get the property
        auto prop = prop_list[i];
        // get the code
        uint32_t code = prop.GetCode();
        //cli::tout << code << "\n";
        // get the property name
        std::string prop_name = enumMap[code];
        // get the key version
        std::string prop_key = string_to_key(prop_name);
        // select based on property code
        switch (code) {
        case SCRSDK::CrDeviceProperty_FNumber: {
            // create JSON-ify property
            (*snap_settings_meta)[prop_key].name = prop_name;
            // set the property type
            (*snap_settings_meta)[prop_key].data_type = prop.GetValueType();
            // define a property entry object
            cli::PropertyValueEntry<uint16_t> prop_e;
            // set the property entry
            set_property_entry<uint16_t>(prop_e, prop);
            // copy over the entry to a JSON-ify property
            copyPropertyValueEntryToProperty<uint16_t>((*snap_settings_meta)[prop_key], prop_e, cli::format_f_number);
            // break the case
            break;
        }
        case SCRSDK::CrDeviceProperty_ShutterSpeed: {
            // create JSON-ify property
            (*snap_settings_meta)[prop_key].name = prop_name;
            // set the property type
            (*snap_settings_meta)[prop_key].data_type = prop.GetValueType();
            // define a property entry object
            cli::PropertyValueEntry<uint32_t> prop_e;
            // set the property entry
            set_property_entry<uint32_t>(prop_e, prop);
            // copy over the entry to a JSON-ify property
            copyPropertyValueEntryToProperty<uint32_t>((*snap_settings_meta)[prop_key], prop_e, cli::format_shutter_speed);
            // break the case
            break;
        }
        case SCRSDK::CrDeviceProperty_ExtendedShutterSpeed: {
            // create JSON-ify property
            (*snap_settings_meta)[prop_key].name = prop_name;
            // set the property type
            (*snap_settings_meta)[prop_key].data_type = prop.GetValueType();
            // define a property entry object
            cli::PropertyValueEntry<uint64_t> prop_e;
            // set the property entry
            set_property_entry<uint64_t>(prop_e, prop);
            // copy over the entry to a JSON-ify property
            copyPropertyValueEntryToProperty<uint64_t>((*snap_settings_meta)[prop_key], prop_e, cli::format_extended_shutter_speed);
            // break the case
            break;
        }
        case SCRSDK::CrDeviceProperty_WhiteBalance: {
            // create JSON-ify property
            (*snap_settings_meta)[prop_key].name = prop_name;
            // set the property type
            (*snap_settings_meta)[prop_key].data_type = prop.GetValueType();
            // define a property entry object
            cli::PropertyValueEntry<uint16_t> prop_e;
            // set the property entry
            set_property_entry<uint16_t>(prop_e, prop);
            // copy over the entry to a JSON-ify property
            copyPropertyValueEntryToProperty<uint16_t>((*snap_settings_meta)[prop_key], prop_e, cli::format_white_balance);
            // break the case
            break;
        }
        case SCRSDK::CrDeviceProperty_WhiteBalanceTint: {
            // create JSON-ify property
            (*snap_settings_meta)[prop_key].name = prop_name;
            // set the property type
            (*snap_settings_meta)[prop_key].data_type = prop.GetValueType();
            // define a property entry object
            cli::PropertyValueEntry<int8_t> prop_e;
            // set the property entry
            set_property_entry<int8_t>(prop_e, prop);
            // copy over the entry to a JSON-ify property
            copyPropertyValueEntryToProperty<int8_t>((*snap_settings_meta)[prop_key], prop_e, format_generic<int8_t>);
            (*snap_settings_meta)[prop_key].step = (uint64_t)(*snap_settings_meta)[prop_key].possible_values.back();
            // break the case
            break;
        }
        case SCRSDK::CrDeviceProperty_IsoSensitivity: {
            // create JSON-ify property
            (*snap_settings_meta)[prop_key].name = prop_name;
            // set the property type
            (*snap_settings_meta)[prop_key].data_type = prop.GetValueType();
            // define a property entry object
            cli::PropertyValueEntry<uint32_t> prop_e;
            // set the property entry
            set_property_entry<uint32_t>(prop_e, prop);
            // copy over the entry to a JSON-ify property
            copyPropertyValueEntryToProperty<uint32_t>((*snap_settings_meta)[prop_key], prop_e, cli::format_iso_sensitivity);
            // break the case
            break;
        }
        case SCRSDK::CrDeviceProperty_IsoAutoMinShutterSpeedMode: {
            // create JSON-ify property
            (*snap_settings_meta)[prop_key].name = prop_name;
            // set the property type
            (*snap_settings_meta)[prop_key].data_type = prop.GetValueType();
            // define a property entry object
            cli::PropertyValueEntry<uint8_t> prop_e;
            // set the property entry
            set_property_entry<uint8_t>(prop_e, prop);
            // copy over the entry to a JSON-ify property
            copyPropertyValueEntryToProperty<uint8_t>((*snap_settings_meta)[prop_key], prop_e, format_iso_auto_min_mode);
            // break the case
            break;
        }
        case SCRSDK::CrDeviceProperty_IsoAutoMinShutterSpeedManual: {
            // create JSON-ify property
            (*snap_settings_meta)[prop_key].name = prop_name;
            // set the property type
            (*snap_settings_meta)[prop_key].data_type = prop.GetValueType();
            // define a property entry object
            cli::PropertyValueEntry<uint64_t> prop_e;
            // set the property entry
            set_property_entry<uint64_t>(prop_e, prop);
            // copy over the entry to a JSON-ify property
            copyPropertyValueEntryToProperty<uint64_t>((*snap_settings_meta)[prop_key], prop_e, cli::format_extended_shutter_speed);
            // break the case
            break;
        }
        case SCRSDK::CrDeviceProperty_IsoAutoMinShutterSpeedPreset : {
            // create JSON-ify property
            (*snap_settings_meta)[prop_key].name = prop_name;
            // set the property type
            (*snap_settings_meta)[prop_key].data_type = prop.GetValueType();
            // define a property entry object
            cli::PropertyValueEntry<uint8_t> prop_e;
            // set the property entry
            set_property_entry<uint8_t>(prop_e, prop);
            // copy over the entry to a JSON-ify property
            copyPropertyValueEntryToProperty<uint8_t>((*snap_settings_meta)[prop_key], prop_e, format_iso_auto_min_preset);
            // break the case
            break;
        }
        case SCRSDK::CrDeviceProperty_ExposureProgramMode: {
            // create JSON-ify property
            (*snap_settings_meta)[prop_key].name = prop_name;
            // set the property type
            (*snap_settings_meta)[prop_key].data_type = prop.GetValueType();
            // define a property entry object    // get the properties
            SCRSDK::CrError status = SCRSDK::GetSelectDeviceProperties(m_device_handle, num_snap_codes, selected_snap_codes, &prop_list, &nprop);
            // ifthe property load failed
            if (CR_FAILED(status)) {
                // set the error state
                error_check = true;
                error_msg = "Error: Failed to get device properties.\n";
                return false;
            }
            cli::PropertyValueEntry<uint32_t> prop_e;
            // set the property entry
            set_property_entry<uint32_t>(prop_e, prop);
            // copy over the entry to a JSON-ify property
            copyPropertyValueEntryToProperty<uint32_t>((*snap_settings_meta)[prop_key], prop_e, cli::format_exposure_program_mode);
            // break the case
            break;
        }
        case SCRSDK::CrDeviceProperty_FocusMode: {
            // create JSON-ify property
            (*snap_settings_meta)[prop_key].name = prop_name;
            // set the property type
            (*snap_settings_meta)[prop_key].data_type = prop.GetValueType();
            // define a property entry object
            cli::PropertyValueEntry<uint16_t> prop_e;
            // set the property entry
            set_property_entry<uint16_t>(prop_e, prop);
            // copy over the entry to a JSON-ify property
            copyPropertyValueEntryToProperty<uint16_t>((*snap_settings_meta)[prop_key], prop_e, cli::format_focus_mode);
            // break the case
            break;
        }
        case SCRSDK::CrDeviceProperty_FocusArea: {
            // create JSON-ify property
            (*snap_settings_meta)[prop_key].name = prop_name;
            // set the property type
            (*snap_settings_meta)[prop_key].data_type = prop.GetValueType();
            // define a property entry object
            cli::PropertyValueEntry<uint16_t> prop_e;
            // set the property entry
            set_property_entry<uint16_t>(prop_e, prop);
            // copy over the entry to a JSON-ify property
            copyPropertyValueEntryToProperty<uint16_t>((*snap_settings_meta)[prop_key], prop_e, cli::format_focus_area);
            // break the case
            break;
        }
        case SCRSDK::CrDeviceProperty_AspectRatio: {
            // create JSON-ify property
            (*snap_settings_meta)[prop_key].name = prop_name;
            // set the property type
            (*snap_settings_meta)[prop_key].data_type = prop.GetValueType();
            // define a property entry object
            cli::PropertyValueEntry<uint16_t> prop_e;
            // set the property entry
            set_property_entry<uint16_t>(prop_e, prop);
            // copy over the entry to a JSON-ify property
            copyPropertyValueEntryToProperty<uint16_t>((*snap_settings_meta)[prop_key], prop_e, format_aspect_ratio);
            // break the case
            break;
        }
        case SCRSDK::CrDeviceProperty_Colortemp: {
            // create JSON-ify property
            (*snap_settings_meta)[prop_key].name = prop_name;
            // set the property type
            (*snap_settings_meta)[prop_key].data_type = prop.GetValueType();
            // define a property entry object
            cli::PropertyValueEntry<uint16_t> prop_e;
            // set the property entry
            set_property_entry<uint16_t>(prop_e, prop);
            // copy over the entry to a JSON-ify property
            copyPropertyValueEntryToProperty<uint16_t>((*snap_settings_meta)[prop_key], prop_e, format_generic<uint16_t>);
            (*snap_settings_meta)[prop_key].step = (uint64_t)(*snap_settings_meta)[prop_key].possible_values.back();
            // break the case
            break;
        }
        case SCRSDK::CrDeviceProperty_StillImageQuality: {
            // create JSON-ify property
            (*snap_settings_meta)[prop_key].name = prop_name;
            // set the property type
            (*snap_settings_meta)[prop_key].data_type = prop.GetValueType();
            // define a property entry object
            cli::PropertyValueEntry<uint16_t> prop_e;
            // set the property entry
            set_property_entry<uint16_t>(prop_e, prop);
            // copy over the entry to a JSON-ify property
            copyPropertyValueEntryToProperty<uint16_t>((*snap_settings_meta)[prop_key], prop_e, format_still_image_quality);
            // break the case
            break;
        }
        case SCRSDK::CrDeviceProperty_ImageSize: {
            // create JSON-ify property
            (*snap_settings_meta)[prop_key].name = prop_name;
            // set the property type
            (*snap_settings_meta)[prop_key].data_type = prop.GetValueType();
            // define a property entry object
            cli::PropertyValueEntry<uint16_t> prop_e;
            // set the property entry
            set_property_entry<uint16_t>(prop_e, prop);
            // copy over the entry to a JSON-ify property
            copyPropertyValueEntryToProperty<uint16_t>((*snap_settings_meta)[prop_key], prop_e, format_image_size);
            // break the case
            break;
        }
        case SCRSDK::CrDeviceProperty_ExposureBiasCompensation: {
            // create JSON-ify property
            (*snap_settings_meta)[prop_key].name = prop_name;
            // set the property type
            (*snap_settings_meta)[prop_key].data_type = prop.GetValueType();
            // define a property entry object
            cli::PropertyValueEntry<int16_t> prop_e;
            // set the property entry
            set_property_entry<int16_t>(prop_e, prop);
            // copy over the entry to a JSON-ify property
            copyPropertyValueEntryToProperty<int16_t>((*snap_settings_meta)[prop_key], prop_e, format_exposure_bias_compensation);
            // break the case
            break;
        }
        case SCRSDK::CrDeviceProperty_DeviceOverheatingState: {
            // create JSON-ify property
            (*snap_settings_meta)[prop_key].name = prop_name;
            // set the property type
            (*snap_settings_meta)[prop_key].data_type = prop.GetValueType();
            // define a property entry object
            cli::PropertyValueEntry<int8_t> prop_e;
            // set the property entry
            set_property_entry<int8_t>(prop_e, prop);
            // copy over the entry to a JSON-ify property
            copyPropertyValueEntryToProperty<int8_t>((*snap_settings_meta)[prop_key], prop_e, format_overheating_state);
            break;
        }
        case SCRSDK::CrDeviceProperty_FocusPositionCurrentValue: {
            // create JSON-ify property
            (*snap_settings_meta)[prop_key].name = prop_name;
            // set the property type
            (*snap_settings_meta)[prop_key].data_type = prop.GetValueType();
            // define a property entry object
            cli::PropertyValueEntry<uint16_t> prop_e;
            // set the property entry
            set_property_entry<uint16_t>(prop_e, prop);
            // copy over the entry to a JSON-ify property
            copyPropertyValueEntryToProperty<uint16_t>((*snap_settings_meta)[prop_key], prop_e, format_generic<uint16_t>);
            (*snap_settings_meta)[prop_key].step = (uint64_t)(*snap_settings_meta)[prop_key].possible_values.back();
            break;
        }
        default:
            break;
        }
    }
    SCRSDK::ReleaseDeviceProperties(m_device_handle, prop_list);
    // was successful
    return true;
}

/**
 * @brief get_snap_properties_as_json - returns a property list of selected properties
 * to display in the snap metadata.
 *
 * @return JSONPropertyMap : the property map
 */
JSONPropertyMap * slr_driver::get_snap_properties_as_json(void) {
    // set the error state
    error_check = false;
    error_msg = "";
    // clear the JSON map
    snap_settings_meta->clear();
    // load the snap codes
    load_snap_codes();
    return snap_settings_meta;
}

/**
 * @brief get_focus_mode - gets just the focus mode
 * @return int : the focus mode or -1 if error
 */
int slr_driver::get_focus_mode(void) {
    // define the focus mode key
    CrInt32u f_mode_key[] = { SCRSDK::CrDeviceProperty_FocusMode };
    // the number of properties loaded
    int32_t nprop = 0;
    // the porperty list raw
    SCRSDK::CrDeviceProperty * prop_list = nullptr;
    // get the properties
    SCRSDK::CrError status = SCRSDK::GetSelectDeviceProperties(m_device_handle, 1, f_mode_key, &prop_list, &nprop);
    // ifthe property load failed
    if (CR_FAILED(status)) {
        // set the error state
        error_check = true;
        error_msg = "Error: Failed to get Focus Mode.\n";
        return -1;
    }
    // get the current value
    int retVal = (int)prop_list[0].GetCurrentValue();
    // release the property list
    SCRSDK::ReleaseDeviceProperties(m_device_handle, prop_list);
    // return the value
    return retVal;
}

/**
 * @brief undo_last_properties_change - restores the previous property settings if
 * the property settings can be undone.
 * @return bool : true is successful, otherwise false
 */
bool slr_driver::undo_last_properties_change(void) {
    // set the error state
    error_check = false;
    error_msg = "";
    // if cannot undo
    if (!can_undo_properties) {
        // set the error state
        error_check = true;
        error_msg = "Warning: There are no previous properties yet.";
        return false;
    }
    // define a properties map for previously only writable
    JSONPropertyMap writable_props;
    // for properties in previous
    for (const auto & pair : (*prev_available_settings)) {
        // if the property was writable
        if (pair.second.writable) {
            writable_props[pair.first] = pair.second;
        }
    }
    // attempt to set the properties
    return set_properties(writable_props);
}

/**
 * @brief shutter_half_press_down - sets the shutter in half press down in auto focus.
 * @return bool : true if successful and false otherwise
 * @pre camera must in AF mode
 * @post must be succeeded by this->shutter_full_press_up();
 */
bool slr_driver::shutter_half_press_down(void) {
    // set the error state
    error_check = false;
    error_msg = "";
    // Shutter Half Press down
    SCRSDK::CrDeviceProperty prop;
    prop.SetCode(SCRSDK::CrDevicePropertyCode::CrDeviceProperty_S1);
    prop.SetCurrentValue(SCRSDK::CrLockIndicator::CrLockIndicator_Locked);
    prop.SetValueType(SCRSDK::CrDataType::CrDataType_UInt16);
    SCRSDK::CrError err = SCRSDK::SetDeviceProperty(m_device_handle, &prop);
    //cli::tout << "Shutter half down " << err << "\n";
    if (CR_FAILED(err)) {
        // set the error state
        error_check = true;
        error_msg = "Error: Failed at shutter half-press down code =" + std::to_string(err);
        return false;
    }
    return true;
}

/**
 * @brief shutter_half_press_up - sets the shutter in half press up in auto focus.
 * @return bool : true if successful and false otherwise
 * @pre camera must in AF mode and this->shutter_half_press_down() has been called.
 */
bool slr_driver::shutter_half_press_up(void) {
    // set the error state
    error_check = false;
    error_msg = "";
    // Shutter half press up
    SCRSDK::CrDeviceProperty prop;
    prop.SetCode(SCRSDK::CrDevicePropertyCode::CrDeviceProperty_S1);
    prop.SetCurrentValue(SCRSDK::CrLockIndicator::CrLockIndicator_Unlocked);
    prop.SetValueType(SCRSDK::CrDataType::CrDataType_UInt16);
    SCRSDK::CrError err = SCRSDK::SetDeviceProperty(m_device_handle, &prop);
    //cli::tout << "Shutter half up " << err << "\n";
    if (CR_FAILED(err)) {
        // set the error state
        error_check = true;
        error_msg = "Error: Failed at shutter half-press up code =" + std::to_string(err);
        return false;
    }
    return true;
}

/**
 * @brief shutter_down - sets the shutter down in single snapshot.
 * @return bool : true if successful and false otherwise
 * @post must be succeeded by this->shutter_up()
 */
bool slr_driver::shutter_down(void) {
    // set the error state
    error_check = false;
    error_msg = "";
    // set the shutter down
    SCRSDK::CrError err = SCRSDK::SendCommand(m_device_handle, SCRSDK::CrCommandId::CrCommandId_Release,
                        SCRSDK::CrCommandParam::CrCommandParam_Down);
    //cli::tout << "Shutter down " << err << "\n";
    if (CR_FAILED(err)) {
        // set the error state
        error_check = true;
        error_msg = "Error: Failed at shutter full down code =" + std::to_string(err);
        return false;
    }
    return true;
}

/**
 * @brief shutter_up - sets the shutter up in single snapshot.
 * @return bool : true if successful and false otherwise
 * @pre must succeed this->shutter_down()
 */
bool slr_driver::shutter_up(void) {
    // set the error state
    error_check = false;
    error_msg = "";
    // set the shutter up
    SCRSDK::CrError err = SCRSDK::SendCommand(m_device_handle, SCRSDK::CrCommandId::CrCommandId_Release,
                        SCRSDK::CrCommandParam::CrCommandParam_Up);
    //cli::tout << "Shutter up " << err << "\n";
    if (CR_FAILED(err)) {
        // set the error state
        error_check = true;
        error_msg = "Error: Failed at shutter full up code =" + std::to_string(err);
        return false;
    }
    return true;
}

/**
 * @brief set_properties - given a property map, sets the property in the camera if the property
 * is writable.
 * @param props : the map of properties
 * @return bool : true id successful, otherwise false
 */
bool slr_driver::set_properties(JSONPropertyMap & props) {
    // initialise the error check
    error_check = false;
    error_msg = "";
    // the number of properties loaded
    int32_t nprop = 0;
    // the porperty list raw
    SCRSDK::CrDeviceProperty * prop_list = nullptr;
    // get the properties
    SCRSDK::CrError status = SCRSDK::GetDeviceProperties(m_device_handle, &prop_list, &nprop);
    // ifthe property load failed
    if (CR_FAILED(status)) {
        // set the error state
        error_check = true;
        error_msg = "Error: While setting properties, failed to get device properties.\n";
        return false;
    }
    // make sure the property list is not null
    if (prop_list == nullptr) {
        // set the error state
        error_check = true;
        error_msg = "Error: While setting properties, the device returned a null properties list.\n";
        return false;
    }
    // define a code property map
    std::map<uint32_t, SCRSDK::CrDeviceProperty*> property_map;
    // for each property in the list
    for (int32_t i = 0; i < nprop; i++) {
        // get the code
        uint32_t code = prop_list[i].GetCode();
        // set in map
        property_map[code] = &prop_list[i];
    }
    // for each property to be set
    for (const auto& pair : props) {
        // get the property code
        uint32_t code = reverse_code_lookup(enumMap, pair.first, string_to_key);
        // make sure the code is defined
        if (code != 0 && property_map.find(code) != property_map.end()) {
            // get the SDK property
            SCRSDK::CrDeviceProperty * sdk_prop = property_map[code];
            // if the property is still writable
            if (sdk_prop->IsSetEnableCurrentValue()) {
                // define a device property for setting
                SCRSDK::CrDeviceProperty set_prop;
                // set the code
                set_prop.SetCode(code);
                // the value
                set_prop.SetCurrentValue((CrInt64u)pair.second.value);
                // set the value type
                set_prop.SetValueType(sdk_prop->GetValueType());
                // set the property in the camera
                SCRSDK::CrError err = SCRSDK::SetDeviceProperty(m_device_handle, &set_prop);
                // ifthe property set failed
                if (CR_FAILED(err)) {
                    // set the error state
                    error_check = true;
                    error_msg += "Failed to set property called " + pair.first + "; ";
                }
            } else {
                // set the error state
                error_check = true;
                error_msg += "Property called " + pair.first + " was not writable; ";
            }
        } else {
            // set the error state
            error_check = true;
            error_msg += "Could not find property code for " + pair.first + "; ";
        }
    }
    // return the error state
    return !error_check;
}

/**
 * @brief set_properties - given a property map, sets the property in the camera without
 * checking if the property is writable
 * @param props : the map of properties
 * @return bool : true id successful, otherwise false
 * @pre properties are writable
 */
bool slr_driver::set_properties_simple(JSONPropertyMap & props) {
    // initialise the error check
    error_check = false;
    error_msg = "";
    // for each property to be set
    for (const auto & pair : props) {
        // cli::tout << "Got here " << pair.first << " " << pair.second.value << "\n";
        // get the property code
        uint32_t code = reverse_code_lookup(enumMap, pair.first, string_to_key);
        // define a device property for setting
        SCRSDK::CrDeviceProperty set_prop;
        // set the code
        set_prop.SetCode(code);
        // the value
        set_prop.SetCurrentValue((CrInt64u)pair.second.value);
        // set the value type
        set_prop.SetValueType(pair.second.data_type);
        // set the property in the camera
        SCRSDK::CrError err = SCRSDK::SetDeviceProperty(m_device_handle, &set_prop);
        // ifthe property set failed
        if (CR_FAILED(err)) {
            // set the error state
            error_check = true;
            error_msg += "Failed to set property called " + pair.first + "; ";
        }
    }
    // return the error state
    return !error_check;
}

/**
 * @brief get_debug - returns the console debug messages and flushes the
 * debug stream.
 * @return std::string : consol messages for debug
 */
std::string slr_driver::get_debug(void) {
    // set the string
    std::string retStr = tout_stream.str();
    // clear the stream
    tout_stream.str("");
    // return the string
    return retStr;
}

/**
 * @brief download_settings_file - downloads a settings file from the camera
 * @param filepath : The path to where hte file will be downloaded
 * @param file_name : the file's name
 * @return bool : true if successful and false otherwise
 */
bool slr_driver::download_settings_file(std::string filepath, std::string file_name) {
    // set the current error check
    error_check = false;
    // set the current error message
    error_msg = "";
    // attempt to download the settings file
    auto err = SCRSDK::DownloadSettingFile(m_device_handle, SCRSDK::CrDownloadSettingFileType::CrDownloadSettingFileType_Setup,
                                           (CrChar*)filepath.c_str(), (CrChar*)file_name.c_str());
    // handle the error case
    if (CR_FAILED(err)) {
        // set the current error check
        error_check = true;
        // set the current error message
        error_msg = "Download Camera-Setting file FAILED\n";
        return false;
    }
    return true;
}

void slr_driver::OnConnected(SCRSDK::DeviceConnectionVersioin version) {
    m_connected.store(true);
    // call the reconnect callback if not null
    if (did_disconnect && on_reconnect_callback != nullptr) on_reconnect_callback();
    // reset the did disconnect variable
    did_disconnect = false;
    cli::text id(this->get_id());
    camera_model = m_info->GetModel();
    camera_id = id.data();
    tout_stream << "Connected to " << camera_model << " (" << camera_id << ")\n";
}

/**
 * @brief OnCompleteDownload - overloaded from cli::CameraDevice - the callback that notifies the
 * completion of a file download
 * @param filename : the file path
 * @param type : the file type
 */
void slr_driver::OnCompleteDownload(CrChar* filename, CrInt32u type) {
    // get the file path and name as text
    cli::text file(filename);
    // select the file type
    switch (type) {
    case SCRSDK::CrDownloadSettingFileType_None:
        if (on_file_download != nullptr) {
            // call the callback
            on_file_download(std::string(file.data()));
        }
        break;
    case SCRSDK::CrDownloadSettingFileType_Setup:
        tout_stream << "Complete download. Camera Setting File: " << file.data() << '\n';
        break;
    default:
        break;
    }
}

void slr_driver::OnDisconnected(CrInt32u error) {
    tout_stream << "Camera disconnected \n";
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
        tout_stream << "Device Disconnected. Reconnecting... " << m_info->GetModel() << " (" << id.data() << ")\n";
        return;
    }
    switch (warning) {
        case SCRSDK::CrWarning_ContentsTransferMode_Invalid:
        case SCRSDK::CrWarning_ContentsTransferMode_DeviceBusy:
        case SCRSDK::CrWarning_ContentsTransferMode_StatusError:
            tout_stream << "\nThe camera is in a condition where it cannot transfer content.\n\n";
            tout_stream << "Please input '0' to return to the TOP-MENU and connect again.\n";
            break;
        case SCRSDK::CrWarning_ContentsTransferMode_CanceledFromCamera:
            tout_stream << "\nContent transfer mode canceled.\n";
            break;
        case SCRSDK::CrWarning_CameraSettings_Read_Result_OK:
            tout_stream << "\nConfiguration file read successfully.\n\n";
            break;
        case SCRSDK::CrWarning_CameraSettings_Read_Result_NG:
            tout_stream << "\nFailed to load configuration file\n\n";
            break;
        case SCRSDK::CrWarning_CameraSettings_Save_Result_NG:
            tout_stream << "\nConfiguration file save request failed.\n\n";
            break;
        case SCRSDK::CrWarning_RequestDisplayStringList_Success:
            tout_stream << "\nRequest for DisplayStringList  successfully\n\n";
            break;
        case SCRSDK::CrWarning_RequestDisplayStringList_Error:
            tout_stream << "\nFailed to Request for DisplayStringList\n\n";
            break;
        case SCRSDK::CrWarning_CustomWBCapture_Result_OK:
            tout_stream << "\nCustom WB capture successful.\n\n";
            break;
        case SCRSDK::CrWarning_CustomWBCapture_Result_Invalid:
        case SCRSDK::CrWarning_CustomWBCapture_Result_NG:
            tout_stream << "\nCustom WB capture failure.\n\n";
            break;
        case SCRSDK::CrWarning_FocusPosition_Result_Invalid:
            tout_stream << "\nFocus Position Result Invalid.\n\n";
            break;
        case SCRSDK::CrWarning_FocusPosition_Result_OK:
            tout_stream << "\nFocus Position Result OK.\n\n";
            break;
        case SCRSDK::CrWarning_FocusPosition_Result_NG:
            tout_stream << "\nFocus Position Result NG.\n\n";
            break;
        case SCRSDK::CrWarning_ControlMonitoring_Result_Start_Failed:
            tout_stream << "\nMonitoring Start Failed.\n\n";
            break;
        case SCRSDK::CrWarning_ControlMonitoring_Result_Stop_Failed:
            tout_stream << "\nMonitoring Stop Failed.\n\n";
            break;
        case SCRSDK::CrWarning_ControlMonitoring_Result_Invalid:
        case SCRSDK::CrWarning_ControlMonitoring_Result_SystemError:
        case SCRSDK::CrWarning_ControlMonitoring_Result_MaximumNumberSimultaneousDeliveries:
        case SCRSDK::CrWarning_ControlMonitoring_Result_ExclusiveError:
        case SCRSDK::CrWarning_ControlMonitoring_Result_AlreadyStartedInDifferentType:
        case SCRSDK::CrWarning_ControlMonitoring_Result_MonitoringStopped:
        case SCRSDK::CrWarning_ControlMonitoring_Result_InvalidParameter:
            tout_stream << "\nMonitoring Result NG.\n\n"; tout_stream << warning;
            break;
        case SCRSDK::CrWarning_ControlMonitoring_LostReceiving:
            tout_stream << "\nMonitoring Lost Receiving.\n\n";
            break;
        case SCRSDK::CrWarning_RequestZoomAndFocusPreset_Result_Success:
            tout_stream << "\nRequest for ZoomAndFocusPreset successfully\n\n";
            break;
        case SCRSDK::CrWarning_RequestZoomAndFocusPreset_Result_DeviceBusy:
        case SCRSDK::CrWarning_RequestZoomAndFocusPreset_Result_Error:
            tout_stream << "\nFailed to Request for ZoomAndFocusPreset\n\n";
            break;
        case SCRSDK::CrWarning_Format_Failed:
            m_media_formatComplete = true;
            tout_stream << std::endl << "Format failed \n\n";
            break;
        case SCRSDK::CrWarning_Format_Invalid:
            m_media_formatComplete = true;
            tout_stream << std::endl << "Format invalid \n\n";
            break;
        case SCRSDK::CrWarning_Format_Complete:
            m_media_formatComplete = true;
            tout_stream << std::endl << "Format completed \n\n";
            break;
        case SCRSDK::CrWarning_Format_Canceled:
            m_media_formatComplete = true;
            tout_stream << std::endl << "Format canceled \n\n";
            break;
        default:
            return;
    }
}

void slr_driver::OnWarningExt(CrInt32u warning, CrInt32 param1, CrInt32 param2, CrInt32 param3) {
    /*
    tout_stream << "<Receive>\n";
    printf("warning: 0x%08X\n", warning);
    printf(" param1: 0x%08X\n", param1);
    printf(" param2: 0x%08X\n", param2);
    printf(" param3: 0x%08X\n", param3);
    tout_stream << "\n<warning>\n";
    tout_stream << " 0x00060001: CrWarningExt_AFStatus\n";
    tout_stream << "             <param1> enum CrWarningExt_AFStatusParam\n";
    tout_stream << "                      0x00000001: CrWarningExt_AFStatusParam_Unlocked\n";
    tout_stream << "                      0x00000002: CrWarningExt_AFStatusParam_Focused_AF_S\n";
    tout_stream << "                      0x00000003: CrWarningExt_AFStatusParam_NotFocused_AF_S\n";
    tout_stream << "                      etc.\n";
    tout_stream << " 0x00060002: CrWarningExt_OperationResults\n";
    tout_stream << "             <param1> enum CrSdkApi\n";
    tout_stream << "                      0x00000002: CrSdkApi_SetDeviceProperty\n";
    tout_stream << "                      0x00000003: CrSdkApi_SendCommand\n";
    tout_stream << "             <param2> CrDevicePropertyCode or CrCommandId\n";
    tout_stream << "             <param3> enum CrWarningExt_OperationResultsParam\n";
    tout_stream << "                      0x00000000: CrWarningExt_OperationResultsParam_Invalid\n";
    tout_stream << "                      0x00000001: CrWarningExt_OperationResultsParam_OK\n";
    tout_stream << "                      0x00000002: CrWarningExt_OperationResultsParam_NG\n";
    tout_stream << "                      etc.\n";
    */
    // if the warning gives a focus state
    if (warning == SCRSDK::CrWarningExt_AFStatus && param1 > 1) {
        // if the on focus warn callback is not null
        if (on_focus_warn != nullptr) {
            // callback
            on_focus_warn((unsigned int)param1);
        }
    }
}

/**
     * @brief CameraDevice::OnError  - overloaded from cli::CameraDevice - callback whenever there is an
     * eror being raised from the camera.
     * @param error    cli::text id(this->get_id());
    cli::text msg = cli::get_message_desc(error);
    if (!msg.empty()) {
        // output is 2 line
        cli::tout << std::endl << msg.data() << std::endl;
        cli::tout << m_info->GetModel() << " (" << id.data() << ")" << std::endl;
        if (SCRSDK::CrError_Connect_TimeOut == error) {
            // append 1 line
            cli::tout << "Please input '0' after Connect camera" << std::endl;
            return;
        }
        if (SCRSDK::CrError_Connect_Disconnected == error)
        {
            return;
        }
        if (SCRSDK::CrError_Connect_SSH_ServerConnectFailed == error
            || SCRSDK::CrError_Connect_SSH_InvalidParameter == error
            || SCRSDK::CrError_Connect_SSH_ServerAuthenticationFailed == error
            || SCRSDK::CrError_Connect_SSH_UserAuthenticationFailed == error
            || SC
     */
void slr_driver::OnError(CrInt32u error) {
    cli::text id(this->get_id());
    cli::text msg = cli::get_message_desc(error);
    if (!msg.empty()) {
        // output is 2 line
        cli::tout << std::endl << msg.data() << std::endl;
        cli::tout << m_info->GetModel() << " (" << id.data() << ")" << std::endl;
        if (SCRSDK::CrError_Connect_TimeOut == error) {
            // append 1 line
            cli::tout << "Please input '0' after Connect camera" << std::endl;
            return;
        }
        if (SCRSDK::CrError_Connect_Disconnected == error)
        {
            return;
        }
        if (SCRSDK::CrError_Connect_SSH_ServerConnectFailed == error
            || SCRSDK::CrError_Connect_SSH_InvalidParameter == error
            || SCRSDK::CrError_Connect_SSH_ServerAuthenticationFailed == error
            || SCRSDK::CrError_Connect_SSH_UserAuthenticationFailed == error
            || SCRSDK::CrError_Connect_SSH_PortForwardFailed == error
            || SCRSDK::CrError_Connect_SSH_GetFingerprintFailed == error)
        {
            m_fingerprint.clear();
            m_userPassword.clear();
        }
        cli::tout << "Please input '0' to return to the TOP-MENU\n";
    }
}


/**
 * @brief OnPropertyChanged - overloaded from cli::CameraDevice - the callback that notifies the
 * a property was changed
 */
void slr_driver::OnPropertyChanged() {

}

/**
 * @brief OnPropertyChangedCodes - overloaded from cli::CameraDevice - the callback that notifies the
 * a property was changed and their codes.
 * @param num : the number of codes changed
 * @param codes : the array of codes
 */
void slr_driver::OnPropertyChangedCodes(CrInt32u num, CrInt32u* codes) {

}

// make the property code map
void slr_driver::make_property_code_mapping(void) {
    // setup the code to name mapping
    std::map<uint32_t, std::string> tmp_enumMap = {
        {SCRSDK::CrDeviceProperty_Undefined, "Undefined"},
        {SCRSDK::CrDeviceProperty_S1, "S1"},
        {SCRSDK::CrDeviceProperty_AEL, "AEL"},
        {SCRSDK::CrDeviceProperty_FEL, "FEL"},
        {SCRSDK::CrDeviceProperty_Reserved1, "Reserved 1"},
        {SCRSDK::CrDeviceProperty_AWBL, "AWBL"},
        {SCRSDK::CrDeviceProperty_FNumber, "F Number"},
        {SCRSDK::CrDeviceProperty_ExposureBiasCompensation, "Exposure Bias Compensation"},
        {SCRSDK::CrDeviceProperty_FlashCompensation, "Flash Compensation"},
        {SCRSDK::CrDeviceProperty_ShutterSpeed, "Shutter Speed"},
        {SCRSDK::CrDeviceProperty_IsoSensitivity, "ISO Sensitivity"},
        {SCRSDK::CrDeviceProperty_ExposureProgramMode, "Exposure Program Mode"},
        {SCRSDK::CrDeviceProperty_FileType, "File Type"},
        {SCRSDK::CrDeviceProperty_JpegQuality, "Jpeg Quality"},
        {SCRSDK::CrDeviceProperty_StillImageQuality, "Still Image Quality"},
        {SCRSDK::CrDeviceProperty_WhiteBalance, "White Balance"},
        {SCRSDK::CrDeviceProperty_FocusMode, "Focus Mode"},
        {SCRSDK::CrDeviceProperty_MeteringMode, "Metering Mode"},
        {SCRSDK::CrDeviceProperty_FlashMode, "Flash Mode"},
        {SCRSDK::CrDeviceProperty_WirelessFlash, "Wireless Flash"},
        {SCRSDK::CrDeviceProperty_RedEyeReduction, "Red Eye Reduction"},
        {SCRSDK::CrDeviceProperty_DriveMode, "Drive Mode"},
        {SCRSDK::CrDeviceProperty_DRO, "DRO"},
        {SCRSDK::CrDeviceProperty_ImageSize, "Image Size"},
        {SCRSDK::CrDeviceProperty_AspectRatio, "Aspect Ratio"},
        {SCRSDK::CrDeviceProperty_PictureEffect, "Picture Effect"},
        {SCRSDK::CrDeviceProperty_FocusArea, "Focus Area"},
        {SCRSDK::CrDeviceProperty_reserved4, "reserved 4"},
        {SCRSDK::CrDeviceProperty_Colortemp, "Colortemp"},
        {SCRSDK::CrDeviceProperty_ColorTuningAB, "Color Tuning AB"},
        {SCRSDK::CrDeviceProperty_ColorTuningGM, "Color Tuning GM"},
        {SCRSDK::CrDeviceProperty_LiveViewDisplayEffect, "Live View Display Effect"},
        {SCRSDK::CrDeviceProperty_StillImageStoreDestination, "Still Image Store Destination"},
        {SCRSDK::CrDeviceProperty_PriorityKeySettings, "Priority Key Settings"},
        {SCRSDK::CrDeviceProperty_AFTrackingSensitivity, "AF Tracking Sensitivity"},
        {SCRSDK::CrDeviceProperty_reserved6, "reserved 6"},
        {SCRSDK::CrDeviceProperty_Focus_Magnifier_Setting, "Focus Magnifier Setting"},
        {SCRSDK::CrDeviceProperty_DateTime_Settings, "Date Time Settings"},
        {SCRSDK::CrDeviceProperty_NearFar, "Near Far"},
        {SCRSDK::CrDeviceProperty_reserved7, "reserved 7"},
        {SCRSDK::CrDeviceProperty_AF_Area_Position, "AF Area Position"},
        {SCRSDK::CrDeviceProperty_reserved8, "reserved 8"},
        {SCRSDK::CrDeviceProperty_reserved9, "reserved 9"},
        {SCRSDK::CrDeviceProperty_Zoom_Scale, "Zoom Scale"},
        {SCRSDK::CrDeviceProperty_Zoom_Setting, "Zoom Setting"},
        {SCRSDK::CrDeviceProperty_Zoom_Operation, "Zoom Operation"},
        {SCRSDK::CrDeviceProperty_Movie_File_Format, "Movie File Format"},
        {SCRSDK::CrDeviceProperty_Movie_Recording_Setting, "Movie Recording Setting"},
        {SCRSDK::CrDeviceProperty_Movie_Recording_FrameRateSetting, "Movie Recording Frame Rate Setting"},
        {SCRSDK::CrDeviceProperty_CompressionFileFormatStill, "Compression File Format Still"},
        {SCRSDK::CrDeviceProperty_MediaSLOT1_FileType, "Media SLOT 1 File Type"},
        {SCRSDK::CrDeviceProperty_MediaSLOT2_FileType, "Media SLOT 2 File Type"},
        {SCRSDK::CrDeviceProperty_MediaSLOT1_JpegQuality  /* Do not use. Will be removed in the next release. */, "Media SLOT 1 Jpeg Quality"},
        {SCRSDK::CrDeviceProperty_MediaSLOT1_ImageQuality, "Media SLOT 1 Image Quality"},
        {SCRSDK::CrDeviceProperty_MediaSLOT2_JpegQuality  /* Do not use. Will be removed in the next release. */, "Media SLOT 2 Jpeg Quality"},
        {SCRSDK::CrDeviceProperty_MediaSLOT2_ImageQuality, "Media SLOT 2 Image Quality"},
        {SCRSDK::CrDeviceProperty_MediaSLOT1_ImageSize, "Media SLOT 1 Image Size"},
        {SCRSDK::CrDeviceProperty_MediaSLOT2_ImageSize, "Media SLOT 2 Image Size"},
        {SCRSDK::CrDeviceProperty_RAW_FileCompressionType, "RAW File Compression Type"},
        {SCRSDK::CrDeviceProperty_MediaSLOT1_RAW_FileCompressionType, "Media SLOT 1 RAW File Compression Type"},
        {SCRSDK::CrDeviceProperty_MediaSLOT2_RAW_FileCompressionType, "Media SLOT 2 RAW File Compression Type"},
        {SCRSDK::CrDeviceProperty_ZoomAndFocusPosition_Save, "Zoom And Focus Position Save"},
        {SCRSDK::CrDeviceProperty_ZoomAndFocusPosition_Load, "Zoom And Focus Position Load"},
        {SCRSDK::CrDeviceProperty_IrisModeSetting, "Iris Mode Setting"},
        {SCRSDK::CrDeviceProperty_ShutterModeSetting, "Shutter Mode Setting"},
        {SCRSDK::CrDeviceProperty_GainControlSetting, "Gain Control Setting"},
        {SCRSDK::CrDeviceProperty_GainBaseIsoSensitivity, "Gain Base Iso Sensitivity"},
        {SCRSDK::CrDeviceProperty_GainBaseSensitivity, "Gain Base Sensitivity"},
        {SCRSDK::CrDeviceProperty_ExposureIndex, "Exposure Index"},
        {SCRSDK::CrDeviceProperty_BaseLookValue, "Base Look Value"},
        {SCRSDK::CrDeviceProperty_PlaybackMedia, "Playback Media"},
        {SCRSDK::CrDeviceProperty_DispModeSetting, "Disp Mode Setting"},
        {SCRSDK::CrDeviceProperty_DispMode, "Disp Mode"},
        {SCRSDK::CrDeviceProperty_TouchOperation, "Touch Operation"},
        {SCRSDK::CrDeviceProperty_SelectFinder, "Select Finder"},
        {SCRSDK::CrDeviceProperty_AutoPowerOffTemperature, "Auto Power Off Temperature"},
        {SCRSDK::CrDeviceProperty_BodyKeyLock, "Body Key Lock"},
        {SCRSDK::CrDeviceProperty_ImageID_Num_Setting, "Image ID Num Setting"},
        {SCRSDK::CrDeviceProperty_ImageID_Num, "Image ID Number"},
        {SCRSDK::CrDeviceProperty_ImageID_String, "Image ID String"},
        {SCRSDK::CrDeviceProperty_ExposureCtrlType, "Exposure Ctrl Type"},
        {SCRSDK::CrDeviceProperty_MonitorLUTSetting, "Monitor LUT Setting"},
        {SCRSDK::CrDeviceProperty_FocalDistanceInMeter, "Focal Distance In Meter"},
        {SCRSDK::CrDeviceProperty_FocalDistanceInFeet, "Focal Distance In Feet"},
        {SCRSDK::CrDeviceProperty_FocalDistanceUnitSetting, "Focal Distance Unit Setting"},
        {SCRSDK::CrDeviceProperty_DigitalZoomScale, "Digital Zoom Scale"},
        {SCRSDK::CrDeviceProperty_ZoomDistance, "Zoom Distance"},
        {SCRSDK::CrDeviceProperty_ZoomDistanceUnitSetting, "Zoom Distance Unit Setting"},
        {SCRSDK::CrDeviceProperty_ShutterModeStatus, "Shutter Mode Status"},
        {SCRSDK::CrDeviceProperty_ShutterSlow, "Shutter Slow"},
        {SCRSDK::CrDeviceProperty_ShutterSlowFrames, "Shutter Slow Frames"},
        {SCRSDK::CrDeviceProperty_Movie_Recording_ResolutionForMain, "Movie Recording Resolution For Main"},
        {SCRSDK::CrDeviceProperty_Movie_Recording_ResolutionForProxy, "Movie Recording Resolution For Proxy"},
        {SCRSDK::CrDeviceProperty_Movie_Recording_FrameRateProxySetting, "Movie Recording Frame Rate Proxy Setting"},
        {SCRSDK::CrDeviceProperty_BatteryRemainDisplayUnit, "Battery Remain Display Unit"},
        {SCRSDK::CrDeviceProperty_PowerSource, "Power Source"},
        {SCRSDK::CrDeviceProperty_MovieShootingMode, "Movie Shooting Mode"},
        {SCRSDK::CrDeviceProperty_MovieShootingModeColorGamut, "Movie Shooting Mode Color Gamut"},
        {SCRSDK::CrDeviceProperty_MovieShootingModeTargetDisplay, "Movie Shooting Mode Target Display"},
        {SCRSDK::CrDeviceProperty_DepthOfFieldAdjustmentMode, "Depth Of Field Adjustment Mode"},
        {SCRSDK::CrDeviceProperty_ColortempStep, "Colortemp Step"},
        {SCRSDK::CrDeviceProperty_WhiteBalanceModeSetting, "White Balance Mode Setting"},
        {SCRSDK::CrDeviceProperty_WhiteBalanceTint, "White Balance Tint"},
        {SCRSDK::CrDeviceProperty_WhiteBalanceTintStep, "White Balance Tint Step"},
        {SCRSDK::CrDeviceProperty_Focus_Operation, "Focus Operation"},
        {SCRSDK::CrDeviceProperty_ShutterECSSetting, "Shutter ECS Setting"},
        {SCRSDK::CrDeviceProperty_ShutterECSNumber, "Shutter ECS Number"},
        {SCRSDK::CrDeviceProperty_ShutterECSNumberStep, "Shutter ECS Number Step"},
        {SCRSDK::CrDeviceProperty_ShutterECSFrequency, "Shutter ECS Frequency"},
        {SCRSDK::CrDeviceProperty_RecorderControlProxySetting, "Recorder Control Proxy Setting"},
        {SCRSDK::CrDeviceProperty_ButtonAssignmentAssignable1, "Button Assignment Assignable 1"},
        {SCRSDK::CrDeviceProperty_ButtonAssignmentAssignable2, "Button Assignment Assignable 2"},
        {SCRSDK::CrDeviceProperty_ButtonAssignmentAssignable3, "Button Assignment Assignable 3"},
        {SCRSDK::CrDeviceProperty_ButtonAssignmentAssignable4, "Button Assignment Assignable 4"},
        {SCRSDK::CrDeviceProperty_ButtonAssignmentAssignable5, "Button Assignment Assignable 5"},
        {SCRSDK::CrDeviceProperty_ButtonAssignmentAssignable6, "Button Assignment Assignable 6"},
        {SCRSDK::CrDeviceProperty_ButtonAssignmentAssignable7, "Button Assignment Assignable 7"},
        {SCRSDK::CrDeviceProperty_ButtonAssignmentAssignable8, "Button Assignment Assignable 8"},
        {SCRSDK::CrDeviceProperty_ButtonAssignmentAssignable9, "Button Assignment Assignable 9"},
        {SCRSDK::CrDeviceProperty_ButtonAssignmentLensAssignable1, "Button Assignment Lens Assignable 1"},
        {SCRSDK::CrDeviceProperty_AssignableButton1, "Assignable Button 1"},
        {SCRSDK::CrDeviceProperty_AssignableButton2, "Assignable Button 2"},
        {SCRSDK::CrDeviceProperty_AssignableButton3, "Assignable Button 3"},
        {SCRSDK::CrDeviceProperty_AssignableButton4, "Assignable Button 4"},
        {SCRSDK::CrDeviceProperty_AssignableButton5, "Assignable Button 5"},
        {SCRSDK::CrDeviceProperty_AssignableButton6, "Assignable Button 6"},
        {SCRSDK::CrDeviceProperty_AssignableButton7, "Assignable Button 7"},
        {SCRSDK::CrDeviceProperty_AssignableButton8, "Assignable Button 8"},
        {SCRSDK::CrDeviceProperty_AssignableButton9, "Assignable Button 9"},
        {SCRSDK::CrDeviceProperty_LensAssignableButton1, "Lens Assignable Button 1"},
        {SCRSDK::CrDeviceProperty_FocusModeSetting, "Focus Mode Setting"},
        {SCRSDK::CrDeviceProperty_ShutterAngle, "Shutter Angle"},
        {SCRSDK::CrDeviceProperty_ShutterSetting, "Shutter Setting"},
        {SCRSDK::CrDeviceProperty_ShutterMode, "Shutter Mode"},
        {SCRSDK::CrDeviceProperty_ShutterSpeedValue, "Shutter Speed Value"},
        {SCRSDK::CrDeviceProperty_NDFilter, "ND Filter"},
        {SCRSDK::CrDeviceProperty_NDFilterModeSetting, "ND Filter Mode Setting"},
        {SCRSDK::CrDeviceProperty_NDFilterValue, "ND Filter Value"},
        {SCRSDK::CrDeviceProperty_GainUnitSetting, "Gain Unit Setting"},
        {SCRSDK::CrDeviceProperty_GaindBValue, "Gaind B Value"},
        {SCRSDK::CrDeviceProperty_AWB, "AWB"},
        {SCRSDK::CrDeviceProperty_SceneFileIndex, "Scene File Index"},
        {SCRSDK::CrDeviceProperty_MoviePlayButton, "Movie Play Button"},
        {SCRSDK::CrDeviceProperty_MoviePlayPauseButton, "Movie Play Pause Button"},
        {SCRSDK::CrDeviceProperty_MoviePlayStopButton, "Movie Play Stop Button"},
        {SCRSDK::CrDeviceProperty_MovieForwardButton, "Movie Forward Button"},
        {SCRSDK::CrDeviceProperty_MovieRewindButton, "Movie Rewind Button"},
        {SCRSDK::CrDeviceProperty_MovieNextButton, "Movie Next Button"},
        {SCRSDK::CrDeviceProperty_MoviePrevButton, "Movie Prev Button"},
        {SCRSDK::CrDeviceProperty_MovieRecReviewButton, "Movie Rec Review Button"},
        {SCRSDK::CrDeviceProperty_FaceEyeDetectionAF, "Face Eye Detection AF"},
        {SCRSDK::CrDeviceProperty_SubjectRecognitionAF, "Subject Recognition AF"},
        {SCRSDK::CrDeviceProperty_AFTransitionSpeed, "AF Transition Speed"},
        {SCRSDK::CrDeviceProperty_AFSubjShiftSens, "AF Subj Shift Sens"},
        {SCRSDK::CrDeviceProperty_AFAssist, "AF Assist"},
        {SCRSDK::CrDeviceProperty_NDPresetOrVariableSwitchingSetting, "ND Preset Or Variable Switching Setting"},
        {SCRSDK::CrDeviceProperty_NDFilterSwitchingSetting, "ND Filter Switching Setting"},
        {SCRSDK::CrDeviceProperty_FunctionOfRemoteTouchOperation, "Function Of Remote Touch Operation"},
        {SCRSDK::CrDeviceProperty_RemoteTouchOperation, "Remote Touch Operation"},
        {SCRSDK::CrDeviceProperty_FollowFocusPositionSetting, "Follow Focus Position Setting"},
        {SCRSDK::CrDeviceProperty_FocusBracketShotNumber, "Focus Bracket Shot Number"},
        {SCRSDK::CrDeviceProperty_FocusBracketFocusRange, "Focus Bracket Focus Range"},
        {SCRSDK::CrDeviceProperty_ExtendedInterfaceMode, "Extended Interface Mode"},
        {SCRSDK::CrDeviceProperty_SQRecordingFrameRateSetting, "SQ Recording Frame Rate Setting"},
        {SCRSDK::CrDeviceProperty_SQFrameRate, "SQ Frame Rate"},
        {SCRSDK::CrDeviceProperty_SQRecordingSetting, "SQ Recording Setting"},
        {SCRSDK::CrDeviceProperty_AudioRecording, "Audio Recording"},
        {SCRSDK::CrDeviceProperty_AudioInputMasterLevel, "Audio Input Master Level"},
        {SCRSDK::CrDeviceProperty_TimeCodePreset, "Time Code Preset"},
        {SCRSDK::CrDeviceProperty_TimeCodeFormat, "Time Code Format"},
        {SCRSDK::CrDeviceProperty_TimeCodeRun, "Time Code Run"},
        {SCRSDK::CrDeviceProperty_TimeCodeMake, "Time Code Make"},
        {SCRSDK::CrDeviceProperty_UserBitPreset, "User Bit Preset"},
        {SCRSDK::CrDeviceProperty_UserBitTimeRec, "User Bit Time Rec"},
        {SCRSDK::CrDeviceProperty_ImageStabilizationSteadyShot, "Image Stabilization Steady Shot"},
        {SCRSDK::CrDeviceProperty_Movie_ImageStabilizationSteadyShot, "Movie Image Stabilization Steady Shot"},
        {SCRSDK::CrDeviceProperty_SilentMode, "Silent Mode"},
        {SCRSDK::CrDeviceProperty_SilentModeApertureDriveInAF, "Silent Mode Aperture Drive In AF"},
        {SCRSDK::CrDeviceProperty_SilentModeShutterWhenPowerOff, "Silent Mode Shutter When Power Off"},
        {SCRSDK::CrDeviceProperty_SilentModeAutoPixelMapping, "Silent Mode Auto Pixel Mapping"},
        {SCRSDK::CrDeviceProperty_ShutterType, "Shutter Type"},
        {SCRSDK::CrDeviceProperty_PictureProfile, "Picture Profile"},
        {SCRSDK::CrDeviceProperty_PictureProfile_BlackLevel, "Picture Profile Black Level"},
        {SCRSDK::CrDeviceProperty_PictureProfile_Gamma, "Picture Profile Gamma"},
        {SCRSDK::CrDeviceProperty_PictureProfile_BlackGammaRange, "Picture Profile Black Gamma Range"},
        {SCRSDK::CrDeviceProperty_PictureProfile_BlackGammaLevel, "Picture Profile Black Gamma Level"},
        {SCRSDK::CrDeviceProperty_PictureProfile_KneeMode, "Picture Profile Knee Mode"},
        {SCRSDK::CrDeviceProperty_PictureProfile_KneeAutoSet_MaxPoint, "Picture Profile Knee Auto Set Max Point"},
        {SCRSDK::CrDeviceProperty_PictureProfile_KneeAutoSet_Sensitivity, "Picture Profile Knee Auto Set Sensitivity"},
        {SCRSDK::CrDeviceProperty_PictureProfile_KneeManualSet_Point, "Picture Profile Knee Manual Set Point"},
        {SCRSDK::CrDeviceProperty_PictureProfile_KneeManualSet_Slope, "Picture Profile Knee Manual Set Slope"},
        {SCRSDK::CrDeviceProperty_PictureProfile_ColorMode, "Picture Profile Color Mode"},
        {SCRSDK::CrDeviceProperty_PictureProfile_Saturation, "Picture Profile Saturation"},
        {SCRSDK::CrDeviceProperty_PictureProfile_ColorPhase, "Picture Profile Color Phase"},
        {SCRSDK::CrDeviceProperty_PictureProfile_ColorDepthRed, "Picture Profile Color Depth Red"},
        {SCRSDK::CrDeviceProperty_PictureProfile_ColorDepthGreen, "Picture Profile Color Depth Green"},
        {SCRSDK::CrDeviceProperty_PictureProfile_ColorDepthBlue, "Picture Profile Color Depth Blue"},
        {SCRSDK::CrDeviceProperty_PictureProfile_ColorDepthCyan, "Picture Profile Color Depth Cyan"},
        {SCRSDK::CrDeviceProperty_PictureProfile_ColorDepthMagenta, "Picture Profile Color Depth Magenta"},
        {SCRSDK::CrDeviceProperty_PictureProfile_ColorDepthYellow, "Picture Profile Color Depth Yellow"},
        {SCRSDK::CrDeviceProperty_PictureProfile_DetailLevel, "Picture Profile Detail Level"},
        {SCRSDK::CrDeviceProperty_PictureProfile_DetailAdjustMode, "Picture Profile Detail Adjust Mode"},
        {SCRSDK::CrDeviceProperty_PictureProfile_DetailAdjustVHBalance, "Picture Profile Detail Adjust VH Balance // Picture Profile Detail Adjust V / H Balance"},
        {SCRSDK::CrDeviceProperty_PictureProfile_DetailAdjustBWBalance, "Picture Profile Detail Adjust BW Balance // Picture Profile Detail Adjust B / W Balance"},
        {SCRSDK::CrDeviceProperty_PictureProfile_DetailAdjustLimit, "Picture Profile Detail Adjust Limit"},
        {SCRSDK::CrDeviceProperty_PictureProfile_DetailAdjustCrispening, "Picture Profile Detail Adjust Crispening"},
        {SCRSDK::CrDeviceProperty_PictureProfile_DetailAdjustHiLightDetail, "Picture Profile Detail Adjust Hi Light Detail // Picture Profile Detail Adjust Hi - Light Detail"},
        {SCRSDK::CrDeviceProperty_PictureProfile_Copy, "Picture Profile Copy"},
        {SCRSDK::CrDeviceProperty_CreativeLook, "Creative Look"},
        {SCRSDK::CrDeviceProperty_CreativeLook_Contrast, "Creative Look Contrast"},
        {SCRSDK::CrDeviceProperty_CreativeLook_Highlights, "Creative Look Highlights"},
        {SCRSDK::CrDeviceProperty_CreativeLook_Shadows, "Creative Look Shadows"},
        {SCRSDK::CrDeviceProperty_CreativeLook_Fade, "Creative Look Fade"},
        {SCRSDK::CrDeviceProperty_CreativeLook_Saturation, "Creative Look Saturation"},
        {SCRSDK::CrDeviceProperty_CreativeLook_Sharpness, "Creative Look Sharpness"},
        {SCRSDK::CrDeviceProperty_CreativeLook_SharpnessRange, "Creative Look Sharpness Range"},
        {SCRSDK::CrDeviceProperty_CreativeLook_Clarity, "Creative Look Clarity"},
        {SCRSDK::CrDeviceProperty_CreativeLook_CustomLook, "Creative Look Custom Look"},
        {SCRSDK::CrDeviceProperty_Movie_ProxyFileFormat, "Movie Proxy File Format"},
        {SCRSDK::CrDeviceProperty_ProxyRecordingSetting, "Proxy Recording Setting"},
        {SCRSDK::CrDeviceProperty_FunctionOfTouchOperation, "Function Of Touch Operation"},
        {SCRSDK::CrDeviceProperty_HighResolutionShutterSpeedSetting, "High Resolution Shutter Speed Setting"},
        {SCRSDK::CrDeviceProperty_DeleteUserBaseLook, "Delete User Base Look"},
        {SCRSDK::CrDeviceProperty_SelectUserBaseLookToEdit, "Select User Base Look To Edit"},
        {SCRSDK::CrDeviceProperty_SelectUserBaseLookToSetInPPLUT, "Select User Base Look To Set In PPLUT"},
        {SCRSDK::CrDeviceProperty_UserBaseLookInput, "User Base Look Input"},
        {SCRSDK::CrDeviceProperty_UserBaseLookAELevelOffset, "User Base Look AE Level Offset"},
        {SCRSDK::CrDeviceProperty_BaseISOSwitchEI, "Base ISO Switch EI"},
        {SCRSDK::CrDeviceProperty_FlickerLessShooting, "Flicker Less Shooting"},
        {SCRSDK::CrDeviceProperty_AudioLevelDisplay, "Audio Level Display"},
        {SCRSDK::CrDeviceProperty_PlaybackVolumeSettings, "Playback Volume Settings"},
        {SCRSDK::CrDeviceProperty_AutoReview, "Auto Review"},
        {SCRSDK::CrDeviceProperty_AudioSignals, "Audio Signals"},
        {SCRSDK::CrDeviceProperty_HDMIResolutionStillPlay, "HDMI Resolution Still Play"},
        {SCRSDK::CrDeviceProperty_Movie_HDMIOutputRecMedia, "Movie HDMI Output Rec Media"},
        {SCRSDK::CrDeviceProperty_Movie_HDMIOutputResolution, "Movie HDMI Output Resolution"},
        {SCRSDK::CrDeviceProperty_Movie_HDMIOutput4KSetting, "Movie HDMI Output 4 K Setting"},
        {SCRSDK::CrDeviceProperty_Movie_HDMIOutputRAW, "Movie HDMI Output RAW"},
        {SCRSDK::CrDeviceProperty_Movie_HDMIOutputRawSetting, "Movie HDMI Output Raw Setting"},
        {SCRSDK::CrDeviceProperty_Movie_HDMIOutputColorGamutForRAWOut, "Movie HDMI Output Color Gamut For RAW Out"},
        {SCRSDK::CrDeviceProperty_Movie_HDMIOutputTimeCode, "Movie HDMI Output Time Code"},
        {SCRSDK::CrDeviceProperty_Movie_HDMIOutputRecControl, "Movie HDMI Output Rec Control"},
        {SCRSDK::CrDeviceProperty_reserved56, "reserved 56"},
        {SCRSDK::CrDeviceProperty_MonitoringOutputDisplayHDMI, "Monitoring Output Display HDMI"},
        {SCRSDK::CrDeviceProperty_Movie_HDMIOutputAudioCH, "Movie HDMI Output Audio CH"},
        {SCRSDK::CrDeviceProperty_Movie_IntervalRec_IntervalTime, "Movie Interval Rec Interval Time"},
        {SCRSDK::CrDeviceProperty_Movie_IntervalRec_FrameRateSetting, "Movie Interval Rec Frame Rate Setting"},
        {SCRSDK::CrDeviceProperty_Movie_IntervalRec_RecordingSetting, "Movie Interval Rec Recording Setting"},
        {SCRSDK::CrDeviceProperty_EframingScaleAuto, "Eframing Scale Auto"},
        {SCRSDK::CrDeviceProperty_EframingSpeedAuto, "Eframing Speed Auto"},
        {SCRSDK::CrDeviceProperty_EframingModeAuto, "Eframing Mode Auto"},
        {SCRSDK::CrDeviceProperty_EframingRecordingImageCrop, "Eframing Recording Image Crop"},
        {SCRSDK::CrDeviceProperty_EframingHDMICrop, "Eframing HDMI Crop"},
        {SCRSDK::CrDeviceProperty_CameraEframing, "Camera Eframing"},
        {SCRSDK::CrDeviceProperty_USBPowerSupply, "USB Power Supply"},
        {SCRSDK::CrDeviceProperty_LongExposureNR, "Long Exposure NR"},
        {SCRSDK::CrDeviceProperty_HighIsoNR, "High Iso NR"},
        {SCRSDK::CrDeviceProperty_HLGStillImage, "HLG Still Image"},
        {SCRSDK::CrDeviceProperty_ColorSpace, "Color Space"},
        {SCRSDK::CrDeviceProperty_BracketOrder, "Bracket Order"},
        {SCRSDK::CrDeviceProperty_FocusBracketOrder, "Focus Bracket Order"},
        {SCRSDK::CrDeviceProperty_FocusBracketExposureLock1stImg, "Focus Bracket Exposure Lock 1st Img"},
        {SCRSDK::CrDeviceProperty_FocusBracketIntervalUntilNextShot, "Focus Bracket Interval Until Next Shot"},
        {SCRSDK::CrDeviceProperty_IntervalRec_ShootingStartTime, "Interval Rec Shooting Start Time"},
        {SCRSDK::CrDeviceProperty_IntervalRec_ShootingInterval, "Interval Rec Shooting Interval"},
        {SCRSDK::CrDeviceProperty_IntervalRec_ShootIntervalPriority, "Interval Rec Shoot Interval Priority"},
        {SCRSDK::CrDeviceProperty_IntervalRec_NumberOfShots, "Interval Rec Number Of Shots"},
        {SCRSDK::CrDeviceProperty_IntervalRec_AETrackingSensitivity, "Interval Rec AE Tracking Sensitivity"},
        {SCRSDK::CrDeviceProperty_IntervalRec_ShutterType, "Interval Rec Shutter Type"},
        {SCRSDK::CrDeviceProperty_ElectricFrontCurtainShutter, "Electric Front Curtain Shutter"},
        {SCRSDK::CrDeviceProperty_WindNoiseReduct, "Wind Noise Reduct"},
        {SCRSDK::CrDeviceProperty_RecordingSelfTimer, "Recording Self Timer"},
        {SCRSDK::CrDeviceProperty_RecordingSelfTimerCountTime, "Recording Self Timer Count Time"},
        {SCRSDK::CrDeviceProperty_RecordingSelfTimerContinuous, "Recording Self Timer Continuous"},
        {SCRSDK::CrDeviceProperty_RecordingSelfTimerStatus, "Recording Self Timer Status"},
        {SCRSDK::CrDeviceProperty_BulbTimerSetting, "Bulb Timer Setting"},
        {SCRSDK::CrDeviceProperty_BulbExposureTimeSetting, "Bulb Exposure Time Setting"},
        {SCRSDK::CrDeviceProperty_AutoSlowShutter, "Auto Slow Shutter"},
        {SCRSDK::CrDeviceProperty_IsoAutoMinShutterSpeedMode, "Iso Auto Min Shutter Speed Mode"},
        {SCRSDK::CrDeviceProperty_IsoAutoMinShutterSpeedManual, "Iso Auto Min Shutter Speed Manual"},
        {SCRSDK::CrDeviceProperty_IsoAutoMinShutterSpeedPreset, "Iso Auto Min Shutter Speed Preset"},
        {SCRSDK::CrDeviceProperty_FocusPositionSetting, "Focus Position Setting"},
        {SCRSDK::CrDeviceProperty_SoftSkinEffect, "Soft Skin Effect"},
        {SCRSDK::CrDeviceProperty_PrioritySetInAF_S, "Priority Set In AF_S"},
        {SCRSDK::CrDeviceProperty_PrioritySetInAF_C, "Priority Set In AF_C"},
        {SCRSDK::CrDeviceProperty_FocusMagnificationTime, "Focus Magnification Time"},
        {SCRSDK::CrDeviceProperty_SubjectRecognitionInAF, "Subject Recognition In AF"},
        {SCRSDK::CrDeviceProperty_RecognitionTarget, "Recognition Target"},
        {SCRSDK::CrDeviceProperty_RightLeftEyeSelect, "Right Left Eye Select"},
        {SCRSDK::CrDeviceProperty_SelectFTPServer, "Select FTP Server"},
        {SCRSDK::CrDeviceProperty_SelectFTPServerID, "Select FTP Server ID"},
        {SCRSDK::CrDeviceProperty_FTP_Function, "FTP Function"},
        {SCRSDK::CrDeviceProperty_FTP_AutoTransfer, "FTP Auto Transfer"},
        {SCRSDK::CrDeviceProperty_FTP_AutoTransferTarget, "FTP Auto Transfer Target"},
        {SCRSDK::CrDeviceProperty_Movie_FTP_AutoTransferTarget, "Movie FTP Auto Transfer Target"},
        {SCRSDK::CrDeviceProperty_FTP_TransferTarget, "FTP Transfer Target"},
        {SCRSDK::CrDeviceProperty_Movie_FTP_TransferTarget, "Movie FTP Transfer Target"},
        {SCRSDK::CrDeviceProperty_FTP_PowerSave, "FTP Power Save"},
        {SCRSDK::CrDeviceProperty_ButtonAssignmentAssignable10, "Button Assignment Assignable 10"},
        {SCRSDK::CrDeviceProperty_ButtonAssignmentAssignable11, "Button Assignment Assignable 11"},
        {SCRSDK::CrDeviceProperty_reserved14, "reserved 14"},
        {SCRSDK::CrDeviceProperty_reserved15, "reserved 15"},
        {SCRSDK::CrDeviceProperty_reserved16, "reserved 16"},
        {SCRSDK::CrDeviceProperty_reserved17, "reserved 17"},
        {SCRSDK::CrDeviceProperty_AssignableButton10, "Assignable Button 10"},
        {SCRSDK::CrDeviceProperty_AssignableButton11, "Assignable Button 11"},
        {SCRSDK::CrDeviceProperty_reserved37, "reserved 37"},
        {SCRSDK::CrDeviceProperty_reserved38, "reserved 38"},
        {SCRSDK::CrDeviceProperty_reserved39, "reserved 39"},
        {SCRSDK::CrDeviceProperty_reserved40, "reserved 40"},
        {SCRSDK::CrDeviceProperty_NDFilterUnitSetting, "ND Filter Unit Setting"},
        {SCRSDK::CrDeviceProperty_NDFilterOpticalDensityValue, "ND Filter Optical Density Value"},
        {SCRSDK::CrDeviceProperty_TNumber, "T Number"},
        {SCRSDK::CrDeviceProperty_IrisDisplayUnit, "Iris Display Unit"},
        {SCRSDK::CrDeviceProperty_Movie_ImageStabilizationLevel, "Movie Image Stabilization Level"},
        {SCRSDK::CrDeviceProperty_ImageStabilizationSteadyShotAdjust, "Image Stabilization Steady Shot Adjust"},
        {SCRSDK::CrDeviceProperty_ImageStabilizationSteadyShotFocalLength, "Image Stabilization Steady Shot Focal Length"},
        {SCRSDK::CrDeviceProperty_ExtendedShutterSpeed, "Extended Shutter Speed"},
        {SCRSDK::CrDeviceProperty_CameraButtonFunction, "Camera Button Function"},
        {SCRSDK::CrDeviceProperty_CameraButtonFunctionMulti, "Camera Button Function Multi"},
        {SCRSDK::CrDeviceProperty_CameraDialFunction, "Camera Dial Function"},
        {SCRSDK::CrDeviceProperty_SynchroterminalForcedOutput, "Synchroterminal Forced Output"},
        {SCRSDK::CrDeviceProperty_ShutterReleaseTimeLagControl, "Shutter Release Time Lag Control"},
        {SCRSDK::CrDeviceProperty_ContinuousShootingSpotBoostFrameSpeed, "Continuous Shooting Spot Boost Frame Speed"},
        {SCRSDK::CrDeviceProperty_TimeShiftShooting, "Time Shift Shooting"},
        {SCRSDK::CrDeviceProperty_TimeShiftTriggerSetting, "Time Shift Trigger Setting"},
        {SCRSDK::CrDeviceProperty_TimeShiftPreShootingTimeSetting, "Time Shift Pre Shooting Time Setting"},
        {SCRSDK::CrDeviceProperty_EmbedLUTFile, "Embed LUT File"},
        {SCRSDK::CrDeviceProperty_APS_C_S35, "APS_C_S35"},
        {SCRSDK::CrDeviceProperty_LensCompensationShading, "Lens Compensation Shading"},
        {SCRSDK::CrDeviceProperty_LensCompensationChromaticAberration, "Lens Compensation Chromatic Aberration"},
        {SCRSDK::CrDeviceProperty_LensCompensationDistortion, "Lens Compensation Distortion"},
        {SCRSDK::CrDeviceProperty_LensCompensationBreathing, "Lens Compensation Breathing"},
        {SCRSDK::CrDeviceProperty_RecordingMedia, "Recording Media"},
        {SCRSDK::CrDeviceProperty_Movie_RecordingMedia, "Movie Recording Media"},
        {SCRSDK::CrDeviceProperty_AutoSwitchMedia, "Auto Switch Media"},
        {SCRSDK::CrDeviceProperty_RecordingFileNumber, "Recording File Number"},
        {SCRSDK::CrDeviceProperty_Movie_RecordingFileNumber, "Movie Recording File Number"},
        {SCRSDK::CrDeviceProperty_RecordingSettingFileName, "Recording Setting File Name"},
        {SCRSDK::CrDeviceProperty_RecordingFolderFormat, "Recording Folder Format"},
        {SCRSDK::CrDeviceProperty_CreateNewFolder, "Create New Folder"},
        {SCRSDK::CrDeviceProperty_SelectIPTCMetadata, "Select IPTC Metadata"},
        {SCRSDK::CrDeviceProperty_WriteCopyrightInfo, "Write Copyright Info"},
        {SCRSDK::CrDeviceProperty_SetPhotographer, "Set Photographer"},
        {SCRSDK::CrDeviceProperty_SetCopyright, "Set Copyright"},
        {SCRSDK::CrDeviceProperty_FileSettingsTitleNameSettings, "File Settings Title Name Settings"},
        {SCRSDK::CrDeviceProperty_FocusBracketRecordingFolder, "Focus Bracket Recording Folder"},
        {SCRSDK::CrDeviceProperty_ReleaseWithoutLens, "Release Without Lens"},
        {SCRSDK::CrDeviceProperty_ReleaseWithoutCard, "Release Without Card"},
        {SCRSDK::CrDeviceProperty_GridLineDisplay, "Grid Line Display"},
        {SCRSDK::CrDeviceProperty_ContinuousShootingSpeedInElectricShutterHiPlus, "Continuous Shooting Speed In Electric Shutter Hi Plus"},
        {SCRSDK::CrDeviceProperty_ContinuousShootingSpeedInElectricShutterHi, "Continuous Shooting Speed In Electric Shutter Hi"},
        {SCRSDK::CrDeviceProperty_ContinuousShootingSpeedInElectricShutterMid, "Continuous Shooting Speed In Electric Shutter Mid"},
        {SCRSDK::CrDeviceProperty_ContinuousShootingSpeedInElectricShutterLo, "Continuous Shooting Speed In Electric Shutter Lo"},
        {SCRSDK::CrDeviceProperty_IsoAutoRangeLimitMin, "Iso Auto Range Limit Min"},
        {SCRSDK::CrDeviceProperty_IsoAutoRangeLimitMax, "Iso Auto Range Limit Max"},
        {SCRSDK::CrDeviceProperty_FacePriorityInMultiMetering, "Face Priority In Multi Metering"},
        {SCRSDK::CrDeviceProperty_PrioritySetInAWB, "Priority Set In AWB"},
        {SCRSDK::CrDeviceProperty_CustomWB_Size_Setting, "Custom WB Size Setting"},
        {SCRSDK::CrDeviceProperty_AFIlluminator, "AF Illuminator"},
        {SCRSDK::CrDeviceProperty_ApertureDriveInAF, "Aperture Drive In AF"},
        {SCRSDK::CrDeviceProperty_AFWithShutter, "AF With Shutter"},
        {SCRSDK::CrDeviceProperty_FullTimeDMF, "Full Time DMF"},
        {SCRSDK::CrDeviceProperty_PreAF, "Pre AF"},
        {SCRSDK::CrDeviceProperty_SubjectRecognitionPersonTrackingSubjectShiftRange, "Subject Recognition Person Tracking Subject Shift Range"},
        {SCRSDK::CrDeviceProperty_SubjectRecognitionAnimalBirdPriority, "Subject Recognition Animal Bird Priority"},
        {SCRSDK::CrDeviceProperty_SubjectRecognitionAnimalBirdDetectionParts, "Subject Recognition Animal Bird Detection Parts"},
        {SCRSDK::CrDeviceProperty_SubjectRecognitionAnimalTrackingSubjectShiftRange, "Subject Recognition Animal Tracking Subject Shift Range"},
        {SCRSDK::CrDeviceProperty_SubjectRecognitionAnimalTrackingSensitivity, "Subject Recognition Animal Tracking Sensitivity"},
        {SCRSDK::CrDeviceProperty_SubjectRecognitionAnimalDetectionSensitivity, "Subject Recognition Animal Detection Sensitivity"},
        {SCRSDK::CrDeviceProperty_SubjectRecognitionAnimalDetectionParts, "Subject Recognition Animal Detection Parts"},
        {SCRSDK::CrDeviceProperty_SubjectRecognitionBirdTrackingSubjectShiftRange, "Subject Recognition Bird Tracking Subject Shift Range"},
        {SCRSDK::CrDeviceProperty_SubjectRecognitionBirdTrackingSensitivity, "Subject Recognition Bird Tracking Sensitivity"},
        {SCRSDK::CrDeviceProperty_SubjectRecognitionBirdDetectionSensitivity, "Subject Recognition Bird Detection Sensitivity"},
        {SCRSDK::CrDeviceProperty_SubjectRecognitionBirdDetectionParts, "Subject Recognition Bird Detection Parts"},
        {SCRSDK::CrDeviceProperty_SubjectRecognitionInsectTrackingSubjectShiftRange, "Subject Recognition Insect Tracking Subject Shift Range"},
        {SCRSDK::CrDeviceProperty_SubjectRecognitionInsectTrackingSensitivity, "Subject Recognition Insect Tracking Sensitivity"},
        {SCRSDK::CrDeviceProperty_SubjectRecognitionInsectDetectionSensitivity, "Subject Recognition Insect Detection Sensitivity"},
        {SCRSDK::CrDeviceProperty_SubjectRecognitionCarTrainTrackingSubjectShiftRange, "Subject Recognition Car Train Tracking Subject Shift Range"},
        {SCRSDK::CrDeviceProperty_SubjectRecognitionCarTrainTrackingSensitivity, "Subject Recognition Car Train Tracking Sensitivity"},
        {SCRSDK::CrDeviceProperty_SubjectRecognitionCarTrainDetectionSensitivity, "Subject Recognition Car Train Detection Sensitivity"},
        {SCRSDK::CrDeviceProperty_SubjectRecognitionPlaneTrackingSubjectShiftRange, "Subject Recognition Plane Tracking Subject Shift Range"},
        {SCRSDK::CrDeviceProperty_SubjectRecognitionPlaneTrackingSensitivity, "Subject Recognition Plane Tracking Sensitivity"},
        {SCRSDK::CrDeviceProperty_SubjectRecognitionPlaneDetectionSensitivity, "Subject Recognition Plane Detection Sensitivity"},
        {SCRSDK::CrDeviceProperty_SubjectRecognitionPriorityOnRegisteredFace, "Subject Recognition Priority On Registered Face"},
        {SCRSDK::CrDeviceProperty_FaceEyeFrameDisplay, "Face Eye Frame Display"},
        {SCRSDK::CrDeviceProperty_FocusMap, "Focus Map"},
        {SCRSDK::CrDeviceProperty_InitialFocusMagnifier, "Initial Focus Magnifier"},
        {SCRSDK::CrDeviceProperty_AFInFocusMagnifier, "AF In Focus Magnifier"},
        {SCRSDK::CrDeviceProperty_AFTrackForSpeedChange, "AF Track For Speed Change"},
        {SCRSDK::CrDeviceProperty_AFFreeSizeAndPositionSetting, "AF Free Size And Position Setting"},
        {SCRSDK::CrDeviceProperty_ZoomAndFocusPresetZoomOnly_Set, "Zoom And Focus Preset Zoom Only Set"},
        {SCRSDK::CrDeviceProperty_PlaySetOfMultiMedia, "Play Set Of Multi Media"},
        {SCRSDK::CrDeviceProperty_RemoteSaveImageSize, "Remote Save Image Size"},
        {SCRSDK::CrDeviceProperty_FTP_TransferStillImageQualitySize, "FTP Transfer Still Image Quality Size"},
        {SCRSDK::CrDeviceProperty_FTP_AutoTransferTarget_StillImage, "FTP Auto Transfer Target Still Image"},
        {SCRSDK::CrDeviceProperty_ProtectImageInFTPTransfer, "Protect Image In FTP Transfer"},
        {SCRSDK::CrDeviceProperty_MonitorBrightnessType, "Monitor Brightness Type"},
        {SCRSDK::CrDeviceProperty_MonitorBrightnessManual, "Monitor Brightness Manual"},
        {SCRSDK::CrDeviceProperty_DisplayQualityFinder, "Display Quality Finder"},
        {SCRSDK::CrDeviceProperty_TCUBDisplaySetting, "TCUB Display Setting"},
        {SCRSDK::CrDeviceProperty_GammaDisplayAssist, "Gamma Display Assist"},
        {SCRSDK::CrDeviceProperty_GammaDisplayAssistType, "Gamma Display Assist Type"},
        {SCRSDK::CrDeviceProperty_AudioSignalsStartEnd, "Audio Signals Start End"},
        {SCRSDK::CrDeviceProperty_AudioSignalsVolume, "Audio Signals Volume"},
        {SCRSDK::CrDeviceProperty_ControlForHDMI, "Control For HDMI"},
        {SCRSDK::CrDeviceProperty_AntidustShutterWhenPowerOff, "Antidust Shutter When Power Off"},
        {SCRSDK::CrDeviceProperty_WakeOnLAN, "Wake On LAN"},
        {SCRSDK::CrDeviceProperty_S2, "S2"},
        {SCRSDK::CrDeviceProperty_reserved10, "reserved 10"},
        {SCRSDK::CrDeviceProperty_reserved11, "reserved 11"},
        {SCRSDK::CrDeviceProperty_reserved12, "reserved 12"},
        {SCRSDK::CrDeviceProperty_reserved13, "reserved 13"},
        {SCRSDK::CrDeviceProperty_Interval_Rec_Mode, "Interval Rec Mode"},
        {SCRSDK::CrDeviceProperty_Still_Image_Trans_Size, "Still Image Trans Size"},
        {SCRSDK::CrDeviceProperty_RAW_J_PC_Save_Image,  "RAW J_PC Save Image"},
        {SCRSDK::CrDeviceProperty_LiveView_Image_Quality,  "Live View Image Quality"},
        {SCRSDK::CrDeviceProperty_CustomWB_Capture_Standby,  "Custom WB Capture Standby"},
        {SCRSDK::CrDeviceProperty_CustomWB_Capture_Standby_Cancel,  "Custom WB Capture Standby Cancel"},
        {SCRSDK::CrDeviceProperty_CustomWB_Capture, "Custom WB Capture"},
        {SCRSDK::CrDeviceProperty_Remocon_Zoom_Speed_Type, "Remocon Zoom Speed Type"},
        {SCRSDK::CrDeviceProperty_GetOnly, "Get Only"},
        {SCRSDK::CrDeviceProperty_SnapshotInfo, "Snapshot Info"},
        {SCRSDK::CrDeviceProperty_BatteryRemain, "Battery Remain"},
        {SCRSDK::CrDeviceProperty_BatteryLevel, "Battery Level"},
        {SCRSDK::CrDeviceProperty_EstimatePictureSize, "Estimate Picture Size"},
        {SCRSDK::CrDeviceProperty_RecordingState, "Recording State"},
        {SCRSDK::CrDeviceProperty_LiveViewStatus, "Live View Status"},
        {SCRSDK::CrDeviceProperty_FocusIndication, "Focus Indication"},
        {SCRSDK::CrDeviceProperty_MediaSLOT1_Status, "Media SLOT 1 Status"},
        {SCRSDK::CrDeviceProperty_MediaSLOT1_RemainingNumber, "Media SLOT 1 Remaining Number"},
        {SCRSDK::CrDeviceProperty_MediaSLOT1_RemainingTime, "Media SLOT 1 Remaining Time"},
        {SCRSDK::CrDeviceProperty_MediaSLOT1_FormatEnableStatus, "Media SLOT 1 Format Enable Status"},
        {SCRSDK::CrDeviceProperty_reserved20, "reserved 20"},
        {SCRSDK::CrDeviceProperty_MediaSLOT2_Status, "Media SLOT 2 Status"},
        {SCRSDK::CrDeviceProperty_MediaSLOT2_FormatEnableStatus, "Media SLOT 2 Format Enable Status"},
        {SCRSDK::CrDeviceProperty_MediaSLOT2_RemainingNumber, "Media SLOT 2 Remaining Number"},
        {SCRSDK::CrDeviceProperty_MediaSLOT2_RemainingTime, "Media SLOT 2 Remaining Time"},
        {SCRSDK::CrDeviceProperty_reserved22, "reserved 22"},
        {SCRSDK::CrDeviceProperty_Media_FormatProgressRate, "Media Format Progress Rate"},
        {SCRSDK::CrDeviceProperty_FTP_ConnectionStatus, "FTP Connection Status"},
        {SCRSDK::CrDeviceProperty_FTP_ConnectionErrorInfo, "FTP Connection Error Info"},
        {SCRSDK::CrDeviceProperty_LiveView_Area, "Live View Area"},
        {SCRSDK::CrDeviceProperty_reserved26, "reserved 26"},
        {SCRSDK::CrDeviceProperty_reserved27, "reserved 27"},
        {SCRSDK::CrDeviceProperty_Interval_Rec_Status, "Interval Rec Status"},
        {SCRSDK::CrDeviceProperty_CustomWB_Execution_State, "Custom WB Execution State"},
        {SCRSDK::CrDeviceProperty_CustomWB_Capturable_Area, "Custom WB Capturable Area"},
        {SCRSDK::CrDeviceProperty_CustomWB_Capture_Frame_Size, "Custom WB Capture Frame Size"},
        {SCRSDK::CrDeviceProperty_CustomWB_Capture_Operation, "Custom WB Capture Operation"},
        {SCRSDK::CrDeviceProperty_reserved32, "reserved 32"},
        {SCRSDK::CrDeviceProperty_Zoom_Operation_Status, "Zoom Operation Status"},
        {SCRSDK::CrDeviceProperty_Zoom_Bar_Information, "Zoom Bar Information"},
        {SCRSDK::CrDeviceProperty_Zoom_Type_Status, "Zoom Type Status"},
        {SCRSDK::CrDeviceProperty_MediaSLOT1_QuickFormatEnableStatus, "Media SLOT 1 Quick Format Enable Status"},
        {SCRSDK::CrDeviceProperty_MediaSLOT2_QuickFormatEnableStatus, "Media SLOT 2 Quick Format Enable Status"},
        {SCRSDK::CrDeviceProperty_Cancel_Media_FormatEnableStatus, "Cancel Media Format Enable Status"},
        {SCRSDK::CrDeviceProperty_Zoom_Speed_Range, "Zoom Speed Range"},
        {SCRSDK::CrDeviceProperty_SdkControlMode, "Sdk Control Mode"},
        {SCRSDK::CrDeviceProperty_ContentsTransferStatus, "Contents Transfer Status"},
        {SCRSDK::CrDeviceProperty_ContentsTransferCancelEnableStatus, "Contents Transfer Cancel Enable Status"},
        {SCRSDK::CrDeviceProperty_ContentsTransferProgress, "Contents Transfer Progress"},
        {SCRSDK::CrDeviceProperty_IsoCurrentSensitivity, "Iso Current Sensitivity"},
        {SCRSDK::CrDeviceProperty_CameraSetting_SaveOperationEnableStatus, "Camera Setting Save Operation Enable Status"},
        {SCRSDK::CrDeviceProperty_CameraSetting_ReadOperationEnableStatus, "Camera Setting Read Operation Enable Status"},
        {SCRSDK::CrDeviceProperty_CameraSetting_SaveRead_State, "Camera Setting Save Read State"},
        {SCRSDK::CrDeviceProperty_CameraSettingsResetEnableStatus, "Camera Settings Reset Enable Status"},
        {SCRSDK::CrDeviceProperty_APS_C_or_Full_SwitchingSetting, "APS_C_or_Full_Switching Setting"},
        {SCRSDK::CrDeviceProperty_APS_C_or_Full_SwitchingEnableStatus, "APS_C or Full Switching Enable Status"},
        {SCRSDK::CrDeviceProperty_DispModeCandidate, "Disp Mode Candidate"},
        {SCRSDK::CrDeviceProperty_ShutterSpeedCurrentValue, "Shutter Speed Current Value"},
        {SCRSDK::CrDeviceProperty_Focus_Speed_Range, "Focus Speed Range"},
        {SCRSDK::CrDeviceProperty_NDFilterMode, "ND Filter Mode"},
        {SCRSDK::CrDeviceProperty_MoviePlayingSpeed, "Movie Playing Speed"},
        {SCRSDK::CrDeviceProperty_MediaSLOT1Player, "Media SLOT 1 Player"},
        {SCRSDK::CrDeviceProperty_MediaSLOT2Player, "Media SLOT 2 Player"},
        {SCRSDK::CrDeviceProperty_BatteryRemainingInMinutes, "Battery Remaining In Minutes"},
        {SCRSDK::CrDeviceProperty_BatteryRemainingInVoltage, "Battery Remaining In Voltage"},
        {SCRSDK::CrDeviceProperty_DCVoltage, "DC Voltage"},
        {SCRSDK::CrDeviceProperty_MoviePlayingState, "Movie Playing State"},
        {SCRSDK::CrDeviceProperty_FocusTouchSpotStatus, "Focus Touch Spot Status"},
        {SCRSDK::CrDeviceProperty_FocusTrackingStatus, "Focus Tracking Status"},
        {SCRSDK::CrDeviceProperty_DepthOfFieldAdjustmentInterlockingMode, "Depth Of Field Adjustment Interlocking Mode"},
        {SCRSDK::CrDeviceProperty_RecorderClipName, "Recorder Clip Name"},
        {SCRSDK::CrDeviceProperty_RecorderControlMainSetting, "Recorder Control Main Setting"},
        {SCRSDK::CrDeviceProperty_RecorderStartMain, "Recorder Start Main"},
        {SCRSDK::CrDeviceProperty_RecorderStartProxy, "Recorder Start Proxy"},
        {SCRSDK::CrDeviceProperty_RecorderMainStatus, "Recorder Main Status"},
        {SCRSDK::CrDeviceProperty_RecorderProxyStatus, "Recorder Proxy Status"},
        {SCRSDK::CrDeviceProperty_RecorderExtRawStatus, "Recorder Ext Raw Status"},
        {SCRSDK::CrDeviceProperty_RecorderSaveDestination, "Recorder Save Destination"},
        {SCRSDK::CrDeviceProperty_AssignableButtonIndicator1, "Assignable Button Indicator 1"},
        {SCRSDK::CrDeviceProperty_AssignableButtonIndicator2, "Assignable Button Indicator 2"},
        {SCRSDK::CrDeviceProperty_AssignableButtonIndicator3, "Assignable Button Indicator 3"},
        {SCRSDK::CrDeviceProperty_AssignableButtonIndicator4, "Assignable Button Indicator 4"},
        {SCRSDK::CrDeviceProperty_AssignableButtonIndicator5, "Assignable Button Indicator 5"},
        {SCRSDK::CrDeviceProperty_AssignableButtonIndicator6, "Assignable Button Indicator 6"},
        {SCRSDK::CrDeviceProperty_AssignableButtonIndicator7, "Assignable Button Indicator 7"},
        {SCRSDK::CrDeviceProperty_AssignableButtonIndicator8, "Assignable Button Indicator 8"},
        {SCRSDK::CrDeviceProperty_AssignableButtonIndicator9, "Assignable Button Indicator 9"},
        {SCRSDK::CrDeviceProperty_LensAssignableButtonIndicator1, "Lens Assignable Button Indicator 1"},
        {SCRSDK::CrDeviceProperty_GaindBCurrentValue, "Gain dB Current Value"},
        {SCRSDK::CrDeviceProperty_SoftwareVersion, "Software Version"},
        {SCRSDK::CrDeviceProperty_CurrentSceneFileEdited, "Current Scene File Edited"},
        {SCRSDK::CrDeviceProperty_MovieRecButtonToggleEnableStatus, "Movie Rec Button Toggle Enable Status"},
        {SCRSDK::CrDeviceProperty_RemoteTouchOperationEnableStatus, "Remote Touch Operation Enable Status"},
        {SCRSDK::CrDeviceProperty_CancelRemoteTouchOperationEnableStatus, "Cancel Remote Touch Operation Enable Status"},
        {SCRSDK::CrDeviceProperty_LensInformationEnableStatus, "Lens Information Enable Status"},
        {SCRSDK::CrDeviceProperty_FollowFocusPositionCurrentValue, "Follow Focus Position Current Value"},
        {SCRSDK::CrDeviceProperty_FocusBracketShootingStatus, "Focus Bracket Shooting Status"},
        {SCRSDK::CrDeviceProperty_PixelMappingEnableStatus, "Pixel Mapping Enable Status"},
        {SCRSDK::CrDeviceProperty_TimeCodePresetResetEnableStatus, "Time Code Preset Reset Enable Status"},
        {SCRSDK::CrDeviceProperty_UserBitPresetResetEnableStatus, "User Bit Preset Reset Enable Status"},
        {SCRSDK::CrDeviceProperty_SensorCleaningEnableStatus, "Sensor Cleaning Enable Status"},
        {SCRSDK::CrDeviceProperty_PictureProfileResetEnableStatus, "Picture Profile Reset Enable Status"},
        {SCRSDK::CrDeviceProperty_CreativeLookResetEnableStatus, "Creative Look Reset Enable Status"},
        {SCRSDK::CrDeviceProperty_LensVersionNumber, "Lens Version Number"},
        {SCRSDK::CrDeviceProperty_DeviceOverheatingState, "Device Overheating State"},
        {SCRSDK::CrDeviceProperty_Movie_IntervalRec_CountDownIntervalTime, "Movie Interval Rec Count Down Interval Time"},
        {SCRSDK::CrDeviceProperty_Movie_IntervalRec_RecordingDuration, "Movie Interval Rec Recording Duration"},
        {SCRSDK::CrDeviceProperty_HighResolutionShutterSpeed, "High Resolution Shutter Speed"},
        {SCRSDK::CrDeviceProperty_BaseLookImportOperationEnableStatus, "Base Look Import Operation Enable Status"},
        {SCRSDK::CrDeviceProperty_LensModelName, "Lens Model Name"},
        {SCRSDK::CrDeviceProperty_FocusPositionCurrentValue, "Focus Position Current Value"},
        {SCRSDK::CrDeviceProperty_FocusDrivingStatus, "Focus Driving Status"},
        {SCRSDK::CrDeviceProperty_FlickerScanStatus, "Flicker Scan Status"},
        {SCRSDK::CrDeviceProperty_FlickerScanEnableStatus, "Flicker Scan Enable Status"},
        {SCRSDK::CrDeviceProperty_FTPServerSettingVersion, "FTP Server Setting Version"},
        {SCRSDK::CrDeviceProperty_FTPServerSettingOperationEnableStatus, "FTP Server Setting Operation Enable Status"},
        {SCRSDK::CrDeviceProperty_FTPTransferSetting_SaveOperationEnableStatus, "FTP Transfer Setting Save Operation Enable Status"},
        {SCRSDK::CrDeviceProperty_FTPTransferSetting_ReadOperationEnableStatus, "FTP Transfer Setting Read Operation Enable Status"},
        {SCRSDK::CrDeviceProperty_FTPTransferSetting_SaveRead_State, "FTP Transfer Setting Save Read State"},
        {SCRSDK::CrDeviceProperty_FTPJobListDataVersion, "FTP Job List Data Version"},
        {SCRSDK::CrDeviceProperty_CameraShakeStatus, "Camera Shake Status"},
        {SCRSDK::CrDeviceProperty_UpdateBodyStatus, "Update Body Status"},
        {SCRSDK::CrDeviceProperty_reserved35, "reserved 35"},
        {SCRSDK::CrDeviceProperty_MediaSLOT1_WritingState, "Media SLOT 1 Writing State"},
        {SCRSDK::CrDeviceProperty_MediaSLOT2_WritingState, "Media SLOT 2 Writing State"},
        {SCRSDK::CrDeviceProperty_reserved36, "reserved 36"},
        {SCRSDK::CrDeviceProperty_MediaSLOT1_RecordingAvailableType, "Media SLOT 1 Recording Available Type"},
        {SCRSDK::CrDeviceProperty_MediaSLOT2_RecordingAvailableType, "Media SLOT 2 Recording Available Type"},
        {SCRSDK::CrDeviceProperty_MediaSLOT3_RecordingAvailableType, "Media SLOT 3 Recording Available Type"},
        {SCRSDK::CrDeviceProperty_CameraOperatingMode, "Camera Operating Mode"},
        {SCRSDK::CrDeviceProperty_PlaybackViewMode, "Playback View Mode"},
        {SCRSDK::CrDeviceProperty_AssignableButtonIndicator10, "Assignable Button Indicator 1 0"},
        {SCRSDK::CrDeviceProperty_AssignableButtonIndicator11, "Assignable Button Indicator 11"},
        {SCRSDK::CrDeviceProperty_reserved41, "reserved 41"},
        {SCRSDK::CrDeviceProperty_reserved42, "reserved 42"},
        {SCRSDK::CrDeviceProperty_reserved43, "reserved 43"},
        {SCRSDK::CrDeviceProperty_reserved44, "reserved 44"},
        {SCRSDK::CrDeviceProperty_MediaSLOT3_Status, "Media SLOT 3 Status"},
        {SCRSDK::CrDeviceProperty_reserved45, "reserved 45"},
        {SCRSDK::CrDeviceProperty_MediaSLOT3_RemainingTime, "Media SLOT 3 Remaining Time"},
        {SCRSDK::CrDeviceProperty_reserved46, "reserved 46"},
        {SCRSDK::CrDeviceProperty_reserved47, "reserved 47"},
        {SCRSDK::CrDeviceProperty_MonitoringDeliveringStatus, "Monitoring Delivering Status"},
        {SCRSDK::CrDeviceProperty_MonitoringIsDelivering, "Monitoring Is Delivering"},
        {SCRSDK::CrDeviceProperty_MonitoringSettingVersion, "Monitoring Setting Version"},
        {SCRSDK::CrDeviceProperty_MonitoringDeliveryTypeSupportInfo, "Monitoring Delivery Type Support Info"},
        {SCRSDK::CrDeviceProperty_MonitoringReserved, "Monitoring Reserved"},
        {SCRSDK::CrDeviceProperty_CameraErrorCautionStatus, "Camera Error Caution Status"},
        {SCRSDK::CrDeviceProperty_SystemErrorCautionStatus, "System Error Caution Status"},
        {SCRSDK::CrDeviceProperty_CameraButtonFunctionStatus, "Camera Button Function Status"},
        {SCRSDK::CrDeviceProperty_FlickerLessShootingStatus, "Flicker Less Shooting Status"},
        {SCRSDK::CrDeviceProperty_ContinuousShootingSpotBoostStatus, "Continuous Shooting Spot Boost Status"},
        {SCRSDK::CrDeviceProperty_ContinuousShootingSpotBoostEnableStatus, "Continuous Shooting Spot Boost Enable Status"},
        {SCRSDK::CrDeviceProperty_TimeShiftShootingStatus, "Time Shift Shooting Status"},
        {SCRSDK::CrDeviceProperty_ZoomDrivingStatus, "Zoom Driving Status"},
        {SCRSDK::CrDeviceProperty_ShootingSelfTimerStatus, "Shooting Self Timer Status"},
        {SCRSDK::CrDeviceProperty_CreateNewFolderEnableStatus, "Create New Folder Enable Status"},
        {SCRSDK::CrDeviceProperty_ForcedFileNumberResetEnableStatus, "Forced File Number Reset Enable Status"},
        {SCRSDK::CrDeviceProperty_DefaultAFFreeSizeAndPositionSetting, "Default AF Free Size And Position Setting"},
        {SCRSDK::CrDeviceProperty_TrackingOnAndAFOnEnableStatus, "Tracking On And AF On Enable Status"},
        {SCRSDK::CrDeviceProperty_ProgramShiftStatus, "Program Shift Status"},
        {SCRSDK::CrDeviceProperty_MeteredManualLevel, "Metered Manual Level"},
        {SCRSDK::CrDeviceProperty_ZoomAndFocusPresetDataVersion, "Zoom And Focus Preset Data Version"},
        {SCRSDK::CrDeviceProperty_SecondBatteryRemain, "Second Battery Remain"},
        {SCRSDK::CrDeviceProperty_SecondBatteryLevel, "Second Battery Level"},
        {SCRSDK::CrDeviceProperty_TotalBatteryRemain, "Total Battery Remain"},
        {SCRSDK::CrDeviceProperty_TotalBatteryLevel, "Total Battery Level"},
        {SCRSDK::CrDeviceProperty_BodySerialNumber, "Body Serial Number"},
        {SCRSDK::CrDeviceProperty_MaxVal, "Max Val"},
    };

    // assign the content
    enumMap = tmp_enumMap;
}

