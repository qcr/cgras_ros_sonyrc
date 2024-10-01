#include <ros/ros.h>
#include <iomanip>
#include "camera_server.h"

int main(int argc, char* argv[]) {

    ros::init(argc, argv, "cgras_ros_sonyrc");
    ros::NodeHandle nh;

    ros::Time last_time = ros::Time::now();

    // create the camera server
    camera_server * cam_srv = new camera_server(&nh);
    // connect to the designated camera
    cam_srv->connect_to_camera();


    /*
    typedef std::shared_ptr<slr_driver> CameraDevicePtr;
    CameraDevicePtr camera = nullptr;

    // if there are camera connected
    if (ncams > 0) {
        std::int32_t cameraNumUniq = 1;

        cli::tout << "Connect to first camera...\n";
        auto* camera_info = camera_list->GetCameraObjectInfo(0);

        cli::tout << "Create camera SDK camera callback object.\n";
        camera = CameraDevicePtr(new slr_driver(cameraNumUniq, camera_info));
        // get the error message pointer
        std::string * err_msg = camera->get_error_message();

        cli::tout << "Release enumerated camera list.\n";
        camera_list->Release();

        // connect to the camera
        camera->connect(SDK::CrSdkControlMode_Remote, SDK::CrReconnecting_ON);
        // detect any arror
        if (camera->was_there_an_error()) {
            cli::tout << *err_msg << "\n";
        }

        ros::Rate r_del(1);
        r_del.sleep();

        if (camera->is_connected()) {
            camera->disconnect();
            cli::tout << "Camera disconnected.\n";
        } else {
            cli::tout << "Camera did not disconnect.\n";
        }
        if (camera->was_there_an_error()) {
            cli::tout << *err_msg << "\n";
        }
    }
    */

    cli::tout << "Got here\n";
    ros::Rate rate(30);


    while (ros::ok()) {

        rate.sleep();
    }

    delete cam_srv;

    return 0;
}
