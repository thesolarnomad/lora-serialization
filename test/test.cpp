TEST_CASE( "LoRa Serialization", "[LoRa]" ) {

    SECTION( "should transform a simple unixtime to a byte array" ) {
        byte x[4];
        LoraEncoder encoder(x);
        encoder.writeUnixtime(1);
        byte expected[] = {1, 0, 0, 0};
        compare_array(expected, x, 0, sizeof(expected));
    }

    SECTION( "should transform a given unixtime to a byte array" ) {
        uint32_t now = 1467632413;
        byte x[4];
        LoraEncoder encoder(x);
        byte expected[] = {0x1d, 0x4b, 0x7a, 0x57};

        encoder.writeUnixtime(now);
        compare_array(expected, x, 0, sizeof(expected));
    }

    SECTION( "latLngToBytes should transform a coordinate to a byte array" ) {
        byte x[8];
        LoraEncoder encoder(x);
        byte expected[] = {0x64, 0xa6, 0xfa, 0xfd, 0x6a, 0x24, 0x04, 0x09};

        encoder.writeLatLng(-33.905052, 151.26641);
        compare_array(expected, x, 0, sizeof(expected));
    }

    SECTION( "uint8ToBytes should transform an unsigned 8bit int to a byte array" ) {
        byte x[1];
        LoraEncoder encoder(x);
        byte expected[] = {0x0A};

        encoder.writeUint8(10);
        compare_array(expected, x, 0, sizeof(expected));
    }

    SECTION( "uint16ToBytes should transform an unsigned 16bit int to a byte array" ) {
        byte x[2];
        LoraEncoder encoder(x);
        byte expected[] = {0x9d, 0x5b};

        encoder.writeUint16(23453);
        compare_array(expected, x, 0, sizeof(expected));
    }

    SECTION( "tempToBytes should transform a temperature to a byte array" ) {
        byte x[2];
        LoraEncoder encoder(x);
        byte expected[] = {0x1f, 0x4c};

        encoder.writeTemperature(80.12);
        compare_array(expected, x, 0, sizeof(expected));
    }

    SECTION( "tempToBytes should transform a negative temperature to a byte array" ) {
        byte x[2];
        LoraEncoder encoder(x);
        byte expected[] = {0xcf, 0xc7};

        encoder.writeTemperature(-123.45);
        compare_array(expected, x, 0, sizeof(expected));
    }

    SECTION( "humidityToBytes should transform a humidity to a byte array" ) {
        byte x[2];
        LoraEncoder encoder(x);
        byte expected[] = {0x0f, 0x27};

        encoder.writeHumidity(99.99);
        compare_array(expected, x, 0, sizeof(expected));
    }

    SECTION( "floatToBytes should transform a float to a byte array" ) {
        byte x[4];
        LoraEncoder encoder(x);
        byte expected[] = {0xea, 0x15, 0x9c, 0x42};        

        encoder.writeRawFloat(78.0428);
        compare_array(expected, x, 0, sizeof(expected));
    }

    SECTION( "floatToBytes should transform a zero  to zeroes" ) {
        byte x[4];
        LoraEncoder encoder(x);
        byte expected[] = {0x00, 0x00, 0x00, 0x00};        

        encoder.writeRawFloat(0.0);
        compare_array(expected, x, 0, sizeof(expected));
    }

    SECTION( "write multiple fields to one byte array" ) {
        byte expected[] = {
            0x1d, 0x4b, 0x7a, 0x57, // Unixtime
            0x64, 0xa6, 0xfa, 0xfd, 0x6a, 0x24, 0x04, 0x09, // coordinate
            0x0A, // Uint8
            0x9d, 0x5b, // Uint16
            0x1f, 0x4c, // temperature
            0x0f, 0x27, // humidity
            0xe1, 0xfa, 0xc7, 0x42 // raw float
        };

        byte x[sizeof(expected)];
        LoraEncoder encoder(x);
        encoder.writeUnixtime(1467632413);
        encoder.writeLatLng(-33.905052, 151.26641);
        encoder.writeUint8(10);
        encoder.writeUint16(23453);
        encoder.writeTemperature(80.12);
        encoder.writeHumidity(99.99);
        encoder.writeRawFloat(99.99);

        REQUIRE(encoder.getLength() == sizeof(expected));
        compare_array(expected, x, 0, sizeof(expected));
    }
}

TEST_CASE( "LoRa Message", "[LoRa]" ) {
    SECTION( "should append encoded bytes without sharing storage" ) {
        LoraMessage message, part;
        const LoraMessage empty;
        part.addUint16(0x0302);
        message.addUint8(1).addMessageContents(empty).addMessageContents(part).addUint8(4);
        part.clear();
        part.addUint8(5);

        byte expected[] = {1, 2, 3, 4};
        REQUIRE(message.valid());
        REQUIRE(message.getLength() == sizeof(expected));
        compare_array(expected, message.getBytes(), 0, sizeof(expected));
    }

    SECTION( "should append itself even when the buffer grows" ) {
        LoraMessage message;
        message.addUint8(1).addUint8(2).addMessageContents(message);
        byte expected[] = {1, 2, 1, 2};
        REQUIRE(message.getLength() == sizeof(expected));
        compare_array(expected, message.getBytes(), 0, sizeof(expected));
    }

    SECTION( "should give copied and assigned messages independent buffers" ) {
        LoraMessage source;
        source.addUint8(42);
        LoraMessage copy(source);
        LoraMessage assigned;
        assigned.addUint16(1);
        assigned = source;
        source.getBytes()[0] = 1;
        copy.getBytes()[0] = 2;

        REQUIRE(source.getBytes()[0] == 1);
        REQUIRE(copy.getBytes()[0] == 2);
        REQUIRE(assigned.getLength() == 1);
        REQUIRE(assigned.getBytes()[0] == 42);
    }

    SECTION( "should recover from a failed copy by assigning a valid message" ) {
        LoraMessage source;
        source.addUint8(42);
        failNextAllocation = true;
        LoraMessage copy(source);
        REQUIRE_FALSE(copy.valid());
        REQUIRE(source.valid());
        copy = source;
        REQUIRE(copy.valid());
        REQUIRE(copy.getBytes()[0] == 42);
    }

    SECTION( "should keep the reserved buffer across clear" ) {
        LoraMessage message;
        REQUIRE_FALSE(message.reserve(-1));
        REQUIRE(message.reserve(0));
        REQUIRE(message.reserve(4));
        byte* storage = message.getBytes();
        message.addUint16(1);
        message.clear();
        REQUIRE(message.valid());
        REQUIRE(message.getLength() == 0);
        message.addUint32(0x04030201);
        REQUIRE(message.getBytes() == storage);
        byte expected[] = {1, 2, 3, 4};
        compare_array(expected, message.getBytes(), 0, sizeof(expected));
    }

    SECTION( "should preserve a message if reserve fails" ) {
        LoraMessage message;
        message.addUint8(42);
        failNextAllocation = true;
        REQUIRE_FALSE(message.reserve(10));
        REQUIRE(message.valid());
        REQUIRE(message.getLength() == 1);
        REQUIRE(message.getBytes()[0] == 42);
    }

    SECTION( "should hide partial messages until cleared after a failed append" ) {
        LoraMessage message, other;
        message.addUint8(1);
        failNextAllocation = true;
        message.addUint16(2).addUint8(3);
        REQUIRE_FALSE(message.valid());
        REQUIRE(message.getLength() == 0);
        REQUIRE_FALSE(message.getBytes());
        other.addUint8(4).addMessageContents(message);
        REQUIRE_FALSE(other.valid());
        REQUIRE(other.getLength() == 0);
        REQUIRE_FALSE(other.getBytes());

        message.clear();
        message.addUint8(42);
        REQUIRE(message.valid());
        REQUIRE(message.getLength() == 1);
        REQUIRE(message.getBytes()[0] == 42);
    }


    SECTION( "should provide a convenient way to add unixtime" ) {
        uint32_t now = 1467632413;
        byte expected[] = {0x1d, 0x4b, 0x7a, 0x57};
        LoraMessage message;

        message.addUnixtime(now);

        REQUIRE(message.getLength() == sizeof(expected));
        compare_array(expected, message.getBytes(), 0, sizeof(expected));
    }

    SECTION( "should provide a convenient way to add latLng" ) {
        byte expected[] = {0x64, 0xa6, 0xfa, 0xfd, 0x6a, 0x24, 0x04, 0x09};
        LoraMessage message;

        message.addLatLng(-33.905052, 151.26641);

        REQUIRE(message.getLength() == sizeof(expected));
        compare_array(expected, message.getBytes(), 0, sizeof(expected));
    }

    SECTION( "should provide a convenient way to add an unsigned 8bit int" ) {
        byte expected[] = {0x0A};
        LoraMessage message;

        message.addUint8(10);

        REQUIRE(message.getLength() == sizeof(expected));
        compare_array(expected, message.getBytes(), 0, sizeof(expected));
    }

    SECTION( "should provide a convenient way to add an unsigned 16bit int" ) {
        byte expected[] = {0x9d, 0x5b};
        LoraMessage message;

        message.addUint16(23453);

        REQUIRE(message.getLength() == sizeof(expected));
        compare_array(expected, message.getBytes(), 0, sizeof(expected));
    }

    SECTION( "should provide a convenient way to add a temperature" ) {
        byte expected[] = {0x1f, 0x4c};
        LoraMessage message;

        message.addTemperature(80.12);

        REQUIRE(message.getLength() == sizeof(expected));
        compare_array(expected, message.getBytes(), 0, sizeof(expected));
    }

    SECTION( "should provide a convenient way to add a humidity" ) {
        byte expected[] = {0x0f, 0x27};
        LoraMessage message;

        message.addHumidity(99.99);

        REQUIRE(message.getLength() == sizeof(expected));
        compare_array(expected, message.getBytes(), 0, sizeof(expected));
    }

    SECTION( "should provide a convenient way to add a bitmap" ) {
        byte expected[] = {0x80};
        LoraMessage message;

        message.addBitmap(true, false, false, false, false, false, false, false);

        REQUIRE(message.getLength() == sizeof(expected));
        compare_array(expected, message.getBytes(), 0, sizeof(expected));
    }

    SECTION( "should allow chaining" ) {
        byte expected[] = {
            0x1d, 0x4b, 0x7a, 0x57, // Unixtime
            0x64, 0xa6, 0xfa, 0xfd, 0x6a, 0x24, 0x04, 0x09, // coordinate
            0x0A, // Uint8
            0x9d, 0x5b, // Uint16
            0x1f, 0x4c, // temperature
            0x0f, 0x27, // humidity
            0x1e, 0x4b, 0x7a, 0x57, // Unixtime,
            0xfd // Bitmap
        };
        LoraMessage message;

        message
            .addUnixtime(1467632413)
            .addLatLng(-33.905052, 151.26641)
            .addUint8(10)
            .addUint16(23453)
            .addTemperature(80.12)
            .addHumidity(99.99)
            .addUnixtime(1467632414)
            .addBitmap(true, true, true, true, true, true, false, true);

        REQUIRE(message.getLength() == sizeof(expected));
        compare_array(expected, message.getBytes(), 0, sizeof(expected));
    }
}
