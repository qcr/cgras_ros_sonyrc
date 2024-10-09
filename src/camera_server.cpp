
#include "camera_server.h"

/**
 * @brief camera_server - The camera service contructor
 * @param nh : the ROS node handle
 */
camera_server::camera_server(ros::NodeHandle * nh) {
    // set the local node handle pointer
    this_nh = nh;
    // create the snap service
    snap_server = new camera_snap_action(*this_nh, "/cgras/camera/snap",
                                         boost::bind(&camera_server::camera_snap_cb, this, _1), false);
    // start the service
    snap_server->start();
    // create the settings service
    settings_server = new camera_setting_action(*this_nh, "/cgras/camera/setting",
                                                boost::bind(&camera_server::camera_setting_cb, this, _1),
                                                false);
    // start the service
    settings_server->start();
    // create the image transporter
    live_view_image_trans = new image_transport::ImageTransport(*this_nh);
    // set hints to compressed
    image_transport_hints = new image_transport::TransportHints("compressed");
    // create the liveview publisher
    live_view_publisher = live_view_image_trans->advertise("/cgras/camera/liveview", 1);
    // create an SDK camera manager
    cam_man = new camera_connection_manager();
    // initialise the live-view image
    the_live_view_image = nullptr;
}

camera_server::~camera_server(void) {
    // release the camera resource
    if (cam_man->is_sdk_initialised()) {
        cam_man->release_sdk();
    }
    // shutdown the services
    settings_server->shutdown();
    snap_server->shutdown();
    // delete the snap service
    delete snap_server;
    // delete the settings service
    delete settings_server;
    // delete the hints
    delete image_transport_hints;
    // delete the image transport
    delete live_view_image_trans;
    // delete the camera manager
    delete cam_man;
}

/**
 * @brief connect_to_camera - attempts to initialise the SDK, enumerate cameras,
 * and connect to the designated camera.
 * @return bool : true if the operation was successful, otherwise false
 */
bool camera_server::connect_to_camera(void) {
    // attempt to initialise the SDK
    if (!cam_man->initialise_sdk()) {
        ROS_INFO("CamMan Error: %s", cam_man->get_error_message()->c_str());
        return false;
    }
    // enumerate cameras
    if (!cam_man->enumerate_cameras()) {
        ROS_INFO("CamMan Error: %s", cam_man->get_error_message()->c_str());
        return false;
    }
    // get the first available USB camera
    if (!cam_man->get_first_camera()) {
        ROS_INFO("CamMan Error: %s", cam_man->get_error_message()->c_str());
        return false;
    }

    if (cam_man->is_camera_usb_listed()) {
        cli::tout << "Camera is listed! \n";
    }
    // return the success state
    return true;
}

/**
 * @brief camera_snap_cb - the camera snap action callback method
 * @param goal : a pointer to the snap-action goal
 */
void camera_server::camera_snap_cb(const cgras_messages::SnapGoalConstPtr & goal) {
    // get the goal command
    std::string goal_command = goal->command;
    // if the command is to capture an image
    if (goal_command == "capture") {

    } else if (goal_command == "reset") { // if the command is to reset

    } else {
        // set error message
        camera_snap_result.error = "Warning: The " + goal_command + " command is either deprecated or wrong.";
        // send the result aborted
        snap_server->setAborted(camera_snap_result);
    }
}

/**
* @brief camera_setting_cb - The camers setting cation callback method
* @param goal : a pointer to the setting-action goal
*/
void camera_server::camera_setting_cb(const cgras_messages::CameraSettingGoalConstPtr & goal) {
    // get the goal command
    std::string goal_command = goal->command;
    // if the goal command is get
    if (goal_command == "get") {

    } else if (goal_command == "set") {

    } else if (goal_command == "reset") {

    } else {
        // the error message
        camera_setting_result.error = "Error: The " + goal_command + " command is wrong.";
        // send the result aborted
        settings_server->setAborted(camera_setting_result);
    }

}

/**
 * @brief publish_live_view - if a live-view image exists, publishes the latest live-view
 * image.
 * @return bool : true if successful, otherwise false
 */
bool camera_server::publish_live_view(void) {
    // see if there is a live-view image available
    if (the_live_view_image != nullptr) {
        // publish the available image
        live_view_publisher.publish(the_live_view_image);
        return true;
    }
    return false;
}
