
#include "camera_server.h"

/**
 * @brief camera_server - The camera service contructor
 * @param nh : the ROS node handle
 */
camera_server::camera_server(ros::NodeHandle * nh) {
    // set the local node handle pointer
    this_nh = nh;
    // the snap topic
    std::string snap_top;
    // the settings topic
    std::string setting_top;
    // the live-view topic
    std::string liveview_top;
    // the live-view rate
    double liveview_rate = 15.0;
    // the camera reconnect rate
    double camera_reconnect_rate = 0.5;

    if (!ros::param::get("snap_topic", snap_top) ) {
        snap_top = "cslics/cgras/camera/snap";
        ROS_INFO("Failed to load snap_topic from the parameter server, using %s instead.", snap_top.c_str());
    }
    if (!ros::param::get("setting_topic", setting_top) ) {
        setting_top = "cslics/cgras/camera/setting";
        ROS_INFO("Failed to load setting_topic from the parameter server, using %s instead.", setting_top.c_str());
    }
    if (!ros::param::get("liveview_topic", liveview_top)) {
        liveview_top = "/cgras/camera/liveview";
        ROS_INFO("Failed to load liveview_topic from the parameter server, using %s instead.", liveview_top.c_str());
    }
    if (!ros::param::get("liveview_frame_rate", liveview_rate)) {
        liveview_rate = 15.0;
        ROS_INFO("Failed to load liveview_frame_rate from the parameter server, using %f instead.", liveview_rate);
    }
    if (!ros::param::get("camera_reconnect_rate", camera_reconnect_rate)) {
        camera_reconnect_rate = 0.5;
        ROS_INFO("Failed to load camera_reconnect_rate from the parameter server, using %f instead.", camera_reconnect_rate);
    }
    // create the snap service
    snap_server = new camera_snap_action(*this_nh, snap_top,
                                         boost::bind(&camera_server::camera_snap_cb, this, _1), false);
    // start the service
    snap_server->start();

    // create the settings service
    settings_server = new camera_setting_action(*this_nh, setting_top,
                                        boost::bind(&camera_server::camera_setting_cb, this, _1), false);
    // start the service
    settings_server->start();
    // create the image transporter
    live_view_image_trans = new image_transport::ImageTransport(*this_nh);
    // set hints to compressed
    image_transport_hints = new image_transport::TransportHints("compressed");
    // create the liveview publisher
    live_view_publisher = live_view_image_trans->advertise(liveview_top, 1);
    // create an SDK camera manager
    cam_man = new camera_connection_manager();
    // initialise the live-view image
    the_live_view_image = nullptr;
    // create the live-view timer event
    liveview_timer = this_nh->createTimer(ros::Duration(1.0/liveview_rate),
                                          &camera_server::liveview_timer_callback, this);
    // make sure the timer is not started
    liveview_timer.stop();
    // create the camera reconnect timer event
    reconnect_timer = this_nh->createTimer(ros::Duration(1.0/camera_reconnect_rate),
                                         &camera_server::camera_timed_reconnect_callback, this);
    // make sure the reconnect timer is started
    reconnect_timer.start();
    // the camera is reconnecting
    is_camera_reconnecting = true;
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
    // test the USB camera is showing up in the lsusb call
    if (!cam_man->is_camera_usb_listed()) {
        ROS_INFO("CamMan Error: %s", cam_man->get_error_message()->c_str());
        return false;
    }
    // connect the camera
    if (!cam_man->connect_selected_camera()) {
        ROS_INFO("CamMan Error: %s", cam_man->get_error_message()->c_str());
        return false;
    }
    // set the camera callbacks
    cam_man->set_connection_state_callbacks(std::bind(&camera_server::camera_disconnected_callback, this),
                                            std::bind(&camera_server::camera_reconnected_callback, this));
    // return the success state
    return true;
}

/**
 * @brief release_the_camera - releases only the camera resources and the Sony SDK.
 */
void camera_server::release_the_camera(void) {
    // release the camera resource
    if (cam_man->is_sdk_initialised()) {
        cam_man->release_sdk();
    }
}

/**
 * @brief camera_snap_cb - the camera snap action callback method
 * @param goal : a pointer to the snap-action goal
 */
void camera_server::camera_snap_cb(const cgras_messages::SnapGoalConstPtr & goal) {
    // if the camera is reconnecting
    if (is_camera_reconnecting) {
        // the error message
        camera_setting_result.error = "Error: The camera is reconnecting, please try again later.";
        // send the result aborted
        settings_server->setAborted(camera_setting_result);
        return;
    }
    // get the goal command
    std::string goal_command = goal->command;
    // if the command is to capture an image
    if (goal_command == "capture") {

    } else if (goal_command == "reset") { // if the command is to reset

    } else {
        // set error message
        camera_snap_result.error = "Warning: The " + goal_command + " command is either malformed or not implemented.";
        // send the result aborted
        snap_server->setAborted(camera_snap_result);
    }
}

/**
* @brief camera_setting_cb - The camers setting cation callback method
* @param goal : a pointer to the setting-action goal
*/
void camera_server::camera_setting_cb(const cgras_messages::CameraSettingGoalConstPtr & goal) {
    // if the camera is reconnecting
    if (is_camera_reconnecting) {
        // the error message
        camera_setting_result.error = "Error: The camera is reconnecting, please try again later.";
        // send the result aborted
        settings_server->setAborted(camera_setting_result);
        return;
    }
    // get the goal command
    std::string goal_command = goal->command;
    // parse the json
    json config_list = json::parse(goal->data);
    // if not an object
    if (!config_list.is_object()) {
        // the error message
        camera_setting_result.error = "Error: Not a valid JSON object.";
        // send the result aborted
        settings_server->setAborted(camera_setting_result);
        return;
    }
    // if the goal command is get
    if (goal_command == "get") {
        // if properties
        if (config_list.begin().key() == "properties") {
            // get the value
            std::string json_val = config_list["properties"];
            // if getting all properties
            if (json_val == "all") {
                // return a list of camera setting commands
                camera_setting_result.config = cam_man->get_camera_properties_json();
                // send success
                settings_server->setSucceeded(camera_setting_result);
            } else {
                // if the property key exists
                if (cam_man->does_camera_have_property(json_val)) {
                    // return the particular property values
                    camera_setting_result.config = cam_man->get_camera_properties_json(json_val);
                    // send success
                    settings_server->setSucceeded(camera_setting_result);
                } else {
                    // the error message
                    camera_setting_result.error = "Error: Getting the property " + json_val + " key does not exist.";
                    // send the result aborted
                    settings_server->setAborted(camera_setting_result);
                }
            }
        } else {
            // the error message
            camera_setting_result.error = "Error: While getting, the parent JSON key was malformed (hint: it should be \"properties\").";
            // send the result aborted
            settings_server->setAborted(camera_setting_result);
        }
    } else if (goal_command == "set") {
        // if properties
        if (config_list.begin().key() == "properties") {
            // get the child properties as JSON string
            std::string json_val = config_list["properties"];
            // attept to set properties
            if (!cam_man->set_camera_properties_json(json_val)) {
                //
            } else {
                // set success
                camera_setting_result.config = cam_man->get_camera_properties_json();
                // send success
                settings_server->setSucceeded(camera_setting_result);
            }
        } else {
            // the error message
            camera_setting_result.error = "Error: While setting, the parent JSON key was malformed (hint: it should be \"properties\").";
            // send the result aborted
            settings_server->setAborted(camera_setting_result);
        }

    } else if (goal_command == "reset") {

    } else {
        // the error message
        camera_setting_result.error = "Error: The " + goal_command + " command is either malformed or not implemented.";
        // send the result aborted
        settings_server->setAborted(camera_setting_result);
    }

}

/*
void received_setting(const cgras_messages::CameraSettingGoal::ConstPtr& goal)
{
    // take action for every command
    // - reset the camera object
    cgras_messages::CameraSettingFeedback action_state;
    cgras_messages::CameraSettingResult result;
    if (!use_camera_)
    {
        result.error = "The camera option is disabled";
        action_server_setting_->setAborted(result);
        return;
    }
    if (controller_ == nullptr)
    {
        result.error = "The camera node is in simulation mode";
        action_server_setting_->setAborted(result);
        return;
    }
    std::lock_guard<std::mutex> lock(camera_lock_);
    try
    {
        if (!controller_->connectAttempt())
        {
            result.error = "The camera is disconnected";
            action_server_setting_->setAborted(result);
            return;
        }
        // GOAL: reset the camera
        if (goal->command == "get")
        {
            std::vector<json> config_list = json::parse(goal->data).get_array();
            std::map<std::string, std::string> config_dict = controller_->getConfigValues(config_list);
            result.config = json::serialize(config_dict);
            action_server_setting_->setSucceeded(result);
        }
        else if (goal->command == "set")
        {
            std::map<std::string, std::string> new_config = json::parse(goal->data).get_object();
            _prev_config_ = controller_->setConfigValues(new_config);
            result.config = json::serialize(_prev_config_);
            action_server_setting_->setSucceeded(result);
        }
        else if (goal->command == "reset")
        {
            if (_prev_config_ != nullptr)
            {
                _prev_config_ = controller_->setConfigValues(*_prev_config_);
            }
            action_server_setting_->setSucceeded(result);
        }
    }
    catch (std::exception& e)
    {
        result.error = e.what();
        action_server_setting_->setAborted(result);
    }
    if (action_server_setting_->isActive())
    {
        action_server_setting_->setAborted(result);
    }
}
*/

/**
 * @brief refresh_live_view_image - requests a new live-view image from the camera and updates
 * the local sensor_msgs/image.
 * @return bool : true if successful and false otherwise.
 */
bool camera_server::refresh_live_view_image(void) {
    // get the latest live-view image from the camera
    if (!cam_man->update_live_view_image()) {
        // log error message
        ROS_INFO("CamMan Error: %s", cam_man->get_error_message()->c_str());
        return false;
    }
    // get a pointer to the camera manager's cv Mat image object
    cv::Mat * img = cam_man->get_live_view_image_ptr();
    // get the sensor msgs image
    the_live_view_image = cv_bridge::CvImage(std_msgs::Header(), sensor_msgs::image_encodings::BGR8, *img).toImageMsg();
    // return success state
    return true;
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

/**
 * @brief liveview_timer_callback - the callback function for processing live-view image
 * publishing.
 */
void camera_server::liveview_timer_callback(const ros::TimerEvent & e) {
    // do basic test first
    if (!cam_man->is_camera_connected()) {
        // start the reconnect event
        reconnect_timer.start();
        // stop the live-view
        liveview_timer.stop();
        ROS_INFO("LIVE VIEW STOPPED!");
        return;
    }
    if (is_camera_reconnecting) {
        return;
    }
    // update the live-view image
    refresh_live_view_image();
    // publish the liveview
    publish_live_view();
}

/**
 * @brief camera_timed_reconnect_callback - the callback function that attempts a reconnection with
 * the camera if the connectio nis lost.
 */
void camera_server::camera_timed_reconnect_callback(const ros::TimerEvent & e) {
    // reconnecting
    is_camera_reconnecting = true;
    // do basic test first
    if (cam_man->is_camera_connected() && cam_man->is_camera_usb_listed()) {
        // stop the reconnect timer
        reconnect_timer.stop();
        // start the live-view again
        liveview_timer.start();
        // no longer reconnecting
        is_camera_reconnecting = false;
        return;
    }
    // release and try again
    release_the_camera();
    // try to reconnect
    if (connect_to_camera()) {
        ROS_INFO("Camera is connected");
        // stop the reconnect timer
        reconnect_timer.stop();
        // wait a few seconds before liveview
        ros::Duration(2.0).sleep();
        // start the live-view
        liveview_timer.start();
        // no longer reconnecting
        is_camera_reconnecting = false;
        ROS_INFO("LIVE VIEW STARTED!");
    }
}

/**
 * @brief camera_disconnected_callback - the callback executed by the camera SDK if the camera
 * becomes disconnected.
 */
void camera_server::camera_disconnected_callback(void) {
    // stop live-view
    liveview_timer.stop();
    // indicating the camera is reconnecting
    is_camera_reconnecting = true;
}

/**
 * @brief camera_reconnected_callback - the callback executed by the camera SDK if the camera
 * becomes reconnected.
 */
void camera_server::camera_reconnected_callback(void) {
    // start live-view
    liveview_timer.start();
    // indicating the camera is connected
    is_camera_reconnecting = false;
}
