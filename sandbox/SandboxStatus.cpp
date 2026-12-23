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

#include "SandboxStatus.hpp"

#include "macros.hpp"

#define TICKS_PER_SECOND 30

SandboxStatus::SandboxStatus()
{
  reset(0);
}

SandboxStatus::~SandboxStatus()
{
  // empty
}

void SandboxStatus::setName(PlayerId id, bool me, const std::string& name)
{
	mPlayerMap[id].name = name;

	if (!me)
	{
		NetworkBallInfo& info = mOtherBalls[id];
		info.mBall.name() = name;
		info.mBall.reset();
		info.mTime = 0;
		info.mLastTime = -1;
	}
}

void SandboxStatus::setColor(PlayerId id, bool me, const Color3& color)
{
	mPlayerMap[id].color = color;

	if (!me)
	{
		NetworkBall& ball = mOtherBalls[id].mBall;
		ball.color() = color;
	}
}

void SandboxStatus::changeStatusState(PlayerId id, float time, int newState)
{
	if (mPlayerMap.find(id) == mPlayerMap.end())
		return;
	mPlayerMap[id].time = time;
	mPlayerMap[id].state = (PlayerInfo::PlayerState) newState;
}

void SandboxStatus::attemptNewTry(PlayerId id, uint32_t session, float time)
{
	BallMap::iterator iter = mOtherBalls.find(id);
	if (session == mSession && iter != mOtherBalls.end() && time >= iter->second.mLastTime)
	{
		iter->second.mBall.reset();
		iter->second.mLastTime = time;
		iter->second.mTime = time;
		incTrys(id, time);
	}
}

void SandboxStatus::updatePosition(PlayerId id, uint32_t session, float time,
    const Vector3& pos, const Vector3& vel)
{
	BallMap::iterator iter = mOtherBalls.find(id);
	if (session != mSession || iter == mOtherBalls.end())
		return;

	NetworkBallInfo& info = iter->second;
	if (time >= info.mLastTime)
	{
		info.mLastTime = time;
		info.mTime = time;
		info.mBall.setPosition(pos, vel);
	}
}

void SandboxStatus::causeExplosion(PlayerId id)
{
	BallMap::iterator iter = mOtherBalls.find(id);
	if (iter != mOtherBalls.end() && iter->second.mLastTime >= 0)
	{
		NetworkBall& ball = iter->second.mBall;
		if (!ball.isInPieces())
			ball.explodeBall();
	}
}

void SandboxStatus::erase(PlayerId id)
{
	mPlayerMap.erase(id);
	mOtherBalls.erase(id);
}

void SandboxStatus::clear()
{
	mPlayerMap.clear();
	mOtherBalls.clear();
	reset(0);
}

void SandboxStatus::reset(uint32_t session)
{
	mSession = session;
	mCurTime = 0.0f;
	mCurTicks = 0;
	mLastTime = mCurTime;
	FOREACH(mOtherBalls, iter)
	{
		iter->second.mBall.reset();
		iter->second.mLastTime = -1;
		iter->second.mTime = 0;
	}

	FOREACH(mPlayerMap, iter)
	{
		PlayerInfo& player = iter->second;
		player.trys = 0;
		player.time = player.firstStartTime = player.lastStartTime = 0;
		player.state = PlayerInfo::STATE_LOBBY;
	}
}

uint32_t SandboxStatus::nextSession()
{
	return mSession + 1;
}

void SandboxStatus::incTrys(PlayerId id, float time)
{
	PlayerInfo& info = mPlayerMap[id];

	if (info.trys == 0)
	{
		info.firstStartTime = time;
	}
	info.time = info.lastStartTime = time;

	info.trys++;
}

void SandboxStatus::update(float interval)
{
	mCurTime += interval;

	FOREACH(mPlayerMap, iter)
	{
		PlayerId id = iter->first;
		PlayerInfo& info = iter->second;

		if (info.state == PlayerInfo::STATE_PLAYING)
		{
			BallMap::iterator iBall = mOtherBalls.find(id);
			if (iBall != mOtherBalls.end())
			{
				NetworkBallInfo& ballinfo = iBall->second;
				NetworkBall& ball = ballinfo.mBall;
				// Predict between packets, but never replay an unbounded
				// backlog of physics steps after a pause.
				if (ballinfo.mLastTime >= 0 && !ball.hasHitGoal() &&
				    (ball.isInPieces() || (info.trys && ballinfo.mTime < ballinfo.mLastTime + 0.1f)))
				{
					ball.update(interval);
					ballinfo.mTime += interval;
				}

				info.time = ballinfo.mTime;
			}
			else
			{
				info.time = mCurTime;
			}
		}
	}

	if ((mCurTime - mLastTime) * TICKS_PER_SECOND >= 1.0f)
	{
		// Keep the remainder of the 16 ms simulation step.
		mCurTicks++;
		mLastTime += 1.0f / TICKS_PER_SECOND;
	}
}
