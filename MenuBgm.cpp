#include "MenuBgm.h"
#include "Log.h"

#include <windows.h>
#include <dshow.h>
#include <wrl/client.h>

#include <cmath>
#include <string>
#include <utility>

#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "strmiids.lib")

namespace
{
	using Microsoft::WRL::ComPtr;

	constexpr wchar_t MENU_LOBBY_BGM[] = L"Menu_lobby_BGM.mp3";
	constexpr wchar_t STAGE_SELECT_BGM[] = L"StageSelect.mp3";
	constexpr float MENU_VOLUME = 0.65f; // 0.0が無音、1.0が元の音量
	constexpr float FADE_OUT_SECONDS = 1.0f;
	constexpr float TRACK_SWITCH_FADE_SECONDS = 0.2f;

	struct Playback
	{
		ComPtr<IMediaControl> control;
		ComPtr<IBasicAudio> audio;
		ComPtr<IMediaSeeking> seeking;
		ComPtr<IMediaEvent> events;
	};

	Playback playback;
	bool comInitialized = false;
	BgmTrack previousRequest = BgmTrack::None;
	BgmTrack playingTrack = BgmTrack::None;
	float fadeRemaining = 0.0f;

	bool CheckAudioResult(HRESULT result, const char* action)
	{
		if (SUCCEEDED(result)) return true;
		Log_Error("BGM: %s failed (0x%08lX).", action, static_cast<unsigned long>(result));
		return false;
	}

	std::wstring ResolveBgmPath(const wchar_t* filename)
	{
		wchar_t executable[MAX_PATH];
		const DWORD length = GetModuleFileNameW(nullptr, executable, MAX_PATH);
		if (length == 0 || length >= MAX_PATH) return {};

		std::wstring path(executable, length);
		const size_t separator = path.find_last_of(L"\\/");
		if (separator == std::wstring::npos) return {};
		path.resize(separator + 1);
		path += L"assets\\bgm\\";
		path += filename;
		return path;
	}

	bool OpenTrack(BgmTrack track)
	{
		const wchar_t* filename = track == BgmTrack::MenuLobby ? MENU_LOBBY_BGM : STAGE_SELECT_BGM;
		const std::wstring path = ResolveBgmPath(filename);
		const DWORD attributes = path.empty() ? INVALID_FILE_ATTRIBUTES : GetFileAttributesW(path.c_str());
		if (attributes == INVALID_FILE_ATTRIBUTES || (attributes & FILE_ATTRIBUTE_DIRECTORY))
		{
			Log_Error("BGM: assets/bgm/%ls is missing beside the executable.", filename);
			return false;
		}

		if (!comInitialized)
		{
			const HRESULT result = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
			if (!CheckAudioResult(result, "COM initialization")) return false;
			comInitialized = true;
		}

		ComPtr<IGraphBuilder> graph;
		if (!CheckAudioResult(CoCreateInstance(CLSID_FilterGraph, nullptr, CLSCTX_INPROC_SERVER,
			IID_PPV_ARGS(graph.GetAddressOf())), "player creation")) return false;
		if (!CheckAudioResult(graph->RenderFile(path.c_str(), nullptr), "MP3 loading")) return false;

		Playback loaded;
		if (!CheckAudioResult(graph.As(&loaded.control), "playback control") ||
			!CheckAudioResult(graph.As(&loaded.audio), "volume control") ||
			!CheckAudioResult(graph.As(&loaded.seeking), "seek control") ||
			!CheckAudioResult(graph.As(&loaded.events), "event setup")) return false;
		playback = std::move(loaded);
		return true;
	}

	bool SetVolume(float gain)
	{
		// DirectShow の音量は 0.01 dB 単位。
		const long volume = gain > 0.00001f ? static_cast<long>(2000.0f * std::log10(gain)) : -10000;
		return CheckAudioResult(playback.audio->put_Volume(volume), "volume change");
	}

	bool Rewind()
	{
		LONGLONG start = 0;
		return CheckAudioResult(playback.seeking->SetPositions(&start, AM_SEEKING_AbsolutePositioning,
			nullptr, AM_SEEKING_NoPositioning), "seek to start");
	}

	void Stop()
	{
		if (playback.control) CheckAudioResult(playback.control->Stop(), "stop");
		playback = {};
		playingTrack = BgmTrack::None;
		fadeRemaining = 0.0f;
	}

	void Start(BgmTrack track)
	{
		if (!OpenTrack(track)) return;
		if (!SetVolume(MENU_VOLUME) || !CheckAudioResult(playback.control->Run(), "play"))
		{
			Stop();
			return;
		}
		playingTrack = track;
	}

	void UpdatePlaybackEvents(bool loop)
	{
		long code;
		LONG_PTR first, second;
		while (playback.events->GetEvent(&code, &first, &second, 0) == S_OK)
		{
			playback.events->FreeEventParams(code, first, second);
			if (code == EC_COMPLETE)
			{
				if (!loop || !Rewind()) Stop();
				return;
			}
			if (code == EC_ERRORABORT || code == EC_USERABORT)
			{
				if (code == EC_ERRORABORT) CheckAudioResult(static_cast<HRESULT>(first), "playback");
				Stop();
				return;
			}
		}
	}
}

void MenuBgm_Update(BgmTrack requestedTrack, float deltaSeconds)
{
	const bool requestChanged = requestedTrack != previousRequest;
	previousRequest = requestedTrack;
	if (playingTrack == BgmTrack::None)
	{
		if (requestChanged && requestedTrack != BgmTrack::None) Start(requestedTrack);
		return;
	}

	if (playingTrack != requestedTrack)
	{
		const float fadeDuration = requestedTrack == BgmTrack::None
			? FADE_OUT_SECONDS : TRACK_SWITCH_FADE_SECONDS;
		if (requestChanged || fadeRemaining <= 0.0f) fadeRemaining = fadeDuration;
		fadeRemaining = std::fmax(0.0f, fadeRemaining - deltaSeconds);
		if (fadeRemaining <= 0.0f || !SetVolume(MENU_VOLUME * fadeRemaining / fadeDuration))
		{
			Stop();
		}
		else
		{
			UpdatePlaybackEvents(false);
		}
		if (playingTrack == BgmTrack::None && requestedTrack != BgmTrack::None) Start(requestedTrack);
		return;
	}

	if (fadeRemaining > 0.0f)
	{
		// フェード中に同じ曲の画面へ戻ったら、曲を止めずに音量を戻す。
		fadeRemaining = 0.0f;
		if (!SetVolume(MENU_VOLUME))
		{
			Stop();
			return;
		}
	}
	UpdatePlaybackEvents(true);
}

void MenuBgm_Shutdown()
{
	Stop();
	previousRequest = BgmTrack::None;
	if (comInitialized)
	{
		CoUninitialize();
		comInitialized = false;
	}
}
