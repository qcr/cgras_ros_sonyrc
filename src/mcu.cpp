/**
 * @file mcu.cpp
 * @authors [Original] Gavin Suddrey (g.suddrey@qut.edu.au), Dasun Gunasinghe (dasun.gunasinghe@qut.edu.au)
 * @brief Updates from original (2022-07-06). Renaming of class to be more generic for future usecases
 * @version 0.2
 * @date 2023-10-05
 * 
 * @copyright Copyright (c) 2023
 * 
 */

// These are custom headers that need updating
#include "mcu.hpp"

#define MAX_NMEA_BUFFER_SIZE 120

MCU::MCU() : _device(-1), _listeners(), _default(nullptr), _is_open(false), _poll_count(0)
{
  ROS_WARN("MCU: Initialising...\n");
}

MCU::~MCU() 
{
  ROS_WARN("MCU: Destructing...\n");
  close();
}

bool MCU::get_is_open(void)
{
  return _is_open;
}

void MCU::open(const std::string port, int baud) {
  _device = ::open(port.c_str(), O_RDWR | O_NOCTTY);
  
  if (_device <= 0) {
    ROS_ERROR("MCU: Failed to open port: %s", port.c_str());
    return;
  }

  ROS_INFO("MCU: Opened port: %s", port.c_str());
  
  if (!set_device_params(baud)) {
    ROS_ERROR("MCU: Setting device parameters failed");
    return;
  }

  _epollfd = epoll_create(1);

  if (_epollfd < 0) {
    close();
    ROS_ERROR("MCU: Failed to create epoll instance");
    return;
  }
  
  _ev.events = EPOLLIN;
  _ev.data.fd = _device;

  if (epoll_ctl(_epollfd, EPOLL_CTL_ADD, _device, &_ev) == -1) {
    ROS_ERROR("MCU: Failed listening to device descriptor");
    return;
    // ROS_BREAK();
  }

  _is_open = true;

  _thread = std::thread([&]() {
    // while (_is_open) {
    //   ROS_WARN("MCU: Waiting for Poll -> count: [%d]\n", _poll_count);
    //   // Increment Poll Count
    //   _poll_count++;
    //   if (_poll() != 0) {
    //     // Reset Poll Count on Data Receipt
    //     _poll_count = 0;
    //     ROS_WARN("MCU: reading...\n");
    //     std::string message = _read();
    //     ROS_WARN("MCU: message -> %s\n", message.c_str());
    //     if (!MCUMessage::is_valid(message)) {
    //       ROS_WARN("MCU: Invalid message (invalid): %s", message.c_str()); 
    //       continue;
    //     }
    //     std::string message_type = MCUMessage::get_type(message);
    //     if (_listeners.count(message_type) != 0) {
    //       _listeners[message_type](message);
    //     } else if (_default != nullptr) {
    //       _default(message);
    //     }
    //   }

    //   // Bail Out If Poll Count is Failing
    //   if (_poll_count > 10)
    //   {
    //     ROS_ERROR("MCU: Poll Count Exceeded [%d]\n", _poll_count);
    //     _poll_count = 0;
    //     _is_open = false;
    //   }
    // }
    standard_read();
  });
}

void MCU::close() {
  if (_device != -1) {
    ROS_WARN("MCU: Closing MCU Safetly...\n");
    _is_open = false;
    ::close(_device);
    _device = -1;
    _thread.join();
    ROS_WARN("MCU: Thread joined.\n");
  }
  else
  {
    ROS_ERROR("MCU: Nothing to close (no device)...[%d]\n", _device);
  }
}

void MCU::standard_read(void)
{
  while (_is_open) {
    ROS_WARN("MCU: Waiting for Poll -> count: [%d]\n", _poll_count);
    // Increment Poll Count
    _poll_count++;
    if (_poll() != 0) {
      // Reset Poll Count on Data Available
      _poll_count = 0;
      ROS_WARN("MCU: reading...\n");
      std::string message = _read();
      ROS_WARN("MCU: message -> %s\n", message.c_str());
      if (!MCUMessage::is_valid(message)) {
        ROS_WARN("MCU: Invalid message (invalid): %s", message.c_str()); 
        empty_msg();
        continue;
      }
      std::string message_type = MCUMessage::get_type(message);
      ROS_WARN("MCU: message type is: %s\n", message_type.c_str());
      if (_listeners.count(message_type) != 0) {
        //Sending message to listener type with validity of true
        _listeners[message_type](message, true);
      } else if (_default != nullptr) {
        //Sending message to listener type with validity of true
        //NOTE: default is currently unused
        _default(message, true);
      }
    }
    else
    {
      ROS_WARN("MCU: poll timeout...could not read\n");
      empty_msg();
    }

    // Bail Out If Poll Count is Failing
    if (_poll_count > 10)
    {
      ROS_ERROR("MCU: Poll Count Exceeded [%d]\n", _poll_count);
      _poll_count = 0;
      _is_open = false;
    }
    
    //arbitrary wait
    std::this_thread::sleep_for(std::chrono::milliseconds(5));
  }
  ROS_WARN("MCU: Here after Thread While Loop.. Device ID: %d\n", _device);
  //close();
}

void MCU::empty_msg(void)
{
  // Hardcoded message types for updating validity
  // TODO: this should loop through listeners and set as invalid
  // NOTE: should all messages be invalid on call?
  std::string empty_msg = "EMPTY";
  _listeners["LEDS"](empty_msg, false);
  _listeners["RANGE"](empty_msg, false);
}

void MCU::addListener(std::string message_type, std::function<void(std::string&, bool)> cb) {
  _listeners.insert({message_type, cb});
}

void MCU::setDefault(std::function<void(std::string&, bool)> cb) {
  _default = cb;
}

void MCU::write(std::string message) {
  // printf("Sending: %s | size: %d\n", message.c_str(), message.size());
  for (int i = 0; i < message.size(); ++i) {
    ::write(_device, message.c_str() + i, 1);
  }
}

std::string MCU::_read() {
  char buffer[MAX_NMEA_BUFFER_SIZE];
  int i = 0;
  int null_count = 0;
  
  while (i < MAX_NMEA_BUFFER_SIZE) {
    if ( null_count > 1000 )
    {
      ROS_ERROR("MCU: Terminating Buffer Read due to NULL Data");
      _is_open = false;
      break;
    }
    
    int read = ::read(_device, buffer + i, 1);
    if (buffer[i] == '\n') {
      break;
    }
    
    if (read == 0)
    {
      null_count += 1;
    }
    i += read;
  }
  if (i != 0 && buffer[i] == '\n') {
    return std::string(buffer, i-1);
  }

  ROS_WARN("MCU: Invalid message received");
  return std::string("");
}

int MCU::_poll() {
  return epoll_wait(_epollfd, _events, MAX_EVENTS, 500);
}

bool MCU::set_device_params(int baud) 
{	
	struct	termios	options;

	fcntl(_device, F_SETFL, 0 );
	tcgetattr(_device, &options );
	options.c_cflag |= (CLOCAL | CREAD);
	// Set the options for the serial port
	options.c_cflag &= ~CSTOPB;
	options.c_cflag &= ~PARENB;
	options.c_cflag &= ~(CSIZE);
	options.c_cflag |= CS8;
	
	options.c_lflag &= ~(ICANON | ECHO | IEXTEN | ECHONL | ECHOE | ISIG);
	
	options.c_iflag &= ~(IXON);
	options.c_iflag &= ~(IXOFF);
	options.c_iflag &= ~(ICRNL);
	options.c_iflag &= ~(INLCR);
	options.c_cc[VMIN] = 0;
	options.c_cc[VTIME] = 5;
	
	switch (baud) {
		case 4800:
			cfsetispeed( &options, B4800 );
			cfsetospeed( &options, B4800 );
			break;
		case 9600:
			cfsetispeed( &options, B9600 );
			cfsetospeed( &options, B9600 );
			break;
		case 19200:
			cfsetispeed( &options, B19200 );
			cfsetospeed( &options, B19200 );
			break;
		case 38400:
			cfsetispeed( &options, B38400 );
			cfsetospeed( &options, B38400 );
			break;
		case 57600:
			cfsetispeed( &options, B57600 );
			cfsetospeed( &options, B57600 );
			break;
		case 115200:
			cfsetispeed( &options, B115200 );
			cfsetospeed( &options, B115200 );
			break;
          case 230400:
			cfsetispeed( &options, B230400 );
			cfsetospeed( &options, B230400 );
			break;
		default:
			ROS_ERROR("MCU: Invalid baud rate");
      return false;
	}
	
	ROS_INFO("MCU: Set baud rate: %d", baud );
	
	if ( tcsetattr(_device, TCSANOW, &options ) < 0 ) {
		return false;
	} else {
		ROS_INFO("MCU: Serial device initialised");
	}
	
	// Flush the serial port input and output buffers
	tcflush(_device, TCIOFLUSH );
	return true;
}
