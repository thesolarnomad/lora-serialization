#include <LoraMessage.h>

void setup() {
    LoraMessage location;
    location.addLatLng(-33.905024, 151.26648);

    static LoraMessage message;
    if (!message.reserve(12)) return;
    message.addUnixtime(1468075322).addMessageContents(location);
    if (message.valid()) {
        do_send(message.getLength(), message.getBytes());
    }
}

void loop(void) {
    os_runloop_once();
}
