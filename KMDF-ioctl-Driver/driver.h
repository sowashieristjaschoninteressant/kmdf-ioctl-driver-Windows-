#pragma once

#include <ntddk.h>
#include <wdf.h>
#include <initguid.h>


#define IOCTL_ECHO CTL_CODE( \
    FILE_DEVICE_UNKNOWN, \
    0x800,\
    METHOD_BUFFERED,\
    FILE_ANY_ACCESS\
)

DEFINE_GUID(GUID_DEVINTERFACE_KMDF_IOCTL_DEMO,
    0x12345678, 0x1234, 0x1234, 0x12, 0x34,
    0x12, 0x34, 0x56, 0x78, 0x90, 0xAB
);

EVT_WDF_IO_QUEUE_IO_DEVICE_CONTROL EvtIoDeviceControl;

DRIVER_INITIALIZE DriverEntry;
NTSTATUS EvtDeviceAdd(
    WDFDRIVER Driver,
    PWDFDEVICE_INIT DeviceInit
);