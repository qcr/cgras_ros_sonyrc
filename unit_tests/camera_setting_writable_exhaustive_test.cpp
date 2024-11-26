#include <ros/ros.h>
#include <actionlib/client/simple_action_client.h>
#include <cgras_messages/CameraSettingAction.h>
#include <gtest/gtest.h>
#include <jsoncpp/json/json.h>
#include <set>
#include <vector>
#include <map>
#include <string>

class CameraSettingExhaustiveTest : public ::testing::Test {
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

    bool areAllPropertiesWritable() {
        Json::Value query;
        query["properties"] = Json::Value(Json::objectValue);

        // Query all properties
        for (const auto& [property, _] : allProperties) {
            query["properties"][property]["name"] = property;
        }

        Json::StreamWriterBuilder writer;
        std::string json_data = Json::writeString(writer, query);

        cgras_messages::CameraSettingGoal goal;
        goal.command = "get";
        goal.data = json_data;

        client->sendGoal(goal);
        client->waitForResult();

        auto result = client->getResult();
        if (result && result->error.empty()) {
            Json::Reader reader;
            Json::Value response;
            reader.parse(result->config, response);

            for (const auto& [property, _] : allProperties) {
                if (!response["properties"][property]["writable"].asBool()) {
                    ROS_WARN_STREAM("Property " << property << " is not writable.");
                    return false;
                }
            }
            return true;
        }
        ROS_ERROR("Failed to retrieve properties or encountered an error.");
        return false;
    }

    actionlib::SimpleActionClient<cgras_messages::CameraSettingAction>* client;

    std::map<std::string, std::vector<int>> allProperties = {
        {"aspect_ratio", {1, 3, 2, 4}},
        {"exposure_bias_compensation", {5000, 4700, 4300, 4000, 3700, 3300, 3000, 2700, 2300, 2000, 1700, 1300, 1000, 700, 300, 0}},
        {"exposure_program_mode", {32768, 2, 3, 4, 1, 7, 32772, 32776, 32775, 32773, 32774}},
        {"f_number", {280, 320, 350, 400, 450, 500, 560, 630, 710, 800, 900, 1000, 1100, 1300, 1400, 1600}},
        {"focus_area", {1, 2, 3, 6, 5, 4, 7}},
        {"focus_mode", {2, 4, 3, 6, 1}},
        {"image_size", {1, 2, 3}},
        {"iso_sensitivity", {16777215, 268435506, 268435520, 268435536, 100, 125, 160, 200, 250, 320, 400, 500, 640, 800, 1000, 1250, 1600}},
        {"shutter_speed", {19660810, 16384010, 13107210, 9830410, 8519690, 6553610, 5242890, 3932170, 3276810}},
        {"white_balance", {0, 17, 18, 19, 20, 33, 34, 35, 36, 1, 256, 257, 258, 259}}
    };
};

TEST_F(CameraSettingExhaustiveTest, ExhaustivePropertyWritability) {
    // Table to track if each property has been writable at least once
    std::map<std::string, bool> property_writability;
    for (const auto& [property, _] : allProperties) {
        property_writability[property] = false;  // Initialize all properties as not writable
    }

    for (const auto& [property, values] : allProperties) {
        for (const auto& value : values) {
            Json::Value setting;
            setting["properties"][property]["name"] = property;
            setting["properties"][property]["value"] = value;

            Json::StreamWriterBuilder writer;
            std::string json_data = Json::writeString(writer, setting);

            // Try setting the property to the current value
            ASSERT_TRUE(setCameraProperty(json_data))
                << "Failed to set property: " << property << " to value: " << value;

            // Check if all properties are writable
            Json::Value query;
            query["properties"] = Json::Value(Json::objectValue);

            // Dynamically query all properties for writability
            for (const auto& [key, _] : allProperties) {
                query["properties"][key]["name"] = key;
            }

            std::string query_json = Json::writeString(writer, query);
            cgras_messages::CameraSettingGoal goal;
            goal.command = "get";
            goal.data = query_json;

            client->sendGoal(goal);
            client->waitForResult();

            auto result = client->getResult();
            ASSERT_TRUE(result && result->error.empty()) << "Failed to query properties or received error response.";

            Json::Reader reader;
            Json::Value response;
            reader.parse(result->config, response);

            // Update property writability table
            for (const auto& [key, _] : allProperties) {
                if (response["properties"][key]["writable"].asBool()) {
                    property_writability[key] = true;
                }
            }
        }
    }

    // Verify all properties were writable at least once
    for (const auto& [property, writable] : property_writability) {
        EXPECT_TRUE(writable) << "Property " << property << " was never writable during the test.";
    }
}

int main(int argc, char** argv) {
    ros::init(argc, argv, "camera_setting_exhaustive_test");
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
