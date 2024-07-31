#include <cgras_ros_sonyrc/slr_driver.h>


/**
 * @brief slr_driver - constructs the driver class
 */
slr_driver::slr_driver(void) {
    // set the current error message
    error_msg = "";
    // set the current camera information list
    camera_info_list = nullptr;

}

// destructor
slr_driver::~slr_driver(void) {
    // if the camera info list is not null
    if (camera_info_list != nullptr) {
        // release the camera info list
        camera_info_list->Release();
    }
}

/**
 * @brief init - attempts to initialise the Sony Remote SDK and returns the successs state of the
 * operation.
 *
 * @return bool : true if the initialisation was successful, but false otherwise.
 */
bool slr_driver::init(void) {
    // initialise the error message
    error_msg = "";
    // attempt initialisation
    bool init_success = SCRSDK::Init();
    // if the initialisation fails
    if (!init_success) {
        // set the error message
        error_msg = "Failed to initialize Remote SDK. Terminating.";
        // release the SDK
        SCRSDK::Release();
    }
    // return the state
    return init_success;
}

/**
 * @brief get_camera_info_list - gets a list of connected camera devices and returns the number of
 * devices connected. If a pointer to a string-vector has been provided, this method will fill the
 * vector with readeable device information (in order).
 *
 * @param info_list : (INPUT) for recieving readeable camera information.
 * @return int : The number of connected devices, or else -1 if there was an error.
 */
int slr_driver::get_camera_info_list(std::vector<std::string> * info_list) {
    // initialise the error message
    error_msg = "";
    // if the camera info list is not null
    if (camera_info_list != nullptr) {
        // release the camera info list
        camera_info_list->Release();
        camera_info_list = nullptr;
    }
    // attempt to get an enumeration of connected devices
    SCRSDK::CrError enum_status = SCRSDK::EnumCameraObjects(&camera_info_list);
    // if there was an error
    if (CR_FAILED(enum_status) || camera_info_list == nullptr) {
        // ensure the list is null
        camera_info_list = nullptr;
        // set the error message
        error_msg = "No cameras detected. Connect a camera and retry.\n";
        // return error
        return -1;
    }
    // otherwise on success, get the number of devices
    int num_cams = (int)camera_info_list->GetCount();

    return num_cams;
}
