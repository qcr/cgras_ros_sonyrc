#pragma once
/**
 * @file mcu.hpp
 * @authors [Original] Gavin Suddrey (g.suddrey@qut.edu.au), Dasun Gunasinghe (dasun.gunasinghe@qut.edu.au)
 * @brief Updates from original (2022-07-06). Renaming of class to be more generic for future usecases
 * @version 0.2
 * @date 2023-10-05
 * 
 * @copyright Copyright (c) 2023
 * 
 */

#include <thread>
#include <unordered_map>
#include <functional>
#include <sys/epoll.h>
#include <iostream>
#include <termios.h>
#include <fcntl.h>
#include <ros/ros.h>
#include <chrono>
#include <thread>
#include "MCUMessage.hpp"


#define MAX_EVENTS 1

/**
 * @brief The MCU is responsible for managing serial communications between the ROS side node and controller hardware. 
 * 
 * NMEA strings are read from the control hardware by a dedicated thread, checked for validity, and transmitted to either a listener that has been registered for the NMEA string type associated with the read message (see MCU::addListener), 
 * or passed to a default handler (see MCU::setDefault). If no default handler exists registered, unknown messages are discarded.
 * 
 * NMEA strings are written to the controller hardware by calling the MCU::write function.
 */
class MCU {

  public:
  /**
   * @brief Construct a new AGVMCU object
   */
  MCU();
  /**
   * @brief Destroy the AGVMCU object
   * 
   * Invokes AGVMCU::close
   */
  ~MCU();

  /**
   * @brief Opens the serial connection to the robot motor controller hardware and starts the read thread
   * 
   * @param port The serial port of the robot motor controller (e.g, /dev/avg)
   * @param baud The baud rate of the serial port
   */
  void open(const std::string port, int baud);

  /**
   * @brief Closes the serial connection between the AGVMCU and the robot motor controller and stops the read thread
   * 
   * This does nothing if no connection is open
   */
  void close();

  /**
   * @brief Get the is_open flag
  */
  bool get_is_open(void);

  /**
   * @brief Sets the serial device parameters such as baud rate and non-blocking io
   * 
   * @param baud The desired baud rate of the serial port
   * @return bool - True if the operation was successful
   */
  bool set_device_params(int baud);
  
  /**
   * @brief Adds a listener for handling NMEA string messages with the type message_type
   * 
   * @param message_type The NMEA string message type (e.g., AGVSM)
   * @param listener The listener for handling NMEA strings that match message_type
   */
  void addListener(std::string message_type, std::function<void(std::string&, bool)> listener);

  /**
   * @brief Set the Default object handler for NMEA string messages with no associated listener
   * @param listener The listener for handling unknown NMEA strings
   */
  void setDefault(std::function<void(std::string&, bool)> listener);

  /**
   * @brief Writes NMEA strings to the robot motor controller hardware
   * 
   * @param message The message to be written to the robot motor controller hardware
   */
  void write(std::string message);

  void standard_read(void);
  void empty_msg(void);

  private:

    /**
   * @brief Reads strings from the serial device. 
   * 
   * Strings should be delimited by the special character sequence \r\n
   * 
   * @return std::string The message read from the serial device
   */
  std::string _read();

  /**
   * @brief Blocks until _device is ready to to be read using _read or timeout expires
   * 
   * @return int 1 if _device is ready to read, 0 if timeout expires
   */
  int _poll();

  /**
   * @brief A map of NMEA message types and their associated listeners
   */
  std::unordered_map<std::string, std::function<void(std::string&, bool)> > _listeners;

  /**
   * @brief The default message handler
   */
  std::function<void(std::string&, bool)> _default;

  /**
   * @brief Thread object used to create the read thread
   */
  std::thread _thread;

  /**
   * @brief The file descriptor of the serial port connection 
   */
  int _device;

  /**
   * @brief The file descriptor of the epoll instance used for watching _device
   * 
   */
  int _epollfd;

  /**
   * @brief Whether the serial port is open (used to terminate the read thread)
   */
  bool _is_open;
  int _poll_count;

  struct epoll_event _ev, _events[MAX_EVENTS];
};
