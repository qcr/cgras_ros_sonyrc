#include <ros/ros.h>
#include <gtest/gtest.h>
#include <actionlib/client/simple_action_client.h>
#include <cgras_messages/SnapAction.h> // Include the action definition
#include <memory>

// Define a typedef for the action client
typedef actionlib::SimpleActionClient<cgras_messages::SnapAction> SnapActionClient;

class SnapActionTest : public ::testing::Test {
protected:
    // Initialize action client in the constructor
    SnapActionTest() : snap_action_client_("snap_action", true) {
        // Wait for the action server to start
        ROS_INFO("Waiting for the snap action server to start...");
        snap_action_client_.waitForServer();
        ROS_INFO("Snap action server started.");
    }

    SnapActionClient snap_action_client_;
};

// Test case: Camera reconnecting error
TEST_F(SnapActionTest, CameraReconnectingError) {
    // Simulate the camera reconnecting state
    ros::param::set("/camera_reconnecting", true); // Simulate a parameter that camera_server would check

    // Create and send the goal with "capture" command
    cgras_messages::SnapGoal goal;
    goal.command = "capture";
    snap_action_client_.sendGoal(goal);

    // Wait for the action to complete or time out
    bool finished_before_timeout = snap_action_client_.waitForResult(ros::Duration(10.0));
    ASSERT_TRUE(finished_before_timeout) << "The snap action did not finish before the timeout.";

    // Verify that the action was aborted with the expected error message
    actionlib::SimpleClientGoalState state = snap_action_client_.getState();
    const cgras_messages::SnapResultConstPtr& result = snap_action_client_.getResult();

    EXPECT_EQ(state, actionlib::SimpleClientGoalState::ABORTED) << "Expected action to be aborted.";
    EXPECT_EQ(result->error, "Error: The camera is reconnecting, please try again later.") << "Unexpected error message.";

    // Reset the camera reconnecting state
    ros::param::set("/camera_reconnecting", false);
}

// Test case: Camera capture failure
TEST_F(SnapActionTest, CaptureCommandFailure) {
    // Simulate a failed camera snapshot
    ros::param::set("/camera_capture_failure", true); // Another parameter for testing purposes

    // Create and send the goal with "capture" command
    cgras_messages::SnapGoal goal;
    goal.command = "capture";
    snap_action_client_.sendGoal(goal);

    // Wait for the action to complete or time out
    bool finished_before_timeout = snap_action_client_.waitForResult(ros::Duration(10.0));
    ASSERT_TRUE(finished_before_timeout) << "The snap action did not finish before the timeout.";

    // Verify that the action was aborted with the expected error message
    actionlib::SimpleClientGoalState state = snap_action_client_.getState();
    const cgras_messages::SnapResultConstPtr& result = snap_action_client_.getResult();

    EXPECT_EQ(state, actionlib::SimpleClientGoalState::ABORTED) << "Expected action to be aborted.";
    EXPECT_TRUE(result->error.find("Error: Camera failed to capture a snap-shot image.") != std::string::npos) << "Unexpected error message.";

    // Reset the camera capture failure state
    ros::param::set("/camera_capture_failure", false);
}

// Test case: Invalid command
TEST_F(SnapActionTest, InvalidCommandError) {
    // Send a goal with an invalid command
    cgras_messages::SnapGoal goal;
    goal.command = "invalid_command";
    snap_action_client_.sendGoal(goal);

    // Wait for the action to complete or time out
    bool finished_before_timeout = snap_action_client_.waitForResult(ros::Duration(10.0));
    ASSERT_TRUE(finished_before_timeout) << "The snap action did not finish before the timeout.";

    // Verify that the action was aborted with the expected error message
    actionlib::SimpleClientGoalState state = snap_action_client_.getState();
    const cgras_messages::SnapResultConstPtr& result = snap_action_client_.getResult();

    EXPECT_EQ(state, actionlib::SimpleClientGoalState::ABORTED) << "Expected action to be aborted.";
    EXPECT_EQ(result->error, "Warning: The invalid_command command is either malformed or not implemented.") << "Unexpected error message.";
}

int main(int argc, char** argv) {
    ros::init(argc, argv, "snap_action_test");
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
