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
// FILE: FDTrailUpdate.cpp ////////////////////////////////////////////////////////////////////////
// Final Day: leaves something behind while the unit moves fast (see FDTrailUpdate.h).
///////////////////////////////////////////////////////////////////////////////////////////////////

#include "PreRTS.h"	// This must go first in EVERY cpp file in the GameEngine

#include "Common/Xfer.h"
#include "GameLogic/GameLogic.h"
#include "GameLogic/Object.h"
#include "GameLogic/ObjectCreationList.h"
#include "GameLogic/Module/FDTrailUpdate.h"
#include "GameLogic/Module/PhysicsUpdate.h"

//-------------------------------------------------------------------------------------------------
FDTrailUpdateModuleData::FDTrailUpdateModuleData()
{
	m_ocl = nullptr;
	m_delay = LOGICFRAMES_PER_SECOND / 2;
	m_minSpeed = 20.0f;
}

//-------------------------------------------------------------------------------------------------
/*static*/ void FDTrailUpdateModuleData::buildFieldParse(MultiIniFieldParse& p)
{
	UpdateModuleData::buildFieldParse(p);
	static const FieldParse dataFieldParse[] =
	{
		{ "TrailOCL",	INI::parseObjectCreationList,		nullptr, offsetof( FDTrailUpdateModuleData, m_ocl ) },
		{ "Delay",		INI::parseDurationUnsignedInt,	nullptr, offsetof( FDTrailUpdateModuleData, m_delay ) },
		{ "MinSpeed",	INI::parseReal,									nullptr, offsetof( FDTrailUpdateModuleData, m_minSpeed ) },
		{ nullptr, nullptr, nullptr, 0 }
	};
	p.add(dataFieldParse);
}

//-------------------------------------------------------------------------------------------------
FDTrailUpdate::FDTrailUpdate( Thing *thing, const ModuleData* moduleData ) : UpdateModule( thing, moduleData )
{
}

//-------------------------------------------------------------------------------------------------
FDTrailUpdate::~FDTrailUpdate()
{
}

//-------------------------------------------------------------------------------------------------
UpdateSleepTime FDTrailUpdate::update()
{
	const FDTrailUpdateModuleData *data = getFDTrailUpdateModuleData();
	Object *self = getObject();
	UnsignedInt delay = data->m_delay > 0 ? data->m_delay : 1;
	if( data->m_ocl == nullptr || self->isEffectivelyDead() || self->testStatus( OBJECT_STATUS_UNDER_CONSTRUCTION ) )
		return UPDATE_SLEEP( delay );

	PhysicsBehavior *physics = self->getPhysics();
	if( physics && !self->isContained() )
	{
		// Velocity is per logic frame.
		Real speed = physics->getVelocityMagnitude() * LOGICFRAMES_PER_SECOND;
		if( speed >= data->m_minSpeed )
			ObjectCreationList::create( data->m_ocl, self, self->getPosition(), self->getPosition(), false );
	}
	return UPDATE_SLEEP( delay );
}

// ------------------------------------------------------------------------------------------------
void FDTrailUpdate::crc( Xfer *xfer )
{
	UpdateModule::crc( xfer );
}

// ------------------------------------------------------------------------------------------------
/** Xfer method
	* Version Info:
	* 1: Initial version */
// ------------------------------------------------------------------------------------------------
void FDTrailUpdate::xfer( Xfer *xfer )
{
	XferVersion currentVersion = 1;
	XferVersion version = currentVersion;
	xfer->xferVersion( &version, currentVersion );
	UpdateModule::xfer( xfer );
}

// ------------------------------------------------------------------------------------------------
void FDTrailUpdate::loadPostProcess()
{
	UpdateModule::loadPostProcess();
}
