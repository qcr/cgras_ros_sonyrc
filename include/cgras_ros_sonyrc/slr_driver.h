#pragma once
#include <cstdlib>
#include <vector>
#include "ros/ros.h"
#include "CRSDK/CameraRemote_SDK.h"
#include "CameraDevice.h"
#include "Text.h"

// define a type for the camera device pointer
typedef std::shared_ptr<cli::CameraDevice> CameraDevicePtr;
// define a type for a list of camera device pointers
typedef std::vector<CameraDevicePtr> CameraDeviceList;

/**
 * @brief The slr_driver class - provides an object wrapper for the Sony Remote Camera SDK and exposes
 * a bespoke set of functions for the given application.
 *
 * @author Rune Rasmussen
 * @date 01/08/2024
 */
class slr_driver {

public:
    /**
     * @brief slr_driver - constructs the driver class
     */
    slr_driver(void);

    // destructor
    virtual ~slr_driver(void);

    /**
     * @brief get_error_message_ptr - returns a pointer to the error message string. If a method returns
     * a fail state, then this string will recieve the error message for the fail state.
     *
     * @return std::string * : pointer to the error message string
     */
    std::string * get_error_message_ptr(void) { return &error_msg; }

    /**
     * @brief init - attempts to initialise the Sony Remote SDK and returns the successs state of the
     * operation.
     *
     * @return bool : true if the initialisation was successful, but false otherwise.
     */
    bool init(void);

    /**
     * @brief release - releases the Sony Remote SDK resource.
     *
     * @pre Must succeed an init() call.
     */
    void release(void) { SCRSDK::Release(); }

    /**
     * @brief get_camera_info_list - gets a list of connected camera devices and returns the number of
     * devices connected. If a pointer to a string-vector has been provided, this method will fill the
     * vector with readeable device information (in order).
     *
     * @param info_list : (INPUT) for recieving readeable camera information.
     * @return int : The number of connected devices, or else -1 if there was an error.
     */
     int get_camera_info_list(std::vector<std::string> * info_list = nullptr);



private:
    // the current error message
    std::string error_msg;
    // the camera information list
    SCRSDK::ICrEnumCameraObjectInfo * camera_info_list;
    // the list of available camera devices
    CameraDeviceList * camera_device_list;
    // the camera device
    CameraDevicePtr camera;

};


