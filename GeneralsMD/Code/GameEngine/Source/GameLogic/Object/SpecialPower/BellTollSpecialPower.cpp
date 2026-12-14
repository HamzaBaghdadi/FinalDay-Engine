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
// FILE: BellTollSpecialPower.cpp /////////////////////////////////////////////////////////////////
// Final Day: the Ashen Cult's Toll (see BellTollSpecialPower.h).
///////////////////////////////////////////////////////////////////////////////////////////////////

#include "PreRTS.h"	// This must go first in EVERY cpp file in the GameEngine

#include "Common/NameKeyGenerator.h"
#include "Common/Player.h"
#include "Common/Xfer.h"
#include "GameLogic/Object.h"
#include "GameLogic/Module/BellNetworkUpdate.h"
#include "GameLogic/Module/BellTollSpecialPower.h"

//-------------------------------------------------------------------------------------------------
BellTollSpecialPower::BellTollSpecialPower( Thing *thing, const ModuleData *moduleData ) : SpecialPowerModule( thing, moduleData )
{
}

//-------------------------------------------------------------------------------------------------
BellTollSpecialPower::~BellTollSpecialPower()
{
}

//-------------------------------------------------------------------------------------------------
static void tollBell( Object *obj, void *userData )
{
	static const NameKeyType key = NAMEKEY( "BellNetworkUpdate" );
	if( obj == nullptr || obj->isEffectivelyDead() )
		return;
	BellNetworkUpdate *bell = (BellNetworkUpdate *)obj->findUpdateModule( key );
	if( bell )
		bell->toll();
}

//-------------------------------------------------------------------------------------------------
void BellTollSpecialPower::doSpecialPower( UnsignedInt commandOptions )
{
	if( !canDoSpecialPower() )
		return;

	// Starts the recharge timer.
	SpecialPowerModule::doSpecialPower( commandOptions );

	Player *player = getObject()->getControllingPlayer();
	if( player )
		player->iterateObjects( tollBell, nullptr );
}

// ------------------------------------------------------------------------------------------------
void BellTollSpecialPower::crc( Xfer *xfer )
{
	SpecialPowerModule::crc( xfer );
}

// ------------------------------------------------------------------------------------------------
/** Xfer method
	* Version Info:
	* 1: Initial version */
// ------------------------------------------------------------------------------------------------
void BellTollSpecialPower::xfer( Xfer *xfer )
{
	XferVersion currentVersion = 1;
	XferVersion version = currentVersion;
	xfer->xferVersion( &version, currentVersion );
	SpecialPowerModule::xfer( xfer );
}

// ------------------------------------------------------------------------------------------------
void BellTollSpecialPower::loadPostProcess()
{
	SpecialPowerModule::loadPostProcess();
}
