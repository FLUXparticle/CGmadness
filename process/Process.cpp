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

#include "Process.hpp"

#include <stdio.h>

Process::Process()
{
  // empty
}

Process::~Process()
{
  // empty
}

void Process::start(Process* previous, bool push)
{
  // empty
}

void Process::stop()
{
  // empty
}

void Process::suspend()
{
  // empty
}

void Process::resume()
{
  // empty
}

void Process::preDisplay()
{
  // empty
}

void Process::drawHUD(float width, float height)
{
  // empty
}

extern "C" void cgm_process_update(Process* p, float dt)
{
	p->update(dt);
}

extern "C" void cgm_process_pre_display(Process* p)
{
	p->preDisplay();
}

extern "C" void cgm_process_draw(const Process* p)
{
	p->draw();
}

extern "C" void cgm_process_draw_hud(Process* p, float width, float height)
{
	p->drawHUD(width, height);
}

extern "C" void cgm_process_start(Process* p, Process* previous, bool push)
{
	p->start(previous, push);
}

extern "C" void cgm_process_stop(Process* p)
{
	p->stop();
}

extern "C" void cgm_process_suspend(Process* p)
{
	p->suspend();
}

extern "C" void cgm_process_resume(Process* p)
{
	p->resume();
}
