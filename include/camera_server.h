#pragma once
// #define DEBUGGING = true

#include <ros/ros.h>
#include <ros/console.h>
#include <image_transport/image_transport.h>
#include <sensor_msgs/Image.h>
#include <sensor_msgs/CompressedImage.h>
#include <sensor_msgs/image_encodings.h>
#include <std_msgs/String.h>
#include <opencv2/opencv.hpp>
#include <cv_bridge/cv_bridge.h>
#include <actionlib/server/simple_action_server.h>
#include <cgras_messages/SnapAction.h>
#include <cgras_messages/CameraSettingAction.h>
#include <nlohmann/json.hpp>
#include "slr_driver.h"
#include <filesystem>

namespace fs = std::filesystem;


using json = nlohmann::json;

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
     * @brief release_the_camera - releases only the camera resources and the Sony SDK.
     */
    void release_the_camera(void);

    /**
     * @brief camera_snap_cb - the camera snap action callback method
     * @param goal : a pointer to the snap-action goal
     * @startuml
     * participant Client      as Foo
     * participant "Snap Action Server" as Foo1
     * participant "Camera Driver" as Foo2
     * entity    "Sony Camera"     as Foo3
     * Foo ->> Foo1 : Send goal("capture")
     * Foo1 ->> Foo2 : take_snap_shot()
     * Foo2 <<->> Foo3 : test_auto_focus()
     * alt test_auto_focus() = false
     *  Foo1 <<- Foo2 : Fail return Error
     *  Foo <<- Foo1 : Send abort(Error)
     * else test_auto_focus() = true
     *  Foo2 ->> Foo3 : shutter_half_press_down()
     *   loop "estimate_focus_acquisition_time()"\nConditions:\n diff(measure_focus_performance()) < threshold \n or N times
     *    Foo2 <<->> Foo3: update_live_view_image()
     *   end
     *    Foo2 ->> Foo3 : shutter_full_press_down()
     *    Foo2 ->> Foo2 : sleep(exposure_time)
     *    Foo2 ->> Foo3 : shutter_full_press_up()
     *    Foo2 <<- Foo3 : OnCompleteDownload() : callback
     *    Foo1 <<- Foo2 : camera_snap_shot_file_callback()
     *    Foo <<- Foo1 : Send result(Image, Metadata)
     *   end
     * @enduml
     */
    void camera_snap_cb(const cgras_messages::SnapGoalConstPtr & goal);

    /**
     * @brief camera_setting_cb - The camers setting cation callback method
     * @param goal : a pointer to the setting-action goal
     * @startuml
     * participant Client      as Foo
     * participant "Setting Action Server" as Foo1
     * participant "Camera Driver" as Foo2
     * entity    "Sony Camera"     as Foo3
     * Foo ->> Foo1 : Send goal("{"properties": "all"}")
     * Foo1 ->> Foo2 : get_available_settings()
     * Foo2 <<->> Foo3 : load_properties()
     * Foo1 <<- Foo2 : Return std::map<std::string, std::string>
     * Foo <<- Foo1 : Send result("{"Settings": {...}}")
       @enduml
     */
    void camera_setting_cb(const cgras_messages::CameraSettingGoalConstPtr & goal);

    /**
     * @brief refresh_live_view_image - requests a new live-view image from the camera and updates
     * the local sensor_msgs/image.
     * @return bool : true if successful and false otherwise.
     */
    bool refresh_live_view_image(void);

    /**
     * @brief publish_live_view - if a live-view image exists, publishes the latest live-view
     * image.
     * @return bool : true if successful, otherwise false
     */
    bool publish_live_view(void);

    /**
     * @brief camera_disconnected_callback - the callback executed by the camera SDK if the camera
     * becomes disconnected.
     */
    void camera_disconnected_callback(void);

    /**
     * @brief camera_reconnected_callback - the callback executed by the camera SDK if the camera
     * becomes reconnected.
     */
    void camera_reconnected_callback(void);


private:
    // the local ROS node handle reference
    ros::NodeHandle * this_nh;
    // the camera connection manager
    camera_connection_manager * cam_man;
    // the RAM Drive path for snap-shots
    std::string ram_path;
    // the settings path
    std::string settings_path;
    // the initial properties file path
    std::string properties_initial_path;
    // the properties settings
    std::string properties_initial;
    // the already initialised variable
    bool already_initialised;
    // the action snap server
    camera_snap_action * snap_server;
    // the settings server
    camera_setting_action * settings_server;
    // the camera snap result variable
    cgras_messages::SnapResult camera_snap_result;
    // the camera snap feedback variable
    cgras_messages::SnapFeedback camera_snap_feedback;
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
    // the current snap goal
    cgras_messages::SnapGoalConstPtr curr_goal;
    // the heartbeat publisher
    ros::Publisher heartbeat_pub;
    // the debug publisher
    ros::Publisher debug_pub;
    // the camera power cycle publisher
    ros::Publisher power_cycle_pub;
    // a timer for outputing debug info
    ros::Timer debug_timer;
    // a variable to measure if there are debug subscribers
    bool has_debug_subs = false;
    // the debug stream
    std::stringstream debug_stream;
    // the liveview timer event
    ros::Timer liveview_timer;
    // the camera reconnect timer event
    ros::Timer reconnect_timer;
    // the heartbeat timer event
    ros::Timer heartbeat_timer;
    // the power on timer event
    ros::Timer power_on_timer;
    // the reconnect period
    double reconnect_period;
    // the reconnect time allowance before power cycle
    int power_cycle_time_off;
    // the period to wait before the camera is powered on after a power off
    int power_cycle_time_on;
    // the reconnect time allowance count-down before power cycle
    double reconnect_t_allowance;
    // the reconnection indication variable
    bool is_camera_reconnecting;
    // the camera power cycle indication variable
    bool is_camera_power_cycle;
    // the snapshot timeout
    unsigned int snapshot_time_out;
    // the snap service mutex
    bool is_in_snap;

    /**
     * @brief liveview_timer_callback - the callback function for processing live-view image
     * publishing.
     */
    void liveview_timer_callback(const ros::TimerEvent&);

    /**
     * @brief camera_timed_reconnect_callback - the callback function that attempts a reconnection with
     * the camera if the connection is lost.
     */
    void camera_timed_reconnect_callback(const ros::TimerEvent&);

    /**
     * @brief heartbeat_callback - the callbacak that publishes a heatbeat signal whenever the camera
     * is runing without errors.
     */
    void heartbeat_callback(const ros::TimerEvent&);

    /**
     * @brief snapshot_timeout_callback - the function that recovers from a failed snapshot
     * operation.
     */
    void snapshot_timeout_callback(const ros::TimerEvent&);

    /**
     * @brief set_initial_properties - If a set of propertied has been loaded, this method sets
     * those properties in the camera.
     * @return bool : true is completely successful, false if there was at least one error.
     * @note See the error message to decide if the method actually failed.
     */
    bool set_initial_properties(void);

    /**
     * @brief debug_connect_callback - the callback whenever the debug publisher gets a
     * subscriber.
     */
    void debug_connect_callback(void);

    /**
     * @brief debug_disconnect_callback - the callback whenever the debug publisher loses
     * a subscriber.
     */
    void debug_disconnect_callback(void);

    /**
     * @brief debug_publish_callback - the timer callback that publishes debug info
     * periodically.
     */
    void debug_publish_callback(const ros::TimerEvent&);

    /**
     * @brief camera_power_back_on_callback - the callback executed by a timer after the camera has
     * been powered in a camera power cycle restart.
     */
    void camera_power_back_on_callback(const ros::TimerEvent &);
    
    /**
     * @brief save_settings_persist - saves the camera settings to file
     */
    void save_settings_persist(void);
};
