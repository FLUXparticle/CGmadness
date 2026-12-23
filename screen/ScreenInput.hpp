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

#ifndef ScreenInput_hpp
#define ScreenInput_hpp

#include "Screen.hpp"

#include "gui/Label.hpp"
#include "gui/Input.hpp"
#include "gui/Button.hpp"

class ScreenInput : public Screen
{
public:
  ScreenInput(const char* strLabel, const char* strOK, const char* strCancel);
  virtual ~ScreenInput();

protected:
	Input mInput;

private:
	Label lLabel;

	Button bOK;
	Button bCancel;

	void clickButtonOK();
	void clickButtonCancel();

	virtual void closedOK();
	virtual void closedCancel();

};

#endif
