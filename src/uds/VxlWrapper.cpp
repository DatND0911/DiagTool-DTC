#include "VxlWrapper.h"
#include <iostream>
#include <cstring>
#include <chrono>
#include <thread>

#ifndef USE_VECTOR_API
#define USE_VECTOR_API 0
#endif

XLportHandle VxlWrapper::g_portHandle = XL_INVALID_PORTHANDLE;
uint32_t VxlWrapper::g_channelMask = 0;
bool VxlWrapper::g_initialized = false;
bool VxlWrapper::g_driverOpened = false;

bool VxlWrapper::init(uint32_t channelMask, uint32_t baudRate) {
#if USE_VECTOR_API
    XLstatus status;

    if (!g_driverOpened) {
        status = xlOpenDriver();
        if (status != XL_SUCCESS) {
            std::cerr << "[VxlWrapper] xlOpenDriver failed: " << xlGetErrorString(status) << "\n";
            return false;
        }
        g_driverOpened = true;
    }

    XLdriverConfig config;
    status = xlGetDriverConfig(&config);
    if (status != XL_SUCCESS) {
        std::cerr << "[VxlWrapper] xlGetDriverConfig failed: " << xlGetErrorString(status) << "\n";
        return false;
    }

    // If channelMask == 0 => auto-select the first available CAN channel
    if (channelMask == 0) {
        for (unsigned int i = 0; i < config.channelCount; i++) {
            if (config.channel[i].channelBusCapabilities & XL_BUS_ACTIVE_CAP_CAN) {
                g_channelMask = xlGetChannelMask(config.channel[i].hwType,
                                                 config.channel[i].hwIndex,
                                                 config.channel[i].channelIndex);
                std::cout << "[VxlWrapper] Using CAN channel: " << config.channel[i].name << "\n";
                break;
            }
        }
    } else {
        g_channelMask = channelMask;
    }

    XLaccess xlChannelMask = g_channelMask;
        status = xlOpenPort(&g_portHandle, const_cast<char*>("DiagTool"), g_channelMask, &xlChannelMask,
                            1, XL_INTERFACE_VERSION, XL_BUS_TYPE_CAN);
    if (status != XL_SUCCESS) {
        std::cerr << "[VxlWrapper] xlOpenPort failed: " << xlGetErrorString(status) << "\n";
        return false;
    }

        // Configure bitrate before activating the channel
        status = xlCanSetChannelBitrate(g_portHandle, g_channelMask, baudRate);
        if (status != XL_SUCCESS) {
            std::cerr << "[VxlWrapper] xlCanSetChannelBitrate failed: " << xlGetErrorString(status) << "\n";
            xlClosePort(g_portHandle);
            g_portHandle = XL_INVALID_PORTHANDLE;
            return false;
        }

        // Activate channel (flags = 0 for default/normal mode)
        status = xlActivateChannel(g_portHandle, g_channelMask, XL_BUS_TYPE_CAN, 0);
    if (status != XL_SUCCESS) {
        std::cerr << "[VxlWrapper] xlActivateChannel failed: " << xlGetErrorString(status) << "\n";
        xlClosePort(g_portHandle);
        g_portHandle = XL_INVALID_PORTHANDLE;
        return false;
    }

    g_initialized = true;
    return true;
#else
    std::cerr << "[VxlWrapper] Vector API disabled (USE_VECTOR_API=0). init() returns false.\n";
    g_initialized = false;
    g_portHandle = XL_INVALID_PORTHANDLE;
    g_channelMask = 0;
    return false;
#endif
}

void VxlWrapper::close() {
#if USE_VECTOR_API
    if (g_initialized) {
        xlDeactivateChannel(g_portHandle, g_channelMask);
        xlClosePort(g_portHandle);
        g_initialized = false;
        g_portHandle = XL_INVALID_PORTHANDLE;
    }
    if (g_driverOpened) {
        xlCloseDriver();
        g_driverOpened = false;
    }
#else
    g_initialized = false;
    g_portHandle = XL_INVALID_PORTHANDLE;
    g_channelMask = 0;
#endif
}

bool VxlWrapper::isHardwareConnected() {
#if USE_VECTOR_API
    // Ensure driver is open
    if (!g_driverOpened) {
        if (xlOpenDriver() != XL_SUCCESS) return false;
        g_driverOpened = true;
    }

    XLdriverConfig config;
    XLstatus status = xlGetDriverConfig(&config);
    if (status != XL_SUCCESS) {
        std::cerr << "[VxlWrapper] xlGetDriverConfig failed: " << xlGetErrorString(status) << "\n";
        return false;
    }

    for (unsigned int i = 0; i < config.channelCount; i++) {
        if (config.channel[i].channelBusCapabilities & XL_BUS_ACTIVE_CAP_CAN) {
            return true;
        }
    }
    return false;
#else
    return false;
#endif
}

bool VxlWrapper::sendUDSRequest(uint32_t txId, uint32_t rxId,
                                const QByteArray &request, QByteArray &response,
                                uint32_t timeoutMs) {
#if USE_VECTOR_API
    if (!g_initialized) {
        std::cerr << "[VxlWrapper] Error: Vector interface not initialized!\n";
        return false;
    }

    XLevent ev;
    memset(&ev, 0, sizeof(ev));
    ev.tag = XL_TRANSMIT_MSG;
    ev.tagData.msg.id = txId;
    ev.tagData.msg.dlc = static_cast<unsigned char>(request.size());
    ev.tagData.msg.flags = 0;
    memcpy(ev.tagData.msg.data, request.data(), request.size());

    unsigned int msgCount = 1;
    XLstatus status = xlCanTransmit(g_portHandle, g_channelMask, &msgCount, &ev);
    if (status != XL_SUCCESS) {
        std::cerr << "[VxlWrapper] xlCanTransmit failed: " << xlGetErrorString(status) << "\n";
        return false;
    }

    // Receive response with timeout
    auto startTime = std::chrono::steady_clock::now();
    bool gotResponse = false;

    while (true) {
        unsigned int eventCount = 1;
        status = xlReceive(g_portHandle, &eventCount, &ev);

        if (status == XL_SUCCESS && ev.tag == XL_RECEIVE_MSG) {
            if (ev.tagData.msg.id == rxId) {
                response = QByteArray(reinterpret_cast<char*>(ev.tagData.msg.data), ev.tagData.msg.dlc);
                gotResponse = true;
                break;
            }
        }

    // Check timeout
        auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
                           std::chrono::steady_clock::now() - startTime)
                           .count();
        if (elapsed >= timeoutMs) {
            break;
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }

    if (!gotResponse) {
        std::cerr << "[VxlWrapper] Timeout: No response from ECU\n";
    }

    return gotResponse;
#else
    (void)txId; (void)rxId; (void)request; (void)response; (void)timeoutMs;
    std::cerr << "[VxlWrapper] Vector API disabled (USE_VECTOR_API=0). sendUDSRequest() returns false.\n";
    return false;
#endif
}

bool VxlWrapper::isInitialized() {
#if USE_VECTOR_API
    return g_initialized && g_portHandle != XL_INVALID_PORTHANDLE && g_channelMask != 0;
#else
    return false;
#endif
}
