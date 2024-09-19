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
#include "slr_driver.h"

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

    cli::tout << "Got here\n";
    ros::Rate rate(30);


    while (ros::ok()) {

        rate.sleep();
    }

    SDK::Release();

    return 0;
}
