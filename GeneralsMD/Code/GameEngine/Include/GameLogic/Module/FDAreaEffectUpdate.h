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
// FILE: FDAreaEffectUpdate.h /////////////////////////////////////////////////////////////////////
// Final Day: an area that puts timed effects on the units inside it. Used for the Ashen Cult's abilities: Ash Ground
// slowing vehicles, Fervor's haste, Smother's blinding, the Bell Crawler's Toll stun, Holy Smoke hiding, and the
// burns and sprints that ride on a unit (AttachObject, see FDAttachedEffectUpdate).
//
//   Behavior = FDAreaEffectUpdate ModuleTag_Area
//     Radius          = 60
//     ScanDelay       = 500      ; ms between scans; 0 = scan once
//     Lifetime        = 0        ; ms; the object is destroyed after it (0 = never; with ScanDelay 0, after the scan)
//     UpgradedLifetime = 0       ; ms; used instead when the owner has LifetimeUpgrade
//     LifetimeUpgrade = Upgrade_AshenCultPitchOil
//     AffectsEnemies  = Yes
//     AffectsAllies   = No       ; allies include the owner's own units
//     OnlyProducer    = No       ; affect only the unit that created this object
//     RequiredKindOf  = VEHICLE
//     ForbiddenKindOf = AIRCRAFT
//     SlowFactor      = 0.7      ; with SlowDuration (ms)
//     SlowDuration    = 1000
//     HasteFactor     = 1.15     ; with HasteDuration (ms)
//     HasteDuration   = 1500
//     BlindDuration   = 0        ; ms: vision and weapon range halved
//     StunDuration    = 0        ; ms: cannot act
//     StealthDuration = 0        ; ms: hidden (units with a StealthUpdate)
//     AttachObject    = AshenCultBurnVehicle   ; object with FDAttachedEffectUpdate put on each unit
//   End
///////////////////////////////////////////////////////////////////////////////////////////////////

#pragma once

#include "Common/KindOf.h"
#include "GameLogic/Module/UpdateModule.h"

//-------------------------------------------------------------------------------------------------
class FDAreaEffectUpdateModuleData : public UpdateModuleData
{
public:
	Real m_radius;
	UnsignedInt m_scanDelay;
	UnsignedInt m_lifetime;
	UnsignedInt m_upgradedLifetime;
	AsciiString m_lifetimeUpgrade;
	Bool m_affectsEnemies;
	Bool m_affectsAllies;
	Bool m_onlyProducer;
	KindOfMaskType m_requiredKindOf;
	KindOfMaskType m_forbiddenKindOf;
	Real m_slowFactor;
	UnsignedInt m_slowDuration;
	Real m_hasteFactor;
	UnsignedInt m_hasteDuration;
	UnsignedInt m_blindDuration;
	UnsignedInt m_stunDuration;
	UnsignedInt m_stealthDuration;
	AsciiString m_attachObject;

	FDAreaEffectUpdateModuleData();
	static void buildFieldParse(MultiIniFieldParse& p);
};

//-------------------------------------------------------------------------------------------------
class FDAreaEffectUpdate : public UpdateModule
{
	MEMORY_POOL_GLUE_WITH_USERLOOKUP_CREATE( FDAreaEffectUpdate, "FDAreaEffectUpdate" )
	MAKE_STANDARD_MODULE_MACRO_WITH_MODULE_DATA( FDAreaEffectUpdate, FDAreaEffectUpdateModuleData )

public:
	FDAreaEffectUpdate( Thing *thing, const ModuleData* moduleData );
	// virtual destructor prototype provided by memory pool declaration

	virtual UpdateSleepTime update() override;

protected:
	void scan();
	void affect( Object *them );

	UnsignedInt m_dieFrame;	///< 0 until the first update, then the frame we are destroyed on (NEVER for none)
};
