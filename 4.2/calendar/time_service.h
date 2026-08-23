#pragma once

#include <Arduino.h>

#include "models.h"

class TimeService {
public:
    void begin();
    void tick(bool wifiConnected);
    bool getSnapshot(TimeSnapshot& out) const;
    bool isSynced() const;

private:
    bool validEpoch(time_t epoch) const;
    void requestSync();

    bool started_ = false;
    uint32_t lastSyncRequestMs_ = 0;
};

uint64_t minuteKey(const TimeSnapshot& snapshot);
