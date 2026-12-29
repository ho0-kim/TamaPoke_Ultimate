#pragma once
#include "gps_time.h"

enum class GpsStatus : uint8_t { Idle, Searching, Missing, NoData, NoFix, Fixed, Error };
void gpsPrepare();
void gpsStart();
void gpsCancel();
GpsStatus gpsStatus();
bool gpsRunning();
GpsFix gpsResult(uint32_t now);
void gpsDiag(char *buf, size_t n);
