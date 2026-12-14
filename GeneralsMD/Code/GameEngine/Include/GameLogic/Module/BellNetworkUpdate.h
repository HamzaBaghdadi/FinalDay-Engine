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
// FILE: BellNetworkUpdate.h //////////////////////////////////////////////////////////////////////
// Final Day: the Ashen Cult's Bell Network. A bell "hears" enemy units moving within its hearing radius, even in the
// fog of war: each one it hears is pinged on its owner's minimap (in the enemy's color), without revealing it.
// A Toll (BellTollSpecialPower) makes every bell of the player run its TollOCL at once (e.g. a short-lived object
// that sees as far as the bell hears).
//
//   Behavior = BellNetworkUpdate ModuleTag_Bell
//     HearingRadius = 600     ; how far this bell hears
//     ScanDelay     = 2000    ; ms between listens (each ping lasts this long)
//     MaxPings      = 8       ; at most this many pings per listen (nearby units share one ping)
//     TollOCL       = OCL_AshenCultTollTower   ; what a Toll creates at this bell (optional)
//     HearingUpgrade        = Upgrade_AshenCultBellBronze   ; optional: with this player upgrade ...
//     UpgradedHearingRadius = 780                           ; ... the bell hears this far
//     FogMarker     = AshenCultBellMarker   ; optional: a 2D animation (Animation2D INI) drawn in the world where a
//                                           ; ping is, faintly, even inside the fog and the black shroud
//   End
//
// The pings are drawn only on the owner's own screen and change nothing in the game logic, so multiplayer games stay
// in sync.
///////////////////////////////////////////////////////////////////////////////////////////////////

#pragma once

#include "GameLogic/Module/UpdateModule.h"

class ObjectCreationList;

//-------------------------------------------------------------------------------------------------
class BellNetworkUpdateModuleData : public UpdateModuleData
{
public:
	Real m_hearingRadius;
	UnsignedInt m_scanDelayFrames;
	Int m_maxPings;
	const ObjectCreationList* m_tollOCL;
	AsciiString m_hearingUpgrade;
	Real m_upgradedHearingRadius;
	AsciiString m_fogMarker;

	BellNetworkUpdateModuleData();
	static void buildFieldParse(MultiIniFieldParse& p);
};

//-------------------------------------------------------------------------------------------------
class BellNetworkUpdate : public UpdateModule
{
	MEMORY_POOL_GLUE_WITH_USERLOOKUP_CREATE( BellNetworkUpdate, "BellNetworkUpdate" )
	MAKE_STANDARD_MODULE_MACRO_WITH_MODULE_DATA( BellNetworkUpdate, BellNetworkUpdateModuleData )

public:
	BellNetworkUpdate( Thing *thing, const ModuleData* moduleData );
	// virtual destructor prototype provided by memory pool declaration

	virtual UpdateSleepTime update() override;

	/// A Toll was rung: run this bell's TollOCL.
	void toll();

protected:
	void listen();
};
