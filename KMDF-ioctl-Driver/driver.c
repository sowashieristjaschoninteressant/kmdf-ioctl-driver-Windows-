#include "Driver.h"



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
    UNREFERENCED_PARAMETER(inputBufferLength);

    NTSTATUS status = STATUS_SUCCESS;

    switch (IoControlCode) {
    case IOCTL_ECHO: {
        PVOID buffer;
        size_t length;
        status = WdfRequestRetrieveInputBuffer(
            Request,
            1,
            &buffer,
            &length
        );

        


        if (NT_SUCCESS(status)) {

            WdfRequestCompleteWithInformation(Request, STATUS_SUCCESS, length);
            return;
        }

        const char message[] = "Hello from kernel";
        size_t messageLength = sizeof(message);

        if (outputBufferLength < messageLength) {
            WdfRequestComplete(
                Request,
                STATUS_BUFFER_TOO_SMALL
            );
            return;
        }

        RtlCopyMemory(
            buffer,
            message,
            messageLength
        );

        WdfRequestCompleteWithInformation(
            Request,
            STATUS_SUCCESS,
            messageLength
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