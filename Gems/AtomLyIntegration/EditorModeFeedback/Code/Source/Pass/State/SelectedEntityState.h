/*
 * Copyright (c) Contributors to the Open 3D Engine Project.
 * For complete copyright and license terms please see the LICENSE at the root of this distribution.
 *
 * SPDX-License-Identifier: Apache-2.0 OR MIT
 *
 */

#pragma once

#include <Pass/State/EditorStateBase.h>

#include <AzToolsFramework/Entity/EditorEntityInfoBus.h>

namespace AZ::Render
{
    //! Class for the Selected Entity outline editor state effect.
    class SelectedEntityState
        : public EditorStateBase
        , private AzToolsFramework::EditorEntityInfoNotificationBus::Handler
    {
    public:
        SelectedEntityState();
        ~SelectedEntityState() override;

        // EditorModeStateParentPass overrides ...
        void UpdatePassData(RPI::ParentPass* parentPass) override;

        // EditorStateBase overrides ...
        AzToolsFramework::EntityIdList GetMaskedEntities() const override;
        AZ::u64 GetMaskedEntitiesRevision() const override;

    private:
        // EditorEntityInfoNotificationBus overrides: a change of the hierarchy changes who is under the selection ...
        void OnEntityInfoResetEnd() override;
        void OnEntityInfoUpdatedAddChildEnd(AZ::EntityId parentId, AZ::EntityId childId) override;
        void OnEntityInfoUpdatedRemoveChildEnd(AZ::EntityId parentId, AZ::EntityId childId) override;

        //! Walks the hierarchy under the selected entities again, when the selection or the hierarchy has changed.
        void RefreshMaskedEntities() const;

        // The selected entities, and they with every entity under them, as of the last refresh
        mutable AzToolsFramework::EntityIdList m_selectedEntities;
        mutable AzToolsFramework::EntityIdList m_maskedEntities;
        mutable AZ::u64 m_maskedEntitiesRevision = 0;
        mutable bool m_hierarchyChanged = true;
    };
} // namespace AZ::Render
