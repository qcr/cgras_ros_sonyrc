#pragma once
#include <iomanip>
#include <cstdlib>
#include <vector>
#include "CRSDK/CameraRemote_SDK.h"
#include "CameraDevice.h"
#include "Text.h"


/**
 * @brief The slr_driver class - provides an object wrapper for the Sony Remote Camera SDK and exposes
 * a bespoke set of functions for the given application.
 *
 * @author Rune Rasmussen
 * @date 01/08/2024
 */
class slr_driver : public cli::CameraDevice{

public:
    /**
     * @brief slr_driver - constructs the driver class of camera device
     *
     * @param no : a unique id number for this camera
     * @param camera_info : the camera information of an available camera.
     */
    slr_driver(std::int32_t no, SCRSDK::ICrCameraObjectInfo const* camera_info);

    // destructor
    virtual ~slr_driver(void);

    /**
     * @brief was_there_an_error - returns the error state of the most recent method call.
     *
     * @return bool - true if there was an error in the last operation, otherwise false
     */
    bool was_there_an_error(void) { return error_check; }

    /**
     * @brief get_error_message - return the most recent error message
     *
     * @return std::string * - the error message pointer
     */
    std::string * get_error_message(void) { return &error_msg; }


    //////// functions overridden fromcli::CameraDevice //////////

    // Try to connect to the device
    bool connect(SCRSDK::CrSdkControlMode openMode, SCRSDK::CrReconnectingSet reconnect);

    // Disconnect from the device
    bool disconnect();

    void OnDisconnected(CrInt32u error) override;

private:
    // the error check
    bool error_check;
    // the current error message
    std::string error_msg;

};


