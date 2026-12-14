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

// FILE: EmbersDie.h //////////////////////////////////////////////////////////////////////////////
// Final Day: when this object dies, its owner gains skill points ("Embers").
// Used by the Ashen Cult: every follower that falls brings the Cult closer to its next Ritual.
//
//   Behavior = EmbersDie ModuleTag_Embers
//     SkillPoints = 8          ; points the owner gains
//     ; plus the usual DieModule filters (DeathTypes, VeterancyLevels, ExemptStatus, RequiredStatus)
//   End
///////////////////////////////////////////////////////////////////////////////////////////////////

#pragma once

#include "Common/INI.h"
#include "GameLogic/Module/DieModule.h"

//-------------------------------------------------------------------------------------------------
class EmbersDieModuleData : public DieModuleData
{
public:
	Int m_skillPoints;	///< skill points granted to the owner on death

	EmbersDieModuleData();

	static void buildFieldParse(MultiIniFieldParse& p);
};

//-------------------------------------------------------------------------------------------------
class EmbersDie : public DieModule
{
	MEMORY_POOL_GLUE_WITH_USERLOOKUP_CREATE( EmbersDie, "EmbersDie" )
	MAKE_STANDARD_MODULE_MACRO_WITH_MODULE_DATA( EmbersDie, EmbersDieModuleData );

public:
	EmbersDie( Thing *thing, const ModuleData* moduleData );
	// virtual destructor prototype provided by memory pool declaration

	virtual void onDie( const DamageInfo *damageInfo ) override;
};
