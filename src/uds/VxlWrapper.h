#pragma once

#ifdef _WIN32
#include <windows.h>
#endif

#include "vxlapi.h"
#include <QByteArray>
#include <cstdint>

class VxlWrapper {
public:
    // Initialize connection to Vector hardware (open port, configure)
    static bool init(uint32_t channelMask, uint32_t baudRate);

    // Close connection
    static void close();

    // Check Vector hardware presence/status
    static bool isHardwareConnected();

    // Check if the Vector CAN interface has been initialized (port open + channel active)
    static bool isInitialized();

    // Send UDS request over CAN (txId: request CAN ID, rxId: response CAN ID, timeout in ms)
    static bool sendUDSRequest(uint32_t txId, uint32_t rxId, 
                                const QByteArray &request, QByteArray &response, 
                                uint32_t timeoutMs = 1000);

private:
    static XLportHandle g_portHandle;
    static uint32_t g_channelMask;
    static bool g_initialized;
    static bool g_driverOpened;
};
