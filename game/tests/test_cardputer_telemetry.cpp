#include <cassert>
#include <cstddef>

#define CARDPUTER_HOLLOWROAD
#include "../src/telemetry.h"

int main() {
    static_assert(TelemetryQueue::capacity == 512, "Cardputer telemetry must conserve RAM");
    TelemetryQueue queue;
    assert(queue.push("event"));
    assert(queue.size == 6);
    queue.consume(6);
    assert(queue.size == 0);
}