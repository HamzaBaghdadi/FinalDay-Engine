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
// FILE: FDAreaEffectUpdate.cpp ///////////////////////////////////////////////////////////////////
// Final Day: an area that puts timed effects on the units inside it (see FDAreaEffectUpdate.h).
///////////////////////////////////////////////////////////////////////////////////////////////////

#include "PreRTS.h"	// This must go first in EVERY cpp file in the GameEngine

#include "Common/NameKeyGenerator.h"
#include "Common/Player.h"
#include "Common/ThingFactory.h"
#include "Common/ThingTemplate.h"
#include "Common/Upgrade.h"
#include "Common/Xfer.h"
#include "GameLogic/GameLogic.h"
#include "GameLogic/Locomotor.h"
#include "GameLogic/Object.h"
#include "GameLogic/PartitionManager.h"
#include "GameLogic/Module/AIUpdate.h"
#include "GameLogic/Module/FDAreaEffectUpdate.h"
#include "GameLogic/Module/FDAttachedEffectUpdate.h"
#include "GameLogic/Module/StealthUpdate.h"

static const UnsignedInt FD_NEVER = 0xffffffff;

//-------------------------------------------------------------------------------------------------
FDAreaEffectUpdateModuleData::FDAreaEffectUpdateModuleData()
{
	m_radius = 50.0f;
	m_scanDelay = 0;
	m_lifetime = 0;
	m_upgradedLifetime = 0;
	m_affectsEnemies = TRUE;
	m_affectsAllies = FALSE;
	m_onlyProducer = FALSE;
	m_requiredKindOf.clear();
	m_forbiddenKindOf.clear();
	m_slowFactor = 0.0f;
	m_slowDuration = 0;
	m_hasteFactor = 0.0f;
	m_hasteDuration = 0;
	m_blindDuration = 0;
	m_stunDuration = 0;
	m_stealthDuration = 0;
}

//-------------------------------------------------------------------------------------------------
/*static*/ void FDAreaEffectUpdateModuleData::buildFieldParse(MultiIniFieldParse& p)
{
	UpdateModuleData::buildFieldParse(p);
	static const FieldParse dataFieldParse[] =
	{
		{ "Radius",						INI::parseReal,									nullptr, offsetof( FDAreaEffectUpdateModuleData, m_radius ) },
		{ "ScanDelay",				INI::parseDurationUnsignedInt,	nullptr, offsetof( FDAreaEffectUpdateModuleData, m_scanDelay ) },
		{ "Lifetime",					INI::parseDurationUnsignedInt,	nullptr, offsetof( FDAreaEffectUpdateModuleData, m_lifetime ) },
		{ "UpgradedLifetime",	INI::parseDurationUnsignedInt,	nullptr, offsetof( FDAreaEffectUpdateModuleData, m_upgradedLifetime ) },
		{ "LifetimeUpgrade",	INI::parseAsciiString,					nullptr, offsetof( FDAreaEffectUpdateModuleData, m_lifetimeUpgrade ) },
		{ "AffectsEnemies",		INI::parseBool,									nullptr, offsetof( FDAreaEffectUpdateModuleData, m_affectsEnemies ) },
		{ "AffectsAllies",		INI::parseBool,									nullptr, offsetof( FDAreaEffectUpdateModuleData, m_affectsAllies ) },
		{ "OnlyProducer",			INI::parseBool,									nullptr, offsetof( FDAreaEffectUpdateModuleData, m_onlyProducer ) },
		{ "RequiredKindOf",		KindOfMaskType::parseFromINI,		nullptr, offsetof( FDAreaEffectUpdateModuleData, m_requiredKindOf ) },
		{ "ForbiddenKindOf",	KindOfMaskType::parseFromINI,		nullptr, offsetof( FDAreaEffectUpdateModuleData, m_forbiddenKindOf ) },
		{ "SlowFactor",				INI::parseReal,									nullptr, offsetof( FDAreaEffectUpdateModuleData, m_slowFactor ) },
		{ "SlowDuration",			INI::parseDurationUnsignedInt,	nullptr, offsetof( FDAreaEffectUpdateModuleData, m_slowDuration ) },
		{ "HasteFactor",			INI::parseReal,									nullptr, offsetof( FDAreaEffectUpdateModuleData, m_hasteFactor ) },
		{ "HasteDuration",		INI::parseDurationUnsignedInt,	nullptr, offsetof( FDAreaEffectUpdateModuleData, m_hasteDuration ) },
		{ "BlindDuration",		INI::parseDurationUnsignedInt,	nullptr, offsetof( FDAreaEffectUpdateModuleData, m_blindDuration ) },
		{ "StunDuration",			INI::parseDurationUnsignedInt,	nullptr, offsetof( FDAreaEffectUpdateModuleData, m_stunDuration ) },
		{ "StealthDuration",	INI::parseDurationUnsignedInt,	nullptr, offsetof( FDAreaEffectUpdateModuleData, m_stealthDuration ) },
		{ "AttachObject",			INI::parseAsciiString,					nullptr, offsetof( FDAreaEffectUpdateModuleData, m_attachObject ) },
		{ nullptr, nullptr, nullptr, 0 }
	};
	p.add(dataFieldParse);
}

//-------------------------------------------------------------------------------------------------
FDAreaEffectUpdate::FDAreaEffectUpdate( Thing *thing, const ModuleData* moduleData ) : UpdateModule( thing, moduleData )
{
	m_dieFrame = 0;
	setWakeFrame( getObject(), UPDATE_SLEEP_NONE );
}

//-------------------------------------------------------------------------------------------------
FDAreaEffectUpdate::~FDAreaEffectUpdate()
{
}

//-------------------------------------------------------------------------------------------------
UpdateSleepTime FDAreaEffectUpdate::update()
{
	const FDAreaEffectUpdateModuleData *data = getFDAreaEffectUpdateModuleData();
	Object *self = getObject();
	UnsignedInt now = TheGameLogic->getFrame();

	if( m_dieFrame == 0 )
	{
		UnsignedInt lifetime = data->m_lifetime;
		Player *owner = self->getControllingPlayer();
		if( data->m_upgradedLifetime > 0 && data->m_lifetimeUpgrade.isNotEmpty() && owner && TheUpgradeCenter )
		{
			const UpgradeTemplate *upgrade = TheUpgradeCenter->findUpgrade( data->m_lifetimeUpgrade );
			if( upgrade && owner->hasUpgradeComplete( upgrade ) )
				lifetime = data->m_upgradedLifetime;
		}
		m_dieFrame = lifetime > 0 ? now + lifetime : FD_NEVER;
	}

	if( now >= m_dieFrame )
	{
		TheGameLogic->destroyObject( self );
		return UPDATE_SLEEP_FOREVER;
	}

	scan();

	if( data->m_scanDelay == 0 )
	{
		// One scan only. Then stay for the rest of our lifetime (e.g. to show a cloud), or go now.
		if( m_dieFrame == FD_NEVER )
		{
			TheGameLogic->destroyObject( self );
			return UPDATE_SLEEP_FOREVER;
		}
		return UPDATE_SLEEP( m_dieFrame - now );
	}

	UnsignedInt sleep = data->m_scanDelay;
	if( m_dieFrame != FD_NEVER && now + sleep > m_dieFrame )
		sleep = m_dieFrame - now;
	return UPDATE_SLEEP( sleep > 0 ? sleep : 1 );
}

//-------------------------------------------------------------------------------------------------
void FDAreaEffectUpdate::scan()
{
	const FDAreaEffectUpdateModuleData *data = getFDAreaEffectUpdateModuleData();
	Object *self = getObject();

	if( data->m_onlyProducer )
	{
		Object *producer = TheGameLogic->findObjectByID( self->getProducerID() );
		if( producer && !producer->isEffectivelyDead() )
			affect( producer );
		return;
	}

	Int flags = 0;
	if( data->m_affectsEnemies )
		flags |= PartitionFilterRelationship::ALLOW_ENEMIES;
	if( data->m_affectsAllies )
		flags |= PartitionFilterRelationship::ALLOW_ALLIES;
	if( flags == 0 )
		return;

	PartitionFilterRelationship filterTeam( self, flags );
	PartitionFilterAlive filterAlive;
	PartitionFilterSameMapStatus filterMapStatus( self );
	PartitionFilter *filters[] = { &filterTeam, &filterAlive, &filterMapStatus, nullptr };

	// The iterator holds its own list, so effects may create objects while we go through it.
	SimpleObjectIterator *iter = ThePartitionManager->iterateObjectsInRange( self, data->m_radius, FROM_CENTER_2D, filters );
	MemoryPoolObjectHolder hold( iter );
	for( Object *them = iter->first(); them; them = iter->next() )
	{
		if( them == self || them->isKindOf( KINDOF_PROJECTILE ) || them->isKindOf( KINDOF_INERT ) )
			continue;
		if( !them->isKindOfMulti( data->m_requiredKindOf, data->m_forbiddenKindOf ) )
			continue;
		affect( them );
	}
}

//-------------------------------------------------------------------------------------------------
void FDAreaEffectUpdate::affect( Object *them )
{
	const FDAreaEffectUpdateModuleData *data = getFDAreaEffectUpdateModuleData();
	Object *self = getObject();
	UnsignedInt now = TheGameLogic->getFrame();

	AIUpdateInterface *ai = them->getAI();
	Locomotor *loco = ai ? ai->getCurLocomotor() : nullptr;
	if( loco && data->m_slowFactor > 0.0f && data->m_slowDuration > 0 )
		loco->fdApplySpeedEffect( data->m_slowFactor, now + data->m_slowDuration );
	if( loco && data->m_hasteFactor > 0.0f && data->m_hasteDuration > 0 )
		loco->fdApplySpeedEffect( data->m_hasteFactor, now + data->m_hasteDuration );

	if( data->m_blindDuration > 0 )
		them->fdBlindUntil( now + data->m_blindDuration );

	if( data->m_stunDuration > 0 )
		them->setDisabledUntil( DISABLED_PARALYZED, now + data->m_stunDuration );

	if( data->m_stealthDuration > 0 )
	{
		StealthUpdate *stealth = them->getStealth();
		// A unit that already stealths for good (innate, or bought with an upgrade) is left alone: a timed grant
		// would switch its stealth off when it runs out.
		Bool permanent = them->testStatus( OBJECT_STATUS_CAN_STEALTH ) && stealth && !stealth->isTemporaryGrant();
		if( stealth && !permanent )
			stealth->receiveGrant( TRUE, data->m_stealthDuration );
	}

	if( data->m_attachObject.isNotEmpty() )
	{
		const ThingTemplate *tmpl = TheThingFactory->findTemplate( data->m_attachObject );
		if( tmpl == nullptr )
			return;
		static const NameKeyType key = NAMEKEY( "FDAttachedEffectUpdate" );

		Object *existing = TheGameLogic->findObjectByID( them->fdGetAttachedEffectID() );
		if( existing && !existing->isEffectivelyDead() )
		{
			if( existing->getTemplate()->isEquivalentTo( tmpl ) )
			{
				FDAttachedEffectUpdate *same = (FDAttachedEffectUpdate *)existing->findUpdateModule( key );
				if( same )
					same->refresh();
				return;
			}
			// A different effect gives way to the new one.
			TheGameLogic->destroyObject( existing );
		}

		Object *effect = TheThingFactory->newObject( tmpl, self->getTeam() );
		if( effect == nullptr )
			return;
		effect->setPosition( them->getPosition() );
		Object *producer = TheGameLogic->findObjectByID( self->getProducerID() );
		if( producer )
			effect->setProducer( producer );
		FDAttachedEffectUpdate *rider = (FDAttachedEffectUpdate *)effect->findUpdateModule( key );
		if( rider )
			rider->attachTo( them, self->getProducerID() );
		else
			TheGameLogic->destroyObject( effect );
	}
}

// ------------------------------------------------------------------------------------------------
void FDAreaEffectUpdate::crc( Xfer *xfer )
{
	UpdateModule::crc( xfer );
}

// ------------------------------------------------------------------------------------------------
/** Xfer method
	* Version Info:
	* 1: Initial version */
// ------------------------------------------------------------------------------------------------
void FDAreaEffectUpdate::xfer( Xfer *xfer )
{
	XferVersion currentVersion = 1;
	XferVersion version = currentVersion;
	xfer->xferVersion( &version, currentVersion );
	UpdateModule::xfer( xfer );
	xfer->xferUnsignedInt( &m_dieFrame );
}

// ------------------------------------------------------------------------------------------------
void FDAreaEffectUpdate::loadPostProcess()
{
	UpdateModule::loadPostProcess();
}
