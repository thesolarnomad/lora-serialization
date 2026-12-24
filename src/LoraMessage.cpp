#if ARDUINO >= 100
    #include "Arduino.h"
#endif
#include <stdlib.h>
#include <limits.h>
#include <string.h>
#include "LoraMessage.h"
#include "LoraEncoder.h"

LoraMessage::LoraMessage() : _buffer(NULL), _currentSize(0), _capacity(0) {}

LoraMessage::LoraMessage(const LoraMessage& other) : _buffer(NULL), _currentSize(0), _capacity(0) {
    addMessageContents(other);
}

LoraMessage& LoraMessage::operator=(const LoraMessage& other) {
    if (this != &other) {
        clear();
        addMessageContents(other);
    }
    return *this;
}

LoraMessage::~LoraMessage() {
    free(_buffer);
}

bool LoraMessage::reserve(int size) {
    if (!valid() || size < 0) return false;
    if (size <= _capacity) return true;
    byte* storage = (byte*) realloc(_buffer, size);
    if (!storage) return false;
    _buffer = storage;
    _capacity = size;
    return true;
}

byte* LoraMessage::append(int delta) {
    if (!valid() || delta > INT_MAX - _currentSize || !reserve(_currentSize + delta)) {
        _currentSize = -1;
        return NULL;
    }
    byte* dest = _buffer + _currentSize;
    _currentSize += delta;
    return dest;
}

LoraMessage& LoraMessage::addUnixtime(uint32_t unixtime) {
    if (byte* p = append(4)) LoraEncoder(p).writeUnixtime(unixtime);
    return *this;
}

LoraMessage& LoraMessage::addRawFloat(float data) {
    if (byte* p = append(4)) LoraEncoder(p).writeRawFloat(data);
    return *this;
}

LoraMessage& LoraMessage::addLatLng(double latitude, double longitude) {
    if (byte* p = append(8)) LoraEncoder(p).writeLatLng(latitude, longitude);
    return *this;
}

LoraMessage& LoraMessage::addUint16(uint16_t i) {
    if (byte* p = append(2)) LoraEncoder(p).writeUint16(i);
    return *this;
}

LoraMessage& LoraMessage::addUint32(uint32_t i) {
    if (byte* p = append(4)) LoraEncoder(p).writeUint32(i);
    return *this;
}

LoraMessage& LoraMessage::addTemperature(float temperature) {
    if (byte* p = append(2)) LoraEncoder(p).writeTemperature(temperature);
    return *this;
}

LoraMessage& LoraMessage::addUint8(uint8_t i) {
    if (byte* p = append(1)) LoraEncoder(p).writeUint8(i);
    return *this;
}

LoraMessage& LoraMessage::addHumidity(float humidity) {
    if (byte* p = append(2)) LoraEncoder(p).writeHumidity(humidity);
    return *this;
}

LoraMessage& LoraMessage::addMessageContents(const LoraMessage& message) {
    const int length = message._currentSize;
    if (!message.valid()) {
        _currentSize = -1;
    } else if (length > 0) {
        byte* dest = append(length);
        // Self-append can move the buffer. Read its address only after growing it.
        if (dest) memcpy(dest, message._buffer, length);
    }
    return *this;
}

LoraMessage& LoraMessage::addBitmap(bool a, bool b, bool c, bool d, bool e, bool f, bool g, bool h) {
    if (byte* p = append(1)) LoraEncoder(p).writeBitmap(a, b, c, d, e, f, g, h);
    return *this;
}

int LoraMessage::getLength() {
    return valid() ? _currentSize : 0;
}

byte* LoraMessage::getBytes() {
    return valid() ? _buffer : NULL;
}
