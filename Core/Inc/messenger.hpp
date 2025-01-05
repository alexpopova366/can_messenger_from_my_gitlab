#ifndef INC_MESSENGERSTUFF_MESSENGER_HPP_
#define INC_MESSENGERSTUFF_MESSENGER_HPP_

#include <cstdint> // For fixed-width integer types
#include <cstring>

union uint64_pack {
        uint64_t data; // Use a 64-bit integer
        uint8_t bytearray[8]; // Use a 4x4-bit char
        struct {
            uint16_t targetTaskId; // Bits 48-63
            uint16_t payloadId;    // Bits 32-47
            uint32_t payload;      // Bits 0-31
        };
    };

class Messenger {
public:
	uint64_pack packet;

    // Constructor (optional for initialization)
    Messenger(uint16_t targetTaskId = 0, uint16_t payloadId = 0, uint32_t payload = 0) {
        set_target_task_id(targetTaskId);
        set_payload_id(payloadId);
        set_payload(payload);
    }

    void set_target_task_id(uint16_t targetTaskId) {
        this->packet.targetTaskId = targetTaskId;
    }

    void set_payload_id(uint16_t payloadId) {
        this->packet.payloadId = payloadId;
    }

    void set_payload(uint32_t payload) {
        this->packet.payload = payload;
    }

    uint16_t get_target_task_id() const {
        return packet.targetTaskId;
    }

    uint16_t get_payload_id() const {
        return packet.payloadId;
    }

    uint32_t get_payload() const {
        return packet.payload;
    }

};

#endif /* INC_MESSENGERSTUFF_MESSENGER_HPP_ */
