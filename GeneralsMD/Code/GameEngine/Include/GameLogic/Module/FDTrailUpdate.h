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
// FILE: FDTrailUpdate.h //////////////////////////////////////////////////////////////////////////
// Final Day: leaves something behind while the unit moves fast (the Martyr Truck's burning oil trail).
//
//   Behavior = FDTrailUpdate ModuleTag_Trail
//     TrailOCL = OCL_AshenCultOilTrail
//     Delay    = 600      ; ms between drops
//     MinSpeed = 25       ; only while moving at least this fast (world units per second)
//   End
///////////////////////////////////////////////////////////////////////////////////////////////////

#pragma once

#include "GameLogic/Module/UpdateModule.h"

class ObjectCreationList;

//-------------------------------------------------------------------------------------------------
class FDTrailUpdateModuleData : public UpdateModuleData
{
public:
	const ObjectCreationList* m_ocl;
	UnsignedInt m_delay;
	Real m_minSpeed;

	FDTrailUpdateModuleData();
	static void buildFieldParse(MultiIniFieldParse& p);
};

//-------------------------------------------------------------------------------------------------
class FDTrailUpdate : public UpdateModule
{
	MEMORY_POOL_GLUE_WITH_USERLOOKUP_CREATE( FDTrailUpdate, "FDTrailUpdate" )
	MAKE_STANDARD_MODULE_MACRO_WITH_MODULE_DATA( FDTrailUpdate, FDTrailUpdateModuleData )

public:
	FDTrailUpdate( Thing *thing, const ModuleData* moduleData );
	// virtual destructor prototype provided by memory pool declaration

	virtual UpdateSleepTime update() override;
};
