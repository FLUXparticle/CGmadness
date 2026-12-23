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

#include "ScreenMain.hpp"

#include "screen/choose/ScreenChooseGame.hpp"
#include "screen/choose/ScreenChooseInfo.hpp"
#include "screen/game/ScreenGameHelp.hpp"

#include "process/Choose.hpp"
#include "process/Editor.hpp"
#include "sandbox/Sandbox.hpp"

#include "utils/Callback.hpp"

#include "hw/keyboard.hpp"
#include "process/Main.hpp"

#include GLUT_H

#include <cstdlib>

ScreenMain::ScreenMain()
{
	gScreenChooseInfo = new ScreenChooseInfo(METHOD_CALLBACK(ScreenMain, clickButtonChooseEditor));

	float y = 6.0f;
	bRaceTheClock = Button(y, METHOD_CALLBACK(ScreenMain, clickButtonRaceTheClock), "Race the Clock", KEY_ENTER);
	addItem(&bRaceTheClock); y -= 1.25f;

	bSandbox = Button(y, METHOD_CALLBACK(ScreenMain, clickButtonSandbox), "Network Game", 's');
	addItem(&bSandbox); y -= 1.25f;

	bCGMEditor = Button(y, METHOD_CALLBACK(ScreenMain, clickButtonCGMEditor), "Editor", 'e');
	addItem(&bCGMEditor); y -= 1.25f;

	bHelp = Button(y, METHOD_CALLBACK(ScreenMain, clickButtonHelp), "Help", 'h');
	addItem(&bHelp); y -= 1.25f;

	bQuit = Button(y, METHOD_CALLBACK(ScreenMain, clickButtonQuit), "Quit", 'q');
	addItem(&bQuit); y -= 1.25f;
}

ScreenMain::~ScreenMain()
{
  // empty
}

void ScreenMain::clickButtonRaceTheClock()
{
	mChoose = new Choose(gScreenChooseGame);
	Main::setState(mChoose, true);
}

void ScreenMain::clickButtonSandbox()
{
	Main::setState(mSandbox, true);
}

void ScreenMain::clickButtonCGMEditor()
{
	mChoose = new Choose(gScreenChooseInfo);
	Main::setState(mChoose, true);
}

void ScreenMain::clickButtonHelp()
{
	Main::setState(gScreenGameHelp, false);
}

void ScreenMain::clickButtonQuit()
{
#if FREEGLUT
	glutLeaveMainLoop();
#else
	exit(0);
#endif
}

void ScreenMain::clickButtonChooseEditor()
{
	Main::setState(mEditor, true);
}
