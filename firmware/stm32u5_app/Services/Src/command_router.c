#include "command_router.h"
#include <string.h>

TsukiCommandRequest CommandRouter_Parse(const TsukiFrame *frame)
{
    TsukiCommandRequest req;
    memset(&req, 0, sizeof(req));
    if (!frame || frame->type != TSUKI_PKT_COMMAND || frame->len < 1u) return req;
    req.command = (TsukiCommand)frame->payload[0];
    req.value = frame->len > 1u ? frame->payload[1] : 0u;
    req.arg = 0u; if (frame->len > 3u) req.arg = (uint16_t)((uint16_t)frame->payload[2] | ((uint16_t)frame->payload[3] << 8));
    req.extra = frame->len > 4u ? &frame->payload[4] : 0;
    req.extra_len = frame->len > 4u ? (uint16_t)(frame->len - 4u) : 0u;
    req.valid = true;
    return req;
}
