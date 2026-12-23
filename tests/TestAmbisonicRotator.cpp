#undef NDEBUG
#include <algorithm>
#include <cassert>
#include <cmath>
#include <vector>

#include <AmbisonicRotator.h>
#include <BFormat.h>

namespace {

constexpr float kPiHalf = 1.5707963267948966f;

void fillFrontSource(spaudio::BFormat& buf, unsigned nSamples)
{
	buf.Reset();
	std::vector<float> w(nSamples, 1.f);
	std::vector<float> x(nSamples, 1.f);
	std::vector<float> zeros(nSamples, 0.f);
	buf.InsertStream(w.data(), 0, nSamples);
	buf.InsertStream(zeros.data(), 1, nSamples);
	buf.InsertStream(zeros.data(), 2, nSamples);
	buf.InsertStream(x.data(), 3, nSamples);
}

void measureMaxSteps(spaudio::BFormat& buf, unsigned nSamples, float& prevX, float& prevY, float& maxStepX, float& maxStepY)
{
	std::vector<float> yOut(nSamples, 0.f);
	std::vector<float> xOut(nSamples, 0.f);
	buf.ExtractStream(yOut.data(), 1, nSamples);
	buf.ExtractStream(xOut.data(), 3, nSamples);
	for (unsigned i = 0; i < nSamples; ++i)
	{
		maxStepX = std::max(maxStepX, std::abs(xOut[i] - prevX));
		maxStepY = std::max(maxStepY, std::abs(yOut[i] - prevY));
		prevX = xOut[i];
		prevY = yOut[i];
	}
}

void testYawNinetyFadeIsSmooth()
{
	spaudio::AmbisonicRotator rotator;
	assert(rotator.Configure(1, true, 128, 48000, 20.f));
	rotator.SetOrientation({ kPiHalf, 0.f, 0.f });

	spaudio::BFormat buf;
	assert(buf.Configure(1, true, 128));

	float prevX = 1.f;
	float prevY = 0.f;
	float maxStepX = 0.f;
	float maxStepY = 0.f;

	for (int block = 0; block < 10; ++block)
	{
		fillFrontSource(buf, 128);
		rotator.Process(&buf, 128);
		measureMaxSteps(buf, 128, prevX, prevY, maxStepX, maxStepY);
	}

	assert(maxStepX < 0.005f);
	assert(maxStepY < 0.005f);
	assert(std::abs(prevX - 0.f) < 1e-5f);
	assert(std::abs(prevY - (-1.f)) < 1e-5f);
}

void testMidFadeRetargetIsSmooth()
{
	spaudio::AmbisonicRotator rotator;
	assert(rotator.Configure(1, true, 128, 48000, 20.f));
	rotator.SetOrientation({ kPiHalf, 0.f, 0.f });

	spaudio::BFormat buf;
	assert(buf.Configure(1, true, 128));

	float prevX = 1.f;
	float prevY = 0.f;
	float maxStepX = 0.f;
	float maxStepY = 0.f;

	for (int block = 0; block < 12; ++block)
	{
		if (block == 4)
			rotator.SetOrientation({ 0.f, 0.f, 0.f });

		fillFrontSource(buf, 128);
		rotator.Process(&buf, 128);
		measureMaxSteps(buf, 128, prevX, prevY, maxStepX, maxStepY);
	}

	assert(maxStepX < 0.005f);
	assert(maxStepY < 0.005f);
	assert(std::abs(prevX - 1.f) < 1e-5f);
	assert(std::abs(prevY - 0.f) < 1e-5f);
}

void testHeadTrackingContinuousUpdates()
{
	spaudio::AmbisonicRotator rotator;
	assert(rotator.Configure(1, true, 512, 48000, 20.f));

	spaudio::BFormat buf;
	assert(buf.Configure(1, true, 512));

	float prevX = 1.f;
	float prevY = 0.f;
	float maxStepX = 0.f;
	float maxStepY = 0.f;

	for (int step = 0; step < 20; ++step)
	{
		if (step % 2 == 0)
			rotator.SetOrientation({ 0.07f * static_cast<float>(step / 2 + 1), 0.f, 0.f });

		fillFrontSource(buf, 512);
		rotator.Process(&buf, 512);
		measureMaxSteps(buf, 512, prevX, prevY, maxStepX, maxStepY);
	}

	assert(maxStepX < 0.001f);
	assert(maxStepY < 0.001f);
}

} // namespace

int main()
{
	testYawNinetyFadeIsSmooth();
	testMidFadeRetargetIsSmooth();
	testHeadTrackingContinuousUpdates();
	return 0;
}
