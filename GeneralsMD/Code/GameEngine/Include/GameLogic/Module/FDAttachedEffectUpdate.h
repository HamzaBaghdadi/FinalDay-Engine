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
// FILE: FDAttachedEffectUpdate.h /////////////////////////////////////////////////////////////////
// Final Day: an effect object that rides on one unit for a while (put there by FDAreaEffectUpdate's AttachObject).
// It follows the unit (so its particle effects burn on it), hurts it over time, can hasten it, and can kill it at
// the end. A unit carries one such effect; hitting it again with the same one refreshes it and adds a stack.
//
//   Behavior = FDAttachedEffectUpdate ModuleTag_Burn
//     Duration        = 4000      ; ms
//     DamageAmount    = 6         ; per tick and per stack
//     DamageDelay     = 500       ; ms between ticks
//     DamageType      = FLAME
//     DeathType       = BURNED
//     MaxStacks       = 3
//     HasteFactor     = 0         ; e.g. 1.8 to make the unit sprint while it lasts
//     KillTargetAtEnd = No        ; e.g. Yes for the Martyr's Run to the Fire
//   End
///////////////////////////////////////////////////////////////////////////////////////////////////

#pragma once

#include "GameLogic/Damage.h"
#include "GameLogic/Module/UpdateModule.h"

//-------------------------------------------------------------------------------------------------
class FDAttachedEffectUpdateModuleData : public UpdateModuleData
{
public:
	UnsignedInt m_duration;
	Real m_damageAmount;
	UnsignedInt m_damageDelay;
	DamageType m_damageType;
	DeathType m_deathType;
	Int m_maxStacks;
	Real m_hasteFactor;
	Bool m_killTargetAtEnd;

	FDAttachedEffectUpdateModuleData();
	static void buildFieldParse(MultiIniFieldParse& p);
};

//-------------------------------------------------------------------------------------------------
class FDAttachedEffectUpdate : public UpdateModule
{
	MEMORY_POOL_GLUE_WITH_USERLOOKUP_CREATE( FDAttachedEffectUpdate, "FDAttachedEffectUpdate" )
	MAKE_STANDARD_MODULE_MACRO_WITH_MODULE_DATA( FDAttachedEffectUpdate, FDAttachedEffectUpdateModuleData )

public:
	FDAttachedEffectUpdate( Thing *thing, const ModuleData* moduleData );
	// virtual destructor prototype provided by memory pool declaration

	virtual UpdateSleepTime update() override;
	virtual void onDelete() override;

	/// Start riding on this unit. sourceID is credited with the damage.
	void attachTo( Object *target, ObjectID sourceID );
	/// Hit again: last the full duration from now and add a stack.
	void refresh();

protected:
	ObjectID m_targetID;
	ObjectID m_sourceID;
	UnsignedInt m_endFrame;
	UnsignedInt m_nextDamageFrame;
	Int m_stacks;
};
