#pragma once

#include "mcu.hpp"

class camera_power_manager
{
public:
    camera_power_manager();

private:

    // The MCU which interfaces to the camera controller hardware.
    MCU mcu;
};
