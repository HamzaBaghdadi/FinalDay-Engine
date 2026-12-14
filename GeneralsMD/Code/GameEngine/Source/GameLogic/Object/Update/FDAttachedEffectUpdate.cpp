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
// FILE: FDAttachedEffectUpdate.cpp ///////////////////////////////////////////////////////////////
// Final Day: an effect object riding on one unit (see FDAttachedEffectUpdate.h).
///////////////////////////////////////////////////////////////////////////////////////////////////

#include "PreRTS.h"	// This must go first in EVERY cpp file in the GameEngine

#define DEFINE_DEATH_NAMES

#include "Common/Xfer.h"
#include "GameLogic/GameLogic.h"
#include "GameLogic/Locomotor.h"
#include "GameLogic/Object.h"
#include "GameLogic/Module/AIUpdate.h"
#include "GameLogic/Module/FDAttachedEffectUpdate.h"

//-------------------------------------------------------------------------------------------------
FDAttachedEffectUpdateModuleData::FDAttachedEffectUpdateModuleData()
{
	m_duration = LOGICFRAMES_PER_SECOND * 4;
	m_damageAmount = 0.0f;
	m_damageDelay = LOGICFRAMES_PER_SECOND / 2;
	m_damageType = DAMAGE_FLAME;
	m_deathType = DEATH_BURNED;
	m_maxStacks = 1;
	m_hasteFactor = 0.0f;
	m_killTargetAtEnd = FALSE;
}

//-------------------------------------------------------------------------------------------------
/*static*/ void FDAttachedEffectUpdateModuleData::buildFieldParse(MultiIniFieldParse& p)
{
	UpdateModuleData::buildFieldParse(p);
	static const FieldParse dataFieldParse[] =
	{
		{ "Duration",					INI::parseDurationUnsignedInt,					nullptr,				offsetof( FDAttachedEffectUpdateModuleData, m_duration ) },
		{ "DamageAmount",			INI::parseReal,													nullptr,				offsetof( FDAttachedEffectUpdateModuleData, m_damageAmount ) },
		{ "DamageDelay",			INI::parseDurationUnsignedInt,					nullptr,				offsetof( FDAttachedEffectUpdateModuleData, m_damageDelay ) },
		{ "DamageType",				DamageTypeFlags::parseSingleBitFromINI,	nullptr,				offsetof( FDAttachedEffectUpdateModuleData, m_damageType ) },
		{ "DeathType",				INI::parseIndexList,										TheDeathNames,	offsetof( FDAttachedEffectUpdateModuleData, m_deathType ) },
		{ "MaxStacks",				INI::parseInt,													nullptr,				offsetof( FDAttachedEffectUpdateModuleData, m_maxStacks ) },
		{ "HasteFactor",			INI::parseReal,													nullptr,				offsetof( FDAttachedEffectUpdateModuleData, m_hasteFactor ) },
		{ "KillTargetAtEnd",	INI::parseBool,													nullptr,				offsetof( FDAttachedEffectUpdateModuleData, m_killTargetAtEnd ) },
		{ nullptr, nullptr, nullptr, 0 }
	};
	p.add(dataFieldParse);
}

//-------------------------------------------------------------------------------------------------
FDAttachedEffectUpdate::FDAttachedEffectUpdate( Thing *thing, const ModuleData* moduleData ) : UpdateModule( thing, moduleData )
{
	m_targetID = INVALID_ID;
	m_sourceID = INVALID_ID;
	m_endFrame = 0;
	m_nextDamageFrame = 0;
	m_stacks = 0;
	setWakeFrame( getObject(), UPDATE_SLEEP_NONE );
}

//-------------------------------------------------------------------------------------------------
FDAttachedEffectUpdate::~FDAttachedEffectUpdate()
{
}

//-------------------------------------------------------------------------------------------------
void FDAttachedEffectUpdate::attachTo( Object *target, ObjectID sourceID )
{
	const FDAttachedEffectUpdateModuleData *data = getFDAttachedEffectUpdateModuleData();
	UnsignedInt now = TheGameLogic->getFrame();
	m_targetID = target->getID();
	m_sourceID = sourceID;
	m_endFrame = now + data->m_duration;
	m_nextDamageFrame = now + 1;
	m_stacks = 1;
	target->fdSetAttachedEffectID( getObject()->getID() );
	getObject()->setPosition( target->getPosition() );
	setWakeFrame( getObject(), UPDATE_SLEEP_NONE );
}

//-------------------------------------------------------------------------------------------------
void FDAttachedEffectUpdate::refresh()
{
	const FDAttachedEffectUpdateModuleData *data = getFDAttachedEffectUpdateModuleData();
	m_endFrame = TheGameLogic->getFrame() + data->m_duration;
	if( m_stacks < data->m_maxStacks )
		++m_stacks;
}

//-------------------------------------------------------------------------------------------------
UpdateSleepTime FDAttachedEffectUpdate::update()
{
	const FDAttachedEffectUpdateModuleData *data = getFDAttachedEffectUpdateModuleData();
	Object *self = getObject();
	Object *target = TheGameLogic->findObjectByID( m_targetID );
	if( target == nullptr || target->isEffectivelyDead() )
	{
		TheGameLogic->destroyObject( self );
		return UPDATE_SLEEP_FOREVER;
	}

	// Ride along, so our particle effects burn on the unit.
	self->setPosition( target->getPosition() );
	UnsignedInt now = TheGameLogic->getFrame();

	if( data->m_hasteFactor > 0.0f )
	{
		AIUpdateInterface *ai = target->getAI();
		Locomotor *loco = ai ? ai->getCurLocomotor() : nullptr;
		if( loco )
			loco->fdApplySpeedEffect( data->m_hasteFactor, m_endFrame );
	}

	if( data->m_damageAmount > 0.0f && now >= m_nextDamageFrame )
	{
		DamageInfo damageInfo;
		damageInfo.in.m_amount = data->m_damageAmount * (Real)( m_stacks > 0 ? m_stacks : 1 );
		damageInfo.in.m_sourceID = m_sourceID;
		damageInfo.in.m_damageType = data->m_damageType;
		damageInfo.in.m_deathType = data->m_deathType;
		target->attemptDamage( &damageInfo );
		m_nextDamageFrame = now + ( data->m_damageDelay > 0 ? data->m_damageDelay : 1 );
		if( target->isEffectivelyDead() )
		{
			TheGameLogic->destroyObject( self );
			return UPDATE_SLEEP_FOREVER;
		}
	}

	if( now >= m_endFrame )
	{
		if( data->m_killTargetAtEnd )
			target->kill( DAMAGE_UNRESISTABLE, data->m_deathType );
		TheGameLogic->destroyObject( self );
		return UPDATE_SLEEP_FOREVER;
	}
	return UPDATE_SLEEP_NONE;
}

//-------------------------------------------------------------------------------------------------
void FDAttachedEffectUpdate::onDelete()
{
	Object *target = TheGameLogic->findObjectByID( m_targetID );
	if( target && target->fdGetAttachedEffectID() == getObject()->getID() )
		target->fdSetAttachedEffectID( INVALID_ID );
	UpdateModule::onDelete();
}

// ------------------------------------------------------------------------------------------------
void FDAttachedEffectUpdate::crc( Xfer *xfer )
{
	UpdateModule::crc( xfer );
}

// ------------------------------------------------------------------------------------------------
/** Xfer method
	* Version Info:
	* 1: Initial version */
// ------------------------------------------------------------------------------------------------
void FDAttachedEffectUpdate::xfer( Xfer *xfer )
{
	XferVersion currentVersion = 1;
	XferVersion version = currentVersion;
	xfer->xferVersion( &version, currentVersion );
	UpdateModule::xfer( xfer );
	xfer->xferObjectID( &m_targetID );
	xfer->xferObjectID( &m_sourceID );
	xfer->xferUnsignedInt( &m_endFrame );
	xfer->xferUnsignedInt( &m_nextDamageFrame );
	xfer->xferInt( &m_stacks );
}

// ------------------------------------------------------------------------------------------------
void FDAttachedEffectUpdate::loadPostProcess()
{
	UpdateModule::loadPostProcess();
}
