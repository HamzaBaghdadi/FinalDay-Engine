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

// FILE: EmbersDie.cpp ////////////////////////////////////////////////////////////////////////////
// Final Day: when this object dies, its owner gains skill points ("Embers").
///////////////////////////////////////////////////////////////////////////////////////////////////

#include "PreRTS.h"	// This must go first in EVERY cpp file in the GameEngine

#include "Common/Player.h"
#include "Common/PlayerList.h"
#include "Common/Xfer.h"
#include "GameClient/Color.h"
#include "GameClient/GameText.h"
#include "GameClient/InGameUI.h"
#include "GameLogic/Module/EmbersDie.h"
#include "GameLogic/Module/RekindleUpdate.h"
#include "GameLogic/Object.h"

// ------------------------------------------------------------------------------------------------
EmbersDieModuleData::EmbersDieModuleData()
{
	m_skillPoints = 0;
}

// ------------------------------------------------------------------------------------------------
/*static*/ void EmbersDieModuleData::buildFieldParse(MultiIniFieldParse& p)
{
	DieModuleData::buildFieldParse(p);

	static const FieldParse dataFieldParse[] =
	{
		{ "SkillPoints", INI::parseInt, nullptr, offsetof( EmbersDieModuleData, m_skillPoints ) },
		{ nullptr, nullptr, nullptr, 0 }
	};
	p.add(dataFieldParse);
}

// ------------------------------------------------------------------------------------------------
EmbersDie::EmbersDie( Thing *thing, const ModuleData* moduleData ) : DieModule( thing, moduleData )
{
}

// ------------------------------------------------------------------------------------------------
EmbersDie::~EmbersDie()
{
}

// ------------------------------------------------------------------------------------------------
void EmbersDie::onDie( const DamageInfo *damageInfo )
{
	const EmbersDieModuleData *data = getEmbersDieModuleData();
	if (!isDieApplicable(damageInfo))
		return;

	Object *obj = getObject();

	// Nothing for objects that never finished being built.
	if (obj->testStatus(OBJECT_STATUS_UNDER_CONSTRUCTION))
		return;

	// The Burning Saint's Rekindle: a nearby Saint may raise the fallen again.
	RekindleUpdate::onFollowerDied(obj);

	if (data->m_skillPoints <= 0)
		return;

	Player *owner = obj->getControllingPlayer();
	if (owner == nullptr)
		return;

	// Game logic: identical on every machine, so multiplayer stays in sync.
	owner->addSkillPoints(data->m_skillPoints);

	// Client only: show the gain to the owner.
	if (owner == ThePlayerList->getLocalPlayer() && TheInGameUI && TheGameText)
	{
		UnicodeString text;
		text.format( TheGameText->fetch( "GUI:AddEmbers" ), data->m_skillPoints );
		Coord3D pos = *obj->getPosition();
		pos.z += 10.0f;
		TheInGameUI->addFloatingText( text, &pos, GameMakeColor( 255, 120, 30, 255 ) );
	}
}

// ------------------------------------------------------------------------------------------------
void EmbersDie::crc( Xfer *xfer )
{
	DieModule::crc( xfer );
}

// ------------------------------------------------------------------------------------------------
/** Xfer method
	* Version Info:
	* 1: Initial version */
// ------------------------------------------------------------------------------------------------
void EmbersDie::xfer( Xfer *xfer )
{
	XferVersion currentVersion = 1;
	XferVersion version = currentVersion;
	xfer->xferVersion( &version, currentVersion );

	DieModule::xfer( xfer );
}

// ------------------------------------------------------------------------------------------------
void EmbersDie::loadPostProcess()
{
	DieModule::loadPostProcess();
}
