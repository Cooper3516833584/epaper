#include "time_service.h"

#include <time.h>

#include "config.h"

namespace {
constexpr time_t MIN_VALID_EPOCH = 1704067200; // 2024-01-01 00:00:00 UTC
}

void TimeService::begin() {
    requestSync();
}

void TimeService::tick(bool wifiConnected) {
    if (!wifiConnected) return;

    if (!started_) {
        requestSync();
        return;
    }

    if (static_cast<uint32_t>(millis() - lastSyncRequestMs_) >=
        Config::NTP_RESYNC_INTERVAL_MS) {
        requestSync();
    }
}

bool TimeService::getSnapshot(TimeSnapshot& out) const {
    const time_t now = time(nullptr);
    if (!validEpoch(now)) {
        out = {};
        return false;
    }

    struct tm localTm;
    localtime_r(&now, &localTm);

    out.valid = true;
    out.year = localTm.tm_year + 1900;
    out.month = localTm.tm_mon + 1;
    out.day = localTm.tm_mday;
    out.hour = localTm.tm_hour;
    out.minute = localTm.tm_min;
    out.weekday = localTm.tm_wday;
    out.epoch = now;
    return true;
}

bool TimeService::isSynced() const {
    return validEpoch(time(nullptr));
}

bool TimeService::validEpoch(time_t epoch) const {
    return epoch >= MIN_VALID_EPOCH;
}

void TimeService::requestSync() {
    configTime(Config::UTC_OFFSET_SECONDS,
               Config::DST_OFFSET_SECONDS,
               Config::NTP_SERVER_1,
               Config::NTP_SERVER_2);
    started_ = true;
    lastSyncRequestMs_ = millis();
    Serial.println(F("[time] NTP sync requested"));
}

uint64_t minuteKey(const TimeSnapshot& snapshot) {
    return (((((static_cast<uint64_t>(snapshot.year) * 13ULL +
                static_cast<uint64_t>(snapshot.month)) * 32ULL +
               static_cast<uint64_t>(snapshot.day)) * 24ULL +
              static_cast<uint64_t>(snapshot.hour)) * 60ULL) +
            static_cast<uint64_t>(snapshot.minute));
}
