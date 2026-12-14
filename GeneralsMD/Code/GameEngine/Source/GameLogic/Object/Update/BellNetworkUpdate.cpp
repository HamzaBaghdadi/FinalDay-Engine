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
// FILE: BellNetworkUpdate.cpp ////////////////////////////////////////////////////////////////////
// Final Day: the Ashen Cult's Bell Network (see BellNetworkUpdate.h).
///////////////////////////////////////////////////////////////////////////////////////////////////

#include "PreRTS.h"	// This must go first in EVERY cpp file in the GameEngine

#include "Common/Player.h"
#include "Common/PlayerList.h"
#include "Common/Radar.h"
#include "Common/Upgrade.h"
#include "Common/Xfer.h"
#include "GameLogic/GameLogic.h"
#include "GameLogic/Object.h"
#include "GameLogic/ObjectCreationList.h"
#include "GameLogic/PartitionManager.h"
#include "GameLogic/Module/BellNetworkUpdate.h"
#include "GameClient/Anim2D.h"
#include "GameClient/InGameUI.h"

//-------------------------------------------------------------------------------------------------
BellNetworkUpdateModuleData::BellNetworkUpdateModuleData()
{
	m_hearingRadius = 300.0f;
	m_scanDelayFrames = LOGICFRAMES_PER_SECOND * 2;
	m_maxPings = 8;
	m_tollOCL = nullptr;
	m_upgradedHearingRadius = 0.0f;
}

//-------------------------------------------------------------------------------------------------
/*static*/ void BellNetworkUpdateModuleData::buildFieldParse(MultiIniFieldParse& p)
{
	UpdateModuleData::buildFieldParse(p);
	static const FieldParse dataFieldParse[] =
	{
		{ "HearingRadius",	INI::parseReal,									nullptr, offsetof( BellNetworkUpdateModuleData, m_hearingRadius ) },
		{ "ScanDelay",			INI::parseDurationUnsignedInt,	nullptr, offsetof( BellNetworkUpdateModuleData, m_scanDelayFrames ) },
		{ "MaxPings",				INI::parseInt,									nullptr, offsetof( BellNetworkUpdateModuleData, m_maxPings ) },
		{ "TollOCL",				INI::parseObjectCreationList,		nullptr, offsetof( BellNetworkUpdateModuleData, m_tollOCL ) },
		{ "HearingUpgrade",	INI::parseAsciiString,					nullptr, offsetof( BellNetworkUpdateModuleData, m_hearingUpgrade ) },
		{ "UpgradedHearingRadius", INI::parseReal,					nullptr, offsetof( BellNetworkUpdateModuleData, m_upgradedHearingRadius ) },
		{ "FogMarker",			INI::parseAsciiString,					nullptr, offsetof( BellNetworkUpdateModuleData, m_fogMarker ) },
		{ nullptr, nullptr, nullptr, 0 }
	};
	p.add(dataFieldParse);
}

//-------------------------------------------------------------------------------------------------
BellNetworkUpdate::BellNetworkUpdate( Thing *thing, const ModuleData* moduleData ) : UpdateModule( thing, moduleData )
{
}

//-------------------------------------------------------------------------------------------------
BellNetworkUpdate::~BellNetworkUpdate()
{
}

//-------------------------------------------------------------------------------------------------
UpdateSleepTime BellNetworkUpdate::update()
{
	const BellNetworkUpdateModuleData *data = getBellNetworkUpdateModuleData();
	listen();
	return UPDATE_SLEEP( data->m_scanDelayFrames > 0 ? data->m_scanDelayFrames : 1 );
}

//-------------------------------------------------------------------------------------------------
/** Pings the enemy units this bell hears on the owner's minimap. Only on the owner's own screen: reads the game
	* state but never changes it. */
//-------------------------------------------------------------------------------------------------
void BellNetworkUpdate::listen()
{
	const BellNetworkUpdateModuleData *data = getBellNetworkUpdateModuleData();
	Object *self = getObject();
	if( TheRadar == nullptr || ThePlayerList == nullptr )
		return;
	Player *owner = self->getControllingPlayer();
	Player *local = ThePlayerList->getLocalPlayer();
	if( owner == nullptr || owner != local )
		return;
	if( self->isEffectivelyDead() || self->testStatus( OBJECT_STATUS_UNDER_CONSTRUCTION ) || self->isDisabled() )
		return;

	PartitionFilterRelationship filterTeam( self, PartitionFilterRelationship::ALLOW_ENEMIES );
	PartitionFilterAlive filterAlive;
	PartitionFilterSameMapStatus filterMapStatus( self );
	PartitionFilter *filters[] = { &filterTeam, &filterAlive, &filterMapStatus, nullptr };

	Real radius = data->m_hearingRadius;
	if( data->m_upgradedHearingRadius > 0.0f && data->m_hearingUpgrade.isNotEmpty() && TheUpgradeCenter )
	{
		const UpgradeTemplate *upgrade = TheUpgradeCenter->findUpgrade( data->m_hearingUpgrade );
		if( upgrade && owner->hasUpgradeComplete( upgrade ) )
			radius = data->m_upgradedHearingRadius;
	}
	SimpleObjectIterator *iter = ThePartitionManager->iterateObjectsInRange( self, radius, FROM_CENTER_2D, filters );
	MemoryPoolObjectHolder hold( iter );

	// Units close to each other share one ping.
	const Real cluster = 60.0f;
	Coord3D pinged[ 32 ];
	Int count = 0;
	const Int maxPings = data->m_maxPings < 32 ? data->m_maxPings : 32;
	const Int localIndex = local->getPlayerIndex();
	const Real seconds = (Real)data->m_scanDelayFrames / LOGICFRAMES_PER_SECOND;

	// A faint marker in the world itself, drawn over the fog and shroud (client side only, like the pings).
	Anim2DTemplate *marker = nullptr;
	if( data->m_fogMarker.isNotEmpty() && TheAnim2DCollection && TheInGameUI )
		marker = TheAnim2DCollection->findTemplate( data->m_fogMarker );

	for( Object *them = iter->first(); them && count < maxPings; them = iter->next() )
	{
		// Bells hear things that move: soldiers, vehicles and aircraft; not buildings, mines or shells.
		if( !them->isKindOf( KINDOF_INFANTRY ) && !them->isKindOf( KINDOF_VEHICLE ) && !them->isKindOf( KINDOF_AIRCRAFT ) )
			continue;
		if( them->isKindOf( KINDOF_PROJECTILE ) )
			continue;
		// Already seen: the minimap shows it anyway.
		if( them->getShroudedStatus( localIndex ) == OBJECTSHROUD_CLEAR )
			continue;
		// Stealthed and not detected: silent.
		if( them->testStatus( OBJECT_STATUS_STEALTHED ) && !them->testStatus( OBJECT_STATUS_DETECTED ) )
			continue;

		const Coord3D *pos = them->getPosition();
		Bool isClose = FALSE;
		for( Int i = 0; i < count && !isClose; ++i )
		{
			Real dx = pinged[ i ].x - pos->x, dy = pinged[ i ].y - pos->y;
			isClose = dx * dx + dy * dy < cluster * cluster;
		}
		if( isClose )
			continue;
		pinged[ count++ ] = *pos;

		Player *theirs = them->getControllingPlayer();
		if( theirs )
			TheRadar->createPlayerEvent( theirs, pos, RADAR_EVENT_BEACON_PULSE, seconds );
		else
			TheRadar->createEvent( pos, RADAR_EVENT_BEACON_PULSE, seconds );

		if( marker )
		{
			Coord3D at = *pos;
			at.z += 10.0f;
			TheInGameUI->addWorldAnimation( marker, &at,
				(WorldAnimationOptions)( WORLD_ANIM_FADE_ON_EXPIRE | WORLD_ANIM_SHOW_IN_SHROUD ), seconds, 0.0f );
		}
	}
}

//-------------------------------------------------------------------------------------------------
void BellNetworkUpdate::toll()
{
	const BellNetworkUpdateModuleData *data = getBellNetworkUpdateModuleData();
	Object *self = getObject();
	if( data->m_tollOCL == nullptr || self->isEffectivelyDead() || self->testStatus( OBJECT_STATUS_UNDER_CONSTRUCTION ) )
		return;
	ObjectCreationList::create( data->m_tollOCL, self, self->getPosition(), self->getPosition(), false );
}

// ------------------------------------------------------------------------------------------------
void BellNetworkUpdate::crc( Xfer *xfer )
{
	UpdateModule::crc( xfer );
}

// ------------------------------------------------------------------------------------------------
/** Xfer method
	* Version Info:
	* 1: Initial version */
// ------------------------------------------------------------------------------------------------
void BellNetworkUpdate::xfer( Xfer *xfer )
{
	XferVersion currentVersion = 1;
	XferVersion version = currentVersion;
	xfer->xferVersion( &version, currentVersion );
	UpdateModule::xfer( xfer );
}

// ------------------------------------------------------------------------------------------------
void BellNetworkUpdate::loadPostProcess()
{
	UpdateModule::loadPostProcess();
}
