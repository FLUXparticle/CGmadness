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

#include "NetworkBall.hpp"

#include "text/text.hpp"

#include "ColorStack.hpp"

#include "graphics/camera.hpp"

void NetworkBall::setPosition(const Vector3& pos, const Vector3& vel)
{
	mPos = pos;
	mVelocity = vel;
	mIsBallInPieces = false;
	mHasBallHitGoal = false;
}

void NetworkBall::update(float interval)
{
	// Only the owner can reset this ball with Enter.
	advance(interval, false);
}

void NetworkBall::drawName() const
{
	float distance = (mPos - sgCamera).len();
	if (distance >= 12.0f || mIsBallInPieces)
		return;

	const Vector3 x = rotateVector(Vector3(1, 0, 0));
	const Vector3 y = rotateVector(Vector3(0, 1, 0));
	const Vector3 z = rotateVector(Vector3(0, 0, 1));
	const GLfloat m[] = {
		x.x, x.y, x.z, 0, y.x, y.y, y.z, 0, z.x, z.y, z.z, 0,
		mPos.x, mPos.y, mPos.z, 1
	};

	float alpha = 1.0f;
	if (distance > 10.0f)
	{
		float t = (distance - 10.0f) / 2.0f;
		alpha = 2 * t * t * t - 3 * t * t + 1;
	}

	glPushMatrix();
	glMultMatrixf(m);
	glScalef(mRadius, mRadius, mRadius);
	glTranslatef(-widthStrokeText(mName.c_str()) / 2.0f, 1.5f, 0.0f);
	glEnable(GL_BLEND);
	ColorStack::colorStack.setColor(Color4(mColor, alpha));
	drawStrokeThinText(mName.c_str());
	glDisable(GL_BLEND);
	glPopMatrix();
}

void NetworkBall::activateBallShader() const
{
	Ball::activateBallShader();
	ColorStack::colorStack.pushColor(mColor);
	ColorStack::colorStack.setColor(Color4::white);
}

void NetworkBall::deactivateBallShader() const
{
	ColorStack::colorStack.popColor();
	Ball::deactivateBallShader();
}
