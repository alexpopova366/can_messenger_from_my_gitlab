/*
 * msg_bno.hpp
 *
 *  Created on: May 18, 2024
 *      Author: alexp
 */

#ifndef INC_MESSENGERSTUFF_MSG_BNO_HPP_
#define INC_MESSENGERSTUFF_MSG_BNO_HPP_


#include <cstdint> // For fixed-width integer types
#include <cstring>
#include "messenger.hpp"


typedef struct {
    double w;
    double x;
    double y;
    double z;
} bno055_vector_t;

//packet count to send bno055_vector_t message through CAN 32bit payload
const int BNO_PACK_LENGTH = sizeof(bno055_vector_t)/sizeof(uint32_t);

class Msg_bno {
public:
	uint64_pack packet[BNO_PACK_LENGTH];

    // Constructor (optional for initialization)
    Msg_bno(uint16_t targetTaskId = 0, uint16_t payloadId = 0, bno055_vector_t payload = {.w=0.0,.x=0.0,.y=0.0,.z=0.0}) {
    	for (int i=0;i<BNO_PACK_LENGTH;i++) {
    			packet[i].targetTaskId=targetTaskId;
    			packet[i].payloadId=payloadId;
    			packet[i].payload = ((uint32_t*)((void*)(&payload)))[i];
        }

    }
    bno055_vector_t get_payload () {
    	bno055_vector_t tmp;
    	for (int i=0;i<BNO_PACK_LENGTH;i++) {
            ((uint32_t*)((void*)(&tmp)))[i] = packet[i].payload;
    	}
        return tmp;
    }
    void set_target_task_id(uint16_t targetTaskId) {
    	for (int i=0;i<BNO_PACK_LENGTH;i++) {
    	    			packet[i].targetTaskId=targetTaskId;
    	        }
    }

    void set_payload_id(uint16_t payloadId) {
        for (int i=0;i<BNO_PACK_LENGTH;i++) {
        	packet[i].payloadId=payloadId;
        }
    }

    void set_payload(uint32_t payload) {
    	for (int i=0;i<BNO_PACK_LENGTH;i++) {
    	    			packet[i].payload = ((uint32_t*)((void*)(&payload)))[i];
    	        }    }

    uint16_t get_target_task_id() const {
        return packet[0].targetTaskId;
    }

    uint16_t get_payload_id() const {
        return packet[0].payloadId;
    }

};






#endif /* INC_MESSENGERSTUFF_MSG_BNO_HPP_ */
