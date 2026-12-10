/*
 * Copyright (c) Contributors to the Open 3D Engine Project.
 * For complete copyright and license terms please see the LICENSE at the root of this distribution.
 *
 * SPDX-License-Identifier: Apache-2.0 OR MIT
 *
 */

#include <AzCore/Math/Crc.h>
#include <AzCore/Math/CrcRuntime.h>
#include <AzCore/Serialization/SerializeContext.h>

#include <string.h>

namespace AZ
{
    AZ_TYPE_INFO_WITH_NAME_IMPL(Crc32, "Crc32", "{9F4E062E-06A0-46D4-85DF-E0DA96467D3A}")

    //=========================================================================
    //
    // Crc32 at run time
    //
    //=========================================================================
    namespace
    {
        // The table, once. Initialized at compile time, so it is there before any other static of the library.
        constexpr AZStd::array<unsigned int, 256> CrcTable = Internal::GetCrcTable();

        // The same steps as Internal::Crc32Set, on that table
        AZ::u32 Crc32OfBytes(const uint8_t* data, size_t size, bool forceLowerCase)
        {
            if (!data)
            {
                return 0;
            }
            unsigned int crc = 0xffffffffL;
            for (; size; --size, ++data)
            {
                uint8_t octet = *data;
                if (forceLowerCase && octet >= 'A' && octet <= 'Z')
                {
                    octet = static_cast<uint8_t>(octet + 'a' - 'A');
                }
                crc = CrcTable[(static_cast<int>(crc) ^ octet) & 0xff] ^ (crc >> 8);
            }
            return crc ^ 0xffffffffL;
        }
    } // namespace

    Crc32 Crc32AtRuntime(AZStd::string_view text)
    {
        // As Crc32(AZStd::string_view): an empty text is 0, and the case is lowered
        return text.empty() ? Crc32() : Crc32(Crc32OfBytes(reinterpret_cast<const uint8_t*>(text.data()), text.size(), true));
    }

    Crc32 Crc32AtRuntime(const void* data, size_t size, bool forceLowerCase)
    {
        return Crc32(Crc32OfBytes(reinterpret_cast<const uint8_t*>(data), size, forceLowerCase));
    }

    //=========================================================================
    //
    // Crc32 constructor
    //
    //=========================================================================
    Crc32::Crc32(const void* data, size_t size, bool forceLowerCase)
        : m_value{ Crc32OfBytes(reinterpret_cast<const uint8_t*>(data), size, forceLowerCase) }
    {
    }

    void Crc32::Set(const void* data, size_t size, bool forceLowerCase)
    {
        m_value = Crc32OfBytes(reinterpret_cast<const uint8_t*>(data), size, forceLowerCase);
    }

    //=========================================================================
    // Crc32 - Add
    //=========================================================================
    void Crc32::Add(const void* data, size_t size, bool forceLowerCase)
    {
        Combine(Crc32{ data, size, forceLowerCase }, size);
    }

    //=========================================================================
    // Crc32 - Reflect
    //=========================================================================
    void Crc32::Reflect(AZ::SerializeContext& context)
    {
        context.Class<Crc32>()
            ->Field("Value", &Crc32::m_value);
    }
}
