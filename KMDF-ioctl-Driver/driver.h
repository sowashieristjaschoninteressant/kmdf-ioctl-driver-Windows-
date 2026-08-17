#pragma once

#include <ntddk.h>
#include <wdf.h>
#include <string.h>
#include "../shared.h"


EVT_WDF_IO_QUEUE_IO_DEVICE_CONTROL EvtIoDeviceControl;

DRIVER_INITIALIZE DriverEntry;
NTSTATUS EvtDeviceAdd(WDFDRIVER Driver,PWDFDEVICE_INIT DeviceInit);