#include <ros/ros.h>
#include <cgras_ros_sonyrc/slr_driver.h>

int main(int argc, char* argv[]) {


    ros::init(argc, argv, "cgras_ros_sonyrc");
    ros::NodeHandle nh, private_nh("~");

    ros::Time last_time = ros::Time::now();

    // create the SDK wrapper
    slr_driver * cam = new slr_driver();
    // geta pointer to the error messages
    std::string * er_msg = cam->get_error_message_ptr();

    // initialise the SDK
    bool did_init = cam->init();

    if (did_init) {
        ROS_INFO("SDK initialisation was successful\n");
    } else {
        ROS_INFO("%s\n", er_msg->c_str());
    }

    // get the camera list
    int num_cameras = cam->get_camera_info_list();

    if (num_cameras > -1) {
        ROS_INFO("Number of camera %d\n", num_cameras);
    } else {
        ROS_INFO("%s\n", er_msg->c_str());
    }


    cam->release();

    ros::Rate rate(30);


    while (ros::ok()) {

    rate.sleep();
    }

    delete cam;
    return 0;
}
