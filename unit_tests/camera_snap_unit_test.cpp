#include <ros/ros.h>
#include <gtest/gtest.h>
#include <actionlib/client/simple_action_client.h>
#include <cgras_messages/SnapAction.h> // Include the action definition

// Define a typedef for the action client
typedef actionlib::SimpleActionClient<cgras_messages::SnapAction> SnapActionClient;

class SnapActionTest : public ::testing::Test {
protected:
    // Initialize action client in the constructor
    SnapActionTest() : snap_action_client_("/cgras/camera/snap", true) {
        // Wait for the action server to start
        ROS_INFO("Waiting for the snap action server to start...");
        snap_action_client_.waitForServer();
        ROS_INFO("Snap action server started.");
    }

    SnapActionClient snap_action_client_;
};

// Test case to verify the "capture" command
TEST_F(SnapActionTest, CaptureCommandTest) {
    // Set up the goal with the "capture" command
    cgras_messages::SnapGoal goal;
    goal.command = "capture";
    goal.tank_id = 0;
    goal.tile_x = 0;
    goal.tile_y = 0;
    goal.grid_x = 0;
    goal.grid_y = 0;

    // Send the goal to the action server and wait for the result
    ROS_INFO("Sending capture command...");
    snap_action_client_.sendGoal(goal);

    // Wait for the action to complete or time out after 10 seconds
    bool finished_before_timeout = snap_action_client_.waitForResult(ros::Duration(10.0));

    // Check if the action completed within the timeout
    ASSERT_TRUE(finished_before_timeout) << "The snap action did not finish before the timeout.";

    // Check the result for success or failure
    actionlib::SimpleClientGoalState state = snap_action_client_.getState();
    const cgras_messages::SnapResultConstPtr& result = snap_action_client_.getResult();

    // Verify that the action succeeded and the result is valid
    EXPECT_EQ(state, actionlib::SimpleClientGoalState::SUCCEEDED) << "Snap action did not succeed.";
    EXPECT_FALSE(result->image.data.empty()) << "Result image is empty.";
    EXPECT_EQ(result->metadata, "{\"grid_x\":0,\"grid_y\":0,\"success\":true,\"tank_id\":0,\"tile_x\":0,\"tile_y\":0}") << "Unexpected metadata in the result.";
    EXPECT_TRUE(result->error.empty()) << "Unexpected error message in the result.";

    // Compute image size in bytes
    size_t bytes_per_pixel = result->image.step / result->image.width; // Step divided by width gives bytes per pixel
    size_t image_size_bytes = result->image.height * result->image.width * bytes_per_pixel;

    // Log and check the image size
    GTEST_LOG_(INFO) << "Image size: " << image_size_bytes << " bytes ("
                     << result->image.height << "x" << result->image.width
                     << ", " << bytes_per_pixel << " bytes per pixel).";

    // Optional: Add an assertion for expected image size range if known
    ASSERT_GT(image_size_bytes, 0) << "Image size should be greater than 0.";
}

TEST_F(SnapActionTest, SequentialCaptureCommandsTest) {
    cgras_messages::SnapGoal goal;
    goal.command = "capture";
    goal.tank_id = 0;
    goal.tile_x = 0;
    goal.tile_y = 0;
    goal.grid_x = 0;
    goal.grid_y = 0;
    ros::Time start_time = ros::Time::now();

    for (int i = 0; i < 100; ++i) {
        ROS_INFO("Sending capture command %d...", i + 1);
        snap_action_client_.sendGoal(goal);

        // Wait for the action to complete or time out after 10 seconds
        bool finished_before_timeout = snap_action_client_.waitForResult(ros::Duration(10.0));
        ASSERT_TRUE(finished_before_timeout) << "Snap action " << i + 1 << " did not finish before the timeout.";

        // Verify action success
        actionlib::SimpleClientGoalState state = snap_action_client_.getState();
        const cgras_messages::SnapResultConstPtr& result = snap_action_client_.getResult();
        EXPECT_EQ(state, actionlib::SimpleClientGoalState::SUCCEEDED) << "Snap action " << i + 1 << " did not succeed.";
        EXPECT_FALSE(result->image.data.empty()) << "Result image for action " << i + 1 << " is empty.";
        EXPECT_TRUE(result->error.empty()) << "Unexpected error message in action " << i + 1 << ".";
    }
    ros::Duration time_taken = ros::Time::now() - start_time;
    GTEST_LOG_(INFO)  << "Completed in " << time_taken.toSec() << " seconds.";
}

TEST_F(SnapActionTest, ContinuousCaptureCommandsTest) {
    cgras_messages::SnapGoal goal;
    goal.command = "capture";
    goal.tank_id = 0;
    goal.tile_x = 0;
    goal.tile_y = 0;
    goal.grid_x = 0;
    goal.grid_y = 0;

    // Duration for the test
    ros::Duration test_duration(30.0); // 30 seconds
    ros::Time start_time = ros::Time::now();
    int capture_count = 0;

    while (ros::Time::now() - start_time < test_duration) {
        ROS_INFO("Sending continuous capture command %d...", capture_count + 1);
        snap_action_client_.sendGoal(goal);

        // Wait for the action to complete or time out after 10 seconds
        bool finished_before_timeout = snap_action_client_.waitForResult(ros::Duration(10.0));
        ASSERT_TRUE(finished_before_timeout)
            << "Continuous snap action " << capture_count + 1 << " did not finish before the timeout.";

        // Verify action success
        actionlib::SimpleClientGoalState state = snap_action_client_.getState();
        const cgras_messages::SnapResultConstPtr& result = snap_action_client_.getResult();
        EXPECT_EQ(state, actionlib::SimpleClientGoalState::SUCCEEDED)
            << "Continuous snap action " << capture_count + 1 << " did not succeed.";
        EXPECT_FALSE(result->image.data.empty())
            << "Result image for continuous action " << capture_count + 1 << " is empty.";
        EXPECT_TRUE(result->error.empty())
            << "Unexpected error message in continuous action " << capture_count + 1 << ".";

        capture_count++;
    }

    GTEST_LOG_(INFO) << "Completed " << capture_count << " capture commands in " << test_duration.toSec() << " seconds.";
}

int main(int argc, char** argv) {
    ros::init(argc, argv, "snap_action_test");
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
