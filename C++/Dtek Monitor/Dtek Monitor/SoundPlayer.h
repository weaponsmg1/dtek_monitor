#pragma once

#include "string"
#include "vector"

class ChimeNote
{
public:
	double startSec;
	double freq;
	double decayRate;
	double amp;

	ChimeNote(double s, double f, double d, double a)
	{
		startSec = s;
		freq = f;
		decayRate = d;
		amp = a;
	}
};

class SoundPlayer
{
private:
	std::vector<unsigned char> outageChimeWav;
	std::vector<unsigned char> restoreChimeWav;

	void buildWarmChimeWav(const std::vector<ChimeNote>& notes, double totalDurationSec, std::vector<unsigned char>& outWav);

public:
	SoundPlayer();
	void playAlert(bool isRestore, const std::string& customFilePathUtf8);
	static std::string openSoundFileDialog(void* ownerHwnd, const std::string& lang);
};
