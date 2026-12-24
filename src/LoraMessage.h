#ifndef _LORA_MESSAGE_H_
#define _LORA_MESSAGE_H_

#if ARDUINO >= 100
    #include "Arduino.h"
#else
    #include <stdint.h>
    typedef uint8_t byte;
#endif

#include "LoraEncoder.h"

class LoraMessage {
    public:
        LoraMessage();
        LoraMessage(const LoraMessage& other);
        LoraMessage& operator=(const LoraMessage& other);
        ~LoraMessage();

        // Reserve total space in bytes. Failure leaves this message unchanged.
        bool reserve(int size);
        // Failed appends hide partial data. Clear to reuse the allocation.
        bool valid() const { return _currentSize >= 0; }
        void clear() { _currentSize = 0; }
        LoraMessage& addMessageContents(const LoraMessage& message);
        LoraMessage& addUnixtime(uint32_t unixtime);
        LoraMessage& addLatLng(double latitude, double longitude);
        LoraMessage& addUint16(uint16_t i);
        LoraMessage& addUint32(uint32_t i);
        LoraMessage& addTemperature(float temperature);
        LoraMessage& addUint8(uint8_t i);
        LoraMessage& addHumidity(float humidity);
        LoraMessage& addBitmap(bool a, bool b, bool c, bool d, bool e, bool f, bool g, bool h);
        LoraMessage& addRawFloat(float value);
        byte* getBytes();
        int getLength();
    private:
        byte* append(int delta);
        byte* _buffer;
        int _currentSize;  // -1 after a failed append
        int _capacity;
};

#endif
