#pragma once

enum class BgmTrack
{
	None,
	MenuLobby,
	StageSelect
};

void MenuBgm_Update(BgmTrack requestedTrack, float deltaSeconds);
void MenuBgm_Shutdown();
