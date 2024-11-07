#include <ros/ros.h>
#include <actionlib/client/simple_action_client.h>
#include <cgras_messages/CameraSettingAction.h>
#include <gtest/gtest.h>
#include <jsoncpp/json/json.h>

class CameraSettingTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Initialize the ROS node handle and action client
        client = new actionlib::SimpleActionClient<cgras_messages::CameraSettingAction>("/cgras/camera/setting", true);
        client->waitForServer();
    }

    void TearDown() override {
        delete client;
    }

    // Helper function to send a "set" command
    bool setCameraProperty(const std::string& json_data) {
        cgras_messages::CameraSettingGoal goal;
        goal.command = "set";
        goal.data = json_data;

        client->sendGoal(goal);
        client->waitForResult();

        actionlib::SimpleClientGoalState state = client->getState();

        return (state == actionlib::SimpleClientGoalState::SUCCEEDED);
    }

    actionlib::SimpleActionClient<cgras_messages::CameraSettingAction>* client;
};

// Test setting the aspect ratio property
TEST_F(CameraSettingTest, SetAspectRatio) {
    Json::Value root;
    root["properties"]["aspect_ratio"]["name"] = "Aspect Ratio";
    root["properties"]["aspect_ratio"]["value"] = 2; // Changing aspect ratio to 16:9 (index 2)
    root["properties"]["aspect_ratio"]["value_readable"] = "2";

    Json::StreamWriterBuilder writer;
    std::string json_data = Json::writeString(writer, root);

    EXPECT_TRUE(setCameraProperty(json_data)) << "Failed to set aspect ratio property";

    // Here, we would typically check the response to ensure the property was set
}

// Test setting the exposure program mode property
TEST_F(CameraSettingTest, SetExposureProgramMode) {
    Json::Value root;
    root["properties"]["exposure_program_mode"]["name"] = "Exposure Program Mode";
    root["properties"]["exposure_program_mode"]["value_readable"] = "3";
    root["properties"]["exposure_program_mode"]["value"] = 3; // Changing mode to A_AperturePriority (index 3)

    Json::StreamWriterBuilder writer;
    std::string json_data = Json::writeString(writer, root);

    EXPECT_TRUE(setCameraProperty(json_data)) << "Failed to set exposure program mode property";
}

// Test setting the focus mode property
TEST_F(CameraSettingTest, SetFocusMode) {
    Json::Value root;
    root["properties"]["focus_mode"]["name"] = "Focus Mode";
    root["properties"]["focus_mode"]["value_readable"] = "1";
    root["properties"]["focus_mode"]["value"] = 1; // Changing focus mode to MF (index 1)

    Json::StreamWriterBuilder writer;
    std::string json_data = Json::writeString(writer, root);

    EXPECT_TRUE(setCameraProperty(json_data)) << "Failed to set focus mode property";
}

// Test setting the image size property
TEST_F(CameraSettingTest, SetImageSize) {
    Json::Value root;
    root["properties"]["image_size"]["name"] = "Image Size";
    root["properties"]["image_size"]["value_readable"] = "2";
    root["properties"]["image_size"]["value"] = 2; // Changing image size to Medium (index 2)

    Json::StreamWriterBuilder writer;
    std::string json_data = Json::writeString(writer, root);

    EXPECT_TRUE(setCameraProperty(json_data)) << "Failed to set image size property";
}

// Test setting the JPEG quality property
TEST_F(CameraSettingTest, SetJpegQuality) {
    Json::Value root;
    root["properties"]["jpeg_quality"]["name"] = "Jpeg Quality";
    root["properties"]["jpeg_quality"]["value_readable"] = "4";
    root["properties"]["jpeg_quality"]["value"] = 4; // Changing JPEG quality to Extra Fine (index 4)

    Json::StreamWriterBuilder writer;
    std::string json_data = Json::writeString(writer, root);

    EXPECT_TRUE(setCameraProperty(json_data)) << "Failed to set JPEG quality property";
}

// Test attempt to set a non-writable property (should not be successful)
TEST_F(CameraSettingTest, SetNonWritableProperty) {
    Json::Value root;
    root["properties"]["colortemp"]["name"] = "Colortemp";
    root["properties"]["colortemp"]["value_readable"] = "5000";
    root["properties"]["colortemp"]["value"] = 5000; // Attempt to change a non-writable property

    Json::StreamWriterBuilder writer;
    std::string json_data = Json::writeString(writer, root);

    EXPECT_FALSE(setCameraProperty(json_data)) << "Non-writable property should not be settable";
}

int main(int argc, char** argv) {
    ros::init(argc, argv, "camera_setting_test");
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
