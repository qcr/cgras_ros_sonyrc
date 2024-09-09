#include "cgras_ros_sonyrc/slr_driver.h"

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
        camera_info_list = nullptr;
    }
}

/**
 * @brief init - attempts to initialise the Sony Remote SDK and returns the successs state of the
 * operation.
 *
 * @return bool : true if the initialisation was successful, but false otherwise.
 */
bool slr_driver::init(void) {
    // Change global locale to native locale
    std::locale::global(std::locale(""));

    // Make the stream's locale the same as the current global locale
    cli::tin.imbue(std::locale());
    cli::tout.imbue(std::locale());

    cli::tout << "RemoteSampleApp v1.12.00 running...\n\n";

    CrInt32u version = SCRSDK::GetSDKVersion();
    int major = (version & 0xFF000000) >> 24;
    int minor = (version & 0x00FF0000) >> 16;
    int patch = (version & 0x0000FF00) >> 8;
    // int reserved = (version & 0x000000FF);

    cli::tout << "Remote SDK version: ";
    cli::tout << major << "." << minor << "." << std::setfill(TEXT('0')) << std::setw(2) << patch << "\n";

    cli::tout << "Initialize Remote SDK...\n";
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
    SCRSDK::ICrEnumCameraObjectInfo* camera_list = nullptr;
    SCRSDK::CrError enum_status = SCRSDK::EnumCameraObjects(&camera_list);
    camera_info_list = camera_list;
    std::cout << std::hex << (int)enum_status << std::endl;
    // if there was an error
    if (CR_FAILED(enum_status) || camera_list == nullptr) {
        // ensure the list is null
        camera_info_list = nullptr;
        // set the error message
        error_msg = "No cameras detected. Connect a camera and retry.\n";
        // return error
        return -1;
    }
    // otherwise on success, get the number of devices
    int num_cams = (int)camera_info_list->GetCount();
    // if the number of cameras is not zero
    if (num_cams > 0 && info_list != nullptr) {
        // get the readable camera info
        for (int i = 0; i < num_cams; i++) {
            // get the camera info
            auto camera_info = camera_info_list->GetCameraObjectInfo(i);
            // get the connection type
            std::string con_type = std::string((char*)camera_info->GetConnectionTypeName());
            // get the camera model
            std::string cam_model = std::string((char*)camera_info->GetModel(),
                                                (int)camera_info->GetModelSize());
            std::string id;
            // if the conection type is TCP/IP
            if (con_type == "IP") {
                // parse in the connection type info
                cli::NetworkInfo ni = cli::parse_ip_info(camera_info->GetId(), camera_info->GetIdSize());
                // make the ID the MAC address
                id = std::string(ni.mac_address);
            } else {
                // otherwise make the id the USB is
                id = std::string((char*)camera_info->GetId());
            }
            // contruct a readable string
            std::string readable = cam_model + " (" + id + ")\n";
            // add to the readable list
            info_list->push_back(readable);
        }
    }
    // return the count
    return num_cams;
}
