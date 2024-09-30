
#include "camera_server.h"

/**
 * @brief camera_server - The camera service contructor
 * @param nh : the ROS node handle
 */
camera_server::camera_server(ros::NodeHandle * nh) {
    // create the snap service
    snap_server = new camera_snap_action(*nh, "/cgras/camera/snap",
                                         boost::bind(&camera_server::camera_snap_cb, this, _1), false);
    // start the service
    snap_server->start();
    // create the settings service
    settings_server = new camera_setting_action(*nh, "/cgras/camera/setting",
                                                boost::bind(&camera_server::camera_setting_cb, this, _1),
                                                false);
    // start the service
    settings_server->start();
}

camera_server::~camera_server(void) {
    // shutdown the services
    settings_server->shutdown();
    snap_server->shutdown();
    // delete the snap service
    delete snap_server;
    // delete the settings service
    delete settings_server;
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
