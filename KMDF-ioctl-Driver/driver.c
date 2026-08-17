#include "Driver.h"
#include <vadefs.h>

NTSTATUS DriverEntry(
    PDRIVER_OBJECT DriverObject,
    PUNICODE_STRING RegistryPath
) {
    WDF_DRIVER_CONFIG config;
    NTSTATUS status;

    WDF_DRIVER_CONFIG_INIT(
        &config,
        EvtDeviceAdd
    );

    status = WdfDriverCreate(
        DriverObject,
        RegistryPath,
        WDF_NO_OBJECT_ATTRIBUTES,
        &config,
        WDF_NO_HANDLE
    );

    return status;
}

VOID EvtIoDeviceControl(WDFQUEUE Queue,
    WDFREQUEST Request,
    size_t outputBufferLength,
    size_t inputBufferLength,
    ULONG IoControlCode)
{

    UNREFERENCED_PARAMETER(Queue);
    UNREFERENCED_PARAMETER(outputBufferLength);

    NTSTATUS status = STATUS_SUCCESS;

    switch (IoControlCode) {
    case IOCTL_ECHO: {

        PVOID Ibuffer = NULL;
        size_t Ilength = 0;

        // 1. retrieve input buffer METHOD_BUFFERED
      
        status = WdfRequestRetrieveInputBuffer(Request,
            1,
            &Ibuffer,
            &Ilength);

        if (!NT_SUCCESS(status)) {
            WdfRequestComplete(Request, status);
            return;
        }

        // 2. okay now i dont rly check for nulltermination. i mean i do i just stop making the chars to uppercase idk if thats such a crazy good idea
        
        char* str = (char*)Ibuffer;

        for (size_t i = 0; i < Ilength; i++) {
            str[i] = RtlUpperChar(str[i]);
        }

        // 3. copy the modified data back
        WdfRequestCompleteWithInformation(
            Request,
            STATUS_SUCCESS,
            inputBufferLength
        );

        return;
    }

    default: status = STATUS_INVALID_DEVICE_REQUEST; break;
    }

    WdfRequestComplete(Request, status);
}


NTSTATUS EvtDeviceAdd(
    WDFDRIVER Driver,
    PWDFDEVICE_INIT DeviceInit
) {
    UNREFERENCED_PARAMETER(Driver);
    NTSTATUS status;
    WDFDEVICE device;

    status = WdfDeviceCreate(
        &DeviceInit,
        WDF_NO_OBJECT_ATTRIBUTES,
        &device
    );

    if (!NT_SUCCESS(status)) {
        return status;
    }

    status = WdfDeviceCreateDeviceInterface(
        device,
        &GUID_DEVINTERFACE_KMDF_IOCTL_DEMO,
        NULL
    );

    if (!NT_SUCCESS(status)) {
        return status;
    }

    WDF_IO_QUEUE_CONFIG queueConfig;
    WDFQUEUE queue;

    WDF_IO_QUEUE_CONFIG_INIT_DEFAULT_QUEUE(
        &queueConfig,
        WdfIoQueueDispatchSequential
    );

    queueConfig.EvtIoDeviceControl = EvtIoDeviceControl;

    status = WdfIoQueueCreate(
        device,
        &queueConfig,
        WDF_NO_OBJECT_ATTRIBUTES,
        &queue
    );

    if (!NT_SUCCESS(status)) {
        return status;
    }

    return STATUS_SUCCESS;
}