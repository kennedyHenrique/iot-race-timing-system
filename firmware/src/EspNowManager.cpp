#include "EspNowManager.h"

EspNowManager *EspNowManager::instance = nullptr;

EspNowManager::EspNowManager()
{
    instance = this;
}

void EspNowManager::printMacAddress()
{
    uint8_t mac[6];
    esp_wifi_get_mac(WIFI_IF_STA, mac);
    Serial.printf("MAC Address deste ESP32-C3: {0x%02X, 0x%02X, 0x%02X, 0x%02X, 0x%02X, 0x%02X}\n",
                  mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
}

bool EspNowManager::beginAsReceiver()
{
    WiFi.mode(WIFI_STA);

    if (esp_now_init() != ESP_OK)
    {
        Serial.println("[ESP-NOW] Falha ao inicializar receptor!");
        return false;
    }

    esp_now_register_recv_cb(EspNowManager::onDataRecv);
    Serial.println("[ESP-NOW] Receptor da Largada pronto.");
    printMacAddress();
    return true;
}

bool EspNowManager::beginAsSender(const uint8_t receiverMac[6], const char *routerSsid)
{
    memcpy(peerMac, receiverMac, 6);
    targetSsid = routerSsid;

    WiFi.mode(WIFI_STA);
    WiFi.disconnect();
    syncChannelWithRouter();

    if (esp_now_init() != ESP_OK)
    {
        Serial.println("[ESP-NOW] Falha ao inicializar transmissor!");
        return false;
    }

    esp_now_register_send_cb(EspNowManager::onDataSent);

    esp_now_peer_info_t peerInfo{};
    memcpy(peerInfo.peer_addr, peerMac, 6);
    peerInfo.channel = 0; // Usa o canal atual configurado no rádio
    peerInfo.encrypt = false;

    if (esp_now_add_peer(&peerInfo) != ESP_OK)
    {
        Serial.println("[ESP-NOW] Falha ao registrar peer da Largada!");
        return false;
    }

    Serial.println("[ESP-NOW] Transmissor da Chegada pareado com sucesso.");
    return true;
}

void EspNowManager::syncChannelWithRouter()
{
    if (targetSsid == nullptr)
        return;

    Serial.printf("[ESP-NOW] Buscando canal Wi-Fi da rede '%s'...\n", targetSsid);
    int n = WiFi.scanNetworks();
    for (int i = 0; i < n; ++i)
    {
        if (WiFi.SSID(i) == targetSsid)
        {
            int32_t ch = WiFi.channel(i);
            esp_wifi_set_promiscuous(true);
            esp_wifi_set_channel(ch, WIFI_SECOND_CHAN_NONE);
            esp_wifi_set_promiscuous(false);
            Serial.printf("[ESP-NOW] Canal sincronizado no CH %d.\n", ch);
            WiFi.scanDelete();
            return;
        }
    }
    WiFi.scanDelete();
    Serial.println("[ESP-NOW] Aviso: SSID não encontrado no scan; mantendo canal padrão.");
}

void EspNowManager::sendFinishEvent(CarLane lane)
{
    FinishEventPacket packet;
    packet.magic = PACKET_MAGIC;
    packet.lane = static_cast<uint8_t>(lane);
    packet.sequence = ++txSequence;

    lastSentPacket = packet;
    deliveryCompleted = false;
    hasPendingRetry = true;

    esp_err_t result = esp_now_send(peerMac, reinterpret_cast<uint8_t *>(&packet), sizeof(packet));
    if (result != ESP_OK)
    {
        Serial.printf("[ESP-NOW] Erro ao enfileirar envio (cod=%d).\n", result);
    }
}

void EspNowManager::updateSender()
{
    if (deliveryCompleted && hasPendingRetry)
    {
        deliveryCompleted = false;
        if (lastDeliverySuccess)
        {
            hasPendingRetry = false;
        }
        else
        {
            // Se o roteador mudou de canal dinamicamente, ressincroniza e reenvia
            Serial.println("[ESP-NOW] Falha na entrega; ressincronizando canal e reenviando...");
            syncChannelWithRouter();
            esp_now_send(peerMac, reinterpret_cast<uint8_t *>(&lastSentPacket), sizeof(lastSentPacket));
            hasPendingRetry = false;
        }
    }
}

void EspNowManager::clearPendingEvents()
{
    noInterrupts();
    finishAReceived = false;
    finishBReceived = false;
    finishATimestampMs = 0;
    finishBTimestampMs = 0;
    interrupts();
}

bool EspNowManager::consumeFinishA(unsigned long &timestampMs)
{
    bool triggered = false;
    noInterrupts();
    if (finishAReceived)
    {
        triggered = true;
        timestampMs = finishATimestampMs;
        finishAReceived = false;
    }
    interrupts();
    return triggered;
}

bool EspNowManager::consumeFinishB(unsigned long &timestampMs)
{
    bool triggered = false;
    noInterrupts();
    if (finishBReceived)
    {
        triggered = true;
        timestampMs = finishBTimestampMs;
        finishBReceived = false;
    }
    interrupts();
    return triggered;
}

void EspNowManager::handleIncomingPacket(const uint8_t *incomingData, int len)
{
    if (len != sizeof(FinishEventPacket))
        return;

    FinishEventPacket packet;
    memcpy(&packet, incomingData, sizeof(FinishEventPacket));

    if (packet.magic != PACKET_MAGIC)
        return;

    unsigned long rxNow = millis();

    if (packet.lane == static_cast<uint8_t>(CarLane::CAR_A) && packet.sequence != lastSeqCarA)
    {
        lastSeqCarA = packet.sequence;
        finishATimestampMs = rxNow;
        finishAReceived = true;
    }
    else if (packet.lane == static_cast<uint8_t>(CarLane::CAR_B) && packet.sequence != lastSeqCarB)
    {
        lastSeqCarB = packet.sequence;
        finishBTimestampMs = rxNow;
        finishBReceived = true;
    }
}

void EspNowManager::onDataSent(const uint8_t *mac_addr, esp_now_send_status_t status)
{
    (void)mac_addr;
    if (instance != nullptr)
    {
        instance->lastDeliverySuccess = (status == ESP_NOW_SEND_SUCCESS);
        instance->deliveryCompleted = true;
    }
}

void EspNowManager::onDataRecv(const uint8_t *mac_addr, const uint8_t *incomingData, int len)
{
    (void)mac_addr;
    if (instance != nullptr)
    {
        instance->handleIncomingPacket(incomingData, len);
    }
}