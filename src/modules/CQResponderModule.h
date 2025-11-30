#pragma once

#include "modules/Modules.h"
#include "mesh/MeshService.h"
#include "configuration.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <string>
#include <vector>
#include "mesh/generated/meshtastic/portnums.pb.h"
#include "mesh/SinglePortModule.h"

class CQResponderModule : public SinglePortModule {
public:
    CQResponderModule() : SinglePortModule(TEXT_MESSAGE_APP) {}

    void handleReceived(MeshPacket *packet) override {

        if (!config.enable_cq_responder) return;

        std::string payload(reinterpret_cast<const char*>(packet->decoded.payload.bytes),
                           packet->decoded.payload.size);

        if (payload == "TestCQ") {
            int delayMs = random(100, 500);
            vTaskDelay(pdMS_TO_TICKS(delayMs));

            if (!ackSeenRecently()) {
                int hopsTaken = packet->hopLimit - packet->hopCount;
                std::string ackMsg = "ACK: From=" + std::to_string(packet->from) +
                                     ", RSSI=" + std::to_string(packet->rxRssi) +
                                     ", SNR=" + std::to_string(packet->rxSnr) +
                                     ", HopsTaken=" + std::to_string(hopsTaken);

                MeshPacket *reply = allocReply(packet);
                reply->decoded.payload.size = ackMsg.size();
                memcpy(reply->decoded.payload.bytes, ackMsg.c_str(), ackMsg.size());
                sendReply(reply);
                recordAck(ackMsg);
            }
        } else if (payload.rfind("ACK: From=", 0) == 0) {
            recordAck(payload);
        }
    }

private:
    std::vector<std::string> recentAcks;

    void recordAck(const std::string &ackMsg) {
        recentAcks.push_back(ackMsg);
        if (recentAcks.size() > 10) recentAcks.erase(recentAcks.begin());
    }

    bool ackSeenRecently() {
        for (const auto &ack : recentAcks) {
            if (ack.rfind("ACK: From=", 0) == 0) return true;
        }
        return false;
    }
};
