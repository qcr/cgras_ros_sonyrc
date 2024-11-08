#include <ros/ros.h>
#include <actionlib/client/simple_action_client.h>
#include <cgras_messages/CameraSettingAction.h>
#include <gtest/gtest.h>
#include <jsoncpp/json/json.h>
#include <set>

class CameraSettingDependencyTest : public ::testing::Test {
protected:
    ros::NodeHandle nh;  // Persistent NodeHandle for logging
    ros::AsyncSpinner spinner{1};  // Spinner to keep callbacks active
    void SetUp() override {
        spinner.start();  // Start the spinner at the beginning of each test
        client = new actionlib::SimpleActionClient<cgras_messages::CameraSettingAction>("/cgras/camera/setting", true);
        client->waitForServer();
    }

    void TearDown() override {
        spinner.stop();  // Stop the spinner
        delete client;
    }

    bool setCameraProperty(const std::string& json_data) {
        cgras_messages::CameraSettingGoal goal;
        goal.command = "set";
        goal.data = json_data;

        client->sendGoal(goal);
        client->waitForResult();

        return (client->getState() == actionlib::SimpleClientGoalState::SUCCEEDED);
    }

    bool checkIfAllPropertiesWritable(const std::set<std::string>& required_properties) {
        Json::Value query;
        query["properties"] = Json::Value(Json::objectValue);

        for (const auto& prop : required_properties) {
            query["properties"][prop]["name"] = prop;
        }

        Json::StreamWriterBuilder writer;
        std::string json_data = Json::writeString(writer, query);

        //ROS_INFO_STREAM("Querying properties: " << json_data);

        cgras_messages::CameraSettingGoal goal;
        goal.command = "get";
        goal.data = json_data;

        client->sendGoal(goal);
        client->waitForResult();

        auto result = client->getResult();
        if (result && result->error == "") {
            Json::Reader reader;
            Json::Value response;
            reader.parse(result->config, response);

            for (const auto& prop : required_properties) {
                bool writable = response["properties"][prop]["writable"].asBool();
                //ROS_INFO_STREAM("Property: " << prop << " writable: " << writable);
                if (!writable) {
                    //ROS_WARN_STREAM("Property " << prop << " is not writable");
                    return false;
                }
            }
            //ROS_INFO("All properties are writable.");
            return true;
        }
        //ROS_ERROR("Failed to get the properties or an error occurred.");
        return false;
    }


    actionlib::SimpleActionClient<cgras_messages::CameraSettingAction>* client;
};

TEST_F(CameraSettingDependencyTest, AllPropertiesWritableInManualMode) {
    std::set<std::string> critical_properties = {
        "exposure_program_mode", "shutter_speed", "iso_sensitivity", "focus_mode"
    };

    Json::Value root1;
    root1["properties"]["exposure_program_mode"]["name"] = "Exposure Program Mode";
    root1["properties"]["exposure_program_mode"]["value_readable"] = "M_Manual";
    root1["properties"]["exposure_program_mode"]["value"] = 1; // Manual mode
    Json::Value root2;
    root2["properties"]["focus_mode"]["name"] = "Focus Mode";
    root2["properties"]["focus_mode"]["value_readable"] = "1";
    root2["properties"]["focus_mode"]["value"] = 1;    // Set to MF (Manual Focus)

    Json::StreamWriterBuilder writer;

    ASSERT_TRUE(setCameraProperty(Json::writeString(writer, root1))) << "Failed to set initial property (Exposure Program Mode)";
    ASSERT_TRUE(setCameraProperty(Json::writeString(writer, root2))) << "Failed to set initial property (Focus Mode)";

    EXPECT_TRUE(checkIfAllPropertiesWritable(critical_properties))
        << "Not all properties became writable in manual mode with manual focus.";
}

TEST_F(CameraSettingDependencyTest, AllPropertiesWritableInAperturePriority) {
    std::set<std::string> critical_properties = {
        "exposure_program_mode", "f_number", "iso_sensitivity", "focus_mode"
    };

    Json::Value root1;
    root1["properties"]["exposure_program_mode"]["name"] = "Exposure Program Mode";
    root1["properties"]["exposure_program_mode"]["value_readable"] = "A_AperturePriority";
    root1["properties"]["exposure_program_mode"]["value"] = 3; // Aperture Priority mode
    Json::Value root2;
    root2["properties"]["focus_mode"]["name"] = "Focus Mode";
    root2["properties"]["focus_mode"]["value_readable"] = "6";
    root2["properties"]["focus_mode"]["value"] = 6;            // Set to DMF (Direct Manual Focus)

    Json::StreamWriterBuilder writer;

    ASSERT_TRUE(setCameraProperty(Json::writeString(writer, root1))) << "Failed to set initial property (Exposure Program Mode)";
    ASSERT_TRUE(setCameraProperty(Json::writeString(writer, root2))) << "Failed to set initial property (Focus Mode)";

    EXPECT_TRUE(checkIfAllPropertiesWritable(critical_properties))
        << "Not all properties became writable in aperture priority mode with DMF focus.";
}

TEST_F(CameraSettingDependencyTest, AllPropertiesWritableInShutterPriority) {
    std::set<std::string> critical_properties = {
        "exposure_program_mode", "iso_sensitivity", "focus_mode"
    };

    Json::Value root1;
    root1["properties"]["exposure_program_mode"]["name"] = "Exposure Program Mode";
    root1["properties"]["exposure_program_mode"]["value_readable"] = "S_ShutterSpeedPriority";
    root1["properties"]["exposure_program_mode"]["value"] = 4; // Shutter Priority mode
    Json::Value root2;
    root2["properties"]["focus_mode"]["name"] = "Focus Mode";
    root2["properties"]["focus_mode"]["value_readable"] = "AF_S";
    root2["properties"]["focus_mode"]["value"] = 2;            // AF-S mode, testing shutter priority dependencies

    Json::StreamWriterBuilder writer;

    ASSERT_TRUE(setCameraProperty(Json::writeString(writer, root1))) << "Failed to set initial property (Exposure Program Mode)";
    ASSERT_TRUE(setCameraProperty(Json::writeString(writer, root2))) << "Failed to set initial property (Focus Mode)";

    EXPECT_TRUE(checkIfAllPropertiesWritable(critical_properties))
        << "Not all properties became writable in shutter priority mode with AF-S focus.";
}



int main(int argc, char** argv) {
    ros::init(argc, argv, "camera_setting_dependency_test");
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
