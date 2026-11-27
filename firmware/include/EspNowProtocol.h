#ifndef ESP_NOW_PROTOCOL_H
#define ESP_NOW_PROTOCOL_H

#include <Arduino.h>

constexpr uint8_t PACKET_MAGIC = 0xA5;

enum class CarLane : uint8_t {
    CAR_A = 1,
    CAR_B = 2
};

struct __attribute__((packed)) FinishEventPacket {
    uint8_t magic = PACKET_MAGIC;
    uint8_t lane = 0;       // 1 = Carro A, 2 = Carro B
    uint32_t sequence = 0;  // Sequencial monotônico contra duplicatas
};

#endif // ESP_NOW_PROTOCOL_H