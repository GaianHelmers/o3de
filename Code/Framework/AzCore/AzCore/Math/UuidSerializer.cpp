/*
 * Copyright (c) Contributors to the Open 3D Engine Project.
 * For complete copyright and license terms please see the LICENSE at the root of this distribution.
 *
 * SPDX-License-Identifier: Apache-2.0 OR MIT
 *
 */

#include <AzCore/Casting/numeric_cast.h>
#include <AzCore/Math/UuidSerializer.h>
#include <AzCore/Memory/SystemAllocator.h>
#include <AzCore/Serialization/Json/JsonSerialization.h>
#include <AzCore/Serialization/Json/StackedString.h>
#include <AzCore/std/string/string.h>

namespace AZ
{
    namespace
    {
        bool IsHexDigit(char character)
        {
            return (character >= '0' && character <= '9') || (character >= 'a' && character <= 'f') ||
                (character >= 'A' && character <= 'F');
        }

        // The end of a uuid in braces that starts at begin, or nullptr when there is none there: "{", then groups of
        // 8, 4, 4, 4 and 12 hexadecimal digits of either case with or without a dash between them, then "}".
        const char* MatchBracedUuid(const char* begin, const char* end)
        {
            static constexpr size_t GroupSizes[] = { 8, 4, 4, 4, 12 };

            if (begin == end || *begin != '{')
            {
                return nullptr;
            }

            const char* position = begin + 1;
            bool firstGroup = true;
            for (const size_t groupSize : GroupSizes)
            {
                if (!firstGroup && position != end && *position == '-')
                {
                    ++position;
                }
                firstGroup = false;

                if (static_cast<size_t>(end - position) < groupSize)
                {
                    return nullptr;
                }
                for (size_t digit = 0; digit < groupSize; ++digit, ++position)
                {
                    if (!IsHexDigit(*position))
                    {
                        return nullptr;
                    }
                }
            }

            return (position != end && *position == '}') ? position + 1 : nullptr;
        }

        // The first uuid in braces in a text (empty when there is none).
        AZStd::string_view FindBracedUuid(const char* begin, const char* end)
        {
            for (const char* position = begin; position != end; ++position)
            {
                if (const char* uuidEnd = MatchBracedUuid(position, end))
                {
                    return AZStd::string_view(position, static_cast<size_t>(uuidEnd - position));
                }
            }
            return {};
        }
    } // namespace

    AZ_CLASS_ALLOCATOR_IMPL(JsonUuidSerializer, SystemAllocator);

    JsonUuidSerializer::MessageResult::MessageResult(AZStd::string_view message, JsonSerializationResult::ResultCode result)
        : m_message(message)
        , m_result(result)
    {
    }

    JsonUuidSerializer::JsonUuidSerializer()
        : m_zeroUuidString(AZ::Uuid::CreateNull().ToString<AZStd::string>())
        , m_zeroUuidStringNoDashes(AZ::Uuid::CreateNull().ToString<AZStd::string>(true, false))
    {
    }

    auto JsonUuidSerializer::GetOperationsFlags() const -> OperationFlags
    {
        return OperationFlags::InitializeNewInstance;
    }

    JsonSerializationResult::Result JsonUuidSerializer::Load(void* outputValue, const Uuid& outputValueTypeId,
        const rapidjson::Value& inputValue, JsonDeserializerContext& context)
    {
        MessageResult result = UnreportedLoad(outputValue, outputValueTypeId, inputValue);
        return context.Report(result.m_result, result.m_message);
    }

    JsonUuidSerializer::MessageResult JsonUuidSerializer::UnreportedLoad(void* outputValue, const Uuid& outputValueTypeId,
        const rapidjson::Value& inputValue)
    {
        namespace JSR = JsonSerializationResult; // Used remove name conflicts in AzCore in uber builds.

        AZ_Assert(azrtti_typeid<Uuid>() == outputValueTypeId,
            "Unable to deserialize Uuid to json because the provided type is %s",
            outputValueTypeId.ToString<AZStd::string>().c_str());
        AZ_UNUSED(outputValueTypeId);
        AZ_Assert(outputValue, "Expected a valid pointer to load from json value.");

        Uuid* valAsUuid = reinterpret_cast<Uuid*>(outputValue);

        if (IsExplicitDefault(inputValue) || (inputValue == m_zeroUuidString.c_str()) || (inputValue == m_zeroUuidStringNoDashes.c_str()))
        {
            *valAsUuid = AZ::Uuid::CreateNull();
            return MessageResult("Uuid value set to default of null.", JSR::ResultCode(JSR::Tasks::ReadField, JSR::Outcomes::DefaultsUsed));
        }

        switch (inputValue.GetType())
        {
        case rapidjson::kArrayType:
            [[fallthrough]];
        case rapidjson::kObjectType:
            [[fallthrough]];
        case rapidjson::kFalseType:
            [[fallthrough]];
        case rapidjson::kTrueType:
            [[fallthrough]];
        case rapidjson::kNumberType:
            [[fallthrough]];
        case rapidjson::kNullType:
            return MessageResult("Unsupported type. Uuids can only be read from strings.",
                JSR::ResultCode(JSR::Tasks::ReadField, JSR::Outcomes::Unsupported));

        case rapidjson::kStringType:
        {
            // The uuid may be anywhere in the string (a type is stored as its uuid followed by its name).
            const AZStd::string_view uuidText =
                FindBracedUuid(inputValue.GetString(), inputValue.GetString() + inputValue.GetStringLength());
            if (!uuidText.empty())
            {
                AZ::Uuid temp = Uuid::CreateString(uuidText.data(), uuidText.size());
                if (temp.IsNull())
                {
                    return MessageResult("Failed to create uuid from string.",
                        JSR::ResultCode(JSR::Tasks::ReadField, JSR::Outcomes::Unsupported));
                }
                *valAsUuid = temp;
                return MessageResult("Successfully read uuid.", JSR::ResultCode(JSR::Tasks::ReadField, JSR::Outcomes::Success));
            }
            else
            {
                return MessageResult("No part of the string could be interpreted as a uuid.",
                    JSR::ResultCode(JSR::Tasks::ReadField, JSR::Outcomes::Unsupported));
            }
        }

        default:
            return MessageResult("Unknown json type encountered in Uuid.", JSR::ResultCode(JSR::Tasks::ReadField, JSR::Outcomes::Unknown));
        }
    }

    JsonSerializationResult::Result JsonUuidSerializer::Store(rapidjson::Value& outputValue, const void* inputValue, const void* defaultValue,
        const Uuid& valueTypeId, JsonSerializerContext& context)
    {
        MessageResult result = UnreportedStore(outputValue, inputValue, defaultValue, valueTypeId, context);
        return context.Report(result.m_result, result.m_message);
    }

    JsonUuidSerializer::MessageResult JsonUuidSerializer::UnreportedStore(rapidjson::Value& outputValue, const void* inputValue,
        const void* defaultValue, const Uuid& valueTypeId, JsonSerializerContext& context)
    {
        namespace JSR = JsonSerializationResult; // Used remove name conflicts in AzCore in uber builds.

        AZ_Assert(azrtti_typeid<Uuid>() == valueTypeId, "Unable to serialize Uuid to json because the provided type is %s",
            valueTypeId.ToString<AZStd::string>().c_str());
        AZ_UNUSED(valueTypeId);

        const Uuid& valAsUuid = *reinterpret_cast<const Uuid*>(inputValue);
        if (context.ShouldKeepDefaults() || !defaultValue || (valAsUuid != *reinterpret_cast<const Uuid*>(defaultValue)))
        {
            AZStd::string valAsString = valAsUuid.ToString<AZStd::string>();
            outputValue.SetString(valAsString.c_str(), aznumeric_caster(valAsString.length()), context.GetJsonAllocator());
            return MessageResult("Uuid successfully stored.", JSR::ResultCode(JSR::Tasks::WriteValue, JSR::Outcomes::Success));
        }
        
        return MessageResult("Default Uuid used.", JSR::ResultCode(JSR::Tasks::WriteValue, JSR::Outcomes::DefaultsUsed));
    }
} // namespace AZ
