#include <ros/ros.h>
#include <cgras_ros_sonyrc/slr_driver.h>

int main(int argc, char* argv[]) {


  ros::init(argc, argv, "cgras_ros_sonyrc");
  ros::NodeHandle nh, private_nh("~");

  ros::Time last_time = ros::Time::now();

  ros::Rate rate(30);


  while (ros::ok()) {

    rate.sleep();
  }

  return 0;
}
