/*
 * Copyright (c) Contributors to the Open 3D Engine Project.
 * For complete copyright and license terms please see the LICENSE at the root of this distribution.
 *
 * SPDX-License-Identifier: Apache-2.0 OR MIT
 *
 */
#pragma once

#include <AzToolsFramework/AzToolsFrameworkAPI.h>
#include <AzCore/Component/Component.h>
#include <AzCore/std/containers/unordered_map.h>
#include <AzCore/std/containers/unordered_set.h>
#include <AzToolsFramework/API/ToolsApplicationAPI.h>
#include "EditorSelectionAccentingBus.h"

namespace AzToolsFramework
{
    namespace Components
    {
        class AZTF_API EditorSelectionAccentSystemComponent
            : public AZ::Component
            , public AzToolsFramework::ToolsApplicationEvents::Bus::Handler
            , public AzToolsFramework::Components::EditorSelectionAccentingRequestBus::Handler
        {
        public:

            enum class ComponentEntityAccentType : AZ::u8
            {
                None,
                Hover,
                Selected,
                ParentSelected,
                SliceSelected
            };

            AZ_COMPONENT(EditorSelectionAccentSystemComponent, "{6E0F0E2C-1FE5-4AFB-9672-DC92B3D2D844}");

            ~EditorSelectionAccentSystemComponent() override = default;

            static void Reflect(AZ::ReflectContext* context);

            ////////////////////////////////////////////////////////////////////////
            // AZ::Component interface implementation
            void Activate() override;
            void Deactivate() override;
            ////////////////////////////////////////////////////////////////////////

            ////////////////////////////////////////////////////////////////////////
            void BeforeEntitySelectionChanged() override {};
            void AfterEntitySelectionChanged(const AzToolsFramework::EntityIdList&, const AzToolsFramework::EntityIdList&) override;

            void BeforeEntityHighlightingChanged() override {};
            void AfterEntityHighlightingChanged() override;
            ////////////////////////////////////////////////////////////////////////

            ////////////////////////////////////////////////////////////////////////
            void ForceSelectionAccentRefresh() override;
            ////////////////////////////////////////////////////////////////////////

        protected:

            static void GetProvidedServices(AZ::ComponentDescriptor::DependencyArrayType& provided)
            {
                provided.push_back(AZ_CRC_CE("EditorSelectionAccentingSelectionService"));
            }

            /**
            * \brief Queues the invalidation, recalculation and application of accents
            */
            void QueueAccentRefresh();

            /**
            * \brief Invalidates all currently applied accents
            */
            void InvalidateAccents();

            /**
            * \brief Recalculates and applies accenting on the currently selected set of entities
            */
            void RecalculateAndApplyAccents();

            /**
            * \brief Applies the hover accent to the entities highlighted now, and gives those no longer highlighted
            * the accent the selection gives them back. The selection's own accents are left as they are.
            */
            void RefreshHoverAccents();

            // Stores a list of entities that are currently accented
            AZStd::unordered_set<AZ::EntityId> m_currentlyAccentedEntities;

            // The accent the selection gives each entity (the selected ones, and every entity under them)
            AZStd::unordered_map<AZ::EntityId, ComponentEntityAccentType> m_selectionAccents;

            // The entities that carry the hover accent now
            AZStd::unordered_set<AZ::EntityId> m_hoverAccentedEntities;

            // Whether the selection changed since the accents were last applied (else only the highlighting did)
            bool m_selectionChanged = true;

            // Indicates if a refresh of accenting is already queued
            bool m_isAccentRefreshQueued = false;
        };
    }

    using EntityAccentType = Components::EditorSelectionAccentSystemComponent::ComponentEntityAccentType;
} // namespace LmbrCentral
