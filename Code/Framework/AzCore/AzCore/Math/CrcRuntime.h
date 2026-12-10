/*
 * Copyright (c) Contributors to the Open 3D Engine Project.
 * For complete copyright and license terms please see the LICENSE at the root of this distribution.
 *
 * SPDX-License-Identifier: Apache-2.0 OR MIT
 *
 */
#pragma once

#include <AzCore/base.h>
#include <AzCore/Math/Crc.h>
#include <AzCore/std/string/string_view.h>

namespace AZ
{
    //! The Crc32 of a text that is only known at run time (a name read from a file): the same value as
    //! Crc32(AZStd::string_view), which lowers the case. Crc32's own constructors are constexpr and take their table
    //! from a function that returns it by value; called at run time, that function builds the table again for every
    //! byte. This one reads a table that is a constant of the library.
    AZCORE_API Crc32 Crc32AtRuntime(AZStd::string_view text);

    //! As Crc32(const void*, size_t, bool), for bytes only known at run time.
    AZCORE_API Crc32 Crc32AtRuntime(const void* data, size_t size, bool forceLowerCase = false);
} // namespace AZ
