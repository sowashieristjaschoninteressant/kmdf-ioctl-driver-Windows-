#include <Windows.h>
#include <stdio.h>
#include <SetupAPI.h>
#include <stdlib.h>
#include <winioctl.h>
#include <initguid.h>

#pragma comment(lib, "setupapi.lib")


#define warn(fmt ,...) printf("[-] " fmt "\n", __VA_ARGS__)
#define info(fmt ,...) printf("[=] " fmt "\n", __VA_ARGS__)
#define okay(fmt, ...) printf("[+] " fmt "\n", __VA_ARGS__)

DEFINE_GUID(GUID_DEVINTERFACE_KMDF_IOCTL_DEMO,
    0x12345678, 0x1234, 0x1234,
    0x12, 0x34, 0x12, 0x34,
    0x56, 0x78, 0x90, 0xAB
);

#define IOCTL_ECHO CTL_CODE( \
    FILE_DEVICE_UNKNOWN, \
    0x800,\
    METHOD_BUFFERED,\
    FILE_ANY_ACCESS\
)

int main() {
    HANDLE hDevice;
    DWORD bytesReturned;

    HDEVINFO deviceInfo = SetupDiGetClassDevsW(
        &GUID_DEVINTERFACE_KMDF_IOCTL_DEMO,
        NULL,
        NULL,
        DIGCF_PRESENT | DIGCF_DEVICEINTERFACE
    );

    if (deviceInfo == INVALID_HANDLE_VALUE) {
        printf("[-] SetupDiGetClassDevs failed %lu\n", GetLastError());
        return -1;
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
        return -1;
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
        return 1;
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
        return 1;
    }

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

    char buffer[128] = "Hello from user mode";

    // damn the acctuall ioctl call
    BOOL success = DeviceIoControl(
        hDevice,
        IOCTL_ECHO,
        buffer,
        sizeof(buffer),
        buffer,
        sizeof(buffer),
        &bytesReturned,
        NULL
    );

    if (!success) {
        printf("DeviceIoControl failed. Error: %lu\n", GetLastError());
        CloseHandle(hDevice);
        return 1;
    }

    okay("ioctl successfull! ");
    okay("Received: %s", buffer);

    CloseHandle(hDevice);
    return 0;
}