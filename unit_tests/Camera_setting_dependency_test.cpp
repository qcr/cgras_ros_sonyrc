#include <ros/ros.h>
#include <actionlib/client/simple_action_client.h>
#include <cgras_messages/CameraSettingAction.h>
#include <gtest/gtest.h>
#include <jsoncpp/json/json.h>
#include <set>

class CameraSettingDependencyTest : public ::testing::Test {
protected:
    void SetUp() override {
        client = new actionlib::SimpleActionClient<cgras_messages::CameraSettingAction>("camera_setting_action", true);
        client->waitForServer();
    }

    void TearDown() override {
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
                if (!response["properties"][prop]["writable"].asBool()) {
                    return false;  // A property is not writable, return false
                }
            }
            return true;  // All properties are writable
        }
        return false;
    }

    actionlib::SimpleActionClient<cgras_messages::CameraSettingAction>* client;
};

TEST_F(CameraSettingDependencyTest, AllPropertiesWritableInManualMode) {
    std::set<std::string> critical_properties = {
        "exposure_program_mode", "shutter_speed", "f_number", "iso_sensitivity", "focus_mode"
    };

    Json::Value root;
    root["properties"]["exposure_program_mode"]["name"] = "Exposure Program Mode";
    root["properties"]["exposure_program_mode"]["value_readable"] = "4";
    root["properties"]["exposure_program_mode"]["value"] = 4; // Manual mode
    root["properties"]["focus_mode"]["name"] = "Focus Mode";
    root["properties"]["focus_mode"]["value_readable"] = "1";
    root["properties"]["focus_mode"]["value"] = 1;            // Set to MF (Manual Focus)

    Json::StreamWriterBuilder writer;
    std::string json_data = Json::writeString(writer, root);

    ASSERT_TRUE(setCameraProperty(json_data)) << "Failed to set initial properties";

    EXPECT_TRUE(checkIfAllPropertiesWritable(critical_properties))
        << "Not all properties became writable in manual mode with manual focus.";
}

TEST_F(CameraSettingDependencyTest, AllPropertiesWritableInAperturePriority) {
    std::set<std::string> critical_properties = {
        "exposure_program_mode", "f_number", "iso_sensitivity", "focus_mode"
    };

    Json::Value root;
    root["properties"]["exposure_program_mode"]["name"] = "Exposure Program Mode";
    root["properties"]["exposure_program_mode"]["value_readable"] = "3";
    root["properties"]["exposure_program_mode"]["value"] = 3; // Aperture Priority mode
    root["properties"]["focus_mode"]["name"] = "Focus Mode";
    root["properties"]["focus_mode"]["value_readable"] = "6";
    root["properties"]["focus_mode"]["value"] = 6;            // Set to DMF (Direct Manual Focus)

    Json::StreamWriterBuilder writer;
    std::string json_data = Json::writeString(writer, root);

    ASSERT_TRUE(setCameraProperty(json_data)) << "Failed to set initial properties";

    EXPECT_TRUE(checkIfAllPropertiesWritable(critical_properties))
        << "Not all properties became writable in aperture priority mode with DMF focus.";
}

TEST_F(CameraSettingDependencyTest, AllPropertiesWritableInShutterPriority) {
    std::set<std::string> critical_properties = {
        "exposure_program_mode", "shutter_speed", "iso_sensitivity", "focus_mode"
    };

    Json::Value root;
    root["properties"]["exposure_program_mode"]["name"] = "Exposure Program Mode";
    root["properties"]["exposure_program_mode"]["value_readable"] = "2";
    root["properties"]["exposure_program_mode"]["value"] = 2; // Shutter Priority mode
    root["properties"]["focus_mode"]["name"] = "Focus Mode";
    root["properties"]["focus_mode"]["value_readable"] = "2";
    root["properties"]["focus_mode"]["value"] = 2;            // AF-S mode, testing shutter priority dependencies

    Json::StreamWriterBuilder writer;
    std::string json_data = Json::writeString(writer, root);

    ASSERT_TRUE(setCameraProperty(json_data)) << "Failed to set initial properties";

    EXPECT_TRUE(checkIfAllPropertiesWritable(critical_properties))
        << "Not all properties became writable in shutter priority mode with AF-S focus.";
}

int main(int argc, char** argv) {
    ros::init(argc, argv, "camera_setting_dependency_test");
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
