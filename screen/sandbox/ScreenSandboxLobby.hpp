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

#ifndef ScreenSandboxLobby_hpp
#define ScreenSandboxLobby_hpp

#include "screen/Screen.hpp"

#include "PlayerList.hpp"

#include "sandbox/SandboxGame.hpp"

#include "gui/ConditionalButton.hpp"

#include "gui/Label.hpp"

#include "Color.hpp"

class ScreenSandboxLobby : public Screen
{
public:
  ScreenSandboxLobby(SandboxGame* parent);
  virtual ~ScreenSandboxLobby();

private:
	SandboxGame* mParent;

	ConditionalButton bStart;
	ConditionalButton bChange;
	Button bDisconnect;

	PlayerList mPlayerList;
	Label mLevel;
	std::string mText;
	void customUpdate(float interval);

	void clickButtonStart();
	void clickButtonChange();
	void clickButtonDisconnect();

};

#endif
