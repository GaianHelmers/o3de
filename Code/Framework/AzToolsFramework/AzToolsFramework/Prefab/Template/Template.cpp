/*
 * Copyright (c) Contributors to the Open 3D Engine Project.
 * For complete copyright and license terms please see the LICENSE at the root of this distribution.
 *
 * SPDX-License-Identifier: Apache-2.0 OR MIT
 *
 */

#include <AzToolsFramework/Prefab/Template/Template.h>

#include <AzCore/std/algorithm.h>

#include <AzToolsFramework/Prefab/Link/Link.h>
#include <AzToolsFramework/Prefab/PrefabDomUtils.h>
#include <AzToolsFramework/Prefab/PrefabSystemComponentInterface.h>

namespace AzToolsFramework
{
    namespace Prefab
    {
        namespace
        {
            // A template's DOM is garbage-collected once it has allocated this much since its last collection: a share
            // of its size then, and at least an absolute amount (a small template is not copied for a few bytes).
            constexpr size_t GarbageCollectMinGrowthPercent = 25;
            constexpr size_t GarbageCollectMinGrowthBytes = 1024 * 1024;
        } // namespace

        Template::Template(const AZ::IO::Path& filePath, PrefabDom prefabDom)
            : m_filePath(filePath)
            , m_prefabDom(AZStd::move(prefabDom))
        {
        }

        Template::Template(const Template& other)
            : m_links(other.m_links)
            , m_filePath(other.m_filePath)
            , m_isLoadedWithErrors(other.m_isLoadedWithErrors)
        {
            // Force a memory clear by first assigning to empty.  Simply calling copyfrom
            // just allocates more memory without clearing existing memory usage.
            m_prefabDom = PrefabDom();
            m_prefabDom.CopyFrom(other.m_prefabDom, m_prefabDom.GetAllocator());
        }

        Template& Template::operator=(const Template& other)
        {
            if (this != &other)
            {
                m_links = other.m_links;
                m_filePath = other.m_filePath;
                m_isLoadedWithErrors = other.m_isLoadedWithErrors;
                // Force a memory clear by first assigning to empty.  Simply calling copyfrom
                // just allocates more memory without clearing existing memory usage.
                m_prefabDom = PrefabDom();
                m_prefabDom.CopyFrom(other.m_prefabDom, m_prefabDom.GetAllocator());
            }
            
            return *this;
        }

        Template::Template(Template&& other) noexcept
            : m_links(AZStd::move(other.m_links))
            , m_filePath(AZStd::move(other.m_filePath))
            , m_isLoadedWithErrors(AZStd::move(other.m_isLoadedWithErrors))
            , m_domBytesWhenCollected(other.m_domBytesWhenCollected)
        {
            m_prefabDom.Swap(other.m_prefabDom);
        }

        Template& Template::operator=(Template&& other) noexcept
        {
            if (this != &other)
            {
                m_links = AZStd::move(other.m_links);
                m_filePath = AZStd::move(other.m_filePath);
                m_isLoadedWithErrors = AZStd::move(other.m_isLoadedWithErrors);
                m_domBytesWhenCollected = other.m_domBytesWhenCollected;
                m_prefabDom.Swap(other.m_prefabDom);
            }
            
            return *this;
        }

        bool Template::HasGrownEnoughToCollect(size_t domBytesNow) const
        {
            if (m_domBytesWhenCollected == 0 || domBytesNow <= m_domBytesWhenCollected)
            {
                return m_domBytesWhenCollected == 0; // never collected: collect. Not grown at all: nothing to free.
            }
            // What the allocator handed out since the last collection bounds what the DOM no longer uses: a document's
            // allocator never takes memory back, so every changed value leaves its old memory behind.
            const size_t growth = domBytesNow - m_domBytesWhenCollected;
            const size_t minGrowthOfSize = m_domBytesWhenCollected / 100 * GarbageCollectMinGrowthPercent;
            return growth >= AZStd::max(minGrowthOfSize, GarbageCollectMinGrowthBytes);
        }

        void Template::GarbageCollect()
        {
            // Copying the whole DOM costs in proportion to the template's size, whatever the change left behind: an
            // edit of one entity in a large level would copy the level. So the DOM is left to grow a bounded amount.
            if (!HasGrownEnoughToCollect(m_prefabDom.GetAllocator().Size()))
            {
                return;
            }

            // rapidjson does not actually free allocations until the PrefabDom object itself goes out of scope.
            // Even calling CopyFrom, or pointer Set, setvalue, etc, just adds additional memory into the objects allocator
            // without freeing pages already allocated (even if nothing points to them anymore except the allocator's page list).
            // The only way to actually clean up memory is to create a new document (and thus, with a new allocator), and then
            // copy into that fresh document.  Then the original can then be swapped and go out of scope, destroying its allocator
            // and thus freeing the memory.
            PrefabDom newDom;
            newDom.CopyFrom(m_prefabDom, newDom.GetAllocator(), true);
            m_prefabDom.Swap(newDom);
            m_domBytesWhenCollected = m_prefabDom.GetAllocator().Size();
        }

        bool Template::IsValid() const
        {
            if (m_prefabDom.IsNull() || m_filePath.empty())
            {
                return false;
            }
            else if (!m_prefabDom.IsObject())
            {
                return false;
            }
            auto source = m_prefabDom.FindMember(PrefabDomUtils::SourceName);
            return (source != m_prefabDom.MemberEnd());
        }

        bool Template::IsLoadedWithErrors() const
        {
            return m_isLoadedWithErrors;
        }

        void Template::MarkAsLoadedWithErrors(bool loadedWithErrors)
        {
            m_isLoadedWithErrors = loadedWithErrors;
        }

        bool Template::IsDirty() const
        {
            return m_isDirty;
        }

        void Template::MarkAsDirty(bool dirty)
        {
            m_isDirty = dirty;
        }

        bool Template::AddLink(LinkId newLinkId)
        {
            if (newLinkId == InvalidLinkId)
            {
                AZ_Error("Prefab", false,
                    "Template::AddLink - "
                    "Attempted to add a link with an invalid id");

                return false;
            }

            if (HasLink(newLinkId))
            {
                AZ_Error("Prefab", false,
                    "Template::AddLink - "
                    "Link with id %u is already stored in this Template.",
                    newLinkId);

                return false;
            }

            m_links.insert(newLinkId);
            return true;
        }

        bool Template::RemoveLink(LinkId linkId)
        {
            return m_links.erase(linkId) != 0;
        }

        bool Template::HasLink(LinkId linkId) const
        {
            return m_links.count(linkId) > 0;
        }

        const Template::Links& Template::GetLinks() const
        {
            return m_links;
        }

        PrefabDom& Template::GetPrefabDom()
        {
            return m_prefabDom;
        }

        const PrefabDom& Template::GetPrefabDom() const
        {
            return m_prefabDom;
        }

        PrefabDomValueReference Template::GetInstancesValue()
        {
            if (!IsValid())
            {
                return AZStd::nullopt;
            }

            AZStd::optional<AZStd::reference_wrapper<PrefabDomValue>> findInstancesResult;
            findInstancesResult = PrefabDomUtils::FindPrefabDomValue(
                m_prefabDom, PrefabDomUtils::InstancesName);
            if (!findInstancesResult.has_value() || !(findInstancesResult->get().IsObject()))
            {
                return AZStd::nullopt;
            }

            return findInstancesResult->get();
        }

        PrefabDomValueConstReference Template::GetInstancesValue() const
        {
            if (!IsValid())
            {
                return AZStd::nullopt;
            }

            AZStd::optional<AZStd::reference_wrapper<const PrefabDomValue>> findInstancesResult;
            findInstancesResult = PrefabDomUtils::FindPrefabDomValue(
                m_prefabDom, PrefabDomUtils::InstancesName);
            if (!findInstancesResult.has_value() || !(findInstancesResult->get().IsObject()))
            {
                return AZStd::nullopt;
            }

            return findInstancesResult->get();
        }

        bool Template::IsProcedural() const
        {
            if (m_isProcedural.has_value())
            {
                return m_isProcedural.value();
            }
            else if (!IsValid())
            {
                return false;
            }
            auto source = m_prefabDom.FindMember(PrefabDomUtils::SourceName);
            if (!source->value.IsString())
            {
                return false;
            }
            AZ::IO::PathView path(source->value.GetString());
            m_isProcedural = AZStd::make_optional(path.Extension().Match(".procprefab"));
            return m_isProcedural.value();
        }

        const AZ::IO::Path& Template::GetFilePath() const
        {
            return m_filePath;
        }

        void Template::SetFilePath(const AZ::IO::PathView& path)
        {
            m_filePath = path;
        }
    } // namespace Prefab
} // namespace AzToolsFramework
