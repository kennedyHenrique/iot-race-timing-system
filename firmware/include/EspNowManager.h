#ifndef ESP_NOW_MANAGER_H
#define ESP_NOW_MANAGER_H

#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include "EspNowProtocol.h"

class EspNowManager {
private:
    static EspNowManager *instance;

    uint8_t peerMac[6] = {0};
    const char *targetSsid = nullptr;
    uint32_t txSequence = 0;

    // Estado usado pelo Receptor (Pórtico de Largada)
    volatile bool finishAReceived = false;
    volatile bool finishBReceived = false;
    volatile unsigned long finishATimestampMs = 0;
    volatile unsigned long finishBTimestampMs = 0;
    volatile uint32_t lastSeqCarA = 0;
    volatile uint32_t lastSeqCarB = 0;

    // Estado usado pelo Transmissor (Pórtico de Chegada)
    volatile bool deliveryCompleted = false;
    volatile bool lastDeliverySuccess = false;
    FinishEventPacket lastSentPacket{};
    bool hasPendingRetry = false;

    void syncChannelWithRouter();
    void handleIncomingPacket(const uint8_t *incomingData, int len);

    static void onDataSent(const uint8_t *mac_addr, esp_now_send_status_t status);
    static void onDataRecv(const uint8_t *mac_addr, const uint8_t *incomingData, int len);

public:
    EspNowManager();

    // Inicializa como Receptor no Pórtico de Largada
    bool beginAsReceiver();

    // Inicializa como Transmissor no Pórtico de Chegada
    bool beginAsSender(const uint8_t receiverMac[6], const char *routerSsid);

    // Métodos do Transmissor (Chegada)
    void sendFinishEvent(CarLane lane);
    void updateSender();

    // Métodos do Receptor (Largada)
    void clearPendingEvents();
    bool consumeFinishA(unsigned long &timestampMs);
    bool consumeFinishB(unsigned long &timestampMs);

    static void printMacAddress();
};

#endif // ESP_NOW_MANAGER_H