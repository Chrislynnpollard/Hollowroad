#pragma once

#include <stddef.h>
#include <stdint.h>
#include <string.h>

struct TelemetryQueue {
    // Dense beginner flocks and future equipment events can burst several
    // records per frame during accelerated simulator runs.
#if defined(IDLEATOM_SIMULATOR)
    static constexpr size_t capacity = 65536;
#elif defined(CARDPUTER_HOLLOWROAD)
    static constexpr size_t capacity = 512;
#else
#error "Hollow Road telemetry target must be Cardputer"
#endif
    char data[capacity] = {};
    size_t head = 0;
    size_t size = 0;
    uint32_t dropped = 0;

    bool push(const char *line) {
        size_t length = strlen(line);
        if (length + 1 > capacity - size) {
            dropped++;
            return false;
        }
        for (size_t index = 0; index < length; index++) {
            data[(head + size++) % capacity] = line[index];
        }
        data[(head + size++) % capacity] = '\n';
        return true;
    }

    size_t contiguous() const {
        return size < capacity - head ? size : capacity - head;
    }

    void consume(size_t count) {
        if (count > size) count = size;
        head = (head + count) % capacity;
        size -= count;
    }

    void clear() { head = size = 0; }
};

template<class Transport, class Wake> size_t drainTelemetry(TelemetryQueue &queue, Transport &transport, Wake wake) {
    if (queue.size == 0) return 0;
    int room = transport.availableForWrite();
    if (room <= 0) {
        wake();
        return 0;
    }
    size_t count = queue.contiguous();
    if (count > (size_t)room) count = room;
    if (count > 256) count = 256;
    size_t written = transport.write((const uint8_t *)queue.data + queue.head, count);
    queue.consume(written);
    return written;
}

inline bool telemetryEscape(const char *text, char *output, size_t capacity) {
    static const char hex[] = "0123456789abcdef";
    size_t used = 0;
    for (const unsigned char *value = (const unsigned char *)text; *value; value++) {
        size_t needed = *value < 32 ? 6 : (*value == '"' || *value == '\\' ? 2 : 1);
        if (used + needed >= capacity) return false;
        if (*value < 32) {
            output[used++] = '\\'; output[used++] = 'u';
            output[used++] = '0'; output[used++] = '0';
            output[used++] = hex[*value >> 4]; output[used++] = hex[*value & 15];
        } else {
            if (needed == 2) output[used++] = '\\';
            output[used++] = *value;
        }
    }
    if (used >= capacity) return false;
    output[used] = '\0';
    return true;
}
