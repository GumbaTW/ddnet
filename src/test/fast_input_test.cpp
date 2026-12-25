#include <game/client/fast_input.h>

#include <gtest/gtest.h>

#include <algorithm>

TEST(FastInput, LegacySettingsPreserveLead)
{
	EXPECT_EQ(FastInput::LegacyOffset(0, 100, 130), 1000);
	EXPECT_EQ(FastInput::LegacyOffset(1, 50, 0), 0);
	EXPECT_EQ(FastInput::LegacyOffset(1, 10, 137), 274);
	const float Offset = FastInput::LegacyOffset(1, 10, 130) / (float)FastInput::UNITS_PER_TICK;
	EXPECT_EQ(FastInput::ExtraTicks(Offset), 2);
	int LargestTick = 0;
	for(int Phase = 0; Phase < 1000; ++Phase)
	{
		int Tick = 1000;
		float Intra = Phase / 1000.0f;
		const float Expected = Intra + Offset;
		FastInput::ApplyOffset(Offset, Tick, Intra);
		EXPECT_GE(Intra, 0.0f);
		EXPECT_LT(Intra, 1.0f);
		EXPECT_NEAR(Tick - 1000 + Intra, Expected, 0.000001f);
		LargestTick = std::max(LargestTick, Tick - 1000);
	}
	EXPECT_EQ(LargestTick, FastInput::ExtraTicks(Offset));
}

TEST(FastInput, EverySliderValueFitsThePredictionHorizon)
{
	for(int Amount = 0; Amount <= 1000; ++Amount)
	{
		const float Offset = Amount / (float)FastInput::UNITS_PER_TICK;
		const int ExtraTicks = FastInput::ExtraTicks(Offset);
		EXPECT_EQ(ExtraTicks, (Amount + 199) / 200);
		EXPECT_LE(ExtraTicks, FastInput::MAX_TICKS);
		for(float Phase : {0.0f, 0.25f, 0.7f, std::nextafter(1.0f, 0.0f)})
		{
			int Tick = 1000;
			float Intra = Phase;
			FastInput::ApplyOffset(Offset, Tick, Intra);
			EXPECT_LE(Tick, 1000 + ExtraTicks);
			EXPECT_GE(Intra, 0.0f);
			EXPECT_LT(Intra, 1.0f);
			EXPECT_NEAR(Tick - 1000 + Intra, Phase + Offset, 0.000001f);
		}
	}
}

TEST(FastInput, HookAimRefreshesBeforeSendWithoutSubTickAiming)
{
	CNetObj_PlayerInput Sent{}, Input{};
	Input.m_Hook = 1;
	FastInput::SetTarget(Input, vec2(100, 0), vec2(0, 0), false);
	auto Turned = Input;
	FastInput::SetTarget(Turned, vec2(0, 100), vec2(100, 0), false);
	EXPECT_EQ(Turned.m_TargetX, 0);
	EXPECT_EQ(Turned.m_TargetY, 100);
	EXPECT_TRUE(FastInput::HasChanged(Input, Turned, Sent));
	EXPECT_FALSE(FastInput::HasChanged(Turned, Turned, Sent));
}

TEST(FastInput, SubTickHookUsesTheAimThatWillBeSent)
{
	CNetObj_PlayerInput Sent{}, Input{};
	Input.m_Hook = 1;
	const vec2 Action(100, 0);
	FastInput::SetTarget(Input, Action, Action, true);
	auto Turned = Input;
	FastInput::SetTarget(Turned, vec2(0, 100), Action, true);
	EXPECT_EQ(Turned.m_TargetX, 100);
	EXPECT_EQ(Turned.m_TargetY, 0);
	EXPECT_FALSE(FastInput::HasChanged(Input, Turned, Sent));
	// Without a press-time sample, SnapInput uses the current mouse position.
	FastInput::SetTarget(Turned, vec2(0, 100), vec2(0, 0), true);
	EXPECT_EQ(Turned.m_TargetY, 100);
}

TEST(FastInput, HeldFireAimUpdatesAfterThePressWasSent)
{
	CNetObj_PlayerInput Sent{};
	Sent.m_Fire = 1;
	Sent.m_TargetX = 100;
	auto Turned = Sent;
	FastInput::SetTarget(Turned, vec2(0, 100), vec2(0, 0), true);
	EXPECT_EQ(Turned.m_TargetY, 100);
	EXPECT_TRUE(FastInput::HasChanged(Sent, Turned, Sent));
}

TEST(FastInput, UnsentFireTapKeepsSubTickAimAcrossCounterWrap)
{
	CNetObj_PlayerInput Sent{}, Locked{};
	Sent.m_Fire = INPUT_STATE_MASK - 1;
	// Press and release before the next network tick: two counter increments.
	Locked.m_Fire = 0;
	FastInput::SetTarget(Locked, vec2(0, 100), vec2(100, 0), true);
	EXPECT_EQ(Locked.m_TargetX, 100);
	EXPECT_EQ(Locked.m_TargetY, 0);
	auto Turned = Locked;
	FastInput::SetTarget(Turned, vec2(0, 100), vec2(100, 0), false);
	EXPECT_EQ(Turned.m_TargetY, 100);
	EXPECT_TRUE(FastInput::HasChanged(Locked, Turned, Sent));
}

TEST(FastInput, WeaponAndDirectionChangesInvalidatePreview)
{
	CNetObj_PlayerInput Sent{}, Input{};
	Input.m_NextWeapon++;
	EXPECT_TRUE(FastInput::HasChanged(Sent, Input, Sent));
	Input = Sent;
	Input.m_WantedWeapon = 1;
	EXPECT_TRUE(FastInput::HasChanged(Sent, Input, Sent));
	Input = Sent;
	Input.m_Direction = -1;
	EXPECT_TRUE(FastInput::HasChanged(Sent, Input, Sent));
}

TEST(FastInput, IdleMouseMovementDoesNotRequireReprediction)
{
	CNetObj_PlayerInput Previous{}, Input{}, Sent{};
	Previous.m_TargetX = 100;
	Input.m_TargetY = 100;
	EXPECT_FALSE(FastInput::HasChanged(Previous, Input, Sent));
	Input.m_Jump = 1;
	EXPECT_TRUE(FastInput::HasChanged(Previous, Input, Sent));
}

TEST(FastInput, ZeroAimMatchesActiveInputNormalization)
{
	CNetObj_PlayerInput Prepared{};
	EXPECT_TRUE(FastInput::SetTarget(Prepared, vec2(0, 0), vec2(0, 0), false));
	EXPECT_EQ(Prepared.m_TargetX, 1);
	EXPECT_EQ(Prepared.m_TargetY, 0);
}

TEST(FastInput, LocalDummyUsesTheLocalHorizonWithOthersDisabled)
{
	EXPECT_TRUE(FastInput::IsLocalClient(3, 3, 10));
	EXPECT_TRUE(FastInput::IsLocalClient(10, 3, 10));
	EXPECT_FALSE(FastInput::IsLocalClient(20, 3, 10));
	EXPECT_FALSE(FastInput::IsLocalClient(-1, -1, -1));
}

TEST(FastInput, FutureStartsAtRegularEndpointAndHookLaunchesFromTee)
{
	FastInput::CHistory History{};
	History.m_aRegular[0] = {1000, vec2(10, 20), vec2(-100, -100)};
	History.m_aFuture[0] = {1001, vec2(14, 24), vec2(50, 20), HOOK_FLYING, -1};
	History.m_aFuture[1] = {1002, vec2(18, 28), vec2(90, 20), HOOK_GRABBED, 7};
	FastInput::CFrame Sample;
	ASSERT_TRUE(History.Sample(1001, 0.25f, 995, 1000, 2, Sample));
	EXPECT_EQ(Sample.m_Pos, vec2(11, 21));
	EXPECT_EQ(Sample.m_HookPos, vec2(20, 20));
	EXPECT_EQ(Sample.m_HookState, HOOK_FLYING);
	ASSERT_TRUE(History.Sample(1002, 0.5f, 995, 1000, 2, Sample));
	EXPECT_EQ(Sample.m_Pos, vec2(16, 26));
	EXPECT_EQ(Sample.m_HookPos, vec2(70, 20));
	EXPECT_EQ(Sample.m_HookedPlayer, 7);
}

TEST(FastInput, RejectsStaleFutureSampleAfterChangingTheAmount)
{
	FastInput::CHistory History{};
	FastInput::CFrame Sample;
	History.m_aFuture[0].m_Tick = 1001;
	History.m_aFuture[1].m_Tick = 802;
	EXPECT_FALSE(History.Sample(1002, 0.5f, 995, 1000, 2, Sample));
	History.m_aFuture[1].m_Tick = 1002;
	EXPECT_TRUE(History.Sample(1002, 0.5f, 995, 1000, 2, Sample));
	EXPECT_FALSE(History.Sample(1002, 0.5f, 995, 1000, 1, Sample));
	EXPECT_FALSE(History.Sample(1001, 0.5f, 995, 1000, 0, Sample));
	History.m_aFuture[0].m_Tick = 801;
	EXPECT_FALSE(History.Sample(1002, 0.5f, 995, 1000, 2, Sample));
}

TEST(FastInput, ValidatesHistoryWrapAndBounds)
{
	FastInput::CHistory History{};
	FastInput::CFrame Sample;
	History.m_aRegular[199].m_Tick = 1199;
	History.m_aRegular[0].m_Tick = 1200;
	EXPECT_TRUE(History.Sample(1200, 0, 1195, 1200, 0, Sample));
	EXPECT_FALSE(History.Sample(1200, 0, 1195, 1199, 0, Sample));
	EXPECT_FALSE(History.Sample(1200, 0, 1200, 1202, 0, Sample));
	EXPECT_FALSE(History.Sample(0, 0, -10, 10, 0, Sample));
	EXPECT_FALSE(History.Sample(-1, 0, -10, 10, 0, Sample));
	History.m_aRegular[0].m_Tick = 1000;
	EXPECT_FALSE(History.Sample(1200, 0, 1195, 1200, 0, Sample));
}
