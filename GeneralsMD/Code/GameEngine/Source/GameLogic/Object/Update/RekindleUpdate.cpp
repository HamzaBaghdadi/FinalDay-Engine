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
// FILE: RekindleUpdate.cpp ///////////////////////////////////////////////////////////////////////
// Final Day: the Burning Saint's Rekindle (see RekindleUpdate.h).
///////////////////////////////////////////////////////////////////////////////////////////////////

#include "PreRTS.h"	// This must go first in EVERY cpp file in the GameEngine

#include "Common/NameKeyGenerator.h"
#include "Common/Player.h"
#include "Common/Xfer.h"
#include "GameLogic/GameLogic.h"
#include "GameLogic/Object.h"
#include "GameLogic/ObjectCreationList.h"
#include "GameLogic/Module/RekindleUpdate.h"

//-------------------------------------------------------------------------------------------------
RekindleUpdateModuleData::RekindleUpdateModuleData()
{
	m_radius = 150.0f;
	m_cooldownFrames = LOGICFRAMES_PER_SECOND * 20;
	m_ocl = nullptr;
}

//-------------------------------------------------------------------------------------------------
/*static*/ void RekindleUpdateModuleData::buildFieldParse(MultiIniFieldParse& p)
{
	UpdateModuleData::buildFieldParse(p);
	static const FieldParse dataFieldParse[] =
	{
		{ "Radius",				INI::parseReal,									nullptr, offsetof( RekindleUpdateModuleData, m_radius ) },
		{ "Cooldown",			INI::parseDurationUnsignedInt,	nullptr, offsetof( RekindleUpdateModuleData, m_cooldownFrames ) },
		{ "RekindleOCL",	INI::parseObjectCreationList,		nullptr, offsetof( RekindleUpdateModuleData, m_ocl ) },
		{ nullptr, nullptr, nullptr, 0 }
	};
	p.add(dataFieldParse);
}

//-------------------------------------------------------------------------------------------------
RekindleUpdate::RekindleUpdate( Thing *thing, const ModuleData* moduleData ) : UpdateModule( thing, moduleData )
{
	m_readyFrame = 0;
	setWakeFrame( getObject(), UPDATE_SLEEP_FOREVER );
}

//-------------------------------------------------------------------------------------------------
RekindleUpdate::~RekindleUpdate()
{
}

//-------------------------------------------------------------------------------------------------
UpdateSleepTime RekindleUpdate::update()
{
	// Nothing to do on its own: it only answers deaths.
	return UPDATE_SLEEP_FOREVER;
}

//-------------------------------------------------------------------------------------------------
Bool RekindleUpdate::canRekindle( Object *dying ) const
{
	const RekindleUpdateModuleData *data = getRekindleUpdateModuleData();
	const Object *self = getObject();
	if( data->m_ocl == nullptr || dying == nullptr || dying == self )
		return FALSE;
	if( self->isEffectivelyDead() || self->isDisabled() || self->testStatus( OBJECT_STATUS_UNDER_CONSTRUCTION ) )
		return FALSE;
	if( !dying->isKindOf( KINDOF_INFANTRY ) || dying->testStatus( OBJECT_STATUS_UNDER_CONSTRUCTION ) )
		return FALSE;
	UnsignedInt now = TheGameLogic->getFrame();
	if( now < m_readyFrame )
		return FALSE;

	const Coord3D *a = self->getPosition();
	const Coord3D *b = dying->getPosition();
	Real dx = a->x - b->x, dy = a->y - b->y;
	if( dx * dx + dy * dy > data->m_radius * data->m_radius )
		return FALSE;

	return TRUE;
}

//-------------------------------------------------------------------------------------------------
void RekindleUpdate::rekindle( Object *dying )
{
	const RekindleUpdateModuleData *data = getRekindleUpdateModuleData();
	m_readyFrame = TheGameLogic->getFrame() + data->m_cooldownFrames;
	ObjectCreationList::create( data->m_ocl, getObject(), dying->getPosition(), dying->getPosition(), false );
}

//-------------------------------------------------------------------------------------------------
struct RekindleSearch
{
	Object *dying;
	RekindleUpdate *found;
};

static void askRekindler( Object *obj, void *userData )
{
	static const NameKeyType key = NAMEKEY( "RekindleUpdate" );
	RekindleSearch *search = (RekindleSearch *)userData;
	if( search->found || obj == nullptr || obj == search->dying )
		return;
	RekindleUpdate *rekindle = (RekindleUpdate *)obj->findUpdateModule( key );
	if( rekindle && rekindle->canRekindle( search->dying ) )
		search->found = rekindle;
}

//-------------------------------------------------------------------------------------------------
/*static*/ void RekindleUpdate::onFollowerDied( Object *dying )
{
	if( dying == nullptr || !dying->isKindOf( KINDOF_INFANTRY ) )
		return;
	Player *owner = dying->getControllingPlayer();
	if( owner == nullptr )
		return;
	RekindleSearch search;
	search.dying = dying;
	search.found = nullptr;
	owner->iterateObjects( askRekindler, &search );
	// Create only after the search: new objects join the owner's teams, which must not change while iterating.
	if( search.found )
		search.found->rekindle( dying );
}

// ------------------------------------------------------------------------------------------------
void RekindleUpdate::crc( Xfer *xfer )
{
	UpdateModule::crc( xfer );
}

// ------------------------------------------------------------------------------------------------
/** Xfer method
	* Version Info:
	* 1: Initial version */
// ------------------------------------------------------------------------------------------------
void RekindleUpdate::xfer( Xfer *xfer )
{
	XferVersion currentVersion = 1;
	XferVersion version = currentVersion;
	xfer->xferVersion( &version, currentVersion );
	UpdateModule::xfer( xfer );
	xfer->xferUnsignedInt( &m_readyFrame );
}

// ------------------------------------------------------------------------------------------------
void RekindleUpdate::loadPostProcess()
{
	UpdateModule::loadPostProcess();
}
