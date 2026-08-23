#include "gzip_decoder.h"

#include <stdlib.h>

// ESP8266 core 3.1.x ships this small inflater for its bootloader. The C
// implementation is compiled separately by gzip_uzlib.c.
extern "C" {
#include "C:/Users/TZDEZACR/AppData/Local/Arduino15/packages/esp8266/hardware/esp8266/3.1.2/tools/sdk/uzlib/src/uzlib.h"
}

namespace {

constexpr size_t OUTPUT_CAPACITY = 2048;
constexpr size_t OUTPUT_CHUNK = 256;

} // namespace

bool decodeGzipPayload(const String& compressed, String& plainText) {
    const size_t inputLength = compressed.length();
    if (inputLength < 18 ||
        static_cast<uint8_t>(compressed[0]) != 0x1f ||
        static_cast<uint8_t>(compressed[1]) != 0x8b) {
        return false;
    }

    uint8_t* output = static_cast<uint8_t*>(malloc(OUTPUT_CAPACITY));
    if (output == nullptr) return false;

    uzlib_init();
    TINF_DATA state;
    uzlib_uncompress_init(&state, nullptr, 0);
    state.source = reinterpret_cast<const unsigned char*>(compressed.c_str());
    // The final four bytes are the gzip CRC/trailer and are consumed by the
    // checksum-aware decoder after the deflate stream reaches TINF_DONE.
    state.source_limit = state.source + inputLength - 4;
    state.source_read_cb = nullptr;

    int result = uzlib_gzip_parse_header(&state);
    if (result != TINF_OK) {
        free(output);
        return false;
    }

    state.dest_start = state.dest = output;
    uint8_t* const outputEnd = output + OUTPUT_CAPACITY - 1;

    while (result == TINF_OK && state.dest < outputEnd) {
        const size_t remaining = static_cast<size_t>(outputEnd - state.dest);
        state.dest_limit = state.dest +
                           (remaining < OUTPUT_CHUNK ? remaining : OUTPUT_CHUNK);
        result = uzlib_uncompress_chksum(&state);
    }

    if (result != TINF_DONE) {
        free(output);
        return false;
    }

    *state.dest = '\0';
    plainText = reinterpret_cast<const char*>(output);
    free(output);
    return plainText.length() > 0;
}
