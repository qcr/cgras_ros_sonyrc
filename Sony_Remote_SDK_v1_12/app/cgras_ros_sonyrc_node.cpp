#include <ros/ros.h>
#include <iomanip>
#include "camera_server.h"

int main(int argc, char* argv[]) {
    // initialise ROS
    ros::init(argc, argv, "cgras_ros_sonyrc");
    // define the node handle
    ros::NodeHandle nh;
    // get the current time
    ros::Time last_time = ros::Time::now();
    // create the camera server
    camera_server * cam_srv = new camera_server(&nh);
    // Enter the spin loop
    ros::spin();
    // delete the camera server
    delete cam_srv;
    // return from main
    return 0;
}
