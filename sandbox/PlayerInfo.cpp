/*
 * CG Madness - a Marble Madness clone
 * Copyright (C) 2007  Sven Reinck <sreinck@gmail.com>
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301, USA.
 */

#include "PlayerInfo.hpp"

const char* sgPlayerStateString[PlayerInfo::CNT_PLAYER_STATES] =
{
		"Lobby",
		"Playing",
		"Finished",
		"Aborted"
};

const char* sgConnectionStateString[CNT_CONNECTION_STATES] =
{
		"connecting ...",
		"connected",
		"connection refused",
		"disconnected"
};

const char* sgConnectionRefusedString[] =
{
		"version mismatch",
    "server full",
    "server closed",
    "password mismatch",
    "name not unique"
};

PlayerInfo::PlayerInfo() :
	state(STATE_LOBBY), time(0), trys(0), firstStartTime(0), lastStartTime(0)
{
  // empty
}
