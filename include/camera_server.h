#pragma once

#include <ros/ros.h>
#include <actionlib/server/simple_action_server.h>
#include <cgras_messages/SnapAction.h>
#include <cgras_messages/CameraSettingAction.h>
#include "slr_driver.h"


// redefine some of the action server types
typedef actionlib::SimpleActionServer<cgras_messages::SnapAction> camera_snap_action;
typedef actionlib::SimpleActionServer<cgras_messages::CameraSettingAction> camera_setting_action;

class camera_server {

private:
    // the action snap server
    camera_snap_action * snap_server;
    // the settings server
    camera_setting_action * settings_server;
    // the camera snap feedback variable
    cgras_messages::SnapFeedback camera_snap_feedback;
    // the camera snap result variable
    cgras_messages::SnapResult camera_snap_result;
    // the camera setting feedback variable
    cgras_messages::CameraSettingFeedback camera_setting_feedback;
    // the camera setting result variable
    cgras_messages::CameraSettingResult camera_setting_result;

public:
    /**
     * @brief camera_server - The camera service contructor
     * @param nh : the ROS node handle
     */
    camera_server(ros::NodeHandle * nh);

    // destructor
    virtual ~camera_server(void);

    /**
     * @brief camera_snap_cb - the camera snap action callback method
     * @param goal : a pointer to the snap-action goal
     */
    void camera_snap_cb(const cgras_messages::SnapGoalConstPtr & goal);

    /**
     * @brief camera_setting_cb - The camers setting cation callback method
     * @param goal : a pointer to the setting-action goal
     */
    void camera_setting_cb(const cgras_messages::CameraSettingGoalConstPtr & goal);

};
