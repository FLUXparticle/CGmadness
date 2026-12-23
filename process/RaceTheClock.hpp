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

#ifndef RaceTheClock_hpp
#define RaceTheClock_hpp

#include "Game.hpp"

#include "utils/SmartPointer.hpp"

class RaceTheClock : public Game
{
public:
  RaceTheClock();
  virtual ~RaceTheClock();
  
  void resetGame();
  
  void update(float interval);
  void drawHUD(float width, float height);

  void resetGameTime();
  
private:
	float gGameTime;
	
	SmartPointer<class ScreenGameMain1> gScreenMain1;
	SmartPointer<class ScreenGameEnd> gScreenEnd;

	void stopWatch();
	void finishedGame();
	
};

#endif
