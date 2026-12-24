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

#include "graphics/callback.hpp"

#include "text/text.hpp"
#include "graphics/camera.hpp"

#include "hw/keyboard.hpp"
#include "idle.hpp"

#include GLUT_H

#include <stdio.h>
#include <math.h>

#define FOV 60.0f

Viewport sgWindowViewport;

static RenderTarget gTargetWindow;

static Process* gProcess;

/*** Scene ***/

static bool closing = false;

/*** Display ***/

static float gFPS = 0.0f;

static Matrix gProjectionText;

static bool gFreeze = false;

static void framerate()
{
	static int timebase = 0;
	static int frameCount = 0;

	frameCount++;

	int time = glutGet(GLUT_ELAPSED_TIME);

	if (time - timebase > 1000)
	{
		gFPS = frameCount * 1000.0 / (time - timebase);

		timebase = time;
		frameCount = 0;
	}
}

static void drawBitmapText(const char *str)
{
	for (; *str; str++)
	{
		glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *str);
	}
}

void setDefaultValues()
{
	glClearColor(0.0f, 0.0f, 0.0f, 1.0f);

	glEnable(GL_DEPTH_TEST);

	glEnable(GL_NORMALIZE);

	glEnable(GL_CULL_FACE);
	glCullFace(GL_BACK);

	{
		float ambient[4] = { 0.2f, 0.2f, 0.2f, 1.0f };
		glLightfv(GL_LIGHT0, GL_AMBIENT, ambient);
		glEnable(GL_LIGHT0);
	}

	glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
	glEnable(GL_COLOR_MATERIAL);
}

extern "C" void cgm_draw_frame()
{
	if (gTargetWindow.width <= 0 || gTargetWindow.height <= 0)
		return;
	Viewport *v = gTargetWindow.viewport;
	float aspect = (float) gTargetWindow.height / gTargetWindow.width;
	gProcess->preDisplay();

	glViewport(0, 0, gTargetWindow.width, gTargetWindow.height);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	{
		glMatrixMode(GL_PROJECTION);
		glLoadMatrixf(&v->projection[0][0]);
		glScalef(aspect, 1.0f, 1.0f);

		glMatrixMode(GL_MODELVIEW);
		glLoadIdentity();
		setCamera();

		gProcess->draw();
	}

	/* draw framerate */
	glMatrixMode(GL_PROJECTION);
	glLoadMatrixf(&gProjectionText[0][0]);

	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();

	glDisable(GL_DEPTH_TEST);

	glMatrixMode(GL_PROJECTION);
	glPushMatrix();
	{
		glScalef(aspect, 1.0f, 1.0f);

		glMatrixMode(GL_MODELVIEW);
		{
			gProcess->drawHUD(1.0f / aspect, 1.0f);
		}
		glMatrixMode(GL_PROJECTION);
	}
	glPopMatrix();

	{
		char text[20];
		sprintf(text, "FPS: %4.1f", gFPS);
		glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
		glRasterPos2f(0.0f, 0.0f);
		drawBitmapText(text);
	}

	glEnable(GL_DEPTH_TEST);

	if (!gFreeze)
	{
		glutSwapBuffers();
	}
	framerate();
}

void reshape(int w, int h)
{
	gTargetWindow.width = w;
	gTargetWindow.height = h;
}

// GLUT requires a display callback. Rust draws after processing events.
static void noop() {}

void requestClose()
{
	closing = true;
}

void startCallback(Process* process)
{
	gProcess = process;
	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();
	glOrtho(0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 1.0f);
	glGetFloatv(GL_PROJECTION_MATRIX, &gProjectionText[0][0]);

	initProjectMat(sgWindowViewport.projection, FOV);

	/* RenderTarget for main window */
	gTargetWindow.framebuffer = 0;
	gTargetWindow.viewport = &sgWindowViewport;

	glutReshapeFunc(reshape);
	glutDisplayFunc(noop);

	reshape(glutGet(GLUT_WINDOW_WIDTH), glutGet(GLUT_WINDOW_HEIGHT));
#ifdef DARWIN
	// Apple GLUT otherwise waits for input in glutCheckLoop().
	glutIdleFunc(noop);
	glutWMCloseFunc(requestClose);
#else
	glutSetOption(GLUT_ACTION_ON_WINDOW_CLOSE, GLUT_ACTION_CONTINUE_EXECUTION);
	glutCloseFunc(requestClose);
#endif
}

extern "C" bool cgm_poll_events()
{
	if (closing)
		return false;
#ifdef DARWIN
	glutCheckLoop();
#else
	glutMainLoopEvent();
#endif
	return !closing;
}

extern "C" bool cgm_idle()
{
	if (sgIdleWorking)
		doIdle();
	return sgIdleWorking;
}

extern "C" void cgm_update(float dt)
{
	gProcess->update(dt);
}

static int intervalMillis = 16;

void setUpdateFrequency(int callsPerSecond)
{
	intervalMillis = callsPerSecond > 0 ? 1000 / callsPerSecond : 16;
}

extern "C" int cgm_interval_ms()
{
	return intervalMillis;
}

extern "C" void cgm_check_freeze()
{
	if (wasFunctionPressed(12))
		gFreeze = !gFreeze;
}

/*** Picking ***/

void centerMouse(int *x, int *y)
{
	*x = gTargetWindow.width / 2;
	*y = gTargetWindow.height / 2;
	glutWarpPointer(*x, *y);
}
