#pragma once

#if defined(DISPLAY_TYPE_DIYLESS3)
#include "display/dt_st7701.h"
#endif

#if defined(DISPLAY_TYPE_GUITION)
#include "display/dt_st7701.h"
#endif

#if defined(DISPLAY_TYPE_ESPNOW)
#include "display/dt_espnow.h"
#endif

void initDisplay();