#pragma once

#include "dt_init.h"

// DisplayTask Interval & Task priority
#define DISPLAYTASK_INTERVAL 33

// Display initialization
DisplayInitResult display_init()
{
    return DisplayInitResult::OK;
}

