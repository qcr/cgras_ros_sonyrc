#include <ros/ros.h>
#if defined(USE_EXPERIMENTAL_FS)
#include <experimental/filesystem>
namespace fs = std::experimental::filesystem;
#else
#include <filesystem>
namespace fs = std::filesystem;
#endif
#include <iomanip>
#include "CRSDK/CameraRemote_SDK.h"
#include "CameraDevice.h"
#include "Text.h"

//#include <cgras_ros_sonyrc/slr_driver.h>
namespace SDK = SCRSDK;

int main(int argc, char* argv[]) {

    ros::init(argc, argv, "cgras_ros_sonyrc");
    ros::NodeHandle nh;

    ros::Time last_time = ros::Time::now();

    ////////// Sony camera setup code follows
    //
    // Change global locale to native locale
    //
    std::locale::global(std::locale(""));
    //
    // Make the stream's locale the same as the current global locale
    //
    cli::tin.imbue(std::locale());
    cli::tout.imbue(std::locale());
    auto init_success = SDK::Init();
    if (!init_success) {
        cli::tout << "Failed to initialize Remote SDK. Terminating.\n";
        SDK::Release();
        std::exit(EXIT_FAILURE);
    }
    cli::tout << "Initialise success.\n";
    SDK::ICrEnumCameraObjectInfo* camera_list = nullptr;
    auto enum_status = SDK::EnumCameraObjects(&camera_list);
    if (CR_FAILED(enum_status) || camera_list == nullptr) {
        cli::tout << "No cameras detected. Connect a camera and retry.\n";
        SDK::Release();
        std::exit(EXIT_FAILURE);
    }
    auto ncams = camera_list->GetCount();
    for (CrInt32u i = 0; i < ncams; ++i) {
        auto camera_info = camera_list->GetCameraObjectInfo(i);
        cli::text conn_type(camera_info->GetConnectionTypeName());
        cli::text model(camera_info->GetModel());
        cli::tout << '[' << i + 1 << ']' << model.data() << '\n';
    }

    /*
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
    */

    ros::Rate rate(30);


    while (ros::ok()) {

    rate.sleep();
    }

    //delete cam;
    return 0;
}
