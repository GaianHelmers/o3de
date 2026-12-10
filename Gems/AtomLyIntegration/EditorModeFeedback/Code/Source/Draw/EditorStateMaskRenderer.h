/*
 * Copyright (c) Contributors to the Open 3D Engine Project.
 * For complete copyright and license terms please see the LICENSE at the root of this distribution.
 *
 * SPDX-License-Identifier: Apache-2.0 OR MIT
 *
 */

#pragma once

#include <Draw/DrawableMeshEntity.h>
#include <Pass/EditorStatePassSystem.h>

#include <AzCore/std/containers/unordered_map.h>

namespace AZ::Render
{
    //! Handles the rendering of supported drawable entity components to the mask with the given draw tag.
    class EditorStateMaskRenderer
    {
    public:
        //! Constructs the mask renderer for the specified draw tag.
        EditorStateMaskRenderer(const Name& name);

        //! Renders the specified entities to this mask.
        //! @param entitiesRevision A number that changes whenever entityIds do: while it is the same as at the last call,
        //! the drawables made then are still the right ones.
        void RenderMaskEntities(
            Data::Instance<RPI::Material> maskMaterial, const AzToolsFramework::EntityIdSet& entityIds, AZ::u64 entitiesRevision);
    private:

        //! The drawable components of the entities tagged for rendering to this mask.
        AZStd::unordered_map<EntityId, DrawableMeshEntity> m_drawableEntities;

        Name m_drawTag; //!< The draw tag for this mask.
        AZ::u64 m_entitiesRevision = 0; //!< The revision of the entities m_drawableEntities was made for.
    };
} // namespace AZ::Render
