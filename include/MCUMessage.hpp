#pragma once
/**
 * @file MCUMessage.hpp
 * @authors [Original] Gavin Suddrey (g.suddrey@qut.edu.au), Dasun Gunasinghe (dasun.gunasinghe@qut.edu.au)
 * @brief Updates from original (2022-07-06). Renaming of class to be more generic for future usecases
 * @version 0.2
 * @date 2023-10-05
 * 
 * @copyright Copyright (c) 2023
 * 
 */
 
#include <sstream>
#include <string>
#include <locale>
#include <algorithm>

/**
 * @brief MCUMessage is an abstract class that provides a template on which to create new message types. 
 */
class MCUMessage {
  public:
  virtual const std::string body() const = 0;

  std::string str() {
    return "$" + body() + "*" + checksum() + "\r\n";
  }

  std::string checksum() {
    return MCUMessage::checksum(body());
  }
  
  static std::string checksum(std::string body) {
    std::stringstream stream;
    std::string result;
    std::locale loc;

    // printf("DEBUG ON CHECKSUM GEN: body-> %s\n", body.c_str());
    // Convert body into checksum (hex)
    int value = 0;
    for (int i = 0; i < body.size(); ++i) {
      value ^= body[i];
    }
    stream << std::hex << value;


    // printf("DEBUG IN CHECKSUM STREAM: %s | size: %d\n", stream.str().c_str(), stream.str().size());
    // Handle size difference (should expect two bytes - two char representations of a word)
    std::string checksum_string = stream.str();
    if (checksum_string.size() < 2)
    {
      // If less than two, we have calculated an 0x0N value, so update for comparison to a two char string
      checksum_string.insert(0, "0");
    }

    // TODO: do we need to handle any other cases here?

    // return checksum_string.toupper();
    // return std::transform(checksum_string.begin(), checksum_string.end(), checksum_string.begin(), ::toupper);
    return std::string(1, std::toupper(checksum_string[0], loc)) + std::toupper(checksum_string[1], loc);
  }
  
  static std::string get_type(const std::string& message) {
    int index = message.find(',') != std::string::npos 
      ? message.find(',') 
      : message.find('*');
    return message.length() > 0 && index != std::string::npos 
      ? message.substr(1, index - 1)
      : "";
  }

  static bool is_valid(const std::string message) {
    if (message.length() == 0) {
      return false;
    }
    
    // Handle 0xN checksum cases (currently expects 0xNM)
    // location of * to denote location of the beginning of the checksum
    int star_loc = message.find('*');
    std::string message_checksum;
    if (star_loc != std::string::npos)
    {
      // printf("FOUND STAR: loc: %d\n", star_loc);
      //Increase by one to get the start of the checksum char
      message_checksum = message.substr(star_loc+1);
    }
    else
    {
      // Cannot get the checksum location
      return false;
    }

    // Slice the body substring by ignoring the '$' and up to the star '*' location (one space before)
    std::string body = message.substr(1, star_loc-1);
    // printf("DEBUG ON VALID CHECK: body-> %s | checksum_received: %s | body_checksum: %s\n", body.c_str(), message_checksum.c_str(), MCUMessage::checksum(body).c_str());
    // printf("COMPARE: %d | size of message checksum: %d | size of calculated checksum: %d\n",message_checksum.compare(MCUMessage::checksum(body)), message_checksum.size(), MCUMessage::checksum(body).size());
    
    return message_checksum.compare(MCUMessage::checksum(body)) == 0;
  }
};