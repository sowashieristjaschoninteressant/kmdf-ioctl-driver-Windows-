#include <Windows.h>
#include <stdio.h>
#include <SetupAPI.h>
#include <stdlib.h>
#include <winioctl.h>

#include "../shared.h"

#pragma comment(lib, "setupapi.lib")


#define warn(fmt ,...) printf("[-] " fmt "\n", __VA_ARGS__)
#define info(fmt ,...) printf("[=] " fmt "\n", __VA_ARGS__)
#define okay(fmt, ...) printf("[+] " fmt "\n", __VA_ARGS__)


PSP_DEVICE_INTERFACE_DETAIL_DATA_W getDevInterfaceDetails(const GUID* guid) {
       
    HDEVINFO deviceInfo = SetupDiGetClassDevsW(
        guid,
        NULL,
        NULL,
        DIGCF_PRESENT | DIGCF_DEVICEINTERFACE
    );

    if (deviceInfo == INVALID_HANDLE_VALUE) {
        warn("SetupDiGetClassDevs failed % lu\n", GetLastError());
        abort();
    }

    SP_DEVICE_INTERFACE_DATA interfaceData = { 0 };
    interfaceData.cbSize = sizeof(interfaceData);

    if (!SetupDiEnumDeviceInterfaces(
        deviceInfo,
        NULL,
        &GUID_DEVINTERFACE_KMDF_IOCTL_DEMO,
        0,
        &interfaceData
    )) {
        warn("SetupDiEnumDeviceInterfaces failed: %lu ", GetLastError());
        abort();
    }

    DWORD requiredSize = 0;

    SetupDiGetDeviceInterfaceDetailW(
        deviceInfo,
        &interfaceData,
        NULL,
        0,
        &requiredSize,
        NULL
    );

    PSP_DEVICE_INTERFACE_DETAIL_DATA_W detailData =
        (PSP_DEVICE_INTERFACE_DETAIL_DATA_W)malloc(requiredSize);

    if (!detailData) {
        SetupDiDestroyDeviceInfoList(deviceInfo);
        abort();
    }

    detailData->cbSize = sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA_W);

    if (!SetupDiGetDeviceInterfaceDetailW(
        deviceInfo,
        &interfaceData,
        detailData,
        requiredSize,
        NULL,
        NULL
    )) {
        warn("SetupDiGetDeviceInterfaceDetail failed: %lu",
            GetLastError());

        free(detailData);
        SetupDiDestroyDeviceInfoList(deviceInfo);
        abort();
    }

    return detailData;
}

int main() {
    HANDLE hDevice;
    DWORD bytesReturned;

    PSP_DEVICE_INTERFACE_DETAIL_DATA_W detailData =  getDevInterfaceDetails(&GUID_DEVINTERFACE_KMDF_IOCTL_DEMO);

    wprintf(L"Device path: %ls\n", detailData->DevicePath);

    okay("found device guid interface!");

    hDevice = CreateFileW(
        detailData->DevicePath,
        GENERIC_READ | GENERIC_WRITE,
        0,
        NULL,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL,
        NULL
    );

    if (hDevice == INVALID_HANDLE_VALUE) {
        printf("failed to open device... %lu\n", GetLastError());
        return -1;
    }

    okay("handle opened successfully!");

    char Ibuffer[21] = "Hello from user mode";
    char Obuffer[50];



    // damn the acctuall ioctl call
    BOOL success = DeviceIoControl(
        hDevice,
        IOCTL_ECHO,
        Ibuffer,
        sizeof(Ibuffer),
        Obuffer,
        sizeof(Obuffer),
        &bytesReturned,
        NULL
    );

    if (!success) {
        printf("DeviceIoControl failed. Error: %lu\n", GetLastError());
        CloseHandle(hDevice);
        return 1;
    }

    okay("ioctl successfull! ");
    okay("Received: %s", Obuffer);

    CloseHandle(hDevice);
    return 0;
}