

#include "camera_server.h"

void stripTrailingNewlinesExceptOne(std::stringstream& ds) {
    // Extract the content of the stream
    std::string content = ds.str();
    // Find the position of the last non-newline character
    auto last_non_newline = content.find_last_not_of('\n');
    // If there are trailing newlines, keep only one
    if (last_non_newline != std::string::npos) {
        content.erase(last_non_newline + 2);  // Keep one trailing newline
    } else {
        // If the entire string was newlines, leave only one
        content = "\n";
    }
    // Clear the original stream and replace it with the modified content
    ds.str(content);
}

void deleteFilesInDirectory(const std::string& directoryPath) {
    try {
        // Check if the directory exists
        if (!fs::exists(directoryPath)) {
            ROS_WARN_STREAM("Directory does not exist: " << directoryPath);
            return;
        }
    } catch (const std::filesystem::filesystem_error& e) {
        ROS_ERROR_STREAM("Filesystem error: " << e.what());
    } catch (const std::exception& e) {
        ROS_ERROR_STREAM("Exception: " << e.what());
    }

    std::string command = "rm -f " + directoryPath + "/*";
    int result = std::system(command.c_str());
    if (result != 0) {
        ROS_ERROR_STREAM("Failed to clear directory contents: " << directoryPath);
    }
}

std::string save_json_to_file(json & json_obj, std::string file_path) {
    // get a file stream
    std::ofstream file(file_path.c_str());
    // open the file stream
    if (file.is_open()) {
        file << json_obj.dump(4);  // Pretty print with 4-space indent
        file.close();
        return "";
    } else {
        return std::string("Unable to open file for writing.");
    }
}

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
    // the heartbeat topic
    std::string heartbeat_top;
    // the debug topic
    std::string debug_top;
    // the camera power cycle topic
    std::string camera_power_top;
    // the live-view rate in Hz
    double liveview_rate = 15.0;
    // the camera reconnect rate in Hz
    double camera_reconnect_rate = 0.5;
    // the heartbeat duration in secs
    double heartbeat_rate = 2.0;
    // initialise the properties path
    properties_initial_path = "";
    // the empty properties list
    properties_initial = "";
    // not yet initialised
    already_initialised = false;
    // the snapshot timeout in seconds
    snapshot_time_out = 5;
    // time to power cycle off
    power_cycle_time_off = 300;
    // time to power cycle back on
    power_cycle_time_on = 10;
    // set the is in power cycle variable
    is_camera_power_cycle = false;

    if (!ros::param::get("snap_topic", snap_top) ) {
        snap_top = "/cgras/camera/snap";
        // ROS_INFO("Failed to load snap_topic from the parameter server, using %s instead.", snap_top.c_str());
        debug_stream << "Failed to load snap_topic from the parameter server, using " << snap_top << " instead.\n";
    }
    if (!ros::param::get("setting_topic", setting_top) ) {
        setting_top = "/cgras/camera/setting";
        // ROS_INFO("Failed to load setting_topic from the parameter server, using %s instead.", setting_top.c_str());
        debug_stream << "Failed to load setting_topic from the parameter server, using " << setting_top << " instead.\n";
    }
    if (!ros::param::get("liveview_topic", liveview_top)) {
        liveview_top = "/cgras/camera/liveview";
        // ROS_INFO("Failed to load liveview_topic from the parameter server, using %s instead.", liveview_top.c_str());
        debug_stream << "Failed to load liveview_topic from the parameter server, using " << liveview_top << " instead.\n";
    }
    if (!ros::param::get("heartbeat_topic", heartbeat_top)) {
        heartbeat_top = "/cgras/camera/heartbeat";
        // ROS_INFO("Failed to load heartbeat_topic from the parameter server, using %s instead.", heartbeat_top.c_str());
        debug_stream << "Failed to load heartbeat_topic from the parameter server, using " << heartbeat_top << " instead.\n";
    }
    if (!ros::param::get("debug_topic", debug_top)) {
        debug_top = "/cgras/camera/debug";
        // ROS_INFO("Failed to load debug_topic from the parameter server, using %s instead.", debug_top.c_str());
        debug_stream << "Failed to load debug_topic from the parameter server, using " << debug_top << " instead.\n";
    }
    if (!ros::param::get("power_cycle_topic", camera_power_top)) {
        camera_power_top = "/camera_enclosure/command_CAMERA_POWER";
        // ROS_INFO("Failed to load camera_power_top from the parameter server, using %s instead.", camera_power_top.c_str());
        debug_stream << "Failed to load camera_power_top from the parameter server, using " << camera_power_top << " instead.\n";
    }
    if (!ros::param::get("liveview_frame_rate", liveview_rate)) {
        liveview_rate = 15.0;
        // ROS_INFO("Failed to load liveview_frame_rate from the parameter server, using %f instead.", liveview_rate);
        debug_stream << "Failed to load liveview_frame_rate from the parameter server, using " << liveview_rate << " instead.\n";
    }
    if (!ros::param::get("camera_reconnect_rate", camera_reconnect_rate)) {
        camera_reconnect_rate = 0.5;
        // ROS_INFO("Failed to load camera_reconnect_rate from the parameter server, using %f instead.", camera_reconnect_rate);
        debug_stream << "Failed to load camera_reconnect_rate from the parameter server, using " << camera_reconnect_rate << " instead.\n";
    }
    if (!ros::param::get("heartbeat_rate", heartbeat_rate)) {
        heartbeat_rate = 2.0;
        // ROS_INFO("Failed to load heartbeat_rate from the parameter server, using %f instead.", heartbeat_rate);
        debug_stream << "Failed to load heartbeat_rate from the parameter server, using " << heartbeat_rate << " instead.\n";
    }
    // temp variable
    double temp_val = 10.0;
    if (!ros::param::get("snapshot_timeout", temp_val)) {
        debug_stream << "Failed to load snapshot_timeout from the parameter server, using " << snapshot_time_out << " instead.\n";
    } else { snapshot_time_out = (unsigned int)temp_val; }

    if (!ros::param::get("power_cycle_time_off", temp_val)) {
        debug_stream << "Failed to load power_cycle_time_off from the parameter server, using " << power_cycle_time_off << " instead.\n";
    } else { power_cycle_time_off = (int)temp_val; }

    // set the count-dowm variable
    reconnect_t_allowance = power_cycle_time_off;

    if (!ros::param::get("power_cycle_time_on", temp_val)) {
        debug_stream << "Failed to load power_cycle_time_off from the parameter server, using " << power_cycle_time_on << " instead.\n";
    } else { power_cycle_time_on = (int)temp_val; }


    if (!ros::param::get("ram_path", ram_path)) {
        // get the current working path
        ram_path = fs::current_path().native();
        // ROS_INFO("Failed to load ram_path from the parameter server, using %s instead.", ram_path.c_str());
        debug_stream << "Failed to load ram_path from the parameter server, using " << ram_path << " instead.\n";
    }
    // get the ram path
    fs::path dirPath(ram_path);
    // if the directory does not exist
    if (!fs::exists(dirPath) || !fs::is_directory(dirPath)) {
        // get the current working path
        ram_path = fs::current_path().native();
        // ROS_INFO("Error: The (ram_path) path %s does not exist, using %s instead.", dirPath.string().c_str(), ram_path.c_str());
        debug_stream << "Error: The (ram_path) path "<< dirPath.string() << " does not exist, using " << ram_path << " instead.\n";
    }
    if (!ros::param::get("camera_properties_json", properties_initial_path)) {
        // ROS_INFO("Failed to load camera_properties_json from the parameter server, using %s instead.",
        //         properties_initial_path.c_str());
        debug_stream << "Failed to load camera_properties_json from the parameter server, using " << properties_initial_path << " instead.\n";
    } else {
        // if the file does not exist
        if (!fs::exists(properties_initial_path)) {
            // ROS_INFO("Error: The (camera_properties_json) path %s does not exist.", properties_initial_path.c_str());
            debug_stream << "Error: The (camera_properties_json) path "<< properties_initial_path << " does not exist.\n";
            properties_initial_path = "";
        } else {
            // set the settings path
            settings_path = std::filesystem::path(properties_initial_path).parent_path().string();
            // Open the properties JSON file
            std::ifstream file(properties_initial_path);
            // if the file can be opened
            if (file.is_open()) {
                // define a JSON object
                json jsonData;
                // parse the file contents into a JSON object
                file >> jsonData;
                // close the file after reading
                file.close();
                // convert the JSON object to a string
                properties_initial = jsonData.dump();
            } else {
                // report the error
                // ROS_INFO("Error: Unable to open file %s", properties_initial_path.c_str());
                debug_stream << "Error: Unable to open file "<< properties_initial_path << " \n";
            }
        }
    }
    // create the snap service camera_properties_json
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
    // create the heartbeat publisher
    heartbeat_pub = this_nh->advertise<std_msgs::String>(heartbeat_top, 1);
    // create the debug publisher
    debug_pub = this_nh->advertise<std_msgs::String>(debug_top, 10,
                                                     boost::bind(&camera_server::debug_connect_callback, this),
                                                     boost::bind(&camera_server::debug_disconnect_callback, this));
    // the camera power cycle topic
    power_cycle_pub = this_nh->advertise<std_msgs::String>(camera_power_top, 1);
    // create an SDK camera manager
    cam_man = new camera_connection_manager();
    // initialise the live-view image
    the_live_view_image = nullptr;
    // create the live-view timer event
    liveview_timer = this_nh->createTimer(ros::Duration(1.0/liveview_rate),
                                          &camera_server::liveview_timer_callback, this);
    // make sure the timer is not started
    liveview_timer.stop();
    // create the heartbeat timer event
    heartbeat_timer = this_nh->createTimer(ros::Duration(heartbeat_rate),
                                           &camera_server::heartbeat_callback, this);
    // make sure the heartbeat timer is not started yet
    heartbeat_timer.stop();
    // create the debug timer event
    debug_timer = this_nh->createTimer(ros::Duration(0.1), &camera_server::debug_publish_callback, this);
    // start the turn on timer
    power_on_timer = this_nh->createTimer(ros::Duration(power_cycle_time_on),
                                          &camera_server::camera_power_back_on_callback, this, true);
    power_on_timer.stop();
    // set the reconect period
    reconnect_period = 1.0/camera_reconnect_rate;
    // create the camera reconnect timer event
    reconnect_timer = this_nh->createTimer(ros::Duration(reconnect_period),
                                         &camera_server::camera_timed_reconnect_callback, this);
    // make sure the reconnect timer is started
    reconnect_timer.start();
    // the camera is reconnecting
    is_camera_reconnecting = true;
    // set the current goal variable
    curr_goal = nullptr;
    // not in snap
    is_in_snap = false;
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
#ifndef DEBUGGING
    // attempt to initialise the SDK
    if (!cam_man->initialise_sdk()) {
        // ROS_INFO("CamMan Error: %s", cam_man->get_error_message()->c_str());
        debug_stream << "CamMan Error: " << cam_man->get_error_message() << " \n";
        return false;
    }
    // enumerate cameras
    if (!cam_man->enumerate_cameras()) {
        // ROS_INFO("CamMan Error: %s", cam_man->get_error_message()->c_str());
        debug_stream << "CamMan Error: " << cam_man->get_error_message() << " \n";
        return false;
    }
    // get the first available USB camera
    if (!cam_man->get_first_camera()) {
        // ROS_INFO("CamMan Error: %s", cam_man->get_error_message()->c_str());
        debug_stream << "CamMan Error: " << cam_man->get_error_message() << " \n";
        return false;
    }
    // test the USB camera is showing up in the lsusb call
    if (!cam_man->is_camera_usb_listed()) {
        // ROS_INFO("CamMan Error: %s", cam_man->get_error_message()->c_str());
        debug_stream << "CamMan Error: " << cam_man->get_error_message() << " \n";
        return false;
    }
    // connect the camera
    if (!cam_man->connect_selected_camera()) {
        // ROS_INFO("CamMan Error: %s", cam_man->get_error_message()->c_str());
        debug_stream << "CamMan Error: " << cam_man->get_error_message() << " \n";
        return false;
    }
#endif
    // set the snap-shot file path
    cam_man->set_snap_shot_file_path(ram_path);
    // set the camera callbacks
    cam_man->set_connection_state_callbacks(std::bind(&camera_server::camera_disconnected_callback, this),
                                            std::bind(&camera_server::camera_reconnected_callback, this));

    // give time for the camera to ready
    ros::Duration(2.0).sleep();
    // if this is the first time through
    if (!already_initialised) {
        // apply the inital settings
        set_initial_properties();
        // make sure not to repeat on reconnection
        already_initialised = true;
    }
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
    // avoid reenterance
    if (is_in_snap) return;
    // initialise the settings result
    camera_snap_result.error = "";
    camera_snap_result.metadata = "";
    camera_snap_feedback.status = "";
    is_in_snap = true;
    // if the camera is reconnecting
    if (is_camera_reconnecting) {
        // the error message
        camera_snap_result.error = "Error: The camera is reconnecting, please try again later.";
        // send the result aborted
        snap_server->setAborted(camera_snap_result);
        is_in_snap = false;
        return;
    }
    // get the goal command
    std::string goal_command = goal->command;
    // if the command is to capture an image
    if (goal_command == "capture") {
        // get a reference to the goal
        curr_goal = goal;
#ifndef DEBUGGING
        // make sure the live-view via timer callback is stopped
        // liveview_timer.stop();
        // start a timeout timer
        ros::Timer ss_timeout = this_nh->createTimer(ros::Duration(snapshot_time_out),
                                                     &camera_server::snapshot_timeout_callback,
                                                     this, true);
        //ros::Time start_time = ros::Time::now();
        //if snap shot fails
        if (!cam_man->take_snap_shot()) {
            // set error message
            camera_snap_result.error = "Error: Camera failed to capture a snap-shot image. ";
            camera_snap_result.error += *cam_man->get_error_message();
            // send the result aborted
            snap_server->setAborted(camera_snap_result);
            is_in_snap = false;
        } else {
            debug_stream << "HAVE SNAPSHOT \n";
            //ros::Duration elapsed_time = ros::Time::now() - start_time;
            //ROS_INFO("Snapshot took for %.2f seconds.", elapsed_time.toSec());
            // stop the timeout
            ss_timeout.stop();
            // set the feedback
            camera_snap_feedback.status = "OK";
            // send feedback message
            snap_server->publishFeedback(camera_snap_feedback);
            // make sure the live-view is restarted
            // liveview_timer.start();
            // get the filepath
            std::string snap_filepath = cam_man->get_snapshot_filepath();
            // define the message
            sensor_msgs::Image im_msg;
            im_msg.header.stamp = ros::Time::now();
            im_msg.encoding = "jpeg";  // Nonstandard, but makes intent clear
            im_msg.height = 0;  // Not meaningful for compressed data
            im_msg.width = 0;
            im_msg.step = 0;
            // load the image file
            std::ifstream file(snap_filepath, std::ios::binary);
            // if the file
            if (!file) {
                // set error message
                camera_snap_result.error = "Error: Could not load image from file path: " + snap_filepath + " .";
                // send the result aborted
                snap_server->setAborted(camera_snap_result);
                is_in_snap = false;
                return;
            }
            // set the data
            im_msg.data = std::vector<uint8_t>((std::istreambuf_iterator<char>(file)),
                                             std::istreambuf_iterator<char>());
            // close the file
            file.close();
            // set the return image
            camera_snap_result.image = im_msg;

            // get the tile coordinates
            int32_t tile_x = goal->tile_x;
            int32_t tile_y = goal->tile_y;
            // get the grid coordinates
            int32_t grid_x = goal->grid_x;
            int32_t grid_y = goal->grid_y;
            // get the tank id
            int32_t tank_id = goal->tank_id;
            // define the return meta data
            json metadata = {
                {"camera_model", cam_man->get_camera_model()},
                {"camera_id", cam_man->get_camera_id()},
                {"success", true},
                {"tank_id", tank_id},
                {"tile_x", tile_x},
                {"tile_y", tile_y},
                {"grid_x", grid_x},
                {"grid_y", grid_y}
            };
            // get the camera properties
            std::string snap_props = cam_man->get_camera_snap_properties_json();
            // set the meta data
            camera_snap_result.metadata = metadata.dump();
            // Remove the closing brace '}'
            camera_snap_result.metadata.pop_back();
            // Append "properties" without its opening '{'
            camera_snap_result.metadata += ", " + snap_props.substr(1);
            // delete any files in the ram drive
            deleteFilesInDirectory(ram_path);
            // if there was a preempt request
            if (snap_server->isPreemptRequested()) {
                // send the preempt result
                // ROS_INFO("snap goal: preemption received");
                snap_server->setPreempted(camera_snap_result);
            } else {
                // send the success result
                snap_server->setSucceeded(camera_snap_result);
            }
            is_in_snap = false;
        }
#else
        // load the image
        cv::Mat cv_image = cv::imread("/home/projects/Pictures/TEST.JPG", cv::IMREAD_COLOR);

        // Check if the image was loaded successfully
        if (cv_image.empty()) {
            // set error message
            camera_snap_result.error = "Error: Could not load image from file path: /home/projects/Pictures/TEST.JPG .";
            // send the result aborted
            snap_server->setAborted(camera_snap_result);
            return;
        }
        // define a cv image bridge
        cv_bridge::CvImage cv_bridge_image;
        // Set encoding and image data
        cv_bridge_image.encoding = "bgr8";
        cv_bridge_image.image = cv_image;
        // set the return image
        camera_snap_result.image = *(cv_bridge_image.toImageMsg());

        // get the tile coordinates
        int32_t tile_x = goal->tile_x;
        int32_t tile_y = goal->tile_y;
        // get the grid coordinates
        int32_t grid_x = goal->grid_x;
        int32_t grid_y = goal->grid_y;
        // get the tank id
        int32_t tank_id = goal->tank_id;
        // define the return meta data
        json metadata = {
            {"success", true},
            {"tank_id", tank_id},
            {"tile_x", tile_x},
            {"tile_y", tile_y},
            {"grid_x", grid_x},
            {"grid_y", grid_y}
        };
        // set the meta data
        camera_snap_result.metadata = metadata.dump();
        // if there was a preempt request
        if (snap_server->isPreemptRequested()) {
            // send the preempt result
            ROS_INFO("snap goal: preemption received");
            snap_server->setPreempted(camera_snap_result);
        } else {
            // send the success result
            snap_server->setSucceeded(camera_snap_result);
        }
#endif
    } else {
        // set error message
        camera_snap_result.error = "Warning: The " + goal_command + " command is either malformed or not implemented.";
        // send the result aborted
        snap_server->setAborted(camera_snap_result);
        is_in_snap = false;
    }
}

/**
* @brief camera_setting_cb - The camers setting cation callback method
* @param goal : a pointer to the setting-action goal
*/
void camera_server::camera_setting_cb(const cgras_messages::CameraSettingGoalConstPtr & goal) {
    // initialise the settings result
    camera_setting_result.error = "";
    camera_setting_result.config = "";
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
    json config_list;
    // try to get config list
    try {
        config_list = json::parse(goal->data);
        // do something with config_list
    } catch (const json::parse_error& e) {
        // the error message
        camera_setting_result.error = "Error parsing JSON: " + std::string(e.what()) + ".";
        // send the result aborted
        settings_server->setAborted(camera_setting_result);
        return;
    }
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
            std::string json_val = config_list["properties"].dump();
            // if getting all properties
            if (json_val == "\"all\"") {
#ifdef DEBUGGING
                camera_setting_result.config = "properties:{}";
                // Open the JSON file
                std::ifstream file("/home/projects/cgras_ws/src/cgras_ros_sonyrc/uml/properties_json.txt");
                if (file.is_open()) {
                    json jsonData;
                    file >> jsonData;
                    file.close();
                    camera_setting_result.config = jsonData.dump();
                }
#else
                // return a list of camera setting commands
                camera_setting_result.config = cam_man->get_camera_properties_json();
#endif
                // send success
                settings_server->setSucceeded(camera_setting_result);
            } else {
#ifndef DEBUGGING
                // if properties
                if (config_list.begin().key() == "properties") {
                    // get the properties as JSON
                    json props = config_list["properties"];
                    // signal if there was an error
                    bool was_error = false;
                    // get the latest properties state
                    cam_man->get_camera_properties_json();
                    // get the key value pairs
                    for (auto & [key, value] : props.items()) {
                        // if the property key exists
                        if (!cam_man->does_camera_have_property(key)) {
                            // there was an error
                            was_error = true;
                            // the error message
                            camera_setting_result.error += "Error: Getting the property " + key + " key does not exist. ";
                        }
                    }
                    // if no errors
                    if (was_error) {
                        // send the result aborted
                        settings_server->setAborted(camera_setting_result);
                    } else {
                        // return the particular property values
                        camera_setting_result.config = cam_man->get_camera_properties_json(props);
                        // send success
                        settings_server->setSucceeded(camera_setting_result);
                        // save settings
                	 save_settings_persist();
                    }
#else
                    // return the particular property values
                    camera_setting_result.config = "properties:{}";
                    // send success
                    settings_server->setSucceeded(camera_setting_result);
#endif
                } else {
                    // the error message
                    camera_setting_result.error = "Error: JSON does not specify \"properties\".";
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
            json json_val = config_list["properties"];
#ifdef DEBUGGING
            ROS_INFO("%s", json_val.dump().c_str());
            cam_man->set_camera_properties_json(json_val);
            // set success
            camera_setting_result.config = json_val.dump();
            // send success
            settings_server->setSucceeded(camera_setting_result);
#else
            // attempt to set properties
            if (cam_man->set_camera_properties_recursive_json(json_val)) {
                if (cam_man->was_there_an_error()) {
                    // ROS_INFO("Camera Setting: Success but with some errors: %s", camera_setting_result.error.c_str());
                    debug_stream << "Camera Setting: Success but with some errors: " << camera_setting_result.error << " \n";
                }
                // set success
                camera_setting_result.config = cam_man->get_camera_properties_json();
                // send success
                settings_server->setSucceeded(camera_setting_result);
                // save settings
                save_settings_persist();
            } else {
                // the error message
                camera_setting_result.error = *cam_man->get_error_message();
                // ROS_INFO("%s", camera_setting_result.error.c_str());
                debug_stream << camera_setting_result.error << " \n";
                // send the result aborted
                settings_server->setAborted(camera_setting_result);
            }
#endif
        } else {
            // the error message
            camera_setting_result.error = "Error: While setting, the parent JSON key was malformed (hint: it should be \"properties\").";
            // send the result aborted
            settings_server->setAborted(camera_setting_result);
        }

    } else if (goal_command == "reset") {
        // attempt to undo the properties
        if (cam_man->undo_properties()) {
            // set success with the current properties list
            camera_setting_result.config = cam_man->get_camera_properties_json();
            // send success
            settings_server->setSucceeded(camera_setting_result);
            // save settings
            save_settings_persist();
        } else {
            // the error message
            camera_setting_result.error = *cam_man->get_error_message();
            // send the result aborted
            settings_server->setAborted(camera_setting_result);
        }

    // } else if (goal_command == "colour_calibrate") {

    }else {
        // the error message
        camera_setting_result.error = "Error: The " + goal_command + " command is either malformed or not implemented.";
        // send the result aborted
        settings_server->setAborted(camera_setting_result);
    }
}

/**
 * @brief refresh_live_view_image - requests a new live-view image from the camera and updates
 * the local sensor_msgs/image.
 * @return bool : true if successful and false otherwise.
 */
bool camera_server::refresh_live_view_image(void) {
    // get the latest live-view image from the camera
    if (!cam_man->update_live_view_image()) {
        // log error message
        // ROS_INFO("CamMan Error: %s", cam_man->get_error_message()->c_str());
        debug_stream << "CamMan Error: " << *cam_man->get_error_message() << " \n";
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
#ifndef DEBUGGING
    // return if reconnecting
    if (is_camera_reconnecting) return;
    // do basic test first
    if (!cam_man->is_camera_connected()) {
        // start the reconnect event
        reconnect_timer.start();
        // stop heatbeat
        heartbeat_timer.stop();
        // stop the live-view
        liveview_timer.stop();
        // ROS_INFO("LIVE VIEW STOPPED!");
        debug_stream << "LIVE VIEW STOPPED!\n";
        return;
    }
    // update the live-view image
    refresh_live_view_image();
    // publish the liveview
    publish_live_view();
#endif
}

/**
 * @brief camera_timed_reconnect_callback - the callback function that attempts a reconnection with
 * the camera if the connectio nis lost.
 */
void camera_server::camera_timed_reconnect_callback(const ros::TimerEvent & e) {
#ifndef DEBUGGING
    // if in power cycle
    if (is_camera_power_cycle) {
        // publish power cycle once
        if (reconnect_t_allowance < 0.0) {
            // define a string message
            std_msgs::String msg;
            // set the data
            msg.data = "0";
            // publish power cycle off
            power_cycle_pub.publish(msg);
            // reset the reconnection allowance
            reconnect_t_allowance = power_cycle_time_off;
            // set the timer to power the camera on
            power_on_timer.start();
        }
        return;
    }
    // reconnecting
    is_camera_reconnecting = true;
    // do basic test first
    if (cam_man->is_camera_connected() && cam_man->is_camera_usb_listed()) {
        // ROS_INFO("Camera is connected");
        debug_stream << "Camera is connected \n";
        // stop the reconnect timer
        reconnect_timer.stop();
        // start the live-view again
        liveview_timer.start();
        // start heatbeat
        heartbeat_timer.start();
        // no longer reconnecting
        is_camera_reconnecting = false;
        // ROS_INFO("LIVE VIEW STARTED!");
        debug_stream << "LIVE VIEW STARTED! \n";
        return;
    }
    // ROS_INFO("TRYING TO CONNECT");
    debug_stream << "TRYING TO CONNECT \n";
    // release and try again
    release_the_camera();
    // give time for the camera to ready
    ros::Duration(2.0).sleep();
    // decrement the allowed time
    reconnect_t_allowance -= reconnect_period;
    // set power cycle state
    is_camera_power_cycle = (reconnect_t_allowance < 0.0);
    // define a string message
    std_msgs::String msg;
    // set the data
    msg.data = "1";
    // publish power cycle on - just in case the camera is not yet on
    power_cycle_pub.publish(msg);
    // try to reconnect
    if (connect_to_camera()) {
        // ROS_INFO("Camera is connected");
        debug_stream << "Camera is connected \n";
        // stop the reconnect timer
        reconnect_timer.stop();
        // wait a few seconds before liveview
        ros::Duration(2.0).sleep();
        // start the live-view
        liveview_timer.start();
        // start heatbeat
        heartbeat_timer.start();
        // no longer reconnecting
        is_camera_reconnecting = false;
        // ROS_INFO("LIVE VIEW STARTED!");
        debug_stream << "LIVE VIEW STARTED! \n";
    }
#else
    // stop the reconnect timer
    reconnect_timer.stop();
    // wait a few seconds before liveview
    ros::Duration(2.0).sleep();
    // start the live-view
    liveview_timer.start();
    // start heatbeat
    heartbeat_timer.start();
    // no longer reconnecting
    is_camera_reconnecting = false;
#endif
}

/**
 * @brief snapshot_timeout_callback - the function that recovers from a failed snapshot
 * operation.
 */
void camera_server::snapshot_timeout_callback(const ros::TimerEvent&) {
    // trigger the on file download condition
    cam_man->on_snapshot_callback("");
}

/**
 * @brief camera_disconnected_callback - the callback executed by the camera SDK if the camera
 * becomes disconnected.
 */
void camera_server::camera_disconnected_callback(void) {
    // stop live-view
    liveview_timer.stop();
    // stop heartbeat
    heartbeat_timer.stop();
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
    // start heatbeat
    heartbeat_timer.start();
    // indicating the camera is connected
    is_camera_reconnecting = false;
}

/**
 * @brief heartbeat_callback - the callbacak that publishes a heatbeat signal whenever the camera
 * is runing without errors.
 */
void camera_server::heartbeat_callback(const ros::TimerEvent&) {
    // define a message
    std_msgs::String msg;
    // set the data
    msg.data = "OK";
    // publish ok
    heartbeat_pub.publish(msg);
}

/**
 * @brief set_initial_properties - If a set of propertied has been loaded, this method sets
 * those properties in the camera.
 * @return bool : true is completely successful, false if there was at least one error.
 * @note See the error message to decide if the method actually failed.
 */
bool camera_server::set_initial_properties(void) {
    // if no properties to set
    if (properties_initial.empty()) {
        // ROS_INFO("Initial properties is an empty set.");
        debug_stream << "Initial properties is an empty set. \n";
        return false;
    }
    // declare a json
    json jsonData;
    // try and convert the loaded properties to JSON
    try {
        jsonData = json::parse(properties_initial);
    } catch (json::parse_error& e) {
        // ROS_INFO("JSON parsing error: %s.", e.what());
        debug_stream << "JSON parsing error: " << e.what() << " \n";
        return false;
    }
    //ROS_INFO("%s", properties_initial.c_str());
    json json_val = jsonData["properties"];
    // set the poperties recursively
    if (!cam_man->set_camera_properties_recursive_json(json_val)) {
        // ROS_INFO("Some errors while setting properties %s.", cam_man->get_error_message()->c_str());
        debug_stream << "Some errors while setting properties " << *cam_man->get_error_message() << " \n";
        ROS_INFO("%s", cam_man->get_camera_properties_json().c_str());
        return false;
    }
    // save settings
    save_settings_persist();
    // ROS_INFO("%s", cam_man->get_camera_properties_json().c_str());
    return true;
}

/**
 * @brief debug_connect_callback - the callback whenever the debug publisher gets a
 * subscriber.
 */
void camera_server::debug_connect_callback(void) {
    // there is at least one subscriber
    has_debug_subs = true;
    // ROS_INFO("Have Sub");
}

/**
 * @brief debug_disconnect_callback - the callback whenever the debug publisher loses
 * a subscriber.
 */
void camera_server::debug_disconnect_callback(void) {
    // get the greater than zero subscriber state
    has_debug_subs = (debug_pub.getNumSubscribers() > 0);
    // ROS_INFO("Have No Sub");
}

/**
 * @brief debug_publish_callback - the timer callback that publishes debug info
 * periodically.
 */
void camera_server::debug_publish_callback(const ros::TimerEvent&) {
    // strip trailing '\n' characters
    stripTrailingNewlinesExceptOne(debug_stream);
    // if there is debug to publish
    if (debug_stream.str().size() > 2) {
        // ROS_INFO("%u", (int)has_debug_subs);
        // if there are subscribers
        if (has_debug_subs) {
            // define a string message
            std_msgs::String msg;
            // get the debug stream string
            msg.data = debug_stream.str();
            // clear the stream after reading
            debug_stream.str("");
            // publish the debug
            debug_pub.publish(msg);
        } else {
            // otherwise output to std stream
            ROS_INFO("%s", debug_stream.str().c_str());
            // clear the stream after reading
            debug_stream.str("");
        }
    }
    // get any debug info from the camera manager
    debug_stream << cam_man->get_debug() << "\n";
}

/**
 * @brief camera_power_back_on_callback - the callback executed by a timer after the camera has
 * been powered in a camera power cycle restart.
 */
void camera_server::camera_power_back_on_callback(const ros::TimerEvent & e) {
    // stop this timer
    power_on_timer.stop();
    // define a string message
    std_msgs::String msg;
    // set the data
    msg.data = "1";
    // power the camera back on
    power_cycle_pub.publish(msg);
    // wait a few seconds before trying to reconnect
    ros::Duration(2.0).sleep();
    // power cycle is finished - resume trying to reconnect
    is_camera_power_cycle = false;
}

/**
* @brief save_settings_persist - saves the camera settings to file
*/
void camera_server::save_settings_persist(void) {
    // make sure there is a properties file
    if (properties_initial_path == "") {
    	debug_stream << "Properties file error: No properties file path in params \n";
        return;
    }
    // get the current properties
    std::string cur_props = cam_man->get_camera_properties_json();
    json properties_json_data = json::parse(cur_props);
    std::string res = save_json_to_file(properties_json_data, properties_initial_path);
    if (!res.empty()) {
        debug_stream << "Properties error: Failed to persist properties \n";
    }
}


