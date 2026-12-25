/* (c) Magnus Auvinen. See licence.txt in the root of the distribution for more information. */
/* If you are missing that file, acquire a complete release at teeworlds.com.                */
#ifndef GAME_CLIENT_FAST_INPUT_H
#define GAME_CLIENT_FAST_INPUT_H

#include <base/vmath.h>
#include <game/gamecore.h>

#include <array>
#include <cmath>

namespace FastInput
{
// One DDNet tick is 200 tenths of a millisecond.
constexpr int UNITS_PER_TICK = 10000 / SERVER_TICK_SPEED;
constexpr int MAX_TICKS = 5;

constexpr int LegacyOffset(int Mode, int Milliseconds, int Hundredths)
{
	return Mode == 1 ? Hundredths * UNITS_PER_TICK / 100 : Milliseconds * 10;
}

inline int ExtraTicks(float Offset)
{
	return Offset > 0.0f ? (int)std::ceil(Offset) : 0;
}

inline void ApplyOffset(float Offset, int &Tick, float &Intra)
{
	if(Offset <= 0.0f)
		return;
	const int WholeTicks = (int)Offset;
	const float CombinedIntra = Intra + (Offset - WholeTicks);
	const int Carry = (int)CombinedIntra;
	Tick += WholeTicks + Carry;
	Intra = CombinedIntra - Carry;
}

inline bool IsLocalClient(int ClientId, int LocalId, int DummyId)
{
	return ClientId >= 0 && (ClientId == LocalId || ClientId == DummyId);
}

struct CFrame
{
	int m_Tick = -1;
	vec2 m_Pos{};
	vec2 m_HookPos{};
	int m_HookState = 0;
	int m_HookedPlayer = -1;

	static CFrame FromCore(int Tick, const CCharacterCore &Core)
	{
		return {Tick, Core.m_Pos, Core.m_HookPos, Core.m_HookState, Core.HookedPlayer()};
	}
};

struct CHistory
{
	std::array<CFrame, 200> m_aRegular;
	std::array<CFrame, MAX_TICKS> m_aFuture;

	void Add(int Tick, const CCharacterCore &Core)
	{
		m_aRegular[Tick % m_aRegular.size()] = CFrame::FromCore(Tick, Core);
	}

	// A correction can rebuild the very same tick. The caller invalidates
	// the entire future on each regular prediction and refills every slot.
	bool Sample(int Tick, float Intra, int Minimum, int Base, int FutureTicks, CFrame &Result) const
	{
		if(Tick <= 0 || Tick - 1 < Minimum || Tick > Base + FutureTicks || Tick > Base + MAX_TICKS)
			return false;
		const auto Frame = [&](int T) -> const CFrame & {
			return T > Base ? m_aFuture[T - Base - 1] : m_aRegular[T % m_aRegular.size()];
		};
		const CFrame &Prev = Frame(Tick - 1);
		const CFrame &Cur = Frame(Tick);
		if(Prev.m_Tick != Tick - 1 || Cur.m_Tick != Tick)
			return false;
		Result = Cur;
		Result.m_Pos = mix(Prev.m_Pos, Cur.m_Pos, Intra);
		Result.m_HookPos = mix(Prev.m_HookState > 0 ? Prev.m_HookPos : Prev.m_Pos, Cur.m_HookPos, Intra);
		return true;
	}
};

// Returns whether SnapInput also needs to correct the stored mouse position.
inline bool SetTarget(CNetObj_PlayerInput &Input, vec2 MousePos, vec2 ActionPos, bool SubTickAiming)
{
	const vec2 Target = SubTickAiming && ActionPos != vec2(0, 0) ? ActionPos : MousePos;
	Input.m_TargetX = (int)Target.x;
	Input.m_TargetY = (int)Target.y;
	if(Input.m_TargetX || Input.m_TargetY)
		return false;
	Input.m_TargetX = 1;
	return true;
}

inline bool HasChanged(const CNetObj_PlayerInput &Previous, const CNetObj_PlayerInput &Input, const CNetObj_PlayerInput &LastSent)
{
	const bool AimChanged = Previous.m_TargetX != Input.m_TargetX || Previous.m_TargetY != Input.m_TargetY;
	const bool AimAffectsPhysics = Input.m_Hook || (Input.m_Fire & 1) || CountInput(LastSent.m_Fire, Input.m_Fire).m_Presses > 0;
	return Previous.m_Direction != Input.m_Direction || Previous.m_Hook != Input.m_Hook ||
	       Previous.m_Fire != Input.m_Fire || Previous.m_Jump != Input.m_Jump ||
	       Previous.m_NextWeapon != Input.m_NextWeapon || Previous.m_PrevWeapon != Input.m_PrevWeapon ||
	       Previous.m_WantedWeapon != Input.m_WantedWeapon || Previous.m_PlayerFlags != Input.m_PlayerFlags ||
	       (AimChanged && AimAffectsPhysics);
}
} // namespace FastInput

#endif
