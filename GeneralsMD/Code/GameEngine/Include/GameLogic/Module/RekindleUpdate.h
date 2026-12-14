/*
**	Command & Conquer Generals Zero Hour(tm)
**	Copyright 2025 Electronic Arts Inc.
**
**	This program is free software: you can redistribute it and/or modify
**	it under the terms of the GNU General Public License as published by
**	the Free Software Foundation, either version 3 of the License, or
**	(at your option) any later version.
**
**	This program is distributed in the hope that it will be useful,
**	but WITHOUT ANY WARRANTY; without even the implied warranty of
**	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
**	GNU General Public License for more details.
**
**	You should have received a copy of the GNU General Public License
**	along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/
// FILE: RekindleUpdate.h /////////////////////////////////////////////////////////////////////////
// Final Day: the Burning Saint's Rekindle. When one of its owner's infantry dies within Radius of this object, the
// RekindleOCL runs at the place of death (e.g. an ember that rises as a new soldier a moment later). At most once per
// Cooldown. The dying unit asks through its EmbersDie module, so only units with EmbersDie can be rekindled.
//
//   Behavior = RekindleUpdate ModuleTag_Rekindle
//     Radius      = 150
//     Cooldown    = 20000      ; ms
//     RekindleOCL = OCL_AshenCultRekindle
//   End
///////////////////////////////////////////////////////////////////////////////////////////////////

#pragma once

#include "GameLogic/Module/UpdateModule.h"

class ObjectCreationList;

//-------------------------------------------------------------------------------------------------
class RekindleUpdateModuleData : public UpdateModuleData
{
public:
	Real m_radius;
	UnsignedInt m_cooldownFrames;
	const ObjectCreationList* m_ocl;

	RekindleUpdateModuleData();
	static void buildFieldParse(MultiIniFieldParse& p);
};

//-------------------------------------------------------------------------------------------------
class RekindleUpdate : public UpdateModule
{
	MEMORY_POOL_GLUE_WITH_USERLOOKUP_CREATE( RekindleUpdate, "RekindleUpdate" )
	MAKE_STANDARD_MODULE_MACRO_WITH_MODULE_DATA( RekindleUpdate, RekindleUpdateModuleData )

public:
	RekindleUpdate( Thing *thing, const ModuleData* moduleData );
	// virtual destructor prototype provided by memory pool declaration

	virtual UpdateSleepTime update() override;

	/// A unit of our owner died: can we rekindle it (infantry, near enough, cooldown over)?
	Bool canRekindle( Object *dying ) const;
	/// Rekindle it: run the OCL where it died and start the cooldown.
	void rekindle( Object *dying );

	/// Called by EmbersDie: asks every rekindler of the dying unit's owner.
	static void onFollowerDied( Object *dying );

protected:
	UnsignedInt m_readyFrame;	///< first frame the next Rekindle may happen
};
