#pragma once

#include <Arduino.h>

// Decode a gzip payload into a UTF-8 text String.
bool decodeGzipPayload(const String& compressed, String& plainText);
