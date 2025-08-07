#include <ros/ros.h>
#include <gtest/gtest.h>
#include <actionlib/client/simple_action_client.h>
#include <cgras_messages/SnapAction.h> // Include the action definition
#include <cgras_messages/MoveAction.h>
#include <std_msgs/String.h>
#include <thread>
#include <chrono>

#include <boost/bind.hpp>
using namespace boost::placeholders;  // For _1, _2, etc.

using namespace cgras_messages;
// Define a typedef for the action client
typedef actionlib::SimpleActionClient<cgras_messages::SnapAction> SnapActionClient;
typedef actionlib::SimpleActionClient<cgras_messages::MoveAction> MoveActionClient;

class SnapActionTest : public ::testing::Test {
protected:
    ros::NodeHandle nh_;
    ros::Publisher light_tog;
    ros::Subscriber telem_sub;
    ros::Subscriber light_val;
    bool got_telem;
    bool got_lght_val;
    std::string telem_message;
    std::string light_val_message; 

    // Initialize action client in the constructor
    SnapActionTest() : snap_action_client_("/cgras/camera/snap", true), move_action_client_("/cgras/robot/move", true) {
        light_tog = nh_.advertise<std_msgs::String>("camera_enclosure/command_LED_INTENSITY", 10);
        telem_sub = nh_.subscribe("camera_enclosure/system_status_TEMP", 10, &SnapActionTest::telem_callback, this);
        light_val = nh_.subscribe("camera_enclosure/system_status_LED_INTENSITY", 10, &SnapActionTest::light_val_callback, this);
        got_telem = false;
        got_lght_val = false;
        // Wait for the action server to start
        ROS_INFO("Waiting for the snap action server to start...");
        snap_action_client_.waitForServer();
        //move_action_client_.waitForServer();
        ROS_INFO("Snap action server started.");
    }

    SnapActionClient snap_action_client_;
    MoveActionClient move_action_client_;

    void telem_callback(const std_msgs::String::ConstPtr & msg) {
        got_telem = true;
        telem_message = msg->data;
    }

    void light_val_callback(const std_msgs::String::ConstPtr & msg) {
        got_lght_val = true;
        light_val_message = msg->data;
    }

public:
    void snap_active_callback()
    {
        // Essentially when the camera action server begins work doing whatever it does (focus->capture->file_transfers->etc)
        ROS_INFO("Snap action ACTIVE.");
    }

    void snap_feedback_callback(const cgras_messages::SnapFeedbackConstPtr& feedback)
    {
        // This is directly after the image is captured but before what ever else is going on with image transport...
        // NOTE: the light is getting turned off at the previous location after "waitForResult" this just means it gets turned off twice
        //  - feel free to remove the double when you check your code in and update the associated production (non-unit_test)) control loop
        std_msgs::String lght_msg;
        lght_msg.data = "0";
        light_tog.publish(lght_msg);
    }

    void snap_done_callback(const actionlib::SimpleClientGoalState& state, const cgras_messages::SnapResultConstPtr& result)
    {
        // Done done...
        ROS_INFO("Snap action DONE.");
    }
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
    boost::bind(&SnapActionTest::snap_done_callback, static_cast<SnapActionTest *>(this), _1, _2);
    snap_action_client_.sendGoal(
        goal,
        boost::bind(&SnapActionTest::snap_done_callback, static_cast<SnapActionTest *>(this), _1, _2),
        boost::bind(&SnapActionTest::snap_active_callback, static_cast<SnapActionTest *>(this)),
        boost::bind(&SnapActionTest::snap_feedback_callback, static_cast<SnapActionTest *>(this), _1));

    // Wait for the action to complete or time out after 10 seconds
    bool finished_before_timeout = snap_action_client_.waitForResult(ros::Duration(20.0));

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

    // TYPE DEFINITIONS
    // int8 MOVE_TO_CAPTURE = 1
    // int8 MOVE_TO_STOW = 2
    // int8 MOVE_TO_CALIBRATE_TAG = 3
    // int8 MOVE_TO_READ_RFID_TAG = 4
    cgras_messages::MoveGoal move_goal;
    move_goal.type = 2; // STOW
    move_goal.tank_id = 1;
    move_goal.placement_x = 0;
    move_goal.placement_y = 0;
    move_goal.capture_x = 0;
    move_goal.capture_x = 0;

    ros::Time start_time = ros::Time::now();

    ros::AsyncSpinner spinner(1);
    spinner.start();

    std_msgs::String lght_msg;

    for (int i = 0; i < 1200; ++i) {
        lght_msg.data = "40";
        light_tog.publish(lght_msg);
        std::this_thread::sleep_for(std::chrono::milliseconds(1000));

        move_action_client_.sendGoal(move_goal);
        bool move_finished_before_timeout = move_action_client_.waitForResult(ros::Duration(30.0));
        std::this_thread::sleep_for(std::chrono::milliseconds(10000));
        move_goal.type = 1;
        continue;


        ROS_INFO("Sending capture command %d...", i + 1);
        ros::Duration time_upto = ros::Time::now() - start_time;
        GTEST_LOG_(INFO)  << "Time since start " << time_upto.toSec() << " seconds.";

        if (got_telem) {
            ROS_INFO("Temperatures %s ", telem_message.c_str());
        }
        if (got_lght_val) {
            ROS_INFO("LED Setting %s ", light_val_message.c_str());
        }
        boost::bind(&SnapActionTest::snap_done_callback, static_cast<SnapActionTest *>(this), _1, _2);
        snap_action_client_.sendGoal(
            goal,
            boost::bind(&SnapActionTest::snap_done_callback, static_cast<SnapActionTest *>(this), _1, _2),
            boost::bind(&SnapActionTest::snap_active_callback, static_cast<SnapActionTest *>(this)),
            boost::bind(&SnapActionTest::snap_feedback_callback, static_cast<SnapActionTest *>(this), _1));

        // Wait for the action to complete or time out after 10 seconds
        bool finished_before_timeout = snap_action_client_.waitForResult(ros::Duration(30.0));
        ASSERT_TRUE(finished_before_timeout) << "Snap action " << i + 1 << " did not finish before the timeout.";
        lght_msg.data = "0";
        light_tog.publish(lght_msg);
        std::this_thread::sleep_for(std::chrono::milliseconds(1000));
        // Verify action success
        actionlib::SimpleClientGoalState state = snap_action_client_.getState();
        const cgras_messages::SnapResultConstPtr& result = snap_action_client_.getResult();
        EXPECT_EQ(state, actionlib::SimpleClientGoalState::SUCCEEDED) << "Snap action " << i + 1 << " did not succeed.";
        EXPECT_FALSE(result->image.data.empty()) << "Result image for action " << i + 1 << " is empty.";
        EXPECT_TRUE(result->error.empty()) << "Unexpected error message in action " << i + 1 << ".";
        GTEST_LOG_(INFO) << result->error;
    }
    ros::Duration time_taken = ros::Time::now() - start_time;
    GTEST_LOG_(INFO)  << "Completed in " << time_taken.toSec() << " seconds.";
    spinner.stop();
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
        boost::bind(&SnapActionTest::snap_done_callback, static_cast<SnapActionTest *>(this), _1, _2);
        snap_action_client_.sendGoal(
            goal,
            boost::bind(&SnapActionTest::snap_done_callback, static_cast<SnapActionTest *>(this), _1, _2),
            boost::bind(&SnapActionTest::snap_active_callback, static_cast<SnapActionTest *>(this)),
            boost::bind(&SnapActionTest::snap_feedback_callback, static_cast<SnapActionTest *>(this), _1));

        // Wait for the action to complete or time out after 10 seconds
        bool finished_before_timeout = snap_action_client_.waitForResult(ros::Duration(20.0));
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
    ::testing::GTEST_FLAG(filter) = "SnapActionTest.SequentialCaptureCommandsTest";
    return RUN_ALL_TESTS();
}
