// Sun Through Windows - sunlight through interior windows for Skyrim SE/AE, with ENB.
// Copyright (C) 2026 tonycubed2
//
// This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public
// License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later
// version.
//
// This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied
// warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License along with this program (LICENSE). If not, see
// <https://www.gnu.org/licenses/>.
//
// Built with CommonLibSSE NG (GPL-3.0-or-later WITH Modding Exception AND GPL-3.0 Linking Exception) and MinHook
// (BSD 2-Clause). Source: https://github.com/Tonycubed2/SunThroughWindows
//
// SunThroughWindows 16
// 16 (Nexus, Kulharin, Sleeping Giant at 17:00, beams in odd places): Lux places most of the inn's light shafts with
//     their top outside the wall (230 units out at the lower windows). Our beam for such a group started there: its
//     ray met nothing (no beam, the turned Lux shafts stayed), or, with the room-centre test below, went straight down
//     outside the wall. The beam now starts on the window's wall from either side, and "is the sunlight heading into
//     the room" uses the nearest window's own inward side instead of the room centre (in the long hall the end windows'
//     sunlit beams were turned straight down). Also: the version in the log and room reports now comes from VERSION.
// 15 (Nexus): Lamplighter (Tesfantom, Nexus 198592). Its "second shadow batch" ([ShadowSlots] bSecondShadowBatch,
//     iSecondBatchSize 0-4 in Lamplighter.ini) raises the game's shadow-casting lights from 4 to up to 8; its
//     Lamplighter.dll refers to the same renderer function (AE id 107137). When Lamplighter.dll is loaded with that
//     batch on, the slots counted here are 4 + iSecondBatchSize, so up to that many windows get a shadow light.
//     Its [ObjectLights] bExtraLights also lifts the per-mesh light limit the extra (no shadow) windows need.
// 14 (Nexus): the Dawnguard eclipse (DLC1Eclipse, Dawnguard.esm 0x006AEC, the weather a Bloodcursed arrow at the sun
//     brings). Read from Dawnguard.esm: its DATA flags are 0x32 (cloudy + aurora), so it was dimmed to the "Cloudy"
//     share, and the window light kept the mod's own sun colour. Its sun still shines, so it now counts as clear,
//     and the window light takes the eclipse's own Sunlight colour (NAM0: day 157,126,104, sunrise 104,119,130,
//     sunset 158,123,86). New option bSunColorFromWeather (F1: "Sun colour from the weather", off by default): every
//     weather's own Sunlight colour for the time of day, blended while the weather changes.
// 13 (Nexus): more sunny windows. The 4 shadow-light slots are the game's (the renderer gives a shadow map only to
//     the first 4 shadow lights, ids 107137 and 52729), so more shadowed windows are not possible. Mods like Native
//     Mesh Light Flicker Fix raise the other limit, the plain lights one mesh can take. iExtraWindows (F1: "Extra sunny
//     windows") gives that many more sunny windows a light beam and a plain sunlight without a shadow: a soft pool
//     of sun where the window's light lands. Off (0) by default: without such a fix, plain lights past the mesh limit
//     make walls and floors flicker.
// 12 (Nexus, Kulharin): Dragonsreach with Lux flickered, lights vanished and a glitched pattern covered the floor and
//     rugs (3 room reports, 8/10/12 h). Causes found in the reports, the code and SkyrimSE.exe 1.6.1170:
//     - our sun and lightning lights were made with shadow depth bias 0. The game makes every placed shadow light with
//       the ref's light data bias or 1.0 (id 17610 at 0x14026f166 -> 0x1402f9c50 -> 0x140167430: ExtraLightData +0x1C,
//       else the constant 1.0 at 0x141ad2870). With 0 the lit floor and rugs shadowed themselves (shadow acne): the
//       striped pattern. Now 1.0, like the game's own lights.
//     - Lux puts 476 dust shafts in Dragonsreach (up to 72 at one window, stacked a few units apart), and every one on
//       the sunny side got its own full-length beam of ours down into the floor: about 170 overlapping beams at 10 h.
//       Shafts of one window whose beam starts lie within 150 units (flat) now share ONE beam (from their highest start).
//     - shafts left showing (where no beam of ours fits) were turned straight along the sunlight, which at 8 h is only
//       26 degrees down, so they lay through the floor. They now point the same way as our beams (at least
//       fBeamSteepness down, straight down where the sunlight would leave the room).
//     - a window's outward side was taken from the room's centre (the average object position). In a long hall that is
//       wrong for the side walls: the east windows of Dragonsreach (x 383) were taken to face south-east (0.4, -0.9);
//       Lux's own shafts at them point -X, so they face east. Each window piece's wall direction now comes from its own
//       vertices (the flat, thin side of the pane); the room centre only says which of the two sides is outside. Used
//       for which windows face the sun, the shafts' window side, the pattern casters and the lightning.
//     - the lit windows were picked again every half second by distance alone: walking a few steps swapped them, so a
//       sun light went out and came back at another window (each report had other windows lit). A lit window now keeps
//       its light until another sunny window is clearly nearer (250 units or a quarter of its distance).
//     - with Lux's 4 shadow lights and our 2 the game has 6 and draws 4; the others were sorted nearest-first every
//       frame, so which 2 Lux lights went dark changed as the camera moved: Lux's lights blinked. The ones that have a
//       slot now keep it until another is much nearer (0.6 of the distance). The 4-light limit itself is the game's.
//     Room report: the shafts left as placed (and why), the shaft groups with their beams, how each window's outward
//     side was found. Sleeping Giant (beam not moving): our beams and turned shafts are re-aimed from the hour every
//     update in the code; a beam that stays put is a shaft this mod left as placed - the report now lists those.
// 11: lightning flashes through the windows when thunder is heard. A sound counts as thunder when its sound
//     descriptor's editor ID has "thunder" in it (read as the game loads the plugins: BGSSoundDescriptorForm::
//     SetFormEditorID, vtable slot 0x33) or a weather lists it as its thunder sound (WTHR SNAM type 3). When the game
//     builds a handle for one (BSAudioManager::GetSoundHandle, ids 66404/67666) and then plays it (BSSoundHandle::Play
//     66355/67616 or FadeInPlay 66384/67645) while you are in an interior with windows, the windows nearest you flash
//     (2 or 3 quick flickers of cold white light from above outside, about half a second). Thunder you can't hear in a
//     room (most vanilla interiors play none; True Storms, Audio Overhaul, Wander and others add interior thunder)
//     gives no flash. F1: "Lightning flashes when thunder is heard" and its brightness. INI: bLightning, fLightning.
// 10 (Nexus, phileaschen): the sunlight and beams came in rain and snow too: the brightness went by the hour only.
//     Now it also goes by the weather outside (the sky keeps the outside weather while you are indoors; room reports
//     show it changing): the weather's own type flags (WTHR DATA: pleasant, cloudy, rainy, snow) pick how much sun
//     gets through: rain 0 and snow 0 (no sunlight, no beams, the room's shafts back as placed, like at night), cloudy
//     0.35, while the weather changes it blends from the old weather to the new one. F1 sliders for the three.
// 15 (v9): room shafts belong to their window. Seen in Hjerim (ELFX): each window has 3 to 6 haze shafts whose top
//     ends sit about 160 units into the room, so the beams that replaced them began in mid air, away from any window,
//     and shafts by windows facing away from the sun were turned to the sun and still shown. Each shaft now takes its
//     nearest window: our beam starts on that window's wall (the shaft's top moved out to the window's plane), only
//     when that window faces the sun; while the sun is up, the shafts of windows facing away from it are hidden (no
//     sunlight comes through them). The room report lists each shaft's window, start and sun-facing.
// 8 (Nexus): sunbeams out of a stone wall in the Windhelm Hall of the Dead catacombs (room report 2026-12-22: no window
//   found in the room, 7 ELFX dust shafts FXAmbBeamDust03/04 by the candle niches, all "turned 1" to the sun). Light shafts
//   that no window is near are the room's own haze, not daylight: they are now left as their plugin placed them (no
//   turning, no beam in their place). The room report header said version 4; it now says the version it is.
// 7 (Nexus): moving "Light beam brightness" or "Light beam steepness" in the F1 menu made the beams vanish. Each change
//   took every beam out of the room from the menu's drawing thread, and they were only made again by the next update
//   after the menu closed, so the beams were gone while you adjusted them. Now brightness is changed in place on the
//   beams already showing (you see it as you drag), and steepness just re-aims them at the next update; nothing is
//   taken out of the room.
// 6 (Nexus): light beams end flat on the floor. The beam mesh (from the vanilla one) was a blade: soft sides that met in a
//   point at the bottom, so every beam ended in a V shape and only its tip reached the floor. beam.nif is now a straight
//   strip (a little wider at the bottom) with flat ends, the glow disc near its top is gone, its axis is measured as the
//   long side of its box (not between its two farthest points), and it is made 15% longer than the distance to the floor
//   so the whole end goes into the floor.
// 5 (Nexus): sunlight first in the shadow-light slots. The game draws only the first 4 lights of its shadow-light list
//   (checked in SkyrimSE.exe 1.6.1170), and new lights go at the end, so with ELFX Shadows the room's lights took all 4.
//   Our sun lights now go to the front each frame and the other shadow lights follow nearest first (SunFirst).
// 4 (Nexus): window pattern shadows - an invisible copy of each window piece just outside it, alpha-tested with a mask made
//   from the window texture (frame and lead lines solid, glass see-through), casts the window's pattern into its sunlight.
//   Light beams (dusty shafts) from sunlit windows down to where the sunlight lands, found with a Havok ray along the
//   sunlight (first surface facing up), not the player's feet height, which cut the beams short when standing upstairs.
//   Beams dimmed to fBeamGlow (F1 slider "Light beam brightness"; the vanilla mesh shows almost white); the room's own
//   light shafts at a window with one of our beams are hidden while it shows (they made white blots; v4 test skipped
//   our beam there instead, so most windows had none).
//   Beams also replace the room's own light shafts (ELFX puts short haze pieces under the roof slats that end in mid
//   air): on the sunny side each is hidden and a beam goes from its top along the sunlight to where it lands (ray: up
//   facing surface or a wall; the timber right at the opening is passed through). Windows with a room shaft get no
//   second beam.
//   Own beam mesh meshes\SunThroughWindows\beam.nif (the vanilla one, which fades to black halfway down and has a cloud
//   texture: now the same brightness all the way down, plain texture, warm color, no dust sheet); beams come down at
//   least fBeamSteepness (60) degrees and go through upper floors to the lowest floor, like hand-placed window rays.
//   Openings where the sunlight would head out of the room again (the slats on the roof slope away from the sun, by the
//   front door: their rays met nothing and the beams stopped at the player's feet height) get a beam straight down.
// 3 (Nexus): license files (LICENSE.txt, README.txt with the copyright and GPL notice) in the download; same DLL as 2.
// 2 (Nexus): all work (lights, light shafts, room report) now runs on the game's main thread at the end of each frame
//   (hook on the call at Main::Update+0xC26, after drawing), not in an SKSE task, which ran on one of the game's job threads
//   while the frame was being drawn. Light shafts are only turned in rooms with a door to the outside (no compass =
//   no sun direction), and only re-set when the sun has moved more than half a degree.
// 1 (Nexus) = test build 15:
// 15: room report "middle of the screen": v14 compared only bounding spheres, so big floor and wall pieces near the
//     camera always came first (all 7 test reports listed floor tiles). Now the line from the game's own camera
//     (its view direction) is tested against each shape's triangles; real hits come first, nearest first.
// 14: room report: "what you are looking at" no longer needs a crosshair (many players have none): every shape the
//     line from the centre of the screen passes through is listed, nearest first, with its object, model and textures.
// 13: each room's own compass, worked out from its door to the outside: interiors are not built facing the same way as
//     the world (the Bannered Mare is turned 90 degrees), so the sun came in from the wrong side and the shafts barely
//     moved the right way. Walking out of the door you face the same real direction inside and outside: inside, that is
//     opposite to where the outside door puts you when you come in (its arrival marker), outside it is where the inside
//     door puts you (its arrival marker). The difference turns the sun into the room's own directions. F1 "Turn the
//     compass" is now an extra turn on top. The room report records it.
// 12: F1 "Save room report" button: writes everything needed to fix a room where the sun does not come through the
//     windows (modded or non-standard windows) to Documents\My Games\Skyrim Special Edition\SKSE\SunThroughWindows
//     Reports\. See WriteReport() for what is recorded.
// 11: v10 turned the light shafts wrong (log: shaft lengths of 9,000-14,000 units; they are about 650): Skyrim SE keeps
//     vertex positions as full floats in every shape (checked in FXAmbBeamXbDust_Dim01.nif: 32-byte vertices, float
//     positions, no full-precision flag), and v10 read them as half floats. Positions are now read as floats; the shaft's
//     hidden EditorMarker shape is left out of the measuring; a shaft that measures longer than 3,000 is not turned.
//     Turning the shafts is on by default (bTurnLightShafts / F1 checkbox).
// 10: the room's light-shaft (haze) objects turn with the sun. Each shaft's long axis is measured from its mesh (vertex
//     data), and while the sun is up the shaft is turned about its top end so that axis points the way the sunlight
//     travels; at night (or with the mod off) it goes back to where its plugin placed it. Only the 3D is turned, never
//     the object itself, so nothing goes into the save. The F1 status line lists which windows are lit (their position).
// 9: v8 test: still no light. Skyrim interiors have no real holes behind their windows: the window is a glowing panel on
//    a solid wall, so with the walls blocking (v7-8) nothing can get in. Back to v6's way (walls do not block, a narrow
//    beam fitted to the window), which put a window-sized sun patch with beam shadows in the room: bWallsBlockSun
//    is now off by default. The window panel still casts no shadow.
// 8: v7 test: no light came in at all. The Whiterun window piece (wrwindows01) is a solid glowing panel (no alpha
//    property; it already cast shadow: shader flags ...0300), so with the walls now blocking, the panel itself blocked
//    the sun. Window pieces now cast NO shadow: the light passes the window opening and the walls and roof block the rest.
// 7: the 14-degree beam (v6) still made a square patch with no slat shadows, low on a wall, with beam shadows across it:
//    the light got in, but neither the window's slats nor the roof cast shadow. Now, in each interior: the window pieces
//    get "cast shadows" and alpha testing (so the gaps between the slats let light through and the slats block it), and
//    the building's own pieces (static objects) are drawn two-sided with "cast shadows", so the roof and walls block
//    light from outside (bWallsBlockSun). The window pieces' original flags are logged.
// 6: the red test showed the light works and casts shadows, but the beam was far too wide: it lit a whole downstairs
//    wall. The roof and walls do not block light from outside (their back faces are not drawn into the shadow map), so
//    the beam itself must have the window's shape: the light now sits further out (800) and its cone just covers the
//    window (cone = 2 x atan(window size x fBeamScale / distance)), so only light through the window lands inside.
// 5: starts 5 s after any loading screen closes, not on the "game loaded" message: in the 4 test SKSE sent no such
//    message for that load (FasterCellLookup's log has none either), so the mod never started and no light was made.
// 4: F1 test switch "Show my lights in red", to tell this mod's light apart from ELFX's fixed light beams.
// 3: the light fades and turns orange as the sun gets low (it was full strength until sunset); a room with no windows is
//    scanned once, not again and again; F1 menu page (SKSE Menu Framework): on/off, windows lit, brightness, beam width,
//    compass, and what it is doing now. Changes there are saved to the INI at once.
// 2: runs only once a save is fully loaded (not during loading or at the main menu), reads the cell's objects first and
//    looks at their 3D after the cell list is let go, and logs each step and any error, to find the cause of a CTD on the
//    first test (the log of version 1 ended at loading: nothing of it ran that the log could show).
// Built against CommonLibSSE-NG for Skyrim AE 1.6.1170 (Address Library ids).
//
// Sunlight through interior windows, drawn by the game's own shadow-casting lights, so it works with ENB.
// In an interior the plugin finds the windows (shapes whose texture path contains one of sWindowWords), works out where
// the sun is for the hour, and puts a shadow-casting spotlight outside the sunny windows nearest you, aimed in through the
// glass. The light follows the sun as the hours pass and fades out at dusk; window frames cast moving shadows.
//
// No records, no placed objects, nothing in the save: the lights are scene-graph lights only (NiPointLight added to the
// ShadowSceneNode), the same call the game uses for a placed light (AE id 106326, from id 17610). Checked in SkyrimSE.exe
// 1.6.1170: that call makes a spot shadow light (BSShadowFrustumLight) when fov < pi, and the frustum light copies the
// light node's world rotation and position every frame, looking along the node's X axis (rotation column 0).
//
// The engine draws at most 4 shadow-casting lights at once, so only iMaxWindows windows (default 2) get a light; the
// rest keep their normal glow. The choice is made again every second as you move.
//
// Log: Documents\My Games\Skyrim Special Edition\SKSE\SunThroughWindows.log
// INI: Data\SKSE\Plugins\SunThroughWindows.ini

#include <Windows.h>

#include <MinHook.h>
#include <mutex>

#include <cfloat>
#include <filesystem>
#include <map>
#include <set>

#include "SKSEMenuFramework.h"

SKSEPluginInfo(
	.Version = REL::Version{ STW_VERSION, 0, 0, 0 },
	.Name = "SunThroughWindows"sv,
	.Author = "tonycubed2"sv,
	.StructCompatibility = SKSE::StructCompatibility::Independent,
	.RuntimeCompatibility = SKSE::VersionIndependence::AddressLibrary)

namespace
{
	constexpr auto kIniPath = L"Data/SKSE/Plugins/SunThroughWindows.ini";
	constexpr float kPi = 3.14159265f;

	struct Settings
	{
		bool        enabled = true;
		int         maxWindows = 2;        // shadow lights used at once (the engine draws 4 in all)
		int         extraWindows = 0;      // (13) more sunny windows with a beam and a plain light (no shadow)
		float       strength = 1.6f;       // light brightness at noon
		float       beamScale = 1.2f;      // cone covers the window size times this
		float       distance = 800.0f;     // how far outside the window the light sits
		float       range = 1600.0f;       // how far into the room the light reaches
		float       maxElevation = 55.0f;  // sun height at noon, degrees
		float       sunrise = 6.0f, sunset = 19.0f;
		float       nearestWindow = 3000.0f;  // windows further than this from you get no light
		float       mergeDistance = 120.0f;   // window pieces closer than this are one window
		float       northDegrees = 0.0f;      // turn the interior's compass (all interiors)
		float       red = 1.0f, green = 0.9f, blue = 0.75f;
		bool        weatherColor = false;  // (14) the window light takes the current weather's Sunlight colour
		float       cloudy = 0.35f, rainy = 0.0f, snowy = 0.0f;  // (10) share of the sunlight in that weather
		bool        lightning = true;      // (11) flashes through the windows when thunder is heard
		float       lightningStrength = 3.0f;
		std::vector<std::string> words{ "window" };
		std::vector<std::string> skipWords{ "frame", "sill", "shutter", "curtain", "bars" };
		bool        logWindows = true;
		bool        testRed = false;
		bool        wallsBlock = false;
		bool        turnShafts = true;
		bool        patternShadows = true;  // the window's frame and lead lines show in its sunlight
		bool        sunFirst = true;        // our sun lights get the game's shadow-light slots before other lights (version 5)
		bool        beams = true;           // a dusty light beam from each sunlit window down to its sunlight
		std::string beamModel = "SunThroughWindows\\beam.nif";
		float       beamGlow = 0.6f;        // how bright the light beams are (1 = as bright as the mesh is made)
		float       beamSteep = 60.0f;      // the beams come down at least this steeply (degrees below level)
		float       beamSink = 1.15f;       // (6) beam length = distance to the floor times this, so its end goes into the floor
		std::vector<std::string> shaftWords{ "fxambbeam", "lightbeam", "fxlightrays", "lightray" };
	} g_set;

	std::string Lower(std::string s)
	{
		for (auto& c : s) {
			c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
		}
		return s;
	}

	std::vector<std::string> Split(const std::string& a_text)
	{
		std::vector<std::string> out;
		std::string              cur;
		for (char c : a_text + ",") {
			if (c == ',') {
				while (!cur.empty() && cur.back() == ' ') cur.pop_back();
				while (!cur.empty() && cur.front() == ' ') cur.erase(cur.begin());
				if (!cur.empty()) out.push_back(Lower(cur));
				cur.clear();
			} else {
				cur += c;
			}
		}
		return out;
	}

	void LoadSettings()
	{
		auto f = [](const wchar_t* k, float d) {
			wchar_t buf[64];
			GetPrivateProfileStringW(L"General", k, std::to_wstring(d).c_str(), buf, 64, kIniPath);
			return static_cast<float>(_wtof(buf));
		};
		auto s = [](const wchar_t* k, const std::string& d) {
			wchar_t buf[1024];
			GetPrivateProfileStringW(L"General", k, std::wstring(d.begin(), d.end()).c_str(), buf, 1024, kIniPath);
			std::wstring w(buf);
			return std::string(w.begin(), w.end());
		};
		g_set.enabled = GetPrivateProfileIntW(L"General", L"bEnabled", 1, kIniPath) != 0;
		g_set.maxWindows = std::clamp(static_cast<int>(GetPrivateProfileIntW(L"General", L"iMaxWindows", 2, kIniPath)), 0, 8);  // (15) 8 with Lamplighter: used as min(this, ShadowSlots())
		g_set.extraWindows = std::clamp(static_cast<int>(GetPrivateProfileIntW(L"General", L"iExtraWindows", 0, kIniPath)), 0, 24);
		g_set.strength = f(L"fStrength", g_set.strength);
		g_set.beamScale = std::clamp(f(L"fBeamScale", g_set.beamScale), 0.3f, 4.0f);
		g_set.distance = f(L"fLightDistance", g_set.distance);
		g_set.range = f(L"fLightRange", g_set.range);
		g_set.maxElevation = f(L"fMaxSunHeight", g_set.maxElevation);
		g_set.sunrise = f(L"fSunrise", g_set.sunrise);
		g_set.sunset = f(L"fSunset", g_set.sunset);
		g_set.nearestWindow = f(L"fWindowRange", g_set.nearestWindow);
		g_set.mergeDistance = f(L"fMergeDistance", g_set.mergeDistance);
		g_set.northDegrees = f(L"fNorthDegrees", g_set.northDegrees);
		g_set.red = f(L"fRed", g_set.red);
		g_set.green = f(L"fGreen", g_set.green);
		g_set.blue = f(L"fBlue", g_set.blue);
		g_set.weatherColor = GetPrivateProfileIntW(L"General", L"bSunColorFromWeather", 0, kIniPath) != 0;
		g_set.cloudy = std::clamp(f(L"fCloudySun", g_set.cloudy), 0.0f, 1.0f);
		g_set.rainy = std::clamp(f(L"fRainSun", g_set.rainy), 0.0f, 1.0f);
		g_set.snowy = std::clamp(f(L"fSnowSun", g_set.snowy), 0.0f, 1.0f);
		g_set.lightning = GetPrivateProfileIntW(L"General", L"bLightning", 1, kIniPath) != 0;
		g_set.lightningStrength = std::clamp(f(L"fLightning", g_set.lightningStrength), 0.2f, 8.0f);
		g_set.words = Split(s(L"sWindowWords", "window"));
		g_set.skipWords = Split(s(L"sSkipWords", "frame, sill, shutter, curtain, bars"));
		g_set.logWindows = GetPrivateProfileIntW(L"General", L"bLogWindows", 1, kIniPath) != 0;
		g_set.wallsBlock = GetPrivateProfileIntW(L"General", L"bWallsBlockSun", 0, kIniPath) != 0;
		g_set.turnShafts = GetPrivateProfileIntW(L"General", L"bTurnLightShafts", 1, kIniPath) != 0;
		g_set.patternShadows = GetPrivateProfileIntW(L"General", L"bWindowPatternShadows", 1, kIniPath) != 0;
		g_set.beams = GetPrivateProfileIntW(L"General", L"bLightBeams", 1, kIniPath) != 0;
		g_set.sunFirst = GetPrivateProfileIntW(L"General", L"bSunFirst", 1, kIniPath) != 0;
		g_set.beamModel = s(L"sBeamModel", g_set.beamModel);
		g_set.beamGlow = std::clamp(f(L"fBeamGlow", g_set.beamGlow), 0.05f, 2.0f);
		g_set.beamSteep = std::clamp(f(L"fBeamSteepness", g_set.beamSteep), 0.0f, 89.0f);
		g_set.shaftWords = Split(s(L"sShaftWords", "fxambbeam, lightbeam, fxlightrays, lightray"));
		logger::info("Settings: extra windows (beam and plain light) {}", g_set.extraWindows);
		logger::info("Settings: on={} windows={} strength={} beam={} distance={} range={} sunHeight={} day {}-{}h", g_set.enabled,
			g_set.maxWindows, g_set.strength, g_set.beamScale, g_set.distance, g_set.range, g_set.maxElevation, g_set.sunrise,
			g_set.sunset);
	}

	// ---- windows of the current interior ----
	struct Window
	{
		RE::NiPoint3 center;
		float        weight = 0;  // summed radius of the pieces
		float        size = 0;    // distance from the centre to the far edge of its pieces
		std::string  texture;
		std::vector<std::string> pieces;  // "ref formID / shape name / texture" of each piece
		// (12) each piece's wall direction (flat, sign not known yet) and weight; outward is set once the room centre is known
		std::vector<std::pair<RE::NiPoint3, float>> normals;
		RE::NiPoint3 outward;
		std::string  outwardFrom = "room centre";
	};

	// a light beam: a copy of g_set.beamModel from a window or roof opening along the sunlight to where it lands
	struct Beam
	{
		RE::NiPointer<RE::NiAVObject> mesh;
		RE::NiPoint3                  travel;       // the sun direction it was last aimed along
		float                         length = 0;
		float                         reach = 0;    // how far its sunlight goes (ray cast)
		RE::NiPoint3                  reachTravel;  // the sun direction that reach was found for
		bool                          haveReach = false;

		bool Showing() const { return mesh && !mesh->GetAppCulled(); }
	};

	void RemoveBeam(Beam& a_b)
	{
		if (a_b.mesh && a_b.mesh->parent) {
			a_b.mesh->parent->DetachChild2(a_b.mesh.get());
		}
		a_b.mesh.reset();
		a_b.length = 0;
		a_b.haveReach = false;
	}

	struct Lit
	{
		std::size_t                window = SIZE_MAX;
		RE::NiPointer<RE::NiPointLight> light;
		RE::NiPointer<RE::BSLight>      bsLight;
		float                           fov = 0;
		Beam                            beam;  // its light beam
		bool                            shadow = true;  // (13) false: an extra window's plain light (no shadow map)
	};

	RE::TESObjectCELL*  g_cell = nullptr;
	std::vector<Window> g_windows;
	RE::NiPoint3        g_roomCenter;
	std::vector<Lit>    g_lit;
	int                 g_scanTries = 0;
	bool                g_scanned = false;
	float       g_roomTurn = 0.0f;     // radians: world heading = room heading + g_roomTurn
	std::string g_roomTurnFrom = "no door to the outside found";
	bool        g_haveCompass = false;  // false: no door to the outside, so no sun direction for this room

	// ---- window pattern shadows ----
	// For each window piece whose texture has a mask (Data\textures\sunthroughwindows\<the window texture's path>), an
	// invisible copy is put just outside it: same shape, two-sided, alpha-tested with the mask (frame and lead lines solid,
	// glass see-through), casting shadow. The sun light comes from outside, so the frame's shadow lands in the room.
	struct MaskPiece
	{
		RE::NiPointer<RE::BSGeometry> geo;
		std::string                   mask;
		std::size_t                   window = SIZE_MAX;  // (12) its window in g_windows (for the outward side)
	};
	std::vector<MaskPiece>                     g_maskPieces;
	std::vector<RE::NiPointer<RE::BSGeometry>> g_casters;
	RE::NiPointer<RE::NiAlphaProperty>         g_alphaTemplate;  // any alpha property of the room, copied for the casters
	bool                                       g_castersOn = false;

	std::string MaskFor(const std::string& a_lowerTex)
	{
		static std::map<std::string, std::string> cache;
		if (auto it = cache.find(a_lowerTex); it != cache.end()) {
			return it->second;
		}
		std::string rel = a_lowerTex;
		std::replace(rel.begin(), rel.end(), '/', '\\');
		if (rel.rfind("data\\", 0) == 0) {
			rel = rel.substr(5);
		}
		if (rel.rfind("textures\\", 0) == 0) {
			rel = rel.substr(9);
		}
		std::string path = "textures\\sunthroughwindows\\" + rel;
		std::error_code ec;
		if (!std::filesystem::exists(std::filesystem::path("Data") / path, ec)) {
			path.clear();
		}
		cache[a_lowerTex] = path;
		return path;
	}
	std::mutex          g_statusLock;
	std::string         g_status = "Not in an interior";

	bool IsWindowTexture(const std::string& a_lower)
	{
		bool hit = false;
		for (const auto& w : g_set.words) {
			if (a_lower.find(w) != std::string::npos) {
				hit = true;
				break;
			}
		}
		if (!hit) {
			return false;
		}
		for (const auto& w : g_set.skipWords) {
			if (a_lower.find(w) != std::string::npos) {
				return false;
			}
		}
		return true;
	}

	std::string TextureOf(RE::BSGeometry* a_geo)
	{
		auto* prop = a_geo->GetGeometryRuntimeData().shaderProperty.get();
		if (!prop) {
			return {};
		}
		if (auto* lit = netimmerse_cast<RE::BSLightingShaderProperty*>(prop)) {
			if (auto* mat = static_cast<RE::BSLightingShaderMaterialBase*>(lit->material); mat && mat->textureSet) {
				if (const char* p = mat->textureSet->GetTexturePath(RE::BSTextureSet::Texture::kDiffuse); p) {
					return p;
				}
			}
		}
		return {};
	}

	void RemoveLights()
	{
		auto* ssn = RE::BSShaderManager::State::GetSingleton().shadowSceneNode[0];
		for (auto& l : g_lit) {
			RemoveBeam(l.beam);
			if (l.light) {
				if (ssn) {
					ssn->RemoveLight(l.light.get());
				}
				if (auto* parent = l.light->parent) {
					parent->DetachChild2(l.light.get());
				}
			}
		}
		g_lit.clear();
	}

	// one object's 3D: window pieces into g_windows (no C++ objects here: an access violation is caught and logged)
	RE::TESObjectREFR* g_curRef = nullptr;  // the object whose 3D ScanGeometry is looking at

	void Vertices(RE::BSGeometry* a_geo, std::vector<RE::NiPoint3>& a_out);

	// (12) the wall direction of a window pane from its own vertices: the pane is wide and thin seen from above, so the
	// thin direction of its flat (x, y) spread is the way it faces. False when the shape has no vertex copy or is not
	// clearly flat (a skylight, a round window): then the room centre decides as before.
	bool PaneNormal(RE::BSGeometry* a_geo, RE::NiPoint3& a_n)
	{
		std::vector<RE::NiPoint3> pts;
		Vertices(a_geo, pts);
		if (pts.size() < 3) {
			return false;
		}
		double mx = 0, my = 0;
		for (const auto& p : pts) {
			mx += p.x;
			my += p.y;
		}
		mx /= pts.size();
		my /= pts.size();
		double sxx = 0, syy = 0, sxy = 0;
		for (const auto& p : pts) {
			const double dx = p.x - mx, dy = p.y - my;
			sxx += dx * dx;
			syy += dy * dy;
			sxy += dx * dy;
		}
		sxx /= pts.size();
		syy /= pts.size();
		sxy /= pts.size();
		const double half = 0.5 * (sxx + syy);
		const double disc = std::sqrt(0.25 * (sxx - syy) * (sxx - syy) + sxy * sxy);
		const double lmax = half + disc, lmin = half - disc;
		if (lmax < 25.0 || lmax < 9.0 * std::max(lmin, 0.0)) {
			return false;  // not at least 3 times wider than it is thick (or tiny)
		}
		const double th = 0.5 * std::atan2(2.0 * sxy, sxx - syy);  // the wide direction
		a_n = { static_cast<float>(-std::sin(th)), static_cast<float>(std::cos(th)), 0.0f };
		return true;
	}

	void ScanGeometry(RE::BSGeometry* a_geo, std::set<std::string>& a_seen)
	{
		const auto tex = Lower(TextureOf(a_geo));
		if (tex.empty() || !IsWindowTexture(tex)) {
			return;
		}
		// the window must cast shadow, with its see-through parts see-through (alpha testing)
		static int logged = 0;
		auto&      rd = a_geo->GetGeometryRuntimeData();
		auto*      sp = rd.shaderProperty.get();
		auto*      ap = rd.alphaProperty.get();
		if (logged < 4) {
			++logged;
			logger::info("  window piece {}: shader flags {:016X}, alpha {}", tex, sp ? sp->flags.underlying() : 0,
				ap ? std::format("flags {:04X} threshold {} blend {} test {}", ap->alphaFlags, ap->alphaThreshold, ap->GetAlphaBlending(),
						 ap->GetAlphaTesting()) :
					 std::string("none"));
		}
		if (sp) {
			// a solid window panel would block the sun: it casts no shadow (the frame around it still does)
			sp->SetFlags(RE::BSShaderProperty::EShaderPropertyFlag8::kCastShadows, false);
		}
		const auto& b = a_geo->worldBound;
		Window* into = nullptr;
		for (auto& w : g_windows) {
			if (w.center.GetDistance(b.center) < g_set.mergeDistance) {
				into = &w;
				break;
			}
		}
		const float wgt = std::max(b.radius, 1.0f);
		RE::NiPoint3 paneN;
		const bool   havePaneN = PaneNormal(a_geo, paneN);
		if (into) {
			into->center = (into->center * into->weight + b.center * wgt) / (into->weight + wgt);
			into->weight += wgt;
			into->size = std::max(into->size, into->center.GetDistance(b.center) + b.radius);
		} else {
			g_windows.push_back({ b.center, wgt, b.radius, tex, {} });
			into = &g_windows.back();
		}
		into->pieces.push_back(std::format("{:08X} / {} / {}", g_curRef ? g_curRef->GetFormID() : 0, a_geo->name.c_str() ? a_geo->name.c_str() : "",
			tex));
		if (havePaneN) {
			into->normals.push_back({ paneN, wgt });
		}
		a_seen.insert(tex);
		if (auto mask = MaskFor(tex); !mask.empty()) {
			g_maskPieces.push_back({ RE::NiPointer<RE::BSGeometry>(a_geo), std::move(mask), static_cast<std::size_t>(into - g_windows.data()) });
		}
	}

	std::size_t g_twoSided = 0;

	void ScanRef(RE::TESObjectREFR* a_ref, std::set<std::string>& a_seen)
	{
		g_curRef = a_ref;
		auto* root = a_ref->Get3D();
		if (!root) {
			return;
		}
		auto*      base = a_ref->GetBaseObject();
		const bool building = g_set.wallsBlock && base && base->Is(RE::FormType::Static);
		RE::BSVisit::TraverseScenegraphGeometries(root, [&](RE::BSGeometry* g) {
			if (!g_alphaTemplate) {
				if (auto* ap = g->GetGeometryRuntimeData().alphaProperty.get()) {
					g_alphaTemplate.reset(ap);
				}
			}
			if (building) {
				// the roof and walls must block light coming from outside: draw them two-sided into the shadow map
				if (auto* sp = g->GetGeometryRuntimeData().shaderProperty.get()) {
					if (!sp->flags.all(RE::BSShaderProperty::EShaderPropertyFlag::kTwoSided)) {
						sp->SetFlags(RE::BSShaderProperty::EShaderPropertyFlag8::kTwoSided, true);
						++g_twoSided;
					}
					sp->SetFlags(RE::BSShaderProperty::EShaderPropertyFlag8::kCastShadows, true);
				}
			}
			ScanGeometry(g, a_seen);  // after: a window piece's shadow is switched off again here
			return RE::BSVisit::BSVisitControl::kContinue;
		});
	}

	int GuardedScanRef(RE::TESObjectREFR* a_ref, std::set<std::string>* a_seen)
	{
		__try {
			ScanRef(a_ref, *a_seen);
			return 0;
		} __except (EXCEPTION_EXECUTE_HANDLER) {
			return static_cast<int>(GetExceptionCode());
		}
	}

	// ---- light shafts (haze beams) ----
	struct Shaft
	{
		RE::NiPointer<RE::TESObjectREFR> ref;
		RE::NiPointer<RE::NiAVObject>    root;
		RE::NiTransform                  original;  // root's local transform as placed
		RE::NiPoint3                     axis;      // world direction of its long axis, pointing down (as placed)
		RE::NiPoint3                     top;       // world position of its top end (as placed)
		bool                             turned = false;
		RE::NiPoint3                     lastTravel;  // sun direction it was last turned to
		bool                             hidden = false;  // hidden while a light beam of ours shows in its place
		int                              window = -1;     // (9) its nearest window in g_windows (-1: none near)
		RE::NiPoint3                     start;           // (9) its top moved out to that window's wall: where our beam starts
		int                              group = -1;      // (12) its group in g_shaftGroups (the group has the beam)
	};
	std::vector<Shaft> g_shafts;

	// (12) shafts of one window whose beam starts are close together share one beam of ours (Lux stacks up to 72 dust
	// shafts at one Dragonsreach window; one beam each made about 170 overlapping beams down into the floor)
	struct ShaftGroup
	{
		std::vector<std::size_t> members;
		int                      window = -1;
		RE::NiPoint3             seed;   // the first member's start (the group takes shafts within kGroupReach of it)
		RE::NiPoint3             start;  // where its beam starts: the members' middle (flat), at the highest start
		Beam                     beam;
	};
	std::vector<ShaftGroup> g_shaftGroups;
	constexpr float         kGroupReach = 150.0f;

	// (12) why each light shaft of the room is left as its plugin placed it (for the room report)
	std::vector<std::string> g_shaftsLeft;

	void ClearShafts()
	{
		g_shafts.clear();
		g_shaftGroups.clear();
		g_shaftsLeft.clear();
	}

	// (9) a window's outward direction, flat. (12) Found once per room (FinishWindows): from its panes' own wall
	// direction; the old way (from the room's centre to the window) only when the panes give none.
	RE::NiPoint3 CentreOutward(const Window& a_w)
	{
		RE::NiPoint3 out{ a_w.center.x - g_roomCenter.x, a_w.center.y - g_roomCenter.y, 0 };
		const float  l = out.Length();
		return l < 1.0f ? RE::NiPoint3{} : out / l;
	}

	RE::NiPoint3 Outward(const Window& a_w)
	{
		return a_w.outward.SqrLength() > 0.25f ? a_w.outward : CentreOutward(a_w);
	}

	// world positions of a shape's vertices (empty when the game keeps no copy of them)
	void Vertices(RE::BSGeometry* a_geo, std::vector<RE::NiPoint3>& a_out)
	{
		auto* tri = netimmerse_cast<RE::BSTriShape*>(a_geo);
		auto* rd = a_geo->GetGeometryRuntimeData().rendererData;
		if (!tri || !rd || !rd->rawVertexData) {
			return;
		}
		auto        desc = a_geo->GetGeometryRuntimeData().vertexDesc;
		std::uint64_t raw = 0;
		std::memcpy(&raw, &desc, sizeof(raw));
		const auto  size = static_cast<std::uint32_t>(raw & 0xF) * 4;  // vertex size in bytes (low 4 bits x 4)
		const auto  count = tri->GetTrishapeRuntimeData().vertexCount;
		const auto& w = a_geo->world;
		for (std::uint32_t i = 0; i < count && size >= 12; ++i) {
			const std::uint8_t* v = rd->rawVertexData + static_cast<std::size_t>(i) * size;
			RE::NiPoint3        p;
			// Skyrim SE: positions are always full floats (the full-precision flag is a Fallout 4 thing)
			std::memcpy(&p.x, v, 4);
			std::memcpy(&p.y, v + 4, 4);
			std::memcpy(&p.z, v + 8, 4);
			a_out.push_back(w * p);
		}
	}

	std::string ModelPath(RE::TESObjectREFR* a_ref)
	{
		auto*       base = a_ref ? a_ref->GetBaseObject() : nullptr;
		auto*       model = base ? base->As<RE::TESModel>() : nullptr;
		const char* path = model ? model->GetModel() : nullptr;
		return path ? path : "";
	}

	bool IsShaft(RE::TESObjectREFR* a_ref)
	{
		auto* base = a_ref->GetBaseObject();
		auto* model = base ? base->As<RE::TESModel>() : nullptr;
		const char* path = model ? model->GetModel() : nullptr;
		if (!path || !*path) {
			return false;
		}
		const auto lower = Lower(path);
		return std::any_of(g_set.shaftWords.begin(), g_set.shaftWords.end(), [&](const std::string& w) { return lower.find(w) != std::string::npos; });
	}

	void MeasureShaft(RE::TESObjectREFR* a_ref)
	{
		auto* root = a_ref->Get3D();
		if (!root) {
			return;
		}
		std::vector<RE::NiPoint3> pts;
		RE::BSVisit::TraverseScenegraphGeometries(root, [&](RE::BSGeometry* g) {
			if (g->name.c_str() && std::string_view(g->name.c_str()).find("EditorMarker") != std::string_view::npos) {
				return RE::BSVisit::BSVisitControl::kContinue;  // hidden marker shape, not the beam
			}
			Vertices(g, pts);
			return RE::BSVisit::BSVisitControl::kContinue;
		});
		auto* base = a_ref->GetBaseObject();
		auto* model = base ? base->As<RE::TESModel>() : nullptr;
		const auto* file = a_ref->GetFile(0);
		if (pts.size() < 2) {
			logger::info("  light shaft {:08X} [{}] ({}): no vertex data, not turned", a_ref->GetFormID(), model ? model->GetModel() : "",
				file ? file->GetFilename() : "");
			g_shaftsLeft.push_back(std::format("{:08X} [{}] ({}) at ({:.0f}, {:.0f}, {:.0f}): no vertex data", a_ref->GetFormID(),
				model ? model->GetModel() : "", file ? file->GetFilename() : "", root->world.translate.x, root->world.translate.y,
				root->world.translate.z));
			return;
		}
		// long axis: the two points furthest apart (from one end to the other)
		RE::NiPoint3 c;
		for (const auto& p : pts) {
			c += p;
		}
		c = c / static_cast<float>(pts.size());
		auto farthest = [&](const RE::NiPoint3& from) {
			std::size_t best = 0;
			float       d = -1;
			for (std::size_t i = 0; i < pts.size(); ++i) {
				if (const float e = pts[i].GetDistance(from); e > d) {
					d = e;
					best = i;
				}
			}
			return pts[best];
		};
		RE::NiPoint3 a = farthest(c), b = farthest(a);
		if (a.z < b.z) {
			std::swap(a, b);  // a: top end
		}
		RE::NiPoint3 axis = b - a;
		const float  len = axis.Length();
		if (len < 10.0f || len > 3000.0f) {
			logger::info("  light shaft {:08X}: measured length {:.0f}, not turned", a_ref->GetFormID(), len);
			g_shaftsLeft.push_back(std::format("{:08X} [{}] ({}) top ({:.0f}, {:.0f}, {:.0f}): measured length {:.0f}", a_ref->GetFormID(),
				model ? model->GetModel() : "", file ? file->GetFilename() : "", a.x, a.y, a.z, len));
			return;
		}
		axis = axis / len;
		Shaft sh;
		sh.ref.reset(a_ref);
		sh.root.reset(root);
		sh.original = root->local;
		sh.axis = axis;
		sh.top = a;
		g_shafts.push_back(sh);
		logger::info("  light shaft {:08X} [{}] ({}): length {:.0f}, points ({:.2f}, {:.2f}, {:.2f})", a_ref->GetFormID(),
			model ? model->GetModel() : "", file ? file->GetFilename() : "", len, axis.x, axis.y, axis.z);
	}

	// rotation that turns unit vector a onto unit vector b
	RE::NiMatrix3 Turn(const RE::NiPoint3& a, const RE::NiPoint3& b)
	{
		RE::NiPoint3 v = a.Cross(b);
		const float  c = a.Dot(b);
		RE::NiMatrix3 m;
		if (c < -0.9999f) {
			// opposite: half turn about any axis at right angles
			RE::NiPoint3 o = std::abs(a.x) < 0.9f ? RE::NiPoint3{ 1, 0, 0 } : RE::NiPoint3{ 0, 1, 0 };
			RE::NiPoint3 k = a.Cross(o);
			k.Unitize();
			for (int i = 0; i < 3; ++i)
				for (int j = 0; j < 3; ++j)
					m.entry[i][j] = 2.0f * (&k.x)[i] * (&k.x)[j] - (i == j ? 1.0f : 0.0f);
			return m;
		}
		const float k = 1.0f / (1.0f + c);
		m.entry[0][0] = v.x * v.x * k + c;
		m.entry[0][1] = v.x * v.y * k - v.z;
		m.entry[0][2] = v.x * v.z * k + v.y;
		m.entry[1][0] = v.y * v.x * k + v.z;
		m.entry[1][1] = v.y * v.y * k + c;
		m.entry[1][2] = v.y * v.z * k - v.x;
		m.entry[2][0] = v.z * v.x * k - v.y;
		m.entry[2][1] = v.z * v.y * k + v.x;
		m.entry[2][2] = v.z * v.z * k + c;
		return m;
	}

	// the room's shafts as they were placed (turned back); with a_all also their beams gone and shown again
	void RestoreShafts(bool a_all = false)
	{
		if (a_all) {
			for (auto& g : g_shaftGroups) {
				RemoveBeam(g.beam);
			}
		}
		for (auto& sh : g_shafts) {
			if (a_all) {
				if (sh.hidden && sh.root) {
					sh.root->SetAppCulled(false);
					sh.hidden = false;
				}
			}
			if (sh.turned && sh.root && sh.root->parent) {
				sh.root->local = sh.original;
				RE::NiUpdateData u{};
				sh.root->Update(u);
				sh.turned = false;
			}
		}
	}

	RE::NiPoint3 BeamTravel(const RE::NiPoint3& a_top, const RE::NiPoint3& a_toSun);

	// (12) a_toSun: towards the sun. Each shaft points the way our beams go (BeamTravel), not straight along the sunlight:
	// at 8 h that is 26 degrees down and the turned Lux shafts lay through the floor.
	void TurnShafts(const RE::NiPoint3& a_toSun)
	{
		for (auto& sh : g_shafts) {
			if (!sh.root || !sh.root->parent || sh.ref->Get3D() != sh.root.get()) {
				continue;  // its 3D was replaced or unloaded
			}
			const RE::NiPoint3 a_travel = BeamTravel(sh.start, a_toSun);
			if (sh.turned && sh.lastTravel.Dot(a_travel) > 0.99996f) {
				continue;  // the sun has moved less than half a degree: leave it as it is
			}
			const auto R = Turn(sh.axis, a_travel);
			// placed world transform, turned about the top end
			auto* parent = sh.root->parent;
			RE::NiTransform placedWorld = parent->world * sh.original;
			RE::NiTransform turnedWorld = placedWorld;
			turnedWorld.rotate = R * placedWorld.rotate;
			turnedWorld.translate = sh.top + R * (placedWorld.translate - sh.top);
			sh.root->local = parent->world.Invert() * turnedWorld;
			RE::NiUpdateData u{};
			sh.root->Update(u);
			sh.turned = true;
			sh.lastTravel = a_travel;
		}
	}

	// ---- light beams: a copy of a vanilla light beam mesh from each sunlit window to where its sunlight lands ----
	RE::NiPointer<RE::NiNode> g_beamModel;  // the loaded model (shared: only copies are placed)
	bool                      g_beamTried = false;
	RE::NiPoint3              g_beamTop, g_beamAxis;  // in the model's own space: its top end and its long axis (downwards)
	float                     g_beamLen = 0;

	bool LoadBeamModel()
	{
		if (g_beamTried) {
			return g_beamModel != nullptr;
		}
		g_beamTried = true;
		RE::NiPointer<RE::NiNode>              m;
		const RE::BSModelDB::DBTraits::ArgsType args{};
		const auto err = RE::BSModelDB::Demand(g_set.beamModel.c_str(), m, args);
		if (err != RE::BSResource::ErrorCode::kNone || !m) {
			logger::info("light beams: could not load {} (error {})", g_set.beamModel, static_cast<int>(err));
			return false;
		}
		RE::NiUpdateData u{};
		m->Update(u);
		std::vector<RE::NiPoint3> pts;
		RE::BSVisit::TraverseScenegraphGeometries(m.get(), [&](RE::BSGeometry* g) {
			if (g->name.c_str() && std::string_view(g->name.c_str()).find("EditorMarker") != std::string_view::npos) {
				return RE::BSVisit::BSVisitControl::kContinue;
			}
			Vertices(g, pts);
			return RE::BSVisit::BSVisitControl::kContinue;
		});
		if (pts.size() < 2) {
			logger::info("light beams: {} has no vertex data", g_set.beamModel);
			return false;
		}
		const auto inv = m->world.Invert();
		for (auto& p : pts) {
			p = inv * p;  // into the model's own space
		}
		// (6) the beam is a straight strip with flat ends now: its long axis is the longest side of its box (the two
		// farthest points were opposite corners, which tilted the axis), its top the middle of the upper end
		RE::NiPoint3 lo = pts[0], hi = pts[0];
		for (const auto& p : pts) {
			lo.x = std::min(lo.x, p.x), lo.y = std::min(lo.y, p.y), lo.z = std::min(lo.z, p.z);
			hi.x = std::max(hi.x, p.x), hi.y = std::max(hi.y, p.y), hi.z = std::max(hi.z, p.z);
		}
		const RE::NiPoint3 size = hi - lo, mid = (hi + lo) * 0.5f;
		RE::NiPoint3       a = mid, b = mid;
		if (size.z >= size.x && size.z >= size.y) {
			a.z = hi.z, b.z = lo.z;
		} else if (size.y >= size.x) {
			a.y = hi.y, b.y = lo.y;
		} else {
			a.x = hi.x, b.x = lo.x;
		}
		g_beamLen = (b - a).Length();
		if (g_beamLen < 10.0f) {
			logger::info("light beams: {} is too small ({:.0f})", g_set.beamModel, g_beamLen);
			return false;
		}
		g_beamAxis = (b - a) / g_beamLen;
		g_beamTop = a;
		g_beamModel = m;
		logger::info("light beams: {} loaded, length {:.0f}, axis ({:.2f}, {:.2f}, {:.2f})", g_set.beamModel, g_beamLen, g_beamAxis.x,
			g_beamAxis.y, g_beamAxis.z);
		return true;
	}

	// The beam copy: its dust specks (a camera-facing sheet of DustTiny, which shows as a blot when the beam is scaled
	// up) are hidden, and the beam itself gets its own material (copies share the model's): warm sunlight color, no
	// greyscale-to-palette tint (the vanilla palette is a cold fog blue), glow set by fBeamGlow.
	// (7) the beam model's own glow per piece, so a beam's glow can be set again later without remaking it
	std::map<std::string, float> g_beamBaseGlow;

	void DimBeam(RE::NiAVObject* a_beam)
	{
		RE::BSVisit::TraverseScenegraphGeometries(a_beam, [&](RE::BSGeometry* g) {
			const std::string_view nm = g->name.c_str() ? g->name.c_str() : "";
			if (nm.find("Dust") != std::string_view::npos || nm.find("EditorMarker") != std::string_view::npos) {
				g->SetAppCulled(true);
				return RE::BSVisit::BSVisitControl::kContinue;
			}
			auto* prop = netimmerse_cast<RE::BSEffectShaderProperty*>(g->GetGeometryRuntimeData().shaderProperty.get());
			auto* src = prop ? static_cast<RE::BSEffectShaderMaterial*>(prop->material) : nullptr;
			if (!src) {
				return RE::BSVisit::BSVisitControl::kContinue;
			}
			// (7) always from the model's first-seen glow: a remade beam can never start from an already dimmed value
			const float baseGlow = g_beamBaseGlow.try_emplace(std::string(nm), src->baseColorScale).first->second;
			if (auto* mat = static_cast<RE::BSEffectShaderMaterial*>(src->Create())) {
				mat->CopyMembers(src);
				mat->baseColorScale = baseGlow * g_set.beamGlow;
				mat->baseColor.red = 1.0f;
				mat->baseColor.green = 0.9f;
				mat->baseColor.blue = 0.72f;
				prop->SetMaterial(mat, true);  // the property keeps its own copy
				mat->~BSEffectShaderMaterial();
				RE::free(mat);
			}
			prop->SetFlags(RE::BSShaderProperty::EShaderPropertyFlag8::kGrayscaleToPaletteColor, false);
			return RE::BSVisit::BSVisitControl::kContinue;
		});
	}

	// (7) new glow on a beam that is already in the room: only its own material's glow value changes, nothing is
	// added to or taken out of the scene, so this is safe from the F1 menu and shows at once
	void SetBeamGlow(RE::NiAVObject* a_beam)
	{
		if (!a_beam) {
			return;
		}
		RE::BSVisit::TraverseScenegraphGeometries(a_beam, [&](RE::BSGeometry* g) {
			const std::string nm = g->name.c_str() ? g->name.c_str() : "";
			auto it = g_beamBaseGlow.find(nm);
			auto* prop = netimmerse_cast<RE::BSEffectShaderProperty*>(g->GetGeometryRuntimeData().shaderProperty.get());
			auto* mat = prop ? static_cast<RE::BSEffectShaderMaterial*>(prop->material) : nullptr;
			if (it != g_beamBaseGlow.end() && mat) {
				mat->baseColorScale = it->second * g_set.beamGlow;
			}
			return RE::BSVisit::BSVisitControl::kContinue;
		});
	}

	// How far the sunlight goes from a window or roof opening: a Havok ray along the sunlight through the room's world.
	// It goes through upper floors and timber down to the lowest floor under it (the beams are meant to reach the
	// ground floor, like hand-placed window rays), and only a wall (a steep surface more than 150 units out) stops it.
	// bhkWorld::PickObject (vfunc 0x33, 0x140e86560 in 1.6.1170) takes the world's read lock itself.
	bool ReachAlong(RE::TESObjectCELL* a_cell, const RE::NiPoint3& a_from, const RE::NiPoint3& a_dir, float& a_dist, std::string& a_how)
	{
		auto* world = a_cell ? a_cell->GetbhkWorld() : nullptr;
		if (!world) {
			a_how = "no Havok world";
			return false;
		}
		a_how.clear();
		const float  hs = RE::bhkWorld::GetWorldScale();
		const float  start = 20.0f;
		RE::NiPoint3 from = a_from + a_dir * start;
		float        gone = start;
		const float  maxLen = 3000.0f;
		float        lastFloor = 0;
		for (int tries = 0; tries < 16 && gone < maxLen; ++tries) {
			const RE::NiPoint3 to = from + a_dir * (maxLen - gone);
			RE::bhkPickData    pick{};
			pick.rayInput.from = RE::hkVector4(from.x * hs, from.y * hs, from.z * hs, 0.0f);
			pick.rayInput.to = RE::hkVector4(to.x * hs, to.y * hs, to.z * hs, 0.0f);
			pick.rayInput.filterInfo.SetCollisionLayer(RE::COL_LAYER::kLOS);
			world->PickObject(pick);
			const float f = pick.rayOutput.hitFraction;
			if (!pick.rayOutput.HasHit() || !(f >= 0.0f && f < 1.0f)) {
				if (lastFloor > 0) {
					a_dist = lastFloor;
					a_how += std::format("lowest floor at {:.0f}", lastFloor);
					return true;
				}
				a_how += std::format("no hit after {:.0f}", gone);
				return false;
			}
			const float        step = (maxLen - gone) * f;
			const RE::NiPoint3 hit = from + a_dir * step;
			const float        dist = gone + step;
			alignas(16) float n[4];
			_mm_store_ps(n, pick.rayOutput.normal.quad);
			if (dist > 150.0f && std::abs(n[2]) < 0.3f) {
				a_dist = dist;
				a_how += std::format("wall at {:.0f} (z {:.0f})", dist, hit.z);
				return true;
			}
			if (n[2] > 0.7f) {
				lastFloor = dist;
				a_how += std::format("floor {:.0f} (z {:.0f}); ", dist, hit.z);
				gone = dist + 5.0f;
				from = hit + a_dir * 5.0f;
				continue;
			}
			a_how += std::format("passed {:.0f} (normal z {:.2f}); ", dist, n[2]);
			gone = dist + 5.0f;
			from = hit + a_dir * 5.0f;
		}
		if (lastFloor > 0) {
			a_dist = lastFloor;
			a_how += std::format("lowest floor at {:.0f}", lastFloor);
			return true;
		}
		return false;
	}

	// a beam from a_top along the sunlight to where it lands; hidden when it should not show
	std::uint32_t g_beamLogs = 0;  // beam lines written to the log (capped)

	// the way a beam (and, 12, a turned shaft) from a_top goes for the sun at a_toSun
	RE::NiPoint3 BeamTravel(const RE::NiPoint3& a_top, const RE::NiPoint3& a_toSun)
	{
		// along the sunlight sideways, but at least fBeamSteepness degrees down, so it comes down into the room
		RE::NiPoint3 travel = -a_toSun;
		{
			const float minDown = std::sin(g_set.beamSteep * kPi / 180.0f);
			RE::NiPoint3 flat{ travel.x, travel.y, 0 };
			const float  fl = flat.Length();
			if (-travel.z < minDown && fl > 0.001f && travel.z < 0.0f) {
				flat = flat / fl;
				travel = flat * std::sqrt(1.0f - minDown * minDown) + RE::NiPoint3{ 0, 0, -minDown };
			}
		}
		// an opening where the sunlight would head out of the room again (roof slats on the slope away from the sun:
		// the light goes straight into the outer wall or out over it, so its ray meets nothing) gets a beam straight
		// down into the room instead, like the hand-placed rays of other mods
		// (16) inward is the nearest window's own inward side (its pane's wall), not towards the room centre: in a long
		// hall (Sleeping Giant) the room centre is along the wall from the end windows, and their sunlit beams were
		// turned straight down
		{
			RE::NiPoint3 inward{ g_roomCenter.x - a_top.x, g_roomCenter.y - a_top.y, 0 };
			float        best = 400.0f;  // only a window this near counts as the opening's own
			for (const auto& w : g_windows) {
				if (const float d = w.center.GetDistance(a_top); d < best) {
					const auto out = Outward(w);
					if (out.SqrLength() > 0.25f) {
						best = d;
						inward = -out;
					}
				}
			}
			if (inward.x * travel.x + inward.y * travel.y < 0.0f) {
				travel = RE::NiPoint3{ 0, 0, -1 };
			}
		}
		return travel;
	}

	void PlaceBeam(Beam& a_b, const RE::NiPoint3& a_top, const RE::NiPoint3& a_toSun, bool a_want, RE::NiNode* a_root,
		RE::TESObjectCELL* a_cell, [[maybe_unused]] float a_fallbackZ, const std::string& a_what)
	{
		const RE::NiPoint3 travel = BeamTravel(a_top, a_toSun);
		if (!a_want || travel.z > -0.05f || !LoadBeamModel()) {
			if (a_b.mesh) {
				a_b.mesh->SetAppCulled(true);
			}
			return;
		}
		if (!a_b.haveReach || a_b.reachTravel.Dot(travel) < 0.99996f) {
			float       d = 0;
			std::string how;
			if (!ReachAlong(a_cell, a_top, travel, d, how)) {
				d = 0;  // the ray meets nothing at all: it starts outside the room's walls, so no beam (was: down to the feet height)
				how += " - no beam";
			}
			if (g_set.logWindows && g_beamLogs < 200) {
				++g_beamLogs;
				logger::info("beam {}: top ({:.0f}, {:.0f}, {:.0f}), sun travel ({:.2f}, {:.2f}, {:.2f}), reach {:.0f} [{}], mesh {}", a_what, a_top.x,
					a_top.y, a_top.z, travel.x, travel.y, travel.z, d, how, std::clamp(d, 80.0f, 2500.0f));
			}
			a_b.reach = d;
			a_b.reachTravel = travel;
			a_b.haveReach = true;
		}
		if (a_b.reach < 60.0f) {
			if (a_b.mesh) {
				a_b.mesh->SetAppCulled(true);
			}
			return;
		}
		// (6) the beam's flat end goes a little past the floor, so the whole end meets it (the floor hides the rest);
		// the vanilla mesh ended in a point that touched the floor only at its tip
		const float len = std::clamp(a_b.reach * g_set.beamSink, 80.0f, 2800.0f);
		if (!a_b.mesh) {
			auto* copy = netimmerse_cast<RE::NiAVObject*>(g_beamModel->Clone());
			if (!copy) {
				return;
			}
			a_b.mesh.reset(copy);
			copy->name = "SunThroughWindows beam";
			DimBeam(copy);
			a_root->AttachChild(copy, true);
		}
		a_b.mesh->SetAppCulled(false);
		if (a_b.length > 0 && std::abs(a_b.length - len) < 5.0f && a_b.travel.Dot(travel) > 0.99996f) {
			return;  // the sun has hardly moved
		}
		// world: rotate the model's axis onto the sunlight, scale its length to reach the floor, its top at the opening
		const float     sc = len / g_beamLen;
		const auto      R = Turn(g_beamAxis, travel);
		RE::NiTransform world;
		world.rotate = R;
		world.scale = sc;
		world.translate = a_top - R * (g_beamTop * sc);
		auto* parent = a_b.mesh->parent;
		a_b.mesh->local = parent ? parent->world.Invert() * world : world;
		RE::NiUpdateData u{};
		a_b.mesh->Update(u);
		a_b.travel = travel;
		a_b.length = len;
	}

	// The room's own light shafts (vanilla, ELFX: under the roof slats and at windows) are short haze pieces that end
	// in mid air. While the sun shines on their side of the building, each is hidden and one of our beams goes from its
	// top along the sunlight all the way to where the light lands. Windows that have a room shaft get no second beam.
	void ShaftBeams(bool a_sunUp, const RE::NiPoint3& a_toSun, float a_strength, RE::NiNode* a_root, RE::TESObjectCELL* a_cell, float a_feetZ)
	{
		static int lastShown = -1;
		int        shown = 0;
		struct Count
		{
			int& n;
			int& last;
			std::size_t total;
			~Count()
			{
				if (n != last && g_set.logWindows) {
					logger::info("room shafts: {} of {} replaced by our beams now", n, total);
					last = n;
				}
			}
		} count{ shown, lastShown, g_shafts.size() };
		RE::NiPoint3 flatSun{ a_toSun.x, a_toSun.y, 0 };
		flatSun.Unitize();
		const bool sunny = a_sunUp && g_haveCompass && a_strength > 0.15f;
		// (12) one beam per group of shafts
		for (auto& g : g_shaftGroups) {
			// (9) its own window decides: the sun comes through it only when the window faces the sun
			const float facing = g.window >= 0 ? Outward(g_windows[g.window]).Dot(flatSun) : -1.0f;
			const bool  want = sunny && g_set.beams && facing >= 0.15f;
			const bool  shady = sunny && g.window >= 0 && facing < 0.15f;
			const auto* first = g.members.empty() ? nullptr : &g_shafts[g.members.front()];
			PlaceBeam(g.beam, g.start, a_toSun, want, a_root, a_cell, a_feetZ,
				std::format("room shafts {:08X} (+{} more)", first && first->ref ? first->ref->GetFormID() : 0, g.members.empty() ? 0 : g.members.size() - 1));
			const bool hide = g.beam.Showing() || shady;
			for (const auto m : g.members) {
				auto& sh = g_shafts[m];
				if (!sh.root || !sh.root->parent || sh.ref->Get3D() != sh.root.get()) {
					continue;
				}
				shown += hide ? 1 : 0;
				if (hide != sh.hidden) {
					sh.root->SetAppCulled(hide);
					sh.hidden = hide;
				}
			}
		}
	}

	bool ShaftAt(const RE::NiPoint3& a_p)
	{
		return std::any_of(g_shafts.begin(), g_shafts.end(), [&](const Shaft& sh) { return sh.start.GetDistance(a_p) < 250.0f; });
	}

	void RemoveCasters()
	{
		for (auto& c : g_casters) {
			if (c && c->parent) {
				c->parent->DetachChild2(c.get());
			}
		}
		g_casters.clear();
		g_castersOn = false;
	}

	// makes one caster; returns it attached to the piece's parent, or null
	RE::BSGeometry* MakeCasterRaw(RE::BSGeometry* a_piece, const char* a_mask, const RE::NiPoint3& a_worldOffset)
	{
		auto* parent = a_piece->parent;
		auto* srcProp = netimmerse_cast<RE::BSLightingShaderProperty*>(a_piece->GetGeometryRuntimeData().shaderProperty.get());
		auto* srcMat = srcProp ? static_cast<RE::BSLightingShaderMaterialBase*>(srcProp->material) : nullptr;
		if (!parent || !srcMat || !srcMat->textureSet || !g_alphaTemplate) {
			return nullptr;
		}
		auto* geo = netimmerse_cast<RE::BSGeometry*>(a_piece->Clone());
		auto* prop = netimmerse_cast<RE::BSLightingShaderProperty*>(srcProp->Clone());
		auto* alpha = netimmerse_cast<RE::NiAlphaProperty*>(g_alphaTemplate->Clone());
		if (!geo || !prop || !alpha) {
			return nullptr;
		}
		// same textures as the window, but the mask as the colour texture (its alpha: frame solid, glass see-through)
		auto* ts = RE::BSShaderTextureSet::Create();
		for (std::uint32_t t = 0; t < static_cast<std::uint32_t>(RE::BSTextureSet::Texture::kTotal); ++t) {
			if (const char* path = srcMat->textureSet->GetTexturePath(static_cast<RE::BSTextureSet::Texture>(t)); path && *path) {
				ts->SetTexturePath(static_cast<RE::BSTextureSet::Texture>(t), path);
			}
		}
		ts->SetTexturePath(RE::BSTextureSet::Texture::kDiffuse, a_mask);
		if (auto* mat = static_cast<RE::BSLightingShaderMaterialBase*>(srcMat->Create())) {
			mat->CopyMembers(srcMat);
			mat->ClearTextures();
			mat->OnLoadTextureSet(0, ts);
			prop->SetMaterial(mat, true);  // the property keeps its own copy
			mat->~BSLightingShaderMaterialBase();
			RE::free(mat);
		}
		prop->SetFlags(RE::BSShaderProperty::EShaderPropertyFlag8::kCastShadows, true);
		prop->SetFlags(RE::BSShaderProperty::EShaderPropertyFlag8::kTwoSided, true);
		alpha->SetAlphaBlending(false);
		alpha->SetAlphaTesting(true);
		alpha->alphaThreshold = 128;
		auto& rd = geo->GetGeometryRuntimeData();
		rd.shaderProperty.reset(prop);
		rd.alphaProperty.reset(alpha);
		prop->SetupGeometry(geo);
		prop->FinishSetupGeometry(geo);
		geo->name = "SunThroughWindows caster";
		geo->local = a_piece->local;
		const float sc = parent->world.scale != 0.0f ? parent->world.scale : 1.0f;
		geo->local.translate += (parent->world.rotate.Transpose() * a_worldOffset) / sc;
		parent->AttachChild(geo, true);
		RE::NiUpdateData u{};
		geo->Update(u);
		return geo;
	}

	RE::BSGeometry* GuardedMakeCaster(RE::BSGeometry* a_piece, const char* a_mask, const RE::NiPoint3* a_offset, std::uint32_t* a_code)
	{
		__try {
			return MakeCasterRaw(a_piece, a_mask, *a_offset);
		} __except (EXCEPTION_EXECUTE_HANDLER) {
			*a_code = GetExceptionCode();
			return nullptr;
		}
	}

	void MakeCasters()
	{
		RemoveCasters();
		g_castersOn = true;
		if (g_maskPieces.empty()) {
			return;
		}
		if (!g_alphaTemplate) {
			logger::info("  window pattern shadows: no alpha property in this room to copy; none made");
			return;
		}
		std::size_t errors = 0;
		for (auto& mp : g_maskPieces) {
			if (!mp.geo || !mp.geo->parent) {
				continue;
			}
			// just outside the window, so the window panel hides it from inside the room. (12) Its window's outward side
			// (from the panes): the room-centre direction ran mostly along the wall for side windows, so the caster sat
			// almost in the pane's own plane.
			RE::NiPoint3 out = mp.window < g_windows.size() ? Outward(g_windows[mp.window]) : RE::NiPoint3{};
			if (out.Length() < 0.5f) {
				out = { mp.geo->worldBound.center.x - g_roomCenter.x, mp.geo->worldBound.center.y - g_roomCenter.y, 0 };
				if (out.Length() < 1.0f) {
					continue;
				}
			}
			out.Unitize();
			const RE::NiPoint3 offset = out * 3.0f;
			std::uint32_t      code = 0;
			if (auto* c = GuardedMakeCaster(mp.geo.get(), mp.mask.c_str(), &offset, &code)) {
				g_casters.emplace_back(c);
			} else if (code && errors++ < 5) {
				logger::error("  error {:08X} making the pattern caster for {}", code, mp.mask);
			}
		}
		logger::info("  window pattern shadows: {} of {} window pieces", g_casters.size(), g_maskPieces.size());
	}

	bool Scan(RE::TESObjectCELL* a_cell)
	{
		RemoveCasters();
		g_maskPieces.clear();
		g_alphaTemplate.reset();
		g_windows.clear();
		RestoreShafts(true);
		ClearShafts();
		// the cell's object list is held only while the list is copied
		std::vector<RE::NiPointer<RE::TESObjectREFR>> refs;
		a_cell->ForEachReference([&](RE::TESObjectREFR* a_ref) {
			if (a_ref && !a_ref->IsDisabled() && !a_ref->IsDeleted()) {
				refs.emplace_back(a_ref);
			}
			return RE::BSContainer::ForEachResult::kContinue;
		});
		logger::info("scan {:08X}: {} objects", a_cell->GetFormID(), refs.size());
		g_roomTurn = 0.0f;
		g_haveCompass = false;
		g_roomTurnFrom = "no door to the outside found";
		for (auto& r : refs) {
			auto* tp = r->extraList.GetByType<RE::ExtraTeleport>();
			if (!tp || !tp->teleportData) {
				continue;
			}
			auto out = tp->teleportData->linkedDoor.get();
			if (!out || !out->GetWorldspace()) {
				continue;  // leads to another interior
			}
			auto* back = out->extraList.GetByType<RE::ExtraTeleport>();
			if (!back || !back->teleportData) {
				continue;
			}
			// walking out: outside you face tp's arrival heading; inside you were facing away from back's arrival heading
			const float hOutside = tp->teleportData->rotation.z;
			const float hInside = back->teleportData->rotation.z + kPi;
			g_roomTurn = std::remainder(hOutside - hInside, 2.0f * kPi);
			g_roomTurnFrom = std::format("door {:08X} to {:08X}: outside {:.1f}, inside {:.1f}, room turned {:.1f} degrees", r->GetFormID(),
				out->GetFormID(), hOutside * 180.0f / kPi, hInside * 180.0f / kPi, g_roomTurn * 180.0f / kPi);
			g_haveCompass = true;
			break;
		}
		logger::info("  compass: {}", g_roomTurnFrom);
		std::size_t           with3D = 0, errors = 0;
		g_twoSided = 0;
		RE::NiPoint3          sum;
		std::set<std::string> seen;
		for (auto& r : refs) {
			if (!r->Get3D()) {
				continue;
			}
			++with3D;
			sum += r->GetPosition();
			if (IsShaft(r.get())) {
				MeasureShaft(r.get());
			}
			if (const int code = GuardedScanRef(r.get(), &seen); code != 0) {
				if (errors++ < 5) {
					logger::error("  error {:08X} reading the 3D of {:08X}", static_cast<std::uint32_t>(code), r->GetFormID());
				}
			}
		}
		if (with3D == 0) {
			logger::info("  no object has 3D yet");
			return false;
		}
		g_roomCenter = sum / static_cast<float>(with3D);
		// (12) each window's outward side: its panes' wall direction, turned to the side away from the room centre.
		// When a window sits about level with the centre along its own wall (the centre cannot tell the sides apart),
		// the room's own light shafts near it decide: they point into the room.
		for (auto& w : g_windows) {
			const RE::NiPoint3 toW = CentreOutward(w);
			RE::NiPoint3       sumN;
			float              wsum = 0;
			for (auto [n, wt] : w.normals) {
				if (n.Dot(toW) < 0.0f) {
					n = -n;
				}
				sumN += n * wt;
				wsum += wt;
			}
			w.outward = {};
			if (wsum > 0.0f && sumN.Length() > 0.5f * wsum) {
				RE::NiPoint3 o = sumN / sumN.Length();
				w.outwardFrom = std::format("panes ({} of {})", w.normals.size(), w.pieces.size());
				if (std::abs(o.Dot(toW)) < 0.25f) {
					RE::NiPoint3 in;
					for (const auto& sh : g_shafts) {
						if (sh.top.GetDistance(w.center) < w.size + 400.0f) {
							in += RE::NiPoint3{ sh.axis.x, sh.axis.y, 0 };
						}
					}
					if (in.Length() > 0.1f) {
						if (o.Dot(in) > 0.0f) {
							o = -o;
						}
						w.outwardFrom += ", side from the room's shafts";
					}
				}
				w.outward = o;
			} else {
				w.outward = toW;
				w.outwardFrom = "room centre (panes give no wall direction)";
			}
		}
		if (g_set.patternShadows) {
			MakeCasters();
		}
		// (8) only light shafts that daylight can reach are turned or replaced by a beam: one with no window within
		// kShaftWindowReach is the room's own haze (ELFX puts dusty shafts by the candle niches of the Windhelm Hall of the
		// Dead catacombs, a room with no window at all), and turning it to the sun made sunbeams out of a stone wall.
		// The farthest daylight shaft in the tested rooms was about 1,000 from a window (the Bannered Mare roof slats).
		{
			constexpr float kShaftWindowReach = 1500.0f;
			std::size_t     kept = 0, left = 0;
			std::erase_if(g_shafts, [&](const Shaft& a_sh) {
				const bool nearWindow = std::any_of(g_windows.begin(), g_windows.end(),
					[&](const Window& a_w) { return a_w.center.GetDistance(a_sh.top) <= kShaftWindowReach; });
				if (nearWindow) {
					++kept;
					return false;
				}
				++left;
				logger::info("  light shaft {:08X} at ({:.0f}, {:.0f}, {:.0f}): no window within {:.0f}, left as placed", a_sh.ref ? a_sh.ref->GetFormID() : 0,
					a_sh.top.x, a_sh.top.y, a_sh.top.z, kShaftWindowReach);
				g_shaftsLeft.push_back(std::format("{:08X} {} top ({:.0f}, {:.0f}, {:.0f}): no window within {:.0f}", a_sh.ref ? a_sh.ref->GetFormID() : 0,
					a_sh.ref ? ModelPath(a_sh.ref.get()) : std::string(), a_sh.top.x, a_sh.top.y, a_sh.top.z, kShaftWindowReach));
				return true;
			});
			if (left) {
				logger::info("  light shafts: {} by a window, {} with no window near (not daylight, left as placed)", kept, left);
			}
		}
		// (9) each shaft's own window (the nearest) and where our beam starts: its top moved out along the window's
		// outward direction to the window's wall
		for (auto& sh : g_shafts) {
			float best = 1e30f;
			for (std::size_t i = 0; i < g_windows.size(); ++i) {
				if (const float d = g_windows[i].center.GetDistance(sh.top); d < best) {
					best = d;
					sh.window = static_cast<int>(i);
				}
			}
			sh.start = sh.top;
			if (sh.window >= 0) {
				const auto& w = g_windows[sh.window];
				const auto  out = Outward(w);
				// (16) onto the window's wall from either side: Lux places most shaft tops outside the wall (Sleeping
				// Giant: 230 units out), and a beam from there started outside the inn (no ray hit, or straight down
				// outside the wall)
				const float push = (w.center - sh.top).Dot(out);
				sh.start = sh.top + out * push;
				logger::info("  light shaft {:08X}: window {} ({:.0f} away), beam starts at ({:.0f}, {:.0f}, {:.0f}), {:.0f} out from its top",
					sh.ref ? sh.ref->GetFormID() : 0, sh.window, best, sh.start.x, sh.start.y, sh.start.z, push > 0.0f ? push : 0.0f);
			}
		}
		// (12) groups: shafts of the same window whose starts are within kGroupReach (flat) of the group's first one
		for (std::size_t i = 0; i < g_shafts.size(); ++i) {
			auto& sh = g_shafts[i];
			int   into = -1;
			for (std::size_t k = 0; k < g_shaftGroups.size(); ++k) {
				const auto& g = g_shaftGroups[k];
				const float dx = g.seed.x - sh.start.x, dy = g.seed.y - sh.start.y;
				if (g.window == sh.window && dx * dx + dy * dy <= kGroupReach * kGroupReach) {
					into = static_cast<int>(k);
					break;
				}
			}
			if (into < 0) {
				ShaftGroup g;
				g.window = sh.window;
				g.seed = sh.start;
				g_shaftGroups.push_back(std::move(g));
				into = static_cast<int>(g_shaftGroups.size() - 1);
			}
			g_shaftGroups[into].members.push_back(i);
			sh.group = into;
		}
		for (auto& g : g_shaftGroups) {
			RE::NiPoint3 mid;
			float        top = -FLT_MAX;
			for (const auto m : g.members) {
				mid += g_shafts[m].start;
				top = std::max(top, g_shafts[m].start.z);
			}
			mid = mid / static_cast<float>(g.members.size());
			g.start = { mid.x, mid.y, top };
		}
		if (!g_shafts.empty()) {
			logger::info("  light shafts: {} in {} groups (one beam per group)", g_shafts.size(), g_shaftGroups.size());
		}
		logger::info("{:08X} '{}': {} windows, {} light shafts ({} objects with 3D, {} errors); {} building pieces made two-sided",
			a_cell->GetFormID(), a_cell->GetFullName() ? a_cell->GetFullName() : "", g_windows.size(), g_shafts.size(), with3D, errors, g_twoSided);
		if (g_set.logWindows) {
			for (const auto& t : seen) {
				logger::info("  window texture: {}", t);
			}
		}
		return true;
	}

	RE::NiColor g_sunColor{ 1.0f, 0.9f, 0.75f };

	// (15) how many shadow-casting lights the game draws: 4, or 4 + Lamplighter's second batch
	int ShadowSlots()
	{
		static int slots = -1;
		if (slots >= 0) {
			return slots;
		}
		slots = 4;
		if (HMODULE lamp = GetModuleHandleW(L"Lamplighter.dll")) {
			wchar_t path[MAX_PATH]{};
			GetModuleFileNameW(lamp, path, MAX_PATH - 1);
			const auto ini = (std::filesystem::path(path).parent_path() / L"Lamplighter.ini").wstring();
			const bool on = GetPrivateProfileIntW(L"ShadowSlots", L"bSecondShadowBatch", 1, ini.c_str()) != 0;
			const int  extra = std::clamp(static_cast<int>(GetPrivateProfileIntW(L"ShadowSlots", L"iSecondBatchSize", 4, ini.c_str())), 0, 4);
			if (on) {
				slots = 4 + extra;
			}
			logger::info("Lamplighter.dll is loaded: second shadow batch {}, {} extra; the game draws {} shadow-casting lights", on ? "on" : "off", extra, slots);
		}
		return slots;
	}

	// (14) the Dawnguard eclipse weather (DLC1Eclipse): flagged cloudy in Dawnguard.esm, but its sun shines
	bool IsEclipse(const RE::TESWeather* a_w)
	{
		static RE::TESWeather* eclipse = nullptr;
		static bool            looked = false;
		if (!looked) {
			if (auto* dh = RE::TESDataHandler::GetSingleton()) {
				eclipse = dh->LookupForm<RE::TESWeather>(0x006AEC, "Dawnguard.esm");
				looked = true;
				logger::info("Dawnguard eclipse weather (DLC1Eclipse): {}", eclipse ? std::format("{:08X}", eclipse->GetFormID()) : "not found");
			}
		}
		return a_w && a_w == eclipse;
	}

	// (10) how much sun one weather lets through, by its type flags (a weather with none of them counts as clear)
	float WeatherSun(RE::TESWeather* a_w)
	{
		if (!a_w) {
			return 1.0f;
		}
		if (IsEclipse(a_w)) {
			return 1.0f;  // (14)
		}
		using F = RE::TESWeather::WeatherDataFlag;
		const auto& fl = a_w->data.flags;
		if (fl.any(F::kRainy)) {
			return g_set.rainy;
		}
		if (fl.any(F::kSnow)) {
			return g_set.snowy;
		}
		if (fl.any(F::kCloudy)) {
			return g_set.cloudy;
		}
		return 1.0f;
	}

	// (10) the outside weather's share of the sunlight; blends from the last weather while the weather changes
	float WeatherFactor()
	{
		auto* sky = RE::Sky::GetSingleton();
		if (!sky || !sky->currentWeather) {
			return 1.0f;
		}
		const float now = WeatherSun(sky->currentWeather);
		const float pct = std::clamp(sky->currentWeatherPct, 0.0f, 1.0f);
		if (!sky->lastWeather || sky->lastWeather == sky->currentWeather || pct >= 1.0f) {
			return now;
		}
		return WeatherSun(sky->lastWeather) + (now - WeatherSun(sky->lastWeather)) * pct;
	}

	// (14) one weather's Sunlight colour (NAM0) for the time of day: t 0 sunrise .. 1 sunset, f the sun's height.
	// Morning blends the sunrise colour into the day colour as the sun climbs, the afternoon the day colour into the
	// sunset colour. Brightest channel scaled to 1: brightness stays the mod's own (strength).
	RE::NiColor WeatherSunColor(const RE::TESWeather* a_w, float a_t, float a_f)
	{
		using CT = RE::TESWeather::ColorTypes;
		using TM = RE::TESWeather::ColorTimes;
		auto col = [&](int a_time) {
			const auto& c = a_w->colorData[CT::kSunlight][a_time];
			return RE::NiColor{ c.red / 255.0f, c.green / 255.0f, c.blue / 255.0f };
		};
		const RE::NiColor edge = col(a_t < 0.5f ? TM::kSunrise : TM::kSunset);
		const RE::NiColor day = col(TM::kDay);
		const float       k = std::clamp(a_f, 0.0f, 1.0f);
		RE::NiColor       c{ edge.red + (day.red - edge.red) * k, edge.green + (day.green - edge.green) * k, edge.blue + (day.blue - edge.blue) * k };
		const float       m = std::max({ c.red, c.green, c.blue });
		if (m > 0.01f) {
			c.red /= m;
			c.green /= m;
			c.blue /= m;
		} else {
			c = { 1.0f, 0.9f, 0.75f };
		}
		return c;
	}

	// (14) the weather's sun colour, blended from the last weather while the weather changes; false: no weather
	bool SkySunColor(float a_t, float a_f, RE::NiColor& a_out, bool a_eclipseOnly)
	{
		auto* sky = RE::Sky::GetSingleton();
		if (!sky || !sky->currentWeather) {
			return false;
		}
		const float pct = std::clamp(sky->currentWeatherPct, 0.0f, 1.0f);
		const bool  blending = sky->lastWeather && sky->lastWeather != sky->currentWeather && pct < 1.0f;
		if (a_eclipseOnly && !IsEclipse(sky->currentWeather) && !(blending && IsEclipse(sky->lastWeather))) {
			return false;
		}
		const RE::NiColor now = WeatherSunColor(sky->currentWeather, a_t, a_f);
		if (!blending) {
			a_out = now;
			return true;
		}
		const RE::NiColor last = WeatherSunColor(sky->lastWeather, a_t, a_f);
		a_out = { last.red + (now.red - last.red) * pct, last.green + (now.green - last.green) * pct, last.blue + (now.blue - last.blue) * pct };
		return true;
	}

	// where the sun is: unit vector from the room towards the sun, and how strong (0 = night or rain)
	bool SunNow(RE::NiPoint3& a_toSun, float& a_strength)
	{
		auto* cal = RE::Calendar::GetSingleton();
		if (!cal) {
			return false;
		}
		const float h = cal->GetHour();
		if (h <= g_set.sunrise || h >= g_set.sunset) {
			return false;
		}
		const float t = (h - g_set.sunrise) / (g_set.sunset - g_set.sunrise);  // 0 sunrise .. 1 sunset
		const float f = std::sin(t * kPi);                                       // sun height: 0 low .. 1 noon
		const float elev = f * g_set.maxElevation * kPi / 180.0f;
		// sunrise in the east (+X), noon in the south (-Y), sunset in the west (-X)
		// in the world: sunrise in the east (+X), noon in the south (-Y), sunset in the west (-X)
		const float az = -t * kPi + g_set.northDegrees * kPi / 180.0f;
		const float wx = std::cos(elev) * std::cos(az), wy = std::cos(elev) * std::sin(az);
		// into this room's own directions (headings: 0 = +Y, clockwise)
		const float flat = std::sqrt(wx * wx + wy * wy);
		const float hRoom = std::atan2(wx, wy) - g_roomTurn;
		a_toSun = { flat * std::sin(hRoom), flat * std::cos(hRoom), std::sin(elev) };
		// fades in over the first low-sun hours and out over the last ones
		const float fade = std::clamp(f / 0.35f, 0.0f, 1.0f);
		a_strength = g_set.strength * fade * fade * (3.0f - 2.0f * fade) * WeatherFactor();
		// low sun turns orange
		const float warm = std::clamp(1.0f - f / 0.5f, 0.0f, 1.0f);
		g_sunColor = { g_set.red + (1.0f - g_set.red) * warm, g_set.green + (0.55f - g_set.green) * warm,
			g_set.blue + (0.30f - g_set.blue) * warm };
		RE::NiColor fromSky;
		if (SkySunColor(t, f, fromSky, !g_set.weatherColor)) {  // (14) every weather when asked; the eclipse always
			g_sunColor = fromSky;
		}
		if (g_set.testRed) {
			g_sunColor = { 1.0f, 0.0f, 0.0f };
		}
		return a_strength > 0.01f;
	}

	RE::NiMatrix3 LookAlong(const RE::NiPoint3& a_dir)
	{
		// the frustum light looks along the node's X axis (rotation column 0)
		RE::NiPoint3 x = a_dir;
		x.Unitize();
		RE::NiPoint3 up{ 0, 0, 1 };
		if (std::abs(x.Dot(up)) > 0.99f) {
			up = { 0, 1, 0 };
		}
		RE::NiPoint3 z = x.Cross(up);
		z.Unitize();
		RE::NiPoint3  y = z.Cross(x);
		RE::NiMatrix3 m;
		m.entry[0][0] = x.x; m.entry[1][0] = x.y; m.entry[2][0] = x.z;
		m.entry[0][1] = y.x; m.entry[1][1] = y.y; m.entry[2][1] = y.z;
		m.entry[0][2] = z.x; m.entry[1][2] = z.y; m.entry[2][2] = z.z;
		return m;
	}

	// (13) an extra window: a plain (no shadow) point light where its sunlight lands (from the beam's ray cast), a
	// soft pool of sun on the floor. Plain lights take no shadow-light slot; they count towards the lights one mesh
	// can take (raised by mods like Native Mesh Light Flicker Fix).
	void PlacePlain(Lit& a_lit, const Window& a_w, const RE::NiPoint3& a_toSun, float a_strength, RE::NiNode* a_root)
	{
		RE::NiPoint3 travel = a_lit.beam.haveReach ? a_lit.beam.reachTravel : -a_toSun;
		const float  len = travel.Length();
		if (len < 0.01f) return;
		travel = travel / len;
		const float  reach = a_lit.beam.haveReach ? std::clamp(a_lit.beam.reach, 60.0f, 2000.0f) : 250.0f;
		const RE::NiPoint3 pos = a_w.center + travel * (reach * 0.85f) + RE::NiPoint3{ 0, 0, 40.0f };
		const float  radius = std::clamp(std::max(a_w.size, 40.0f) * 2.5f * g_set.beamScale, 150.0f, 900.0f);
		const float  fade = a_strength * 0.6f;
		if (!a_lit.light) {
			auto* light = RE::NiPointLight::Create();
			if (!light) return;
			a_lit.light.reset(light);
			a_root->AttachChild(light, true);
			light->local.translate = pos;
			auto& d = light->GetLightRuntimeData();
			d.ambient = { 0, 0, 0 };
			d.diffuse = g_sunColor;
			d.radius = { radius, radius, radius };
			d.fade = fade;
			RE::NiUpdateData u{};
			light->Update(u);
			RE::ShadowSceneNode::LIGHT_CREATE_PARAMS p{};
			p.dynamic = true;
			p.shadowLight = false;
			p.portalStrict = false;
			p.affectLand = false;
			p.affectWater = true;
			p.neverFades = true;
			p.fov = 2.0f * kPi;
			p.falloff = 1.0f;
			p.nearDistance = 5.0f;
			p.depthBias = 1.0f;
			p.sceneGraphIndex = 0;
			auto* ssn = RE::BSShaderManager::State::GetSingleton().shadowSceneNode[0];
			a_lit.bsLight.reset(ssn ? ssn->AddLight(light, p) : nullptr);
			logger::info("plain sun light for an extra window at ({:.0f}, {:.0f}, {:.0f}): lands at ({:.0f}, {:.0f}, {:.0f}), radius {:.0f}",
				a_w.center.x, a_w.center.y, a_w.center.z, pos.x, pos.y, pos.z, radius);
		} else {
			a_lit.light->local.translate = pos;
			auto& d = a_lit.light->GetLightRuntimeData();
			d.fade = fade;
			d.diffuse = g_sunColor;
			d.radius = { radius, radius, radius };
			RE::NiUpdateData u{};
			a_lit.light->Update(u);
		}
	}

	void Place(Lit& a_lit, const Window& a_w, const RE::NiPoint3& a_toSun, float a_strength, RE::NiNode* a_root, const RE::NiColor* a_color = nullptr)
	{
		const RE::NiColor color = a_color ? *a_color : g_sunColor;
		const RE::NiPoint3 pos = a_w.center + a_toSun * g_set.distance;
		if (!a_lit.light) {
			auto* light = RE::NiPointLight::Create();
			if (!light) {
				return;
			}
			a_lit.light.reset(light);
			a_root->AttachChild(light, true);
			light->local.translate = pos;
			light->local.rotate = LookAlong(-a_toSun);
			auto& d = light->GetLightRuntimeData();
			d.ambient = { 0, 0, 0 };
			d.diffuse = color;
			const float reach = g_set.distance + g_set.range;
			d.radius = { reach, reach, reach };
			d.fade = a_strength;
			RE::NiUpdateData u{};
			light->Update(u);
			RE::ShadowSceneNode::LIGHT_CREATE_PARAMS p{};
			p.dynamic = true;
			p.shadowLight = true;
			p.portalStrict = false;
			p.affectLand = false;
			p.affectWater = true;
			p.neverFades = true;
			// < pi: spot (frustum) shadow light; just wide enough to cover the window
			p.fov = std::clamp(2.0f * std::atan(std::max(a_w.size, 20.0f) * g_set.beamScale / g_set.distance), 3.0f * kPi / 180.0f, 2.0f);
			p.falloff = 1.0f;
			p.nearDistance = 5.0f;  // the game's default near distance
			// (12) the game's own shadow depth bias for placed lights (1.0 when the ref has no light data: SkyrimSE.exe
			// 1.6.1170, 0x140167430 / constant at 0x141ad2870). 0 made the lit floor shadow itself (acne pattern).
			p.depthBias = 1.0f;
			p.sceneGraphIndex = 0;
			auto* ssn = RE::BSShaderManager::State::GetSingleton().shadowSceneNode[0];
			logger::info("adding a light for a window at ({:.0f}, {:.0f}, {:.0f})", a_w.center.x, a_w.center.y, a_w.center.z);
			a_lit.bsLight.reset(ssn ? ssn->AddLight(light, p) : nullptr);
			a_lit.fov = p.fov;
			logger::info("light on for a window at ({:.0f}, {:.0f}, {:.0f}), size {:.0f}, cone {:.1f} degrees [{}], strength {:.2f}",
				a_w.center.x, a_w.center.y, a_w.center.z, a_w.size, p.fov * 180.0f / kPi, a_w.texture, a_strength);
		} else {
			a_lit.light->local.translate = pos;
			a_lit.light->local.rotate = LookAlong(-a_toSun);
			a_lit.light->GetLightRuntimeData().fade = a_strength;
			a_lit.light->GetLightRuntimeData().diffuse = color;
			RE::NiUpdateData u{};
			a_lit.light->Update(u);
		}
	}

	std::atomic<bool>                     g_gameReady{ false };
	std::atomic<bool>                     g_rebuild{ false };
	std::atomic<bool>                     g_glowChanged{ false };  // (7) F1 brightness slider moved
	std::chrono::steady_clock::time_point g_readyAt;

	bool Busy()
	{
		auto* ui = RE::UI::GetSingleton();
		return !ui || ui->IsMenuOpen(RE::LoadingMenu::MENU_NAME) || ui->IsMenuOpen(RE::MainMenu::MENU_NAME);
	}

	void SetStatus(std::string a_text)
	{
		std::lock_guard l(g_statusLock);
		g_status = std::move(a_text);
	}

	void Tick()
	{
		const auto now = std::chrono::steady_clock::now();
		if (Busy() || !RE::PlayerCharacter::GetSingleton() || !RE::PlayerCharacter::GetSingleton()->Is3DLoaded()) {
			g_readyAt = now + 5s;
			return;
		}
		if (now < g_readyAt) {
			return;
		}
		if (!g_gameReady) {
			g_gameReady = true;
			logger::info("in game: started");
		}
		if (g_rebuild.exchange(false)) {
			RemoveLights();  // the cone is set when a light is made: remake them
		}
		if (!g_set.enabled) {
			if (!g_lit.empty()) {
				RemoveLights();
			}
			RestoreShafts(true);
			if (!g_casters.empty()) {
				RemoveCasters();
			}
			SetStatus("Off");
			return;
		}
		auto* player = RE::PlayerCharacter::GetSingleton();
		auto* cell = player ? player->GetParentCell() : nullptr;
		if (!cell || !cell->IsInteriorCell() || !cell->IsAttached()) {
			if (g_cell) {
				RemoveLights();
				RestoreShafts(true);
				RemoveCasters();
				g_maskPieces.clear();
				ClearShafts();
				g_windows.clear();
				g_cell = nullptr;
			}
			SetStatus("Not in an interior");
			return;
		}
		auto* loaded = cell->GetRuntimeData().loadedData;
		auto* root = loaded ? loaded->cell3D.get() : nullptr;
		if (!root) {
			return;
		}
		if (cell != g_cell) {
			RemoveLights();
			RestoreShafts(true);
			RemoveCasters();
			g_maskPieces.clear();
			ClearShafts();
			logger::info("in interior {:08X}", cell->GetFormID());
			g_cell = cell;
			g_scanTries = 0;
			g_scanned = false;
			g_windows.clear();
		}
		if (!g_scanned && g_scanTries < 10) {
			++g_scanTries;
			g_scanned = Scan(cell);
		}
		if (g_scanned && g_set.patternShadows != g_castersOn) {
			if (g_set.patternShadows) {
				MakeCasters();
			} else {
				RemoveCasters();
			}
		}

		RE::NiPoint3 toSun;
		float        strength = 0;
		std::vector<std::pair<float, std::size_t>> pick;
		const bool sunUp = SunNow(toSun, strength);
		if (sunUp && g_set.turnShafts && g_haveCompass) {
			TurnShafts(toSun);
		} else {
			RestoreShafts();
		}
		if (sunUp) {
			const auto me = player->GetPosition();
			RE::NiPoint3 flatSun{ toSun.x, toSun.y, 0 };
			flatSun.Unitize();
			for (std::size_t i = 0; i < g_windows.size(); ++i) {
				const auto& w = g_windows[i];
				const float d = w.center.GetDistance(me);
				// (12) a window lit now keeps its light until another sunny window is clearly nearer: picked again every
				// half second by distance alone, a few steps swapped the windows and the light went out and came back
				const bool litNow = std::any_of(g_lit.begin(), g_lit.end(), [&](const Lit& l) { return l.window == i; });
				if (d > g_set.nearestWindow * (litNow ? 1.1f : 1.0f)) {
					continue;
				}
				const RE::NiPoint3 out = Outward(w);
				if (out.SqrLength() < 0.25f) {
					continue;
				}
				if (out.Dot(flatSun) < (litNow ? 0.10f : 0.15f)) {
					continue;  // the sun is on the other side of the building
				}
				pick.push_back({ litNow ? d - std::max(250.0f, d * 0.25f) : d, i });
			}
			std::sort(pick.begin(), pick.end());
			const int shadowWindows = std::min(g_set.maxWindows, ShadowSlots());  // (15)
			if (pick.size() > static_cast<std::size_t>(shadowWindows + g_set.extraWindows)) {
				pick.resize(shadowWindows + g_set.extraWindows);
			}
		}
		// lights on windows no longer picked go
		auto* ssn = RE::BSShaderManager::State::GetSingleton().shadowSceneNode[0];
		for (auto it = g_lit.begin(); it != g_lit.end();) {
			const bool keep = std::any_of(pick.begin(), pick.end(), [&](const auto& p) { return p.second == it->window; });
			if (!keep) {
				RemoveBeam(it->beam);
				if (it->light) {
					if (ssn) ssn->RemoveLight(it->light.get());
					if (auto* parent = it->light->parent) parent->DetachChild2(it->light.get());
				}
				it = g_lit.erase(it);
			} else {
				++it;
			}
		}
		// (13) the nearest iMaxWindows windows get the shadow lights; the next iExtraWindows a plain light
		for (std::size_t k = 0; k < pick.size(); ++k) {
			const std::size_t i = pick[k].second;
			const bool        shadow = k < static_cast<std::size_t>(std::min(g_set.maxWindows, ShadowSlots()));
			auto it = std::find_if(g_lit.begin(), g_lit.end(), [&](const Lit& l) { return l.window == i; });
			if (it == g_lit.end()) {
				g_lit.push_back({ i, nullptr, nullptr });
				it = std::prev(g_lit.end());
				it->shadow = shadow;
			}
			if (it->shadow != shadow) {  // it moved between the shadow and the plain windows: its light is made again
				if (it->light) {
					if (ssn) ssn->RemoveLight(it->light.get());
					if (auto* parent = it->light->parent) parent->DetachChild2(it->light.get());
				}
				it->light.reset();
				it->bsLight.reset();
				it->shadow = shadow;
			}
			PlaceBeam(it->beam, g_windows[i].center, toSun, g_set.beams && strength > 0.15f && !ShaftAt(g_windows[i].center), root, cell,
				player->GetPosition().z, std::format("window ({:.0f}, {:.0f}, {:.0f})", g_windows[i].center.x, g_windows[i].center.y, g_windows[i].center.z));
			if (shadow) Place(*it, g_windows[i], toSun, strength, root);
			else PlacePlain(*it, g_windows[i], toSun, strength, root);
		}
		ShaftBeams(sunUp, toSun, strength, root, cell, player->GetPosition().z);
		const char* name = cell->GetFullName();
		std::string st = std::format("{} - {} windows found, {} lit, {} light shafts", name && *name ? name : "this interior", g_windows.size(),
			g_lit.size(), g_shafts.size());
		for (const auto& l : g_lit) {
			if (l.window < g_windows.size()) {
				const auto& w = g_windows[l.window];
				st += std::format("\n  {} window at ({:.0f}, {:.0f}, {:.0f}), {:.0f} units from you, its sunlight goes {:.0f} units",
					l.shadow ? "lit" : "extra (no shadow)", w.center.x, w.center.y, w.center.z, w.center.GetDistance(player->GetPosition()), l.beam.reach);
			}
		}
		if (strength <= 0.01f) {
			st += " (no sun now)";
		} else if (pick.empty()) {
			st += " (sun on the other side)";
		} else {
			st += std::format(" (sun {:.0f}%)", 100.0f * strength / std::max(g_set.strength, 0.01f));
		}
		SetStatus(std::move(st));
	}


	void LogTickError(std::uint32_t a_code)
	{
		static int n = 0;
		if (n++ < 10) {
			logger::error("error {:08X} in the update; lights taken away", a_code);
		}
	}

	void GuardedTick()
	{
		std::uint32_t code = 0;
		__try {
			Tick();
		} __except (EXCEPTION_EXECUTE_HANDLER) {
			code = GetExceptionCode();
		}
		if (code) {
			LogTickError(code);
		}
	}

	std::atomic<bool> g_reportQueued{ false };
	void GuardedReport();

	// Runs on the game's main thread at the end of every frame, after the frame is drawn (Main::Update+0xC26, AE ID 36564).
	// Lights and the scene graph are only changed here, never while the game's job threads are drawing.
	// ---- (11) lightning flashes when thunder is heard ---------------------------------------------------------
	std::mutex                          g_thunderLock;
	std::set<const RE::BSISoundDescriptor*> g_thunderSounds;  // descriptors that are thunder
	std::vector<std::uint32_t>          g_thunderHandles;     // handles built from them, not played yet
	std::atomic<int>                    g_thunderHeard{ 0 };  // played since the last frame
	std::atomic<std::uint32_t>          g_thunderCount{ 0 };  // (report)
	std::vector<Lit>                    g_flash;              // the flash lights showing now
	std::chrono::steady_clock::time_point g_flashStart;
	int                                 g_flashPulses = 3;

	struct SetEditorIDHook
	{
		static bool thunk(RE::BGSSoundDescriptorForm* a_form, const char* a_id)
		{
			const bool r = func(a_form, a_id);
			if (a_id && a_form && Lower(a_id).find("thunder") != std::string::npos) {
				std::lock_guard l(g_thunderLock);
				g_thunderSounds.insert(static_cast<const RE::BSISoundDescriptor*>(a_form));
			}
			return r;
		}
		static inline REL::Relocation<decltype(thunk)> func;
	};

	using GetSoundHandle_t = bool (*)(RE::BSAudioManager*, RE::BSSoundHandle&, RE::BSISoundDescriptor*, std::uint32_t);
	using Play_t = bool (*)(RE::BSSoundHandle*);
	using FadeInPlay_t = bool (*)(RE::BSSoundHandle*, std::uint16_t);
	GetSoundHandle_t g_origGetSoundHandle = nullptr;
	Play_t           g_origPlay = nullptr;
	FadeInPlay_t     g_origFadeInPlay = nullptr;

	bool HookGetSoundHandle(RE::BSAudioManager* a_mgr, RE::BSSoundHandle& a_handle, RE::BSISoundDescriptor* a_desc, std::uint32_t a_flags)
	{
		const bool r = g_origGetSoundHandle(a_mgr, a_handle, a_desc, a_flags);
		if (r && a_desc && a_handle.soundID != RE::BSSoundHandle::kInvalidID) {
			std::lock_guard l(g_thunderLock);
			if (g_thunderSounds.contains(a_desc)) {
				if (g_thunderHandles.size() > 64) {
					g_thunderHandles.erase(g_thunderHandles.begin());
				}
				g_thunderHandles.push_back(a_handle.soundID);
			}
		}
		return r;
	}

	void NotePlayed(const RE::BSSoundHandle* a_h)
	{
		if (!a_h || a_h->soundID == RE::BSSoundHandle::kInvalidID) {
			return;
		}
		std::lock_guard l(g_thunderLock);
		auto it = std::find(g_thunderHandles.begin(), g_thunderHandles.end(), a_h->soundID);
		if (it != g_thunderHandles.end()) {
			g_thunderHandles.erase(it);
			++g_thunderHeard;
			++g_thunderCount;
		}
	}

	bool HookPlay(RE::BSSoundHandle* a_h)
	{
		const bool r = g_origPlay(a_h);
		if (r) {
			NotePlayed(a_h);
		}
		return r;
	}

	bool HookFadeInPlay(RE::BSSoundHandle* a_h, std::uint16_t a_ms)
	{
		const bool r = g_origFadeInPlay(a_h, a_ms);
		if (r) {
			NotePlayed(a_h);
		}
		return r;
	}

	void InstallThunderHooks()
	{
		REL::Relocation<std::uintptr_t> vtbl{ RE::VTABLE_BGSSoundDescriptorForm[0] };
		SetEditorIDHook::func = vtbl.write_vfunc(0x33, SetEditorIDHook::thunk);
		const auto init = MH_Initialize();
		if (init != MH_OK && init != MH_ERROR_ALREADY_INITIALIZED) {
			logger::error("lightning: MinHook did not start ({}): no lightning flashes", static_cast<int>(init));
			return;
		}
		struct H
		{
			std::uintptr_t addr;
			void*          detour;
			void**         orig;
			const char*    name;
		} hooks[] = {
			{ REL::RelocationID(66404, 67666).address(), reinterpret_cast<void*>(&HookGetSoundHandle), reinterpret_cast<void**>(&g_origGetSoundHandle), "BSAudioManager::GetSoundHandle" },
			{ REL::RelocationID(66355, 67616).address(), reinterpret_cast<void*>(&HookPlay), reinterpret_cast<void**>(&g_origPlay), "BSSoundHandle::Play" },
			{ REL::RelocationID(66384, 67645).address(), reinterpret_cast<void*>(&HookFadeInPlay), reinterpret_cast<void**>(&g_origFadeInPlay), "BSSoundHandle::FadeInPlay" },
		};
		for (auto& h : hooks) {
			if (MH_CreateHook(reinterpret_cast<void*>(h.addr), h.detour, h.orig) != MH_OK || MH_EnableHook(reinterpret_cast<void*>(h.addr)) != MH_OK) {
				logger::error("lightning: could not hook {} at {:X}: no lightning flashes", h.name, h.addr);
				return;
			}
		}
		logger::info("lightning: listening for thunder sounds");
	}

	// at kDataLoaded: the weathers' own thunder sounds count too (whatever their editor IDs)
	void AddWeatherThunder()
	{
		auto* dh = RE::TESDataHandler::GetSingleton();
		if (!dh) {
			return;
		}
		std::size_t fromWeathers = 0;
		std::lock_guard l(g_thunderLock);
		for (auto* w : dh->GetFormArray<RE::TESWeather>()) {
			if (!w) {
				continue;
			}
			for (auto* snd : w->sounds) {
				if (snd && snd->type == RE::TESWeather::SoundType::kThunder) {
					if (auto* f = RE::TESForm::LookupByID<RE::BGSSoundDescriptorForm>(snd->soundFormID)) {
						fromWeathers += g_thunderSounds.insert(static_cast<const RE::BSISoundDescriptor*>(f)).second ? 1 : 0;
					}
				}
			}
		}
		logger::info("lightning: {} thunder sounds ({} more from the weathers' thunder lists)", g_thunderSounds.size(), fromWeathers);
	}

	void RemoveFlash()
	{
		auto* ssn = RE::BSShaderManager::State::GetSingleton().shadowSceneNode[0];
		for (auto& l : g_flash) {
			if (l.light) {
				if (ssn) {
					ssn->RemoveLight(l.light.get());
				}
				if (auto* parent = l.light->parent) {
					parent->DetachChild2(l.light.get());
				}
			}
		}
		g_flash.clear();
	}

	// brightness of the flash t seconds after it starts: 2 or 3 quick flickers, each one fading out
	float FlashLevel(float a_t)
	{
		static const float kAt[3] = { 0.0f, 0.16f, 0.36f };
		static const float kPeak[3] = { 1.0f, 0.55f, 0.85f };
		float v = 0;
		for (int i = 0; i < g_flashPulses; ++i) {
			const float d = a_t - kAt[i];
			if (d >= 0 && d < 0.12f) {
				v = std::max(v, kPeak[i] * (1.0f - d / 0.12f));
			}
		}
		return v;
	}

	// every frame, main thread
	void FlashFrame()
	{
		const int heard = g_thunderHeard.exchange(0);
		auto*     player = RE::PlayerCharacter::GetSingleton();
		auto*     cell = player ? player->GetParentCell() : nullptr;
		auto*     loaded = cell ? cell->GetRuntimeData().loadedData : nullptr;
		auto*     root = loaded ? loaded->cell3D.get() : nullptr;
		const bool can = g_set.enabled && g_set.lightning && g_gameReady && !Busy() && cell && cell == g_cell && cell->IsInteriorCell() && root &&
		                 !g_windows.empty();
		if (!can) {
			if (!g_flash.empty()) {
				RemoveFlash();
			}
			return;
		}
		const auto now = std::chrono::steady_clock::now();
		if (heard > 0) {
			g_flashStart = now;
			g_flashPulses = 2 + static_cast<int>(GetTickCount() % 2);
			if (g_set.logWindows) {
				logger::info("lightning: thunder heard, the windows flash");
			}
			if (g_flash.empty()) {
				// the windows nearest you (any side: lightning lights the whole sky)
				std::vector<std::pair<float, std::size_t>> pick;
				const auto me = player->GetPosition();
				for (std::size_t i = 0; i < g_windows.size(); ++i) {
					const float d = g_windows[i].center.GetDistance(me);
					if (d <= g_set.nearestWindow) {
						pick.push_back({ d, i });
					}
				}
				std::sort(pick.begin(), pick.end());
				const std::size_t n = std::min<std::size_t>(pick.size(), std::max(1, g_set.maxWindows));
				for (std::size_t k = 0; k < n; ++k) {
					g_flash.push_back({ pick[k].second, nullptr, nullptr });
				}
			}
		}
		if (g_flash.empty()) {
			return;
		}
		const float t = std::chrono::duration<float>(now - g_flashStart).count();
		if (t > 0.6f) {
			RemoveFlash();
			return;
		}
		static const RE::NiColor kFlash{ 0.82f, 0.88f, 1.0f };
		const float level = g_set.lightningStrength * FlashLevel(t);
		for (auto& l : g_flash) {
			if (l.window >= g_windows.size()) {
				continue;
			}
			const auto& w = g_windows[l.window];
			RE::NiPoint3 out = Outward(w);  // (12) the window's own outward side
			if (out.Length() < 0.5f) {
				out = { 0, 1, 0 };
			}
			out.Unitize();
			RE::NiPoint3 toFlash = out + RE::NiPoint3{ 0, 0, 0.9f };  // high in the sky outside that window
			toFlash.Unitize();
			Place(l, w, toFlash, std::max(level, 0.0f), root, &kFlash);
		}
	}

	void GuardedFlash()
	{
		__try {
			FlashFrame();
		} __except (EXCEPTION_EXECUTE_HANDLER) {
			static int n = 0;
			if (n++ < 5) {
				logger::error("error {:08X} in the lightning flash", GetExceptionCode());
			}
		}
	}

	// ---- sunlight first in the shadow-light slots (version 5) -------------------------------------------------
	// How the game picks its shadow-casting lights (SkyrimSE.exe 1.6.1170, checked in the disassembly): every frame
	// the renderer (ids 107137 and 52729) walks ShadowSceneNode::activeShadowLights (+0x148) IN ORDER and gives a
	// shadow map (mask channel 0-3, BSShadowLight +0x520) to the first 4 lights that pass the visibility test; every
	// later light gets none (+0x520 stays 255) and is not drawn. New lights are added at the end of that list, so
	// with ELFX Shadows (which turns most room lights into shadow lights) the room's own lights fill the 4 slots and
	// the sun never gets one. Here our sun lights are moved to the front, and the other shadow lights follow nearest
	// to the camera first: when there are more than 4, the ones that miss out are the farthest away.
	void SunFirst()
	{
		if (!g_set.enabled || !g_set.sunFirst || (g_lit.empty() && g_flash.empty())) {
			return;
		}
		auto* ssn = RE::BSShaderManager::State::GetSingleton().shadowSceneNode[0];
		if (!ssn) {
			return;
		}
		auto& arr = ssn->GetRuntimeData().activeShadowLights;
		if (arr.size() < 2) {
			return;
		}
		std::vector<RE::NiPointer<RE::BSShadowLight>> mine, others;
		mine.reserve(arr.size());
		others.reserve(arr.size());
		for (auto& l : arr) {
			const bool isMine = l && (std::any_of(g_lit.begin(), g_lit.end(), [&](const Lit& a) { return a.bsLight.get() == l.get(); }) ||
			                          std::any_of(g_flash.begin(), g_flash.end(), [&](const Lit& a) { return a.bsLight.get() == l.get(); }));
			(isMine ? mine : others).push_back(l);
		}
		if (mine.empty()) {
			return;
		}
		RE::NiPoint3 cam{};
		if (auto* pc = RE::PlayerCamera::GetSingleton(); pc && pc->cameraRoot) {
			cam = pc->cameraRoot->world.translate;
		}
		auto dist = [&](const RE::NiPointer<RE::BSShadowLight>& a) {
			return (a && a->light) ? a->light->world.translate.GetSquaredDistance(cam) : FLT_MAX;
		};
		// (12) the lights that had a slot keep it until another is much nearer (0.6 of the distance): sorted nearest-first
		// every frame, the Lux lights that missed out changed as the camera moved, so Lux's lights blinked
		static std::set<const RE::BSShadowLight*> slotted;
		auto rank = [&](const RE::NiPointer<RE::BSShadowLight>& a) {
			const float d = dist(a);
			return slotted.contains(a.get()) ? d * 0.36f : d;
		};
		std::stable_sort(others.begin(), others.end(), [&](const auto& a, const auto& b) { return rank(a) < rank(b); });
		{
			const std::size_t all = static_cast<std::size_t>(ShadowSlots());
			const std::size_t freeSlots = mine.size() < all ? all - mine.size() : 0;
			slotted.clear();
			for (std::size_t k = 0; k < others.size() && k < freeSlots; ++k) {
				slotted.insert(others[k].get());
			}
		}
		bool changed = false;
		std::size_t i = 0;
		for (auto* list : { &mine, &others }) {
			for (auto& l : *list) {
				if (arr[static_cast<std::uint32_t>(i)].get() != l.get()) {
					arr[static_cast<std::uint32_t>(i)] = l;
					changed = true;
				}
				++i;
			}
		}
		static std::size_t lastOthers = SIZE_MAX;
		if (changed && g_set.logWindows && others.size() != lastOthers) {
			lastOthers = others.size();
			logger::info("shadow lights: {} of ours put first, {} others after them (nearest first); the game draws {}",
				mine.size(), others.size(), ShadowSlots());
		}
	}

	struct MainUpdateHook
	{
		static void thunk()
		{
			func();
			GuardedFlash();  // (11) before SunFirst, so a new flash light gets a shadow slot this frame
			SunFirst();
			static bool logged = false;
			if (!logged) {
				logged = true;
				logger::info("updates run at the end of each frame on the main thread (thread {})", GetCurrentThreadId());
			}
			static auto next = std::chrono::steady_clock::now();
			const auto  now = std::chrono::steady_clock::now();
			if (g_reportQueued.exchange(false)) {
				GuardedReport();
			}
			if (g_glowChanged.exchange(false)) {
				// (7) main thread, every frame (the menu is open, so it shows while dragging)
				for (auto& l : g_lit) {
					SetBeamGlow(l.beam.mesh.get());
				}
				for (auto& g : g_shaftGroups) {
					SetBeamGlow(g.beam.mesh.get());
				}
			}
			if (now >= next) {
				next = now + 500ms;
				GuardedTick();
			}
		}
		static inline REL::Relocation<decltype(thunk)> func;
	};

	bool InstallMainUpdateHook()
	{
		REL::Relocation<std::uintptr_t> target{ REL::RelocationID(35565, 36564), REL::Relocate(0x748, 0xC26) };
		if (*reinterpret_cast<const std::uint8_t*>(target.address()) != 0xE8) {
			logger::error("Main::Update call not found at {:X}: mod stays off", target.address());
			return false;
		}
		SKSE::AllocTrampoline(14);
		MainUpdateHook::func = SKSE::GetTrampoline().write_call<5>(target.address(), MainUpdateHook::thunk);
		logger::info("hooked the end of Main::Update");
		return true;
	}

	// ---- F1 menu ----
	void WriteIni(const wchar_t* a_key, const std::wstring& a_value) { WritePrivateProfileStringW(L"General", a_key, a_value.c_str(), kIniPath); }
	std::wstring F(float a_v) { return std::format(L"{:.2f}", a_v); }


	// ---- room report (F1 "Save room report") ----
	std::string P3(const RE::NiPoint3& p) { return std::format("({:.1f}, {:.1f}, {:.1f})", p.x, p.y, p.z); }

	std::string FileOf(const RE::TESForm* f)
	{
		if (!f) {
			return "-";
		}
		const auto* first = f->GetFile(0);
		const auto* last = f->GetFile(-1);
		std::string out = first ? std::string(first->GetFilename()) : std::string("(made in game)");
		if (last && last != first) {
			out += " > " + std::string(last->GetFilename());
		}
		return out;
	}

	std::string FormText(const RE::TESForm* f)
	{
		if (!f) {
			return "none";
		}
		const char* ed = f->GetFormEditorID();
		const char* nm = f->GetName();
		return std::format("{:08X} {} '{}' '{}' [{}]", f->GetFormID(), RE::FormTypeToString(f->GetFormType()), ed ? ed : "", nm ? nm : "",
			FileOf(f));
	}

	std::string ModelOf(const RE::TESForm* f)
	{
		auto* m = f ? f->As<RE::TESModel>() : nullptr;
		const char* p = m ? m->GetModel() : nullptr;
		return p ? p : "";
	}

	void WriteShape(std::ofstream& o, RE::BSGeometry* g, int depth)
	{
		std::string pad(depth * 2, ' ');
		auto&       rd = g->GetGeometryRuntimeData();
		auto*       sp = rd.shaderProperty.get();
		auto*       ap = rd.alphaProperty.get();
		o << pad << "shape '" << (g->name.c_str() ? g->name.c_str() : "") << "' " << g->GetRTTI()->GetName() << " bound " << P3(g->worldBound.center)
		  << " r " << std::format("{:.1f}", g->worldBound.radius) << (g->GetFlags().any(RE::NiAVObject::Flag::kHidden) ? " HIDDEN" : "");
		if (auto* tri = netimmerse_cast<RE::BSTriShape*>(g)) {
			o << " verts " << tri->GetTrishapeRuntimeData().vertexCount << " tris " << tri->GetTrishapeRuntimeData().triangleCount
			  << (rd.rendererData && rd.rendererData->rawVertexData ? " (vertex copy kept)" : " (no vertex copy)");
		}
		o << "\n";
		if (sp) {
			o << pad << "  shader " << sp->GetRTTI()->GetName() << std::format(" flags {:016X}", sp->flags.underlying())
			  << (sp->flags.all(RE::BSShaderProperty::EShaderPropertyFlag::kCastShadows) ? " castShadows" : "")
			  << (sp->flags.all(RE::BSShaderProperty::EShaderPropertyFlag::kTwoSided) ? " twoSided" : "");
			if (auto* lit = netimmerse_cast<RE::BSLightingShaderProperty*>(sp)) {
				if (auto* mat = static_cast<RE::BSLightingShaderMaterialBase*>(lit->material)) {
					o << " feature " << static_cast<int>(mat->GetFeature()) << "\n";
					if (mat->textureSet) {
						static const char* slot[] = { "diffuse", "normal", "glow/skin", "height", "env", "envmask", "multilayer", "backlight" };
						for (std::uint32_t t = 0; t < 8; ++t) {
							const char* path = mat->textureSet->GetTexturePath(static_cast<RE::BSTextureSet::Texture>(t));
							if (path && *path) {
								o << pad << "    " << slot[t] << ": " << path << "\n";
							}
						}
					}
				} else {
					o << "\n";
				}
			} else if (auto* eff = netimmerse_cast<RE::BSEffectShaderProperty*>(sp)) {
				auto* mat = static_cast<RE::BSEffectShaderMaterial*>(eff->material);
				o << "\n" << pad << "    effect texture: " << (mat ? mat->sourceTexturePath.c_str() : "") << "\n";
			} else {
				o << "\n";
			}
		}
		if (ap) {
			o << pad << "  alpha " << std::format("flags {:04X} threshold {} blend {} test {}", ap->alphaFlags, ap->alphaThreshold, ap->GetAlphaBlending(),
								   ap->GetAlphaTesting())
			  << "\n";
		}
		const auto tex = Lower(TextureOf(g));
		if (!tex.empty() && IsWindowTexture(tex)) {
			o << pad << "  >> counted as WINDOW\n";
		}
	}

	void WriteNode(std::ofstream& o, RE::NiAVObject* a_obj, int depth, int& budget)
	{
		if (!a_obj || budget-- <= 0) {
			return;
		}
		if (auto* g = a_obj->AsGeometry()) {
			WriteShape(o, g, depth);
			return;
		}
		if (auto* n = a_obj->AsNode()) {
			o << std::string(depth * 2, ' ') << "node '" << (n->name.c_str() ? n->name.c_str() : "") << "' " << n->GetRTTI()->GetName()
			  << (n->GetFlags().any(RE::NiAVObject::Flag::kHidden) ? " HIDDEN" : "") << "\n";
			for (auto& c : n->GetChildren()) {
				WriteNode(o, c.get(), depth + 1, budget);
			}
		}
	}

	std::string WriteReport()
	{
		auto* player = RE::PlayerCharacter::GetSingleton();
		auto* cell = player ? player->GetParentCell() : nullptr;
		if (!cell) {
			return "No room: not in game";
		}
		auto dir = SKSE::log::log_directory();
		if (!dir) {
			return "Could not find the Documents folder";
		}
		*dir /= "SunThroughWindows Reports";
		std::error_code ec;
		std::filesystem::create_directories(*dir, ec);
		const auto  now = std::chrono::system_clock::now();
		const auto  tt = std::chrono::system_clock::to_time_t(now);
		std::tm     tmv{};
		localtime_s(&tmv, &tt);
		const char* ed = cell->GetFormEditorID();
		std::string name = std::format("Room {} {:04}-{:02}-{:02} {:02}-{:02}-{:02}.txt", ed && *ed ? ed : std::format("{:08X}", cell->GetFormID()),
			tmv.tm_year + 1900, tmv.tm_mon + 1, tmv.tm_mday, tmv.tm_hour, tmv.tm_min, tmv.tm_sec);
		const auto    path = *dir / name;
		std::ofstream o(path);
		if (!o) {
			return "Could not write " + path.string();
		}

		o << "SunThroughWindows " << STW_VERSION << " room report\n";
		o << "game " << REL::Module::get().version().string() << "\n\n";

		o << "== SETTINGS ==\n";
		o << std::format("enabled {} windows {} strength {:.2f} beamScale {:.2f} distance {:.0f} range {:.0f} sunHeight {:.0f} sunrise {:.1f} sunset {:.1f}\n",
			g_set.enabled, g_set.maxWindows, g_set.strength, g_set.beamScale, g_set.distance, g_set.range, g_set.maxElevation, g_set.sunrise, g_set.sunset);
		o << std::format("windowRange {:.0f} merge {:.0f} north {:.0f} colour {:.2f} {:.2f} {:.2f} wallsBlock {} turnShafts {} testRed {}\n",
			g_set.nearestWindow, g_set.mergeDistance, g_set.northDegrees, g_set.red, g_set.green, g_set.blue, g_set.wallsBlock, g_set.turnShafts, g_set.testRed);
		o << "window words:";
		for (auto& w : g_set.words) o << " [" << w << "]";
		o << "\nskip words:";
		for (auto& w : g_set.skipWords) o << " [" << w << "]";
		o << "\nshaft words:";
		for (auto& w : g_set.shaftWords) o << " [" << w << "]";
		o << "\n\n";

		o << "== TIME AND SUN ==\n";
		auto* cal = RE::Calendar::GetSingleton();
		o << "game hour " << (cal ? std::format("{:.2f}", cal->GetHour()) : "?") << "\n";
		RE::NiPoint3 toSun;
		float        strength = 0;
		const bool   up = SunNow(toSun, strength);
		o << "sun up " << up << " toward sun " << P3(toSun) << std::format(" strength {:.2f}", strength) << "\n";
		if (auto* sky = RE::Sky::GetSingleton()) {
			o << "weather " << FormText(sky->currentWeather) << "\n";
			if (sky->currentWeather) {
				o << std::format("weather flags 0x{:02X} (1 pleasant, 2 cloudy, 4 rainy, 8 snow), last ", sky->currentWeather->data.flags.underlying())
				  << FormText(sky->lastWeather) << std::format(", change {:.2f}, sun let through {:.2f}\n", sky->currentWeatherPct, WeatherFactor());
			{
				std::lock_guard l(g_thunderLock);
				o << std::format("lightning {} (brightness {:.2f}): {} thunder sounds known, thunder heard {} times this session\n",
					g_set.lightning ? "on" : "off", g_set.lightningStrength, g_thunderSounds.size(), g_thunderCount.load());
			}
			}
		}
		o << "\n";

		o << "== ROOM ==\n";
		o << "cell " << FormText(cell) << " interior " << cell->IsInteriorCell() << "\n";
		if (auto* loc = cell->GetLocation()) {
			o << "location " << FormText(loc) << "\n";
		}
		o << "player at " << P3(player->GetPosition()) << std::format(" facing {:.1f} deg (Z angle)", player->GetAngleZ() * 180.0f / kPi) << "\n";
		if (auto* cam = RE::PlayerCamera::GetSingleton(); cam && cam->cameraRoot) {
			const auto& r = cam->cameraRoot->world.rotate;
			o << "camera at " << P3(cam->cameraRoot->world.translate) << " looking " << P3({ r.entry[0][1], r.entry[1][1], r.entry[2][1] }) << "\n";
		}
		// what is in the middle of the screen: the game camera's centre line against every shape's triangles
		if (auto* cam = RE::Main::WorldRootCamera()) {
			const auto   eye = cam->world.translate;
			const auto&  r = cam->world.rotate;
			RE::NiPoint3 fwd{ r.entry[0][0], r.entry[1][0], r.entry[2][0] };  // a camera looks along its X axis
			fwd.Unitize();
			o << "game camera at " << P3(eye) << " looking " << P3(fwd) << "\n";
			struct Hit
			{
				float              t;      // distance to the hit (or to the bound centre when the shape has no triangle copy)
				bool               exact;  // hit a triangle
				RE::TESObjectREFR* ref;
				RE::BSGeometry*    geo;
			};
			std::vector<Hit> hits;
			auto rayTri = [&](const RE::NiPoint3& a, const RE::NiPoint3& b, const RE::NiPoint3& c, float& t) {
				const RE::NiPoint3 e1 = b - a, e2 = c - a;
				const RE::NiPoint3 p = fwd.Cross(e2);
				const float        det = e1.Dot(p);
				if (std::abs(det) < 1e-6f) return false;
				const float        inv = 1.0f / det;
				const RE::NiPoint3 s0 = eye - a;
				const float        u = s0.Dot(p) * inv;
				if (u < 0.0f || u > 1.0f) return false;
				const RE::NiPoint3 q = s0.Cross(e1);
				const float        v = fwd.Dot(q) * inv;
				if (v < 0.0f || u + v > 1.0f) return false;
				t = e2.Dot(q) * inv;
				return t > 1.0f;
			};
			cell->ForEachReference([&](RE::TESObjectREFR* ref) {
				auto* root = ref ? ref->Get3D() : nullptr;
				if (!root || ref == player) {
					return RE::BSContainer::ForEachResult::kContinue;
				}
				RE::BSVisit::TraverseScenegraphGeometries(root, [&](RE::BSGeometry* g) {
					const auto& bd = g->worldBound;
					const auto  d = bd.center - eye;
					const float tc = d.Dot(fwd);
					if (bd.radius <= 0.0f || tc < -bd.radius || (d - fwd * tc).Length() > bd.radius) {
						return RE::BSVisit::BSVisitControl::kContinue;  // the line misses its bounds
					}
					auto* tri = netimmerse_cast<RE::BSTriShape*>(g);
					auto* rd = g->GetGeometryRuntimeData().rendererData;
					if (tri && rd && rd->rawVertexData && rd->rawIndexData) {
						auto          desc = g->GetGeometryRuntimeData().vertexDesc;
						std::uint64_t raw = 0;
						std::memcpy(&raw, &desc, sizeof(raw));
						const auto size = static_cast<std::uint32_t>(raw & 0xF) * 4;
						const auto nv = tri->GetTrishapeRuntimeData().vertexCount;
						const auto nt = tri->GetTrishapeRuntimeData().triangleCount;
						auto vert = [&](std::uint16_t i) {
							RE::NiPoint3 p;
							std::memcpy(&p.x, rd->rawVertexData + static_cast<std::size_t>(i) * size, 12);
							return g->world * p;
						};
						float best = FLT_MAX;
						for (std::uint32_t k = 0; k < nt && size >= 12; ++k) {
							const std::uint16_t i0 = rd->rawIndexData[k * 3], i1 = rd->rawIndexData[k * 3 + 1], i2 = rd->rawIndexData[k * 3 + 2];
							if (i0 >= nv || i1 >= nv || i2 >= nv) continue;
							float t;
							if (rayTri(vert(i0), vert(i1), vert(i2), t) && t < best) best = t;
						}
						if (best < FLT_MAX) {
							hits.push_back({ best, true, ref, g });
						}
					} else {
						hits.push_back({ std::max(tc, 0.0f), false, ref, g });
					}
					return RE::BSVisit::BSVisitControl::kContinue;
				});
				return RE::BSContainer::ForEachResult::kContinue;
			});
			std::sort(hits.begin(), hits.end(), [](const Hit& a, const Hit& b) { return a.exact != b.exact ? a.exact : a.t < b.t; });
			o << "\nIN THE MIDDLE OF THE SCREEN (shapes the centre line really hits, nearest first; then shapes with no triangle copy "
				 "whose bounds it passes):\n";
			for (std::size_t i = 0; i < hits.size() && i < 25; ++i) {
				const auto& h = hits[i];
				o << std::format("  {} {:.0f} units away: ", h.exact ? "HIT" : "near", h.t) << FormText(h.ref) << " model "
				  << ModelOf(h.ref->GetBaseObject()) << "\n";
				WriteShape(o, h.geo, 2);
			}
			o << "\n";
		}
		if (auto* pick = RE::CrosshairPickData::GetSingleton()) {
			auto t = pick->GetActiveTarget().get();
			o << "crosshair on: " << (t ? FormText(t.get()) + " base " + FormText(t->GetBaseObject()) + " model " + ModelOf(t->GetBaseObject()) : std::string("nothing")) << "\n";
		}
		o << "\n";

		o << "== DOORS (to work out the building's real compass) ==\n";
		cell->ForEachReference([&](RE::TESObjectREFR* r) {
			if (!r) return RE::BSContainer::ForEachResult::kContinue;
			auto* tp = r->extraList.GetByType<RE::ExtraTeleport>();
			if (!tp || !tp->teleportData) return RE::BSContainer::ForEachResult::kContinue;
			auto other = tp->teleportData->linkedDoor.get();
			o << "door " << FormText(r) << " at " << P3(r->GetPosition()) << std::format(" angleZ {:.1f}", r->GetAngleZ() * 180.0f / kPi) << "\n";
			o << "  arrive at " << P3(tp->teleportData->position) << std::format(" rotZ {:.1f}", tp->teleportData->rotation.z * 180.0f / kPi) << "\n";
			if (other) {
				auto* ws = other->GetWorldspace();
				auto* oc = other->GetParentCell();
				o << "  leads to " << FormText(other.get()) << " at " << P3(other->GetPosition())
				  << std::format(" angleZ {:.1f}", other->GetAngleZ() * 180.0f / kPi) << " in " << (ws ? FormText(ws) : FormText(oc)) << "\n";
				if (ws) {
					const float d = (other->GetAngleZ() - r->GetAngleZ()) * 180.0f / kPi;
					o << std::format("  suggested compass (outside door angle - inside door angle): {:.1f}\n", std::fmod(d + 540.0f, 360.0f) - 180.0f);
				}
			}
			return RE::BSContainer::ForEachResult::kContinue;
		});
		o << "\n";

		o << "room compass used: " << g_roomTurnFrom << "\n\n";
		o << "window pattern shadows: " << (g_set.patternShadows ? "on" : "off") << ", " << g_casters.size() << " casters made for "
		  << g_maskPieces.size() << " window pieces with a mask, alpha template " << (g_alphaTemplate ? "found" : "none") << "\n";
		for (const auto& mp : g_maskPieces) {
			o << "  mask " << mp.mask << "\n";
		}
		o << "\n";
		o << "== WINDOWS FOUND ==\n";
		o << "room centre " << P3(g_roomCenter) << "\n";
		for (std::size_t i = 0; i < g_windows.size(); ++i) {
			const auto& w = g_windows[i];
			const RE::NiPoint3 out = Outward(w);
			RE::NiPoint3 flat{ toSun.x, toSun.y, 0 };
			flat.Unitize();
			const bool lit = std::any_of(g_lit.begin(), g_lit.end(), [&](const Lit& l) { return l.window == i; });
			o << std::format("window {} at {} size {:.0f} outward {} (from {}; room centre says {}) sun-facing {:.2f} distance {:.0f} lit {}\n", i,
				P3(w.center), w.size, P3(out), w.outwardFrom, P3(CentreOutward(w)), out.Dot(flat), w.center.GetDistance(player->GetPosition()), lit);
			for (const auto& pc : w.pieces) o << "  piece " << pc << "\n";
		}
		o << "\n== MY LIGHTS ==\n";
		for (const auto& l : g_lit) {
			if (!l.light) continue;
			const auto& d = l.light->GetLightRuntimeData();
			const auto& r = l.light->world.rotate;
			o << std::format("window {} light at {} pointing {} cone {:.1f} radius {:.0f} fade {:.2f} colour {:.2f} {:.2f} {:.2f} added {}\n", l.window,
				P3(l.light->world.translate), P3({ r.entry[0][0], r.entry[1][0], r.entry[2][0] }), l.fov * 180.0f / kPi, d.radius.x, d.fade, d.diffuse.red,
				d.diffuse.green, d.diffuse.blue, l.bsLight != nullptr);
		}

		o << "\n== SHADOW-CASTING LIGHTS THE GAME HAS NOW (it draws at most 4) ==\n";
		if (auto* ssn = RE::BSShaderManager::State::GetSingleton().shadowSceneNode[0]) {
			auto& rd = ssn->GetRuntimeData();
			o << "active lights " << rd.activeLights.size() << ", active shadow lights " << rd.activeShadowLights.size() << "\n";
			for (auto& sl : rd.activeShadowLights) {
				if (!sl || !sl->light) continue;
				auto* nl = sl->light.get();
				const bool mine = std::any_of(g_lit.begin(), g_lit.end(), [&](const Lit& l) { return l.light.get() == nl; });
				o << "  " << (mine ? "MINE " : "") << "at " << P3(nl->world.translate) << std::format(" radius {:.0f}", nl->GetLightRuntimeData().radius.x)
				  << " parent '" << (nl->parent && nl->parent->name.c_str() ? nl->parent->name.c_str() : "") << "'\n";
			}
		}

		o << "\n== LIGHT SHAFTS ==\n";
		for (const auto& sh : g_shafts) {
			o << FormText(sh.ref.get()) << " model " << ModelOf(sh.ref->GetBaseObject()) << " top " << P3(sh.top) << " axis " << P3(sh.axis)
			  << " turned " << sh.turned << " hidden " << sh.hidden;
			if (sh.window >= 0 && sh.window < static_cast<int>(g_windows.size())) {
				RE::NiPoint3 toSun;
				float        str = 0;
				std::string  f = "sun down";
				if (SunNow(toSun, str)) {
					RE::NiPoint3 flat{ toSun.x, toSun.y, 0 };
					flat.Unitize();
					f = std::format("sun-facing {:.2f}", Outward(g_windows[sh.window]).Dot(flat));
				}
				o << " window " << sh.window << " beam start " << P3(sh.start) << " " << f;
			} else {
				o << " no window";
			}
			o << " group " << sh.group << "\n";
		}
		o << "\n== LIGHT SHAFT GROUPS (one beam of ours each) ==\n";
		for (std::size_t k = 0; k < g_shaftGroups.size(); ++k) {
			const auto& g = g_shaftGroups[k];
			o << std::format("group {} window {} shafts {} beam start {} beam {} reach {:.0f} length {:.0f}", k, g.window, g.members.size(), P3(g.start),
				g.beam.Showing() ? "showing" : (g.beam.mesh ? "hidden" : "none"), g.beam.reach, g.beam.length);
			if (g.beam.mesh) {
				o << " travel " << P3(g.beam.travel);
			}
			o << "\n";
		}
		o << "\n== LIGHT SHAFTS LEFT AS PLACED (not turned, no beam of ours: they never move) ==\n";
		if (g_shaftsLeft.empty()) {
			o << "none\n";
		}
		for (const auto& s : g_shaftsLeft) {
			o << s << "\n";
		}
		o << "\n== MY WINDOW BEAMS ==\n";
		for (const auto& l : g_lit) {
			o << std::format("window {} beam {} reach {:.0f} length {:.0f}", l.window, l.beam.Showing() ? "showing" : (l.beam.mesh ? "hidden" : "none"),
				l.beam.reach, l.beam.length);
			if (l.beam.mesh) {
				o << " travel " << P3(l.beam.travel);
			}
			o << "\n";
		}

		o << "\n== PLACED LIGHTS (LIGH) ==\n";
		cell->ForEachReference([&](RE::TESObjectREFR* r) {
			auto* base = r ? r->GetBaseObject() : nullptr;
			auto* lg = base ? base->As<RE::TESObjectLIGH>() : nullptr;
			if (!lg) return RE::BSContainer::ForEachResult::kContinue;
			const auto fl = lg->data.flags.underlying();
			const char* kind = (fl & (1u << 10)) ? "SPOT SHADOW" : (fl & (1u << 11)) ? "HEMI SHADOW" : (fl & (1u << 12)) ? "OMNI SHADOW" : "no shadow";
			o << FormText(r) << " base " << FormText(lg) << " at " << P3(r->GetPosition()) << std::format(" radius {} fov {:.0f} ", lg->data.radius, lg->data.fov)
			  << kind << (r->IsDisabled() ? " DISABLED" : "") << "\n";
			return RE::BSContainer::ForEachResult::kContinue;
		});

		o << "\n== EVERY OBJECT IN THE ROOM, WITH ITS 3D (shapes, shaders, textures) ==\n";
		std::vector<RE::NiPointer<RE::TESObjectREFR>> refs;
		cell->ForEachReference([&](RE::TESObjectREFR* r) {
			if (r) refs.emplace_back(r);
			return RE::BSContainer::ForEachResult::kContinue;
		});
		for (auto& r : refs) {
			auto* base = r->GetBaseObject();
			o << "\nREF " << FormText(r.get()) << "\n  base " << FormText(base) << "\n  model " << ModelOf(base) << "\n  at " << P3(r->GetPosition())
			  << " angle " << P3(r->GetAngle()) << (r->IsDisabled() ? " DISABLED" : "") << (r->IsDeleted() ? " DELETED" : "") << "\n";
			auto* root = r->Get3D();
			if (!root) {
				o << "  (no 3D loaded)\n";
				continue;
			}
			o << "  3D scale " << root->world.scale << " bound " << P3(root->worldBound.center) << " r " << root->worldBound.radius << "\n";
			int budget = 400;
			WriteNode(o, root, 1, budget);
		}

		o << "\n== PLUGINS (load order) ==\n";
		if (auto* dh = RE::TESDataHandler::GetSingleton()) {
			for (auto* f : dh->files) {
				if (f && f->compileIndex != 0xFF) {
					o << std::format("{:02X} {:03X} {}\n", f->compileIndex, f->smallFileCompileIndex, f->GetFilename());
				}
			}
		}
		o.close();
		logger::info("room report saved: {}", path.string());
		return "Saved: " + path.string();
	}

	std::mutex  g_reportLock;
	std::string g_reportStatus;

	void GuardedReport()
	{
		std::string msg;
		try {
			msg = WriteReport();
		} catch (const std::exception& e) {
			msg = std::string("Report failed: ") + e.what();
		}
		RE::SendHUDMessage::ShowHUDMessage(msg.starts_with("Saved") ? "Sun Through Windows: room report saved" : "Sun Through Windows: report failed", nullptr, false);
		std::lock_guard l(g_reportLock);
		g_reportStatus = msg;
	}

	void __stdcall Render()
	{
		using namespace ImGuiMCP;
		{
			std::lock_guard l(g_statusLock);
			TextWrapped("%s", g_status.c_str());
		}
		SeparatorText("Settings");
		if (Checkbox("Sunlight through windows", &g_set.enabled)) {
			WriteIni(L"bEnabled", g_set.enabled ? L"1" : L"0");
		}
		if (SliderInt("Windows lit at once", &g_set.maxWindows, 1, ShadowSlots())) {
			WriteIni(L"iMaxWindows", std::to_wstring(g_set.maxWindows));
		}
		TextDisabled(ShadowSlots() > 4 ? "With Lamplighter's second shadow batch the game draws up to 8 shadow-casting lights; torches use some of them." :
		                                 "The game draws at most 4 shadow-casting lights in all (8 with Lamplighter); ELFX and torches use some of them.");
		if (SliderInt("Extra sunny windows (no shadow)", &g_set.extraWindows, 0, 24)) {
			WriteIni(L"iExtraWindows", std::to_wstring(g_set.extraWindows));
		}
		TextDisabled("More windows get a light beam and a soft sunlight without the window shadow. Needs Lamplighter, Native Mesh Light Flicker Fix or Light Limit Fix: without one, walls and floors can flicker.");
		if (SliderFloat("Brightness", &g_set.strength, 0.2f, 4.0f, "%.2f")) {
			WriteIni(L"fStrength", F(g_set.strength));
		}
		if (SliderFloat("Beam size (x window)", &g_set.beamScale, 0.5f, 3.0f, "%.2f")) {
			WriteIni(L"fBeamScale", F(g_set.beamScale));
			g_rebuild = true;
		}
		if (Checkbox("Turn the light shafts with the sun", &g_set.turnShafts)) {
			WriteIni(L"bTurnLightShafts", g_set.turnShafts ? L"1" : L"0");
		}
		if (Checkbox("Light beams from sunlit windows", &g_set.beams)) {
			WriteIni(L"bLightBeams", g_set.beams ? L"1" : L"0");
		}
		TextDisabled("A dusty light beam from each sunlit window down to where its sunlight lands.");
		if (SliderFloat("Light beam steepness (degrees)", &g_set.beamSteep, 0.0f, 89.0f, "%.0f")) {
			WriteIni(L"fBeamSteepness", F(g_set.beamSteep));
			// (7) the next update aims the beams at the new angle (it notices the changed direction itself)
		}
		if (SliderFloat("Light beam brightness", &g_set.beamGlow, 0.05f, 2.0f, "%.2f")) {
			WriteIni(L"fBeamGlow", F(g_set.beamGlow));
			g_glowChanged = true;  // (7) set in place on the beams showing now, at the end of this frame (they used to vanish)
		}
		if (Checkbox("Sunlight gets a shadow slot first", &g_set.sunFirst)) {
			WriteIni(L"bSunFirst", g_set.sunFirst ? L"1" : L"0");
		}
		TextDisabled("The game draws only 4 shadow-casting lights. With this on, the sun takes its slots first and the");
		TextDisabled("lights farthest from you miss out. Matters with ELFX Shadows and other mods that add shadow lights.");
		if (Checkbox("Window pattern in the sunlight", &g_set.patternShadows)) {
			WriteIni(L"bWindowPatternShadows", g_set.patternShadows ? L"1" : L"0");
		}
		TextDisabled("The window's frame and lead lines show in its patch of sunlight (windows with a pattern mask).");
		TextDisabled("Each room's compass comes from its door to the outside; this turns all rooms a bit more.");
		if (SliderFloat("Turn the compass (degrees)", &g_set.northDegrees, -180.0f, 180.0f, "%.0f")) {
			WriteIni(L"fNorthDegrees", F(g_set.northDegrees));
		}
		TextDisabled("If the sun comes in on the wrong side of a building, turn the compass.");
		SeparatorText("Weather");
		if (Checkbox("Sun colour from the weather", &g_set.weatherColor)) {
			WriteIni(L"bSunColorFromWeather", g_set.weatherColor ? L"1" : L"0");
		}
		TextDisabled("The window light takes the colour of the weather's own sunlight (the Dawnguard eclipse always does).");
		TextDisabled("How much sunlight comes in by the weather outside (0 = none, 1 = like a clear day).");
		if (SliderFloat("Cloudy", &g_set.cloudy, 0.0f, 1.0f, "%.2f")) {
			WriteIni(L"fCloudySun", F(g_set.cloudy));
		}
		if (SliderFloat("Rain", &g_set.rainy, 0.0f, 1.0f, "%.2f")) {
			WriteIni(L"fRainSun", F(g_set.rainy));
		}
		if (SliderFloat("Snow", &g_set.snowy, 0.0f, 1.0f, "%.2f")) {
			WriteIni(L"fSnowSun", F(g_set.snowy));
		}
		if (Checkbox("Lightning flashes when thunder is heard", &g_set.lightning)) {
			WriteIni(L"bLightning", g_set.lightning ? L"1" : L"0");
		}
		TextDisabled("Only thunder you can hear in the room flashes the windows (needs a mod with interior thunder).");
		if (SliderFloat("Lightning brightness", &g_set.lightningStrength, 0.2f, 8.0f, "%.2f")) {
			WriteIni(L"fLightning", F(g_set.lightningStrength));
		}
		SeparatorText("Room report");
		TextWrapped("If the sun does not come through a room's windows (modded or unusual windows): put a window in the middle of the screen, then save (no crosshair needed). "
					"The report records the room, its windows, every object's 3D and textures, doors, lights and settings.");
		if (Button("Save room report")) {
			{
				std::lock_guard l(g_reportLock);
				g_reportStatus = "Saving...";
			}
			g_reportQueued = true;
		}
		{
			std::lock_guard l(g_reportLock);
			if (!g_reportStatus.empty()) {
				TextWrapped("%s", g_reportStatus.c_str());
			}
		}
		SeparatorText("Test");
		Checkbox("Show my lights in red", &g_set.testRed);
		TextDisabled("Only this mod's light turns red; ELFX's own light beams stay as they are. Not saved.");
	}

	void RegisterMenu()
	{
		if (!SKSEMenuFramework::IsInstalled()) {
			logger::info("SKSE Menu Framework not installed: no F1 menu page");
			return;
		}
		SKSEMenuFramework::SetSection("Sun Through Windows");
		SKSEMenuFramework::AddSectionItem("Settings", Render);
		logger::info("page added to the F1 menu");
	}

	void OnMessage(SKSE::MessagingInterface::Message* a_msg)
	{
		switch (a_msg->type) {
		case SKSE::MessagingInterface::kPostLoadGame:
		case SKSE::MessagingInterface::kNewGame:
			g_readyAt = std::chrono::steady_clock::now() + 5s;
			break;
		case SKSE::MessagingInterface::kPreLoadGame:
			g_gameReady = false;
			// sent on the main thread before the load starts: take the lights away now
			RemoveLights();
			RemoveFlash();
			RemoveCasters();
			g_maskPieces.clear();
			g_alphaTemplate.reset();
			ClearShafts();  // the 3D is about to go: nothing to put back
			g_windows.clear();
			g_cell = nullptr;
			break;
		case SKSE::MessagingInterface::kDataLoaded:
			AddWeatherThunder();
			RegisterMenu();
			break;
		default:
			break;
		}
	}
}

SKSEPluginLoad(const SKSE::LoadInterface* a_skse)
{
	SKSE::Init(a_skse);
	logger::info("SunThroughWindows {} loading; game runtime {}", STW_VERSION, REL::Module::get().version().string());
	LoadSettings();
	if (!InstallMainUpdateHook()) {
		return true;
	}
	InstallThunderHooks();  // (11) before the plugins load: the sound editor IDs are read as they load
	SKSE::GetMessagingInterface()->RegisterListener(OnMessage);
	return true;
}
