#include "SoundPlayer.h"
#include "Models.h"
#include "windows.h"
#include "mmsystem.h"
#include "commdlg.h"
#include "cmath"
#include "cstring"

SoundPlayer::SoundPlayer()
{
	// Outage alert: soft warm descending 2-note chime (A4 -> E4)
	std::vector<ChimeNote> outageNotes;
	outageNotes.push_back(ChimeNote(0.00, 440.00, 5.5, 0.26));
	outageNotes.push_back(ChimeNote(0.15, 329.63, 4.2, 0.30));
	buildWarmChimeWav(outageNotes, 0.80, outageChimeWav);

	// Power-ON alert: warm gentle ascending 3-note chord (G4 -> B4 -> D5)
	std::vector<ChimeNote> restoreNotes;
	restoreNotes.push_back(ChimeNote(0.00, 392.00, 5.0, 0.22));
	restoreNotes.push_back(ChimeNote(0.12, 493.88, 4.6, 0.24));
	restoreNotes.push_back(ChimeNote(0.24, 587.33, 3.8, 0.28));
	buildWarmChimeWav(restoreNotes, 0.92, restoreChimeWav);

	// Schedule change alert: soft informative 2-note interval (A4 -> C5)
	std::vector<ChimeNote> changeNotes;
	changeNotes.push_back(ChimeNote(0.00, 440.00, 5.4, 0.22));
	changeNotes.push_back(ChimeNote(0.14, 523.25, 4.4, 0.26));
	buildWarmChimeWav(changeNotes, 0.78, changeChimeWav);
}

void SoundPlayer::buildWarmChimeWav(const std::vector<ChimeNote>& notes, double totalDurationSec, std::vector<unsigned char>& outWav)
{
	const int sampleRate = 44100;
	const double pi = 3.14159265358979323846;
	int totalSamples = (int)(totalDurationSec * sampleRate);
	if (totalSamples <= 0)
	{
		return;
	}

	std::vector<short> pcm((size_t)totalSamples, 0);
	for (int i = 0; i < totalSamples; i++)
	{
		double sec = (double)i / (double)sampleRate;
		double mix = 0.0;

		for (size_t n = 0; n < notes.size(); n++)
		{
			double dt = sec - notes[n].startSec;
			if (dt < 0.0)
			{
				continue;
			}
			double attack = (dt < 0.014) ? (dt / 0.014) : 1.0;
			double env = attack * std::exp(-notes[n].decayRate * dt);
			double f = notes[n].freq;
			double fundamental = std::sin(2.0 * pi * f * dt);
			double harmonic2 = std::sin(2.0 * pi * (f * 2.0) * dt) * std::exp(-12.0 * dt);
			double harmonic3 = std::sin(2.0 * pi * (f * 3.0) * dt) * std::exp(-22.0 * dt);
			double sample = (0.84 * fundamental + 0.13 * harmonic2 + 0.03 * harmonic3) * env * notes[n].amp;
			mix += sample;
		}

		// Smooth tail fade-out on last 50ms to prevent any end click
		double rem = totalDurationSec - sec;
		if (rem < 0.05)
		{
			double fade = rem / 0.05;
			if (fade < 0.0) fade = 0.0;
			mix *= fade;
		}

		double clamped = std::tanh(mix);
		pcm[(size_t)i] = (short)(clamped * 30000.0);
	}

	unsigned int dataSize = (unsigned int)(pcm.size() * sizeof(short));
	unsigned int riffSize = 36 + dataSize;
	outWav.resize(44 + dataSize);
	unsigned char* p = outWav.data();

	std::memcpy(p + 0, "RIFF", 4);
	std::memcpy(p + 4, &riffSize, 4);
	std::memcpy(p + 8, "WAVE", 4);
	std::memcpy(p + 12, "fmt ", 4);
	unsigned int fmtSize = 16;
	unsigned short audioFmt = 1;
	unsigned short channels = 1;
	unsigned int byteRate = sampleRate * 2;
	unsigned short blockAlign = 2;
	unsigned short bitsPerSample = 16;
	std::memcpy(p + 16, &fmtSize, 4);
	std::memcpy(p + 20, &audioFmt, 2);
	std::memcpy(p + 22, &channels, 2);
	std::memcpy(p + 24, &sampleRate, 4);
	std::memcpy(p + 28, &byteRate, 4);
	std::memcpy(p + 32, &blockAlign, 2);
	std::memcpy(p + 34, &bitsPerSample, 2);
	std::memcpy(p + 36, "data", 4);
	std::memcpy(p + 40, &dataSize, 4);
	if (dataSize > 0)
	{
		std::memcpy(p + 44, pcm.data(), dataSize);
	}
}

void SoundPlayer::playAlert(bool isRestore, const std::string& customFilePathUtf8)
{
	playAlertKind(isRestore ? ALERT_RESTORE : ALERT_OUTAGE, customFilePathUtf8);
}

void SoundPlayer::playAlertKind(int alertKind, const std::string& customFilePathUtf8)
{
	if (!customFilePathUtf8.empty())
	{
		std::wstring wPath = ScheduleProcessor::utf8ToWide(customFilePathUtf8);
		if (GetFileAttributesW(wPath.c_str()) != INVALID_FILE_ATTRIBUTES)
		{
			mciSendStringW(L"close dtek_alert_snd", nullptr, 0, nullptr);
			std::wstring openCmd = L"open \"" + wPath + L"\" alias dtek_alert_snd";
			if (mciSendStringW(openCmd.c_str(), nullptr, 0, nullptr) == 0)
			{
				mciSendStringW(L"play dtek_alert_snd", nullptr, 0, nullptr);
				return;
			}
		}
	}

	const std::vector<unsigned char>& wav = (alertKind == ALERT_RESTORE)
		? restoreChimeWav
		: ((alertKind == ALERT_SCHEDULE_CHANGE) ? changeChimeWav : outageChimeWav);
	if (!wav.empty())
	{
		PlaySoundW((LPCWSTR)wav.data(), nullptr, SND_MEMORY | SND_ASYNC | SND_NODEFAULT);
	}
}

std::string SoundPlayer::openSoundFileDialog(void* ownerHwnd, const std::string& lang)
{
	wchar_t fileBuf[MAX_PATH] = {};
	OPENFILENAMEW ofn = {};
	ofn.lStructSize = sizeof(ofn);
	ofn.hwndOwner = (HWND)ownerHwnd;
	ofn.lpstrFile = fileBuf;
	ofn.nMaxFile = MAX_PATH;
	if (lang == "en")
	{
		ofn.lpstrFilter = L"Audio Files (*.wav;*.mp3;*.ogg;*.wma)\0*.wav;*.mp3;*.ogg;*.wma\0All Files (*.*)\0*.*\0";
		ofn.lpstrTitle = L"Choose notification sound file";
	}
	else
	{
		ofn.lpstrFilter = L"\x0410\x0443\x0434\x0456\x043e\x0444\x0430\x0439\x043b\x0438 (*.wav;*.mp3;*.ogg;*.wma)\0*.wav;*.mp3;*.ogg;*.wma\0\x0423\x0441\x0456 \x0444\x0430\x0439\x043b\x0438 (*.*)\0*.*\0";
		ofn.lpstrTitle = L"\x041e\x0431\x0435\x0440\x0456\x0442\x044c \x0437\x0432\x0443\x043a\x043e\x0432\x0438\x0439 \x0444\x0430\x0439\x043b";
	}
	ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR;
	if (GetOpenFileNameW(&ofn))
	{
		return ScheduleProcessor::wideToUtf8(fileBuf);
	}
	return "";
}
