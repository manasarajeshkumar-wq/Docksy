#pragma once
#include <stdint.h>

// Connects to Wi-Fi and sends audits in the background, so loop() never waits.
void startAlarmAudit();

// Queues one finished pickup for POST /alarm-audits.
void auditPickup(uint32_t liftedAtMs, uint32_t durationMs, bool warned);
