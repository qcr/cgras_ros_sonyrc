#pragma once

#include <ros/ros.h>
#include <ros/console.h>
#include <image_transport/image_transport.h>
#include <sensor_msgs/Image.h>
#include <sensor_msgs/image_encodings.h>
#include <opencv2/opencv.hpp>
#include <cv_bridge/cv_bridge.h>
#include <actionlib/server/simple_action_server.h>
#include <cgras_messages/SnapAction.h>
#include <cgras_messages/CameraSettingAction.h>
#include "slr_driver.h"


// redefine some of the action server types
typedef actionlib::SimpleActionServer<cgras_messages::SnapAction> camera_snap_action;
typedef actionlib::SimpleActionServer<cgras_messages::CameraSettingAction> camera_setting_action;

class camera_server {

public:
    /**
     * @brief camera_server - The camera service contructor
     * @param nh : the ROS node handle
     */
    camera_server(ros::NodeHandle * nh);

    // destructor
    virtual ~camera_server(void);

    /**
     * @brief connect_to_camera - attempts to initialise the SDK, enumerate cameras,
     * and connect to the designated camera.
     * @return bool : true if the operation was successful, otherwise false
     */
    bool connect_to_camera(void);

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

    /**
     * @brief publish_live_view - if a live-view image exists, publishes the latest live-view
     * image.
     * @return bool : true if successful, otherwise false
     */
    bool publish_live_view(void);

private:
    // the local ROS node handle reference
    ros::NodeHandle * this_nh;
    // the camera connection manager
    camera_connection_manager * cam_man;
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
    // the live-view image transport
    image_transport::ImageTransport * live_view_image_trans;
    // the image transport hint
    image_transport::TransportHints * image_transport_hints;
    // the live-view image publisher
    image_transport::Publisher live_view_publisher;
    // the most recent live-view image
    sensor_msgs::ImagePtr the_live_view_image;

};
