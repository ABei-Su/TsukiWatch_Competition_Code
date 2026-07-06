#ifndef COMMAND_ROUTER_H
#define COMMAND_ROUTER_H

#include "tsuki_protocol.h"
#include "tsuki_types.h"

typedef struct {
    TsukiCommand command;
    uint8_t value;
    uint16_t arg;
    const uint8_t *extra;
    uint16_t extra_len;
    bool valid;
} TsukiCommandRequest;

TsukiCommandRequest CommandRouter_Parse(const TsukiFrame *frame);

#endif