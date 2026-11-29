/*
 * Copyright 2024-2026 f0rw4rd (experimental fork)
 *
 * Licensed under the Apache License, Version 2.0 (the "License"); you
 * may not use this file except in compliance with the License. You may obtain
 * a copy of the License at:
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 */
#include "utils/BufferHelpers.h"

#include <opendnp3/app/DeviceAttributes.h>
#include <opendnp3/gen/GroupVariation.h>
#include <opendnp3/logging/LogLevels.h>

#include <ser4cpp/util/HexConversions.h>

#include "dnp3mocks/MockAPDUHeaderHandler.h"
#include "dnp3mocks/MockLogHandler.h"

#include <app/parsing/APDUParser.h>
#include <catch.hpp>

using namespace opendnp3;
using namespace ser4cpp;

#define SUITE(name) "DeviceAttrUnicodeTestSuite - " name

TEST_CASE(SUITE("DeviceAttrType UNICODE enum value"))
{
    REQUIRE(static_cast<uint8_t>(DeviceAttrType::UNICODE) == 0x08);
}

TEST_CASE(SUITE("Group50Var0 enum value"))
{
    REQUIRE(static_cast<uint16_t>(GroupVariation::Group50Var0) == 0x3200);
}

TEST_CASE(SUITE("Group50Var0 string mapping"))
{
    REQUIRE(std::string("Group50Var0") == GroupVariationSpec::to_string(GroupVariation::Group50Var0));
}

TEST_CASE(SUITE("Group50Var0 human string"))
{
    REQUIRE(std::string("Time and Date - Default Variation")
            == GroupVariationSpec::to_human_string(GroupVariation::Group50Var0));
}

TEST_CASE(SUITE("Group50Var0 from_type"))
{
    REQUIRE(GroupVariation::Group50Var0 == GroupVariationSpec::from_type(0x3200));
}

TEST_CASE(SUITE("Group50Var0 from_string"))
{
    REQUIRE(GroupVariation::Group50Var0 == GroupVariationSpec::from_string("Group50Var0"));
}

TEST_CASE(SUITE("Parse Group0 device attribute with Unicode type code"))
{
    // Group 0, variation 210 (example), range qualifier 0x00
    // Range: start=210, stop=210 (1 object)
    // Object: type_code=8 (Unicode), length=4, payload="Test" (as Unicode-designated)
    const std::string hex = "00 D2 00"     // group 0, var 210, qualifier 0x00 (UINT8_START_STOP)
                            "D2 D2"        // range: start=210, stop=210
                            "08"           // type_code = 8 (Unicode)
                            "04"           // payload length = 4
                            "54 65 73 74"; // "Test"

    HexSequence buffer(hex);
    MockApduHeaderHandler mock;
    MockLogHandler log;

    auto result = APDUParser::Parse(buffer.ToRSeq(), mock, &log.logger);
    REQUIRE(result == ParseResult::OK);
}

namespace
{
class AttributeRecorder : public MockApduHeaderHandler
{
public:
    void OnDeviceAttribute(uint8_t set, uint8_t variation, const DeviceAttributeValue& value) override
    {
        sets.push_back(set);
        variations.push_back(variation);
        values.push_back(value);
    }

    std::vector<uint8_t> sets;
    std::vector<uint8_t> variations;
    std::vector<DeviceAttributeValue> values;
};
} // namespace

TEST_CASE(SUITE("Parse Group0Var255 list of attribute variations in a range"))
{
    // response to a read of g0v255: set 0 lists the attribute variations it supports
    const std::string hex = "00 FF 00"     // group 0, var 255, qualifier 0x00 (UINT8_START_STOP)
                            "00 00"        // range: set 0
                            "FE"           // type_code = 254 (list of UINT8-BSTR8)
                            "04"           // payload length = 4
                            "FC 00 FA 00"; // variations 252 and 250, properties 0

    HexSequence buffer(hex);
    AttributeRecorder handler;
    MockLogHandler log;

    REQUIRE(APDUParser::Parse(buffer.ToRSeq(), handler, &log.logger) == ParseResult::OK);
    REQUIRE(handler.values.size() == 1);
    REQUIRE(handler.sets[0] == 0);
    REQUIRE(handler.variations[0] == 255);
    REQUIRE(handler.values[0].type == DeviceAttrType::ATTR_LIST);
    REQUIRE(handler.values[0].rawValue == std::vector<uint8_t>{0xFC, 0x00, 0xFA, 0x00});
}
