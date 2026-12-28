#include "UiRenderer.h"
#include "windows.h"
#include "cstring"
#include "cstdio"
#include "cmath"
#include "algorithm"

static ImU32 toU32(const ImVec4& c)
{
	return ImGui::ColorConvertFloat4ToU32(c);
}

static ImVec4 hexColor(unsigned int rgb, float alpha = 1.0f)
{
	float r = ((rgb >> 16) & 0xFF) / 255.0f;
	float g = ((rgb >> 8) & 0xFF) / 255.0f;
	float b = (rgb & 0xFF) / 255.0f;
	return ImVec4(r, g, b, alpha);
}

static std::string getFileBasename(const std::string& path)
{
	size_t pos = path.find_last_of("\\/");
	if (pos == std::string::npos)
	{
		return path;
	}
	return path.substr(pos + 1);
}

UiRenderer::UiRenderer()
{
	fontRegular = nullptr;
	fontBold = nullptr;
	fontSmall = nullptr;
	fontTitle = nullptr;
	fontHero = nullptr;
	fontGrid = nullptr;
	uiScale = 1.0f;
	currentThemeName = "dark";
	originalScalePercent = 0;
	modalOpen = false;
	modalRequiredFirstRun = false;
	modalTab = 0;
	editAddrIndex = 0;
	std::memset(labelBuf, 0, sizeof(labelBuf));
	std::memset(cityBuf, 0, sizeof(cityBuf));
	std::memset(streetBuf, 0, sizeof(streetBuf));
	std::memset(houseBuf, 0, sizeof(houseBuf));
	cityDropdownOpen = false;
	streetDropdownOpen = false;
	houseDropdownOpen = false;
	housesLoading = false;
	selectedDayIndex = 0;
	testOutageFeedbackUntil = 0;
	testRestoreFeedbackUntil = 0;
	testChangeFeedbackUntil = 0;
	applyTheme("dark");
}

float UiRenderer::sc(float v) const
{
	return std::floor(v * uiScale + 0.5f);
}

void UiRenderer::initFonts(ImGuiIO& io, float dpiScale)
{
	uiScale = (dpiScale >= 0.75f && dpiScale <= 3.0f) ? dpiScale : 1.0f;

	static const ImWchar ranges[] =
	{
		0x0020, 0x00FF, // Basic Latin + Latin Supplement
		0x0400, 0x052F, // Cyrillic + Ukrainian (І, і, Ї, ї, Є, є, Ґ, ґ)
		0x2010, 0x2026, // Dashes, quotes, ellipsis
		0
	};

	ImFontConfig cfg;
	cfg.OversampleH = 3;
	cfg.OversampleV = 2;
	cfg.PixelSnapH = true;

	const char* regPath = "C:\\Windows\\Fonts\\segoeui.ttf";
	const char* boldPath = "C:\\Windows\\Fonts\\segoeuib.ttf";

	float szRegular = std::floor(17.0f * uiScale + 0.5f);
	float szSmall = std::floor(15.0f * uiScale + 0.5f);
	float szTitle = std::floor(22.0f * uiScale + 0.5f);
	float szHero = std::floor(28.0f * uiScale + 0.5f);
	float szGrid = std::floor(14.0f * uiScale + 0.5f);

	if (GetFileAttributesA(regPath) != INVALID_FILE_ATTRIBUTES)
	{
		fontRegular = io.Fonts->AddFontFromFileTTF(regPath, szRegular, &cfg, ranges);
		fontSmall = io.Fonts->AddFontFromFileTTF(regPath, szSmall, &cfg, ranges);
		fontGrid = io.Fonts->AddFontFromFileTTF(regPath, szGrid, &cfg, ranges);
	}
	if (GetFileAttributesA(boldPath) != INVALID_FILE_ATTRIBUTES)
	{
		fontBold = io.Fonts->AddFontFromFileTTF(boldPath, szRegular, &cfg, ranges);
		fontTitle = io.Fonts->AddFontFromFileTTF(boldPath, szTitle, &cfg, ranges);
		fontHero = io.Fonts->AddFontFromFileTTF(boldPath, szHero, &cfg, ranges);
	}

	if (!fontRegular)
	{
		fontRegular = io.Fonts->AddFontDefault();
	}
	if (!fontSmall) fontSmall = fontRegular;
	if (!fontGrid) fontGrid = fontSmall;
	if (!fontBold) fontBold = fontRegular;
	if (!fontTitle) fontTitle = fontBold;
	if (!fontHero) fontHero = fontTitle;
}

void UiRenderer::applyTheme(const std::string& themeName)
{
	currentThemeName = (themeName == "light") ? "light" : "dark";
	bool light = (currentThemeName == "light");

	if (!light)
	{
		// Modern Dark (Deep midnight-indigo + glass-tinted cards + vibrant accents)
		palette.bgPage = hexColor(0x080b12);
		palette.bgCard = hexColor(0x101624);
		palette.bgSubtle = hexColor(0x0c111c);
		palette.bgElevated = hexColor(0x182135);
		palette.bgHover = hexColor(0x1f2b44);
		palette.textMain = hexColor(0xf8fafc);
		palette.textSecondary = hexColor(0xcbd5e1);
		palette.textMuted = hexColor(0x8295b0);
		palette.border = hexColor(0x1e2a40);
		palette.yellow = hexColor(0xffca28);
		palette.yellowHover = hexColor(0xf5b800);
		palette.outageBg = hexColor(0x24190c);
		palette.outageBorder = hexColor(0xb45309);
		palette.outageText = hexColor(0xfef3c7);
		palette.okBg = hexColor(0x09221a);
		palette.okBorder = hexColor(0x059669);
		palette.okText = hexColor(0xd1fae5);
		palette.slotOff = hexColor(0x283347);
		palette.slotOn = hexColor(0x0d2b22);
		palette.slotMaybe = hexColor(0x283244);
		palette.slotIcon = hexColor(0xf8fafc);
		palette.currentHour = hexColor(0x38bdf8);
		palette.currentHourBg = hexColor(0x0f2942);
		palette.syncBg = hexColor(0x10203a);
		palette.syncBorder = hexColor(0x2563eb);
		palette.syncText = hexColor(0xbae6fd);
		palette.errorBg = hexColor(0x301118);
		palette.errorBorder = hexColor(0xbe123c);
		palette.errorText = hexColor(0xfecdd3);
		palette.pillBg = hexColor(0x122640);
		palette.pillBorder = hexColor(0x0284c7);
		palette.pillText = hexColor(0x7dd3fc);
		palette.pillOffBg = hexColor(0x33200b);
		palette.pillOffBorder = hexColor(0xd97706);
		palette.pillOffText = hexColor(0xfde68a);
	}
	else
	{
		// Modern Light
		palette.bgPage = hexColor(0xeef2f7);
		palette.bgCard = hexColor(0xffffff);
		palette.bgSubtle = hexColor(0xf6f8fb);
		palette.bgElevated = hexColor(0xedf1f7);
		palette.bgHover = hexColor(0xe2e8f0);
		palette.textMain = hexColor(0x0f172a);
		palette.textSecondary = hexColor(0x334155);
		palette.textMuted = hexColor(0x64748b);
		palette.border = hexColor(0xd8e0eb);
		palette.yellow = hexColor(0xffd426);
		palette.yellowHover = hexColor(0xf2c511);
		palette.outageBg = hexColor(0xfffbeb);
		palette.outageBorder = hexColor(0xf59e0b);
		palette.outageText = hexColor(0x78350f);
		palette.okBg = hexColor(0xecfdf5);
		palette.okBorder = hexColor(0x34d399);
		palette.okText = hexColor(0x064e3b);
		palette.slotOff = hexColor(0xe2e8f0);
		palette.slotOn = hexColor(0xd1fae5);
		palette.slotMaybe = hexColor(0xe2e8f0);
		palette.slotIcon = hexColor(0x1e293b);
		palette.currentHour = hexColor(0x0284c7);
		palette.currentHourBg = hexColor(0xe0f2fe);
		palette.syncBg = hexColor(0xeff6ff);
		palette.syncBorder = hexColor(0x93c5fd);
		palette.syncText = hexColor(0x1e40af);
		palette.errorBg = hexColor(0xfef2f2);
		palette.errorBorder = hexColor(0xfca5a5);
		palette.errorText = hexColor(0x991b1b);
		palette.pillBg = hexColor(0xe0f2fe);
		palette.pillBorder = hexColor(0x7dd3fc);
		palette.pillText = hexColor(0x0369a1);
		palette.pillOffBg = hexColor(0xfef3c7);
		palette.pillOffBorder = hexColor(0xfcd34d);
		palette.pillOffText = hexColor(0x92400e);
	}

	if (ImGui::GetCurrentContext() == nullptr)
	{
		return;
	}

	ImGuiStyle& st = ImGui::GetStyle();
	st.WindowRounding = 0.0f;
	st.ChildRounding = 12.0f * uiScale;
	st.FrameRounding = 8.0f * uiScale;
	st.PopupRounding = 10.0f * uiScale;
	st.ScrollbarRounding = 8.0f * uiScale;
	st.GrabRounding = 6.0f * uiScale;
	st.WindowBorderSize = 0.0f;
	st.ChildBorderSize = 1.0f;
	st.FrameBorderSize = 1.0f;
	st.PopupBorderSize = 1.0f;
	st.WindowPadding = ImVec2(std::floor(20.0f * uiScale), std::floor(16.0f * uiScale));
	st.FramePadding = ImVec2(std::floor(10.0f * uiScale), std::floor(7.0f * uiScale));
	st.ItemSpacing = ImVec2(std::floor(10.0f * uiScale), std::floor(9.0f * uiScale));
	st.ScrollbarSize = std::floor(12.0f * uiScale);
	st.GrabMinSize = std::floor(10.0f * uiScale);

	st.Colors[ImGuiCol_WindowBg] = palette.bgPage;
	st.Colors[ImGuiCol_ChildBg] = palette.bgCard;
	st.Colors[ImGuiCol_PopupBg] = palette.bgCard;
	st.Colors[ImGuiCol_Border] = palette.border;
	st.Colors[ImGuiCol_Text] = palette.textMain;
	st.Colors[ImGuiCol_TextDisabled] = palette.textMuted;
	st.Colors[ImGuiCol_FrameBg] = palette.bgSubtle;
	st.Colors[ImGuiCol_FrameBgHovered] = palette.bgHover;
	st.Colors[ImGuiCol_FrameBgActive] = palette.bgElevated;
	st.Colors[ImGuiCol_Button] = palette.bgCard;
	st.Colors[ImGuiCol_ButtonHovered] = palette.bgHover;
	st.Colors[ImGuiCol_ButtonActive] = palette.bgElevated;
	st.Colors[ImGuiCol_Header] = palette.bgElevated;
	st.Colors[ImGuiCol_HeaderHovered] = palette.bgHover;
	st.Colors[ImGuiCol_HeaderActive] = palette.bgElevated;
	st.Colors[ImGuiCol_CheckMark] = palette.yellow;
	st.Colors[ImGuiCol_ModalWindowDimBg] = ImVec4(0.02f, 0.03f, 0.06f, 0.72f);
	st.Colors[ImGuiCol_ScrollbarBg] = palette.bgSubtle;
	st.Colors[ImGuiCol_ScrollbarGrab] = palette.border;
	st.Colors[ImGuiCol_ScrollbarGrabHovered] = palette.textMuted;
}

void UiRenderer::queueTheme(const std::string& themeName)
{
	if (!themeName.empty()) pendingThemeName = themeName;
}

void UiRenderer::reapplyCurrentTheme()
{
	applyTheme(currentThemeName);
}

const ThemePalette& UiRenderer::getPalette() const
{
	return palette;
}

void UiRenderer::setConfigPathDisplay(const std::string& pathUtf8)
{
	configPathDisplay = pathUtf8;
}

void UiRenderer::setSyncStatus(const std::string& stage, const std::string& message)
{
	syncStage = stage;
	syncMessage = message;
}

void UiRenderer::onDirectoryLoaded(const std::string& regionId, bool ok, const AddressDirectory& dir)
{
	if (ok && dir.loaded)
	{
		dirCache[regionId] = dir;
		if (dirStatusRegion == regionId)
		{
			dirStatusState = "ready";
		}
	}
	else if (dirStatusRegion == regionId)
	{
		dirStatusState = "error";
	}
}

void UiRenderer::onHousesLoaded(bool ok, const std::vector<std::string>& houses, const std::map<std::string, HouseGroupEntry>& groups, const ScheduleData& currentData)
{
	housesLoading = false;
	if (ok)
	{
		housesList = houses;
		housesGroups = groups;
		updateDetectedGroupsFromHouse(currentData);
	}
}

void UiRenderer::onScheduleRefreshed(const ScheduleData& data)
{
	if (data.days.empty())
	{
		selectedDayIndex = 0;
		return;
	}
	for (size_t i = 0; i < data.days.size(); i++)
	{
		if (data.days[i].isToday)
		{
			selectedDayIndex = (int)i;
			return;
		}
	}
	if (selectedDayIndex >= (int)data.days.size())
	{
		selectedDayIndex = 0;
	}
}

void UiRenderer::drawLightningBolt(ImDrawList* dl, ImVec2 center, float s, ImU32 color) const
{
	ImVec2 top(center.x + 0.08f * s, center.y - 0.44f * s);
	ImVec2 midLeft(center.x - 0.32f * s, center.y + 0.05f * s);
	ImVec2 innerLeft(center.x - 0.03f * s, center.y + 0.05f * s);
	ImVec2 bot(center.x - 0.08f * s, center.y + 0.44f * s);
	ImVec2 midRight(center.x + 0.32f * s, center.y - 0.05f * s);
	ImVec2 innerRight(center.x + 0.03f * s, center.y - 0.05f * s);

	// Slight 0.02*s overlap along the shared diagonal eliminates any AA hairline seam
	ImVec2 seamL(innerLeft.x + 0.015f * s, innerLeft.y + 0.015f * s);
	ImVec2 seamR(innerRight.x - 0.015f * s, innerRight.y - 0.015f * s);
	dl->AddQuadFilled(top, innerRight, seamL, midLeft, color);
	dl->AddQuadFilled(seamR, midRight, bot, innerLeft, color);
}

void UiRenderer::drawSlotIcon(ImDrawList* dl, ImVec2 center, float size, const std::string& state) const
{
	ImU32 fg = toU32(palette.slotIcon);
	ImU32 yel = toU32(palette.yellow);

	if (state == "no")
	{
		drawLightningBolt(dl, center, size * 0.90f, fg);
		float r = size * 0.35f;
		ImVec2 a(center.x - r, center.y - r);
		ImVec2 b(center.x + r, center.y + r);
		// Cutout shadow line in slot background color for crisp slash separation
		dl->AddLine(ImVec2(a.x + 0.8f, a.y - 0.8f), ImVec2(b.x + 0.8f, b.y - 0.8f), toU32(palette.slotOff), 3.6f);
		dl->AddLine(a, b, fg, 1.9f);
	}
	else if (state == "first" || state == "second")
	{
		drawLightningBolt(dl, center, size * 0.92f, yel);
	}
	else if (state == "maybe" || state == "mfirst" || state == "msecond")
	{
		drawLightningBolt(dl, center, size * 0.88f, toU32(palette.textMuted));
	}
}

void UiRenderer::drawLogoBadge(ImDrawList* dl, ImVec2 pos, float size) const
{
	ImVec2 tl(std::floor(pos.x), std::floor(pos.y));
	ImVec2 br(tl.x + std::floor(size), tl.y + std::floor(size));
	float rad = std::floor(size * 0.24f);
	dl->AddRectFilled(tl, br, toU32(hexColor(0x161d2b)), rad);
	if (currentThemeName != "light")
	{
		dl->AddRect(tl, br, toU32(hexColor(0x2a364d)), rad, 0, 1.0f);
	}
	drawLightningBolt(dl, ImVec2((tl.x + br.x) * 0.5f, (tl.y + br.y) * 0.5f), size * 0.65f, toU32(palette.yellow));
}

std::string UiRenderer::getActiveDisplayMode(const ScheduleData& data, const AddressProfile& profile) const
{
	if (!data.hasMultipleGroups || data.groups.size() <= 1)
	{
		return "all";
	}
	if (profile.displayGroupMode == "all" || profile.displayGroupMode.empty())
	{
		return "all";
	}
	for (size_t i = 0; i < data.groups.size(); i++)
	{
		if (data.groups[i].groupKey == profile.displayGroupMode)
		{
			return profile.displayGroupMode;
		}
	}
	return "all";
}

std::vector<GroupSchedule> UiRenderer::getVisibleGroupSchedules(const ScheduleData& data, const AddressProfile& profile, const DaySchedule& day) const
{
	std::string mode = getActiveDisplayMode(data, profile);
	if (mode == "all")
	{
		return day.groupSchedules;
	}
	std::vector<GroupSchedule> out;
	for (size_t i = 0; i < day.groupSchedules.size(); i++)
	{
		if (day.groupSchedules[i].groupKey == mode)
		{
			out.push_back(day.groupSchedules[i]);
		}
	}
	if (out.empty() && !day.groupSchedules.empty())
	{
		out.push_back(day.groupSchedules[0]);
	}
	return out;
}

TransitionInfo UiRenderer::getEffectiveTransition(const ScheduleData& data, const AddressProfile& profile) const
{
	std::string mode = getActiveDisplayMode(data, profile);
	if (mode != "all")
	{
		auto it = data.transitionsByGroup.find(mode);
		if (it != data.transitionsByGroup.end())
		{
			return it->second;
		}
	}
	return data.nextTransition;
}

void UiRenderer::updateDetectedGroupsFromHouse(const ScheduleData& data)
{
	editCfg.ensureAtLeastOneAddress();
	AddressProfile& curAddr = editCfg.addresses[(size_t)editAddrIndex];
	std::string h = ScheduleProcessor::trim(houseBuf);
	detectedGroups.clear();

	auto it = housesGroups.find(h);
	if (it == housesGroups.end() && !h.empty())
	{
		std::string lh = ScheduleProcessor::toLowerUtf8(h);
		for (auto k = housesGroups.begin(); k != housesGroups.end(); ++k)
		{
			if (ScheduleProcessor::toLowerUtf8(k->first) == lh)
			{
				it = k;
				break;
			}
		}
	}

	if (it != housesGroups.end() && !it->second.groups.empty())
	{
		detectedGroups = it->second.groups;
		curAddr.fallbackGroup = detectedGroups[0].groupKey;
	}
	else if (data.hasMultipleGroups && data.house == h && data.street == ScheduleProcessor::trim(streetBuf))
	{
		detectedGroups = data.groups;
	}
}

void UiRenderer::triggerHousesIfReady(const UiCallbacks& cb)
{
	editCfg.ensureAtLeastOneAddress();
	const AddressProfile& curAddr = editCfg.addresses[(size_t)editAddrIndex];
	RegionInfo reg = ScheduleProcessor::getRegionById(curAddr.region);
	std::string c = reg.hasCity ? ScheduleProcessor::trim(cityBuf) : reg.fixedCity;
	std::string s = ScheduleProcessor::trim(streetBuf);
	if (s.empty() || (reg.hasCity && c.empty()))
	{
		return;
	}
	std::string key = reg.id + "||" + c + "||" + s;
	if (housesLoadedKey == key)
	{
		return;
	}
	housesLoadedKey = key;
	housesLoading = true;
	housesList.clear();
	housesGroups.clear();
	if (cb.onRequestHouses)
	{
		cb.onRequestHouses(reg.id, c, s);
	}
}

void UiRenderer::commitBuffersToEditAddress()
{
	editCfg.ensureAtLeastOneAddress();
	if (editAddrIndex < 0 || editAddrIndex >= (int)editCfg.addresses.size())
	{
		editAddrIndex = 0;
	}
	AddressProfile& curAddr = editCfg.addresses[(size_t)editAddrIndex];
	RegionInfo curReg = ScheduleProcessor::getRegionById(curAddr.region);
	curAddr.label = ScheduleProcessor::trim(labelBuf);
	curAddr.city = curReg.hasCity ? ScheduleProcessor::trim(cityBuf) : curReg.fixedCity;
	curAddr.street = ScheduleProcessor::trim(streetBuf);
	curAddr.house = ScheduleProcessor::trim(houseBuf);
	if (detectedGroups.size() <= 1 && !detectedGroups.empty())
	{
		curAddr.displayGroupMode = "all";
		curAddr.notifyGroupMode = "all";
		curAddr.restoreNotifyGroupMode = "all";
	}
}

void UiRenderer::syncBuffersFromEditAddress(const std::map<std::string, ScheduleData>& schedulesById, const UiCallbacks& cb)
{
	editCfg.ensureAtLeastOneAddress();
	if (editAddrIndex < 0 || editAddrIndex >= (int)editCfg.addresses.size())
	{
		editAddrIndex = 0;
	}
	const AddressProfile& curAddr = editCfg.addresses[(size_t)editAddrIndex];
	std::memset(labelBuf, 0, sizeof(labelBuf));
	std::memset(cityBuf, 0, sizeof(cityBuf));
	std::memset(streetBuf, 0, sizeof(streetBuf));
	std::memset(houseBuf, 0, sizeof(houseBuf));

	strncpy_s(labelBuf, curAddr.label.c_str(), sizeof(labelBuf) - 1);
	strncpy_s(cityBuf, curAddr.city.c_str(), sizeof(cityBuf) - 1);
	strncpy_s(streetBuf, curAddr.street.c_str(), sizeof(streetBuf) - 1);
	strncpy_s(houseBuf, curAddr.house.c_str(), sizeof(houseBuf) - 1);

	cityDropdownOpen = false;
	streetDropdownOpen = false;
	houseDropdownOpen = false;
	housesLoadedKey.clear();
	housesList.clear();
	housesGroups.clear();

	auto sit = schedulesById.find(curAddr.id);
	if (sit != schedulesById.end() && sit->second.hasMultipleGroups)
	{
		detectedGroups = sit->second.groups;
	}
	else
	{
		detectedGroups.clear();
	}

	dirStatusRegion = curAddr.region;
	if (dirCache.find(curAddr.region) != dirCache.end() && dirCache[curAddr.region].loaded)
	{
		dirStatusState = "ready";
	}
	else
	{
		dirStatusState = "loading";
		if (cb.onRequestDirectory)
		{
			cb.onRequestDirectory(curAddr.region, false);
		}
	}

	if (!curAddr.street.empty())
	{
		triggerHousesIfReady(cb);
	}
}

void UiRenderer::openSettingsModal(const AppSettings& currentCfg, const std::map<std::string, ScheduleData>& schedulesById, bool requiredFirstRun, const UiCallbacks& cb, bool addNewAddressImmediately)
{
	modalOpen = true;
	modalRequiredFirstRun = requiredFirstRun;
	modalTab = 0;
	editCfg = currentCfg;
	editCfg.ensureAtLeastOneAddress();
	originalLang = currentCfg.language;
	originalTheme = currentCfg.theme;
	originalScalePercent = currentCfg.uiScalePercent;

	if (addNewAddressImmediately)
	{
		AddressProfile np;
		np.id = editCfg.generateNextAddressId();
		np.region = editCfg.activeAddress().region;
		np.city = editCfg.activeAddress().city;
		editCfg.addresses.push_back(np);
		editAddrIndex = (int)editCfg.addresses.size() - 1;
	}
	else
	{
		editAddrIndex = editCfg.activeAddressIndex;
		if (editAddrIndex < 0 || editAddrIndex >= (int)editCfg.addresses.size())
		{
			editAddrIndex = 0;
		}
	}

	testOutageFeedbackUntil = 0;
	testRestoreFeedbackUntil = 0;
	testChangeFeedbackUntil = 0;

	if (cb.onModalOpenChanged)
	{
		cb.onModalOpenChanged(true);
	}

	syncBuffersFromEditAddress(schedulesById, cb);
}

bool UiRenderer::isModalOpen() const
{
	return modalOpen;
}

void UiRenderer::renderFooter(const AppSettings& cfg, const AddressProfile& profile, const ScheduleData& data, const Translator& tr)
{
	ImGui::Spacing();
	ImGui::PushFont(fontSmall);
	std::string left = std::string(tr.get("footerLastSync")) + " " + (data.fetchedAtDisplay.empty() ? u8"—" : data.fetchedAtDisplay);
	ImGui::TextColored(palette.textMuted, "%s", left.c_str());

	std::string right = std::string(tr.get("footerAutoRefresh")) + " " + std::to_string(cfg.refreshMinutes) + " " + tr.get("unitMin");
	if (profile.notificationsEnabled)
	{
		right += std::string(" | ") + tr.get("footerNotifyOn") + " " + std::to_string(profile.notifyMinutesBefore) + " " + tr.get("unitMin");
	}
	else
	{
		right += std::string(" | ") + tr.get("footerNotifyOff");
	}
	if (cfg.minimizeToTray) right += std::string(" | ") + tr.get("footerTrayOn");
	if (cfg.autoStart) right += std::string(" | ") + tr.get("footerAutoStartOn");

	float rw = ImGui::CalcTextSize(right.c_str()).x;
	float rx = ImGui::GetWindowContentRegionMax().x - rw;
	if (rx > ImGui::GetCursorPosX() + 10.0f)
	{
		ImGui::SameLine();
		ImGui::SetCursorPosX(rx);
	}
	ImGui::TextColored(palette.textMuted, "%s", right.c_str());
	ImGui::PopFont();
}

void UiRenderer::drawCardShadow(ImDrawList* dl, ImVec2 tl, ImVec2 br, float rounding) const
{
	if (currentThemeName == "light")
	{
		dl->AddRectFilled(ImVec2(tl.x, tl.y + sc(3.0f)), ImVec2(br.x, br.y + sc(4.0f)), IM_COL32(15, 23, 42, 16), rounding);
	}
}

void UiRenderer::drawDonutChart(ImDrawList* dl, ImVec2 center, float radius, float thickness, float onRatio, ImU32 onCol, ImU32 offCol) const
{
	const float pi = 3.14159265f;
	const float startAngle = -pi * 0.5f;
	const int segs = 48;

	// Background full ring (OFF)
	dl->PathClear();
	dl->PathArcTo(center, radius, 0.0f, pi * 2.0f, segs);
	dl->PathStroke(offCol, ImDrawFlags_Closed, thickness);

	// Foreground arc (ON)
	if (onRatio > 0.005f)
	{
		float clamped = onRatio > 0.999f ? 0.999f : onRatio;
		float endAngle = startAngle + clamped * pi * 2.0f;
		int arcSegs = std::max(6, (int)(segs * clamped));
		dl->PathClear();
		dl->PathArcTo(center, radius, startAngle, endAngle, arcSegs);
		dl->PathStroke(onCol, 0, thickness);
	}
}

void UiRenderer::renderModernSidebar(const AppSettings& cfg, const std::map<std::string, ScheduleData>& schedulesById, const Translator& tr, bool hasConfig, const UiCallbacks& cb)
{
	ImGui::PushStyleColor(ImGuiCol_ChildBg, palette.bgCard);
	ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(sc(14.0f), sc(14.0f)));
	ImGui::BeginChild("##mod_sidebar", ImVec2(-1.0f, -1.0f), true, ImGuiWindowFlags_NoScrollbar);

	ImDrawList* dl = ImGui::GetWindowDrawList();
	float sbW = ImGui::GetContentRegionAvail().x;

	// === BRAND ===
	ImVec2 brandPos = ImGui::GetCursorScreenPos();
	float brandStartY = ImGui::GetCursorPosY();
	float logoSz = sc(36.0f);
	drawLogoBadge(dl, brandPos, logoSz);

	ImGui::PushFont(fontTitle);
	float titleH = ImGui::CalcTextSize("DTEK Monitor").y;
	ImGui::SetCursorPos(ImVec2(ImGui::GetCursorPosX() + logoSz + sc(10.0f), brandStartY + std::floor((logoSz - titleH) * 0.5f)));
	ImGui::TextUnformatted("DTEK Monitor");
	ImGui::PopFont();

	ImGui::SetCursorPosY(brandStartY + logoSz + sc(10.0f));
	ImGui::Separator();
	ImGui::Dummy(ImVec2(0, sc(6.0f)));

	// Reserve space at bottom for quick controls (Theme, Site, Settings)
	float btnH = ImGui::GetFrameHeight() + sc(2.0f);
	float footerReserve = btnH * 2.0f + sc(26.0f);
	float listH = ImGui::GetContentRegionAvail().y - footerReserve;
	if (listH < sc(120.0f)) listH = sc(120.0f);

	// === ADDRESSES LIST ===
	ImGui::BeginChild("##mod_sb_list", ImVec2(-1.0f, listH), false);
	ImGui::PushFont(fontGrid);
	ImGui::TextColored(palette.textMuted, "%s (%zu)", tr.get("sidebarAddresses"), cfg.addresses.size());
	ImGui::PopFont();
	ImGui::Spacing();

	float availW = ImGui::GetContentRegionAvail().x;
	ImDrawList* ldl = ImGui::GetWindowDrawList();

	for (size_t i = 0; i < cfg.addresses.size(); i++)
	{
		const AddressProfile& p = cfg.addresses[i];
		bool active = ((int)i == cfg.activeAddressIndex);

		auto sit = schedulesById.find(p.id);
		bool hasData = (sit != schedulesById.end() && sit->second.ok);
		bool isOff = false;
		std::string subLine = tr.get("sidebarLoading");
		std::string queueBadge;
		float onRatio = 0.0f;

		if (hasData)
		{
			const ScheduleData& sd = sit->second;
			TransitionInfo t = getEffectiveTransition(sd, p);
			isOff = sd.currentOutage.isOutage || (t.valid && t.schedulePowerOffNow);
			subLine = isOff ? std::string(tr.get("sidebarPowerOff")) : std::string(tr.get("sidebarPowerOn"));
			if (t.valid && !t.nextChangeTime.empty())
			{
				subLine += std::string(" · ") + tr.get("modernUntil") + " " + t.nextChangeTime;
			}
			std::string gKey = !sd.groupKey.empty() ? sd.groupKey : p.fallbackGroup;
			if (!gKey.empty())
			{
				std::string shortG = gKey;
				if (shortG.rfind("GPV", 0) == 0) shortG = shortG.substr(3);
				queueBadge = shortG;
			}
			for (size_t d = 0; d < sd.days.size(); d++)
			{
				if (sd.days[d].isToday && !sd.days[d].groupSchedules.empty())
				{
					onRatio = (float)sd.days[d].groupSchedules[0].stats.onMinutes / 1440.0f;
					break;
				}
			}
		}
		else if (!p.fallbackGroup.empty())
		{
			std::string shortG = p.fallbackGroup;
			if (shortG.rfind("GPV", 0) == 0) shortG = shortG.substr(3);
			queueBadge = shortG;
		}

		float cardH = sc(78.0f);
		ImVec2 cPos = ImGui::GetCursorScreenPos();
		ImVec2 cBr(cPos.x + availW, cPos.y + cardH);

		bool clicked = ImGui::InvisibleButton(("##sb_addr_" + std::to_string(i)).c_str(), ImVec2(availW, cardH));
		bool hovered = ImGui::IsItemHovered();

		ImVec4 bgCol = active ? palette.bgElevated : (hovered ? palette.bgHover : palette.bgSubtle);
		ImVec4 brCol = active ? palette.yellow : palette.border;
		float rad = sc(10.0f);
		ldl->AddRectFilled(cPos, cBr, toU32(bgCol), rad);
		ldl->AddRect(cPos, cBr, toU32(brCol), rad, 0, active ? 1.5f : 1.0f);

		// Glowing live status dot
		ImVec4 dotBase = !hasData ? palette.textMuted : (isOff ? hexColor(0xf97316) : hexColor(0x10b981));
		ImVec2 dotC(cPos.x + sc(16.0f), cPos.y + sc(22.0f));
		if (hasData)
		{
			ImVec4 glow = dotBase;
			glow.w = 0.25f;
			ldl->AddCircleFilled(dotC, sc(8.0f), toU32(glow));
		}
		ldl->AddCircleFilled(dotC, sc(4.2f), toU32(dotBase));

		// Queue badge pill on top right
		float rightLimit = cBr.x - sc(10.0f);
		if (!queueBadge.empty())
		{
			ImVec2 qbSz = fontGrid->CalcTextSizeA(fontGrid->FontSize, FLT_MAX, 0.0f, queueBadge.c_str());
			float pillW = qbSz.x + sc(12.0f);
			float pillH = qbSz.y + sc(4.0f);
			ImVec2 pTl(cBr.x - sc(8.0f) - pillW, cPos.y + sc(10.0f));
			ImVec2 pBr(pTl.x + pillW, pTl.y + pillH);
			ldl->AddRectFilled(pTl, pBr, toU32(palette.bgCard), sc(6.0f));
			ldl->AddRect(pTl, pBr, toU32(palette.border), sc(6.0f));
			ldl->AddText(fontGrid, fontGrid->FontSize, ImVec2(std::floor(pTl.x + sc(6.0f)), std::floor(pTl.y + sc(2.0f))), toU32(palette.textSecondary), queueBadge.c_str());
			rightLimit = pTl.x - sc(6.0f);
		}

		// Address display name
		std::string title = p.getDisplayName();
		ldl->PushClipRect(ImVec2(cPos.x + sc(28.0f), cPos.y + sc(8.0f)), ImVec2(rightLimit, cPos.y + sc(32.0f)), true);
		ldl->AddText(fontBold, fontBold->FontSize, ImVec2(std::floor(cPos.x + sc(28.0f)), std::floor(cPos.y + sc(12.0f))), toU32(palette.textMain), title.c_str());
		ldl->PopClipRect();

		// Status subline
		ldl->PushClipRect(ImVec2(cPos.x + sc(12.0f), cPos.y + sc(34.0f)), ImVec2(cBr.x - sc(10.0f), cPos.y + sc(56.0f)), true);
		ImU32 subCol = !hasData ? toU32(palette.textMuted) : (isOff ? toU32(hexColor(0xf59e0b)) : toU32(hexColor(0x10b981)));
		ldl->AddText(fontSmall, fontSmall->FontSize, ImVec2(std::floor(cPos.x + sc(12.0f)), std::floor(cPos.y + sc(36.0f))), subCol, subLine.c_str());
		ldl->PopClipRect();

		// Mini daily power progress bar inside card
		float barX0 = cPos.x + sc(12.0f);
		float barX1 = cBr.x - sc(12.0f);
		float barY = cBr.y - sc(12.0f);
		float barH = sc(4.5f);
		ldl->AddRectFilled(ImVec2(barX0, barY), ImVec2(barX1, barY + barH), toU32(palette.slotOff), sc(2.5f));
		if (hasData && onRatio > 0.01f)
		{
			ldl->AddRectFilled(ImVec2(barX0, barY), ImVec2(barX0 + (barX1 - barX0) * onRatio, barY + barH), toU32(hexColor(0x10b981)), sc(2.5f));
		}

		if (hovered)
		{
			ImGui::SetTooltip("%s", p.getFullAddress().c_str());
		}
		if (clicked && cb.onSelectAddress)
		{
			cb.onSelectAddress((int)i);
		}
		ImGui::Dummy(ImVec2(0, sc(3.0f)));
	}

	// + Add Address button
	ImGui::PushStyleColor(ImGuiCol_Button, palette.bgSubtle);
	ImGui::PushStyleColor(ImGuiCol_ButtonHovered, palette.bgHover);
	ImGui::PushStyleColor(ImGuiCol_Border, palette.border);
	ImGui::PushStyleColor(ImGuiCol_Text, palette.yellow);
	if (ImGui::Button(tr.get("btnAddAddress"), ImVec2(-1.0f, btnH)))
	{
		openSettingsModal(cfg, schedulesById, false, cb, true);
	}
	ImGui::PopStyleColor(4);
	ImGui::EndChild();

	// === BOTTOM SIDEBAR CONTROLS ===
	ImGui::Separator();
	ImGui::Spacing();

	float halfW = std::floor((sbW - sc(6.0f)) * 0.5f);
	bool isDark = (cfg.theme != "light");

	// Row 1: Theme switcher (Dark | Light)
	ImGui::PushFont(fontSmall);
	ImGui::PushStyleColor(ImGuiCol_Button, isDark ? palette.bgElevated : palette.bgSubtle);
	ImGui::PushStyleColor(ImGuiCol_Border, isDark ? palette.currentHour : palette.border);
	ImGui::PushStyleColor(ImGuiCol_Text, isDark ? palette.textMain : palette.textMuted);
	if (ImGui::Button((std::string(tr.get("themeDark")) + "##sb_dk").c_str(), ImVec2(halfW, btnH)))
	{
		if (cb.onQuickSwitchTheme) cb.onQuickSwitchTheme("dark");
	}
	ImGui::PopStyleColor(3);

	ImGui::SameLine(0, sc(6.0f));
	ImGui::PushStyleColor(ImGuiCol_Button, !isDark ? palette.bgElevated : palette.bgSubtle);
	ImGui::PushStyleColor(ImGuiCol_Border, !isDark ? palette.currentHour : palette.border);
	ImGui::PushStyleColor(ImGuiCol_Text, !isDark ? palette.textMain : palette.textMuted);
	if (ImGui::Button((std::string(tr.get("themeLight")) + "##sb_lt").c_str(), ImVec2(halfW, btnH)))
	{
		if (cb.onQuickSwitchTheme) cb.onQuickSwitchTheme("light");
	}
	ImGui::PopStyleColor(3);

	// Row 2: DTEK Site & Settings
	std::string regId = cfg.activeAddress().region;
	if (ImGui::Button((std::string(tr.get("btnOpenSite")) + "##sb_site").c_str(), ImVec2(halfW, btnH)))
	{
		if (cb.onOpenSite) cb.onOpenSite(regId);
	}
	ImGui::SameLine(0, sc(6.0f));
	if (ImGui::Button((std::string(tr.get("btnSettings")) + "##sb_set").c_str(), ImVec2(halfW, btnH)))
	{
		openSettingsModal(cfg, schedulesById, !hasConfig, cb, false);
	}
	ImGui::PopFont();

	ImGui::EndChild();
	ImGui::PopStyleVar();
	ImGui::PopStyleColor();
}

void UiRenderer::renderModernBentoRow(const AddressProfile& profile, const ScheduleData& data, const Translator& tr, bool hasConfig)
{
	// Sync banner if loading / verification / error
	if (!syncStage.empty() && syncStage != "ready")
	{
		ImVec4 bg = (syncStage == "error") ? palette.errorBg : (syncStage == "verification" ? palette.outageBg : palette.syncBg);
		ImVec4 br = (syncStage == "error") ? palette.errorBorder : (syncStage == "verification" ? palette.outageBorder : palette.syncBorder);
		ImVec4 tx = (syncStage == "error") ? palette.errorText : (syncStage == "verification" ? palette.outageText : palette.syncText);

		float syncH = ImGui::GetFrameHeight() + sc(4.0f);
		ImGui::PushStyleColor(ImGuiCol_ChildBg, bg);
		ImGui::PushStyleColor(ImGuiCol_Border, br);
		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(sc(14.0f), 0.0f));
		ImGui::BeginChild("##mod_sync_banner", ImVec2(-1.0f, syncH), true, ImGuiWindowFlags_NoScrollbar);
		ImVec2 bts = ImGui::CalcTextSize(syncMessage.c_str());
		ImGui::SetCursorPosY(std::floor((syncH - bts.y) * 0.5f));
		ImGui::TextColored(tx, "%s", syncMessage.c_str());
		ImGui::EndChild();
		ImGui::PopStyleVar();
		ImGui::PopStyleColor(2);
		ImGui::Spacing();
	}

	TransitionInfo trans = getEffectiveTransition(data, profile);
	bool isOutage = data.ok && data.currentOutage.isOutage;
	bool isSchedOffNow = data.ok && !isOutage && trans.valid && trans.schedulePowerOffNow;
	bool anyOff = isOutage || isSchedOffNow;

	// Today stats for Donut Chart
	int todayOnMins = 1440;
	int todayOffMins = 0;
	bool hasStats = false;
	if (data.ok && !data.days.empty())
	{
		int dayIdx = (selectedDayIndex >= 0 && selectedDayIndex < (int)data.days.size()) ? selectedDayIndex : 0;
		std::vector<GroupSchedule> vg = getVisibleGroupSchedules(data, profile, data.days[(size_t)dayIdx]);
		if (!vg.empty())
		{
			todayOnMins = vg[0].stats.onMinutes;
			todayOffMins = vg[0].stats.offMinutes;
			hasStats = true;
		}
	}

	float bentoH = sc(126.0f);
	ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(sc(6.0f), 0.0f));
	if (ImGui::BeginTable("##mod_bento_tbl", 3, ImGuiTableFlags_SizingStretchProp))
	{
		ImGui::TableSetupColumn("##b0", ImGuiTableColumnFlags_WidthStretch, 0.40f);
		ImGui::TableSetupColumn("##b1", ImGuiTableColumnFlags_WidthStretch, 0.27f);
		ImGui::TableSetupColumn("##b2", ImGuiTableColumnFlags_WidthStretch, 0.33f);
		ImGui::TableNextRow();

		// === BENTO CARD 1: HERO LIVE STATUS WITH GLOWING ICON ===
		ImGui::TableSetColumnIndex(0);
		ImVec4 c1Bg = (!hasConfig || !data.ok) ? palette.bgCard : (anyOff ? palette.outageBg : palette.okBg);
		ImVec4 c1Br = (!hasConfig || !data.ok) ? palette.border : (anyOff ? palette.outageBorder : palette.okBorder);
		ImVec4 c1Accent = (!hasConfig || !data.ok) ? palette.textMuted : (anyOff ? hexColor(0xf97316) : hexColor(0x10b981));

		ImGui::PushStyleColor(ImGuiCol_ChildBg, c1Bg);
		ImGui::PushStyleColor(ImGuiCol_Border, c1Br);
		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(sc(16.0f), sc(14.0f)));
		ImGui::BeginChild("##bento_status", ImVec2(-1.0f, bentoH), true, ImGuiWindowFlags_NoScrollbar);
		{
			ImDrawList* dl = ImGui::GetWindowDrawList();
			ImVec2 p0 = ImGui::GetCursorScreenPos();
			float iconR = sc(24.0f);
			ImVec2 ic(p0.x + iconR, p0.y + sc(38.0f));

			ImVec4 halo = c1Accent;
			halo.w = 0.20f;
			dl->AddCircleFilled(ic, iconR + sc(5.0f), toU32(halo));
			ImVec4 inner = c1Accent;
			inner.w = 0.32f;
			dl->AddCircleFilled(ic, iconR, toU32(inner));
			dl->AddCircle(ic, iconR, toU32(c1Accent), 32, 1.5f);
			drawLightningBolt(dl, ic, sc(26.0f), toU32(anyOff ? palette.yellow : hexColor(0xffffff)));

			float tx = ImGui::GetCursorPosX() + iconR * 2.0f + sc(16.0f);
			ImGui::SetCursorPos(ImVec2(tx, ImGui::GetCursorPosY() + sc(4.0f)));
			ImGui::BeginGroup();
			if (!hasConfig)
			{
				ImGui::PushFont(fontTitle);
				ImGui::TextUnformatted(tr.get("statusNeedAddressTitle"));
				ImGui::PopFont();
			}
			else if (!data.ok)
			{
				ImGui::PushFont(fontTitle);
				ImGui::TextUnformatted(tr.get("statusLoadingTitle"));
				ImGui::PopFont();
			}
			else
			{
				ImGui::PushFont(fontHero);
				ImGui::TextColored(anyOff ? palette.outageText : palette.okText, "%s", anyOff ? tr.get("modernStatusOff") : tr.get("modernStatusOn"));
				ImGui::PopFont();

				ImGui::PushFont(fontSmall);
				ImGui::PushTextWrapPos(0.0f);
				if (isOutage && !data.currentOutage.reason.empty())
				{
					ImGui::TextWrapped("%s", data.currentOutage.reason.c_str());
				}
				else if (isSchedOffNow)
				{
					ImGui::PushStyleColor(ImGuiCol_Text, palette.outageText);
					ImGui::TextWrapped("%s %s", tr.get("statusRestoreBySchedule"), trans.nextChangeTime.c_str());
					ImGui::PopStyleColor();
				}
				else if (!data.currentOutage.updateTimestamp.empty())
				{
					ImGui::PushStyleColor(ImGuiCol_Text, palette.textMuted);
					ImGui::TextWrapped("%s %s", tr.get("statusUpdatedAt"), data.currentOutage.updateTimestamp.c_str());
					ImGui::PopStyleColor();
				}
				else
				{
					ImGui::PushStyleColor(ImGuiCol_Text, palette.textMuted);
					ImGui::TextWrapped("%s", tr.get("statusNoOutagesSoon"));
					ImGui::PopStyleColor();
				}
				ImGui::PopTextWrapPos();
				ImGui::PopFont();
			}
			ImGui::EndGroup();
		}
		ImGui::EndChild();
		ImGui::PopStyleVar();
		ImGui::PopStyleColor(2);

		// === BENTO CARD 2: BIG COUNTDOWN DISPLAY ===
		ImGui::TableSetColumnIndex(1);
		ImGui::PushStyleColor(ImGuiCol_ChildBg, palette.bgCard);
		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(sc(16.0f), sc(14.0f)));
		ImGui::BeginChild("##bento_countdown", ImVec2(-1.0f, bentoH), true, ImGuiWindowFlags_NoScrollbar);
		{
			ImGui::PushFont(fontGrid);
			const char* cdHead = (anyOff || trans.schedulePowerOffNow) ? tr.get("modernUntilRestore") : tr.get("modernUntilOutage");
			ImGui::TextColored(palette.textMuted, "%s", cdHead);
			ImGui::PopFont();

			ImGui::Spacing();
			if (data.ok && trans.valid && !trans.nextChangeTime.empty())
			{
				std::string cdBig = tr.formatDuration(trans.minutesUntilChange);
				ImGui::PushFont(fontHero);
				ImGui::TextColored(anyOff ? palette.yellow : palette.currentHour, "%s", cdBig.c_str());
				ImGui::PopFont();

				std::string tom = trans.nextChangeIsTomorrow ? tr.get("statusTomorrowWord") : "";
				std::string atStr = std::string(tr.get("statusAt")) + " " + trans.nextChangeTime + tom;
				ImGui::PushFont(fontSmall);
				ImGui::TextColored(palette.textSecondary, "%s", atStr.c_str());
				ImGui::PopFont();
			}
			else
			{
				ImGui::PushFont(fontTitle);
				ImGui::TextColored(hexColor(0x10b981), "%s", data.ok ? tr.get("modernAllDayOn") : u8"—");
				ImGui::PopFont();
			}
		}
		ImGui::EndChild();
		ImGui::PopStyleVar();
		ImGui::PopStyleColor();

		// === BENTO CARD 3: VECTOR DONUT CHART ===
		ImGui::TableSetColumnIndex(2);
		ImGui::PushStyleColor(ImGuiCol_ChildBg, palette.bgCard);
		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(sc(16.0f), sc(14.0f)));
		ImGui::BeginChild("##bento_donut", ImVec2(-1.0f, bentoH), true, ImGuiWindowFlags_NoScrollbar);
		{
			ImGui::PushFont(fontGrid);
			ImGui::TextColored(palette.textMuted, "%s", tr.get("modernTodayPower"));
			ImGui::PopFont();

			float onRatio = hasStats ? ((float)todayOnMins / 1440.0f) : 0.0f;
			int onPct = hasStats ? (int)std::round(onRatio * 100.0f) : 0;

			ImVec2 dp = ImGui::GetCursorScreenPos();
			float radius = sc(29.0f);
			float thick = sc(8.0f);
			ImVec2 center(dp.x + radius + sc(4.0f), dp.y + radius + sc(10.0f));
			ImDrawList* ddl = ImGui::GetWindowDrawList();
			drawDonutChart(ddl, center, radius, thick, onRatio, toU32(hexColor(0x10b981)), toU32(palette.slotOff));

			std::string pctTxt = hasStats ? (std::to_string(onPct) + "%") : u8"—";
			ImVec2 pts = fontBold->CalcTextSizeA(fontBold->FontSize, FLT_MAX, 0.0f, pctTxt.c_str());
			ddl->AddText(fontBold, fontBold->FontSize, ImVec2(std::floor(center.x - pts.x * 0.5f), std::floor(center.y - pts.y * 0.5f)), toU32(palette.textMain), pctTxt.c_str());

			float statsX = ImGui::GetCursorPosX() + radius * 2.0f + sc(14.0f);
			ImGui::SetCursorPos(ImVec2(statsX, ImGui::GetCursorPosY() + sc(10.0f)));
			ImGui::BeginGroup();
			ImGui::PushFont(fontGrid);
			ImGui::TextColored(hexColor(0x10b981), "%s", tr.get("statOn"));
			ImGui::PopFont();
			ImGui::PushFont(fontBold);
			ImGui::TextUnformatted(hasStats ? tr.formatDuration(todayOnMins).c_str() : u8"—");
			ImGui::PopFont();
			ImGui::PushFont(fontGrid);
			ImGui::TextColored(palette.textMuted, "%s: %s", tr.get("statOff"), hasStats ? tr.formatDuration(todayOffMins).c_str() : u8"—");
			ImGui::PopFont();
			ImGui::EndGroup();
		}
		ImGui::EndChild();
		ImGui::PopStyleVar();
		ImGui::PopStyleColor();

		ImGui::EndTable();
	}
	ImGui::PopStyleVar();
	ImGui::Spacing();
}

void UiRenderer::renderModernScheduleCard(const AddressProfile& profile, const ScheduleData& data, const Translator& tr, const UiCallbacks& cb)
{
	ImGui::PushStyleColor(ImGuiCol_ChildBg, palette.bgCard);
	ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(sc(18.0f), sc(16.0f)));
	ImGui::BeginChild("##mod_schedule_card", ImVec2(-1.0f, 0.0f), ImGuiChildFlags_Border | ImGuiChildFlags_AutoResizeY, ImGuiWindowFlags_NoScrollbar);

	// Header row: Schedule Title + Day segmented pills on right
	float hdrStartX = ImGui::GetCursorPosX();
	float hdrStartY = ImGui::GetCursorPosY();
	ImGui::PushFont(fontTitle);
	float titleH = ImGui::CalcTextSize(tr.get("scheduleTitle")).y;
	ImGui::TextUnformatted(tr.get("scheduleTitle"));
	ImGui::PopFont();

	if (data.days.empty())
	{
		ImGui::Spacing();
		ImGui::TextColored(palette.textMuted, "%s", tr.get("summaryNoData"));
		ImGui::EndChild();
		ImGui::PopStyleVar();
		ImGui::PopStyleColor();
		return;
	}

	if (selectedDayIndex < 0 || selectedDayIndex >= (int)data.days.size())
	{
		selectedDayIndex = 0;
	}

	// Segmented Day Switcher aligned right
	float dayTabH = ImGui::GetFrameHeight() + sc(4.0f);
	float totalDayW = 0.0f;
	std::vector<std::string> dayLabels;
	std::vector<float> dayWidths;
	for (size_t i = 0; i < data.days.size(); i++)
	{
		const DaySchedule& d = data.days[i];
		std::string lbl = d.dateStr;
		if (d.isToday) lbl = std::string(tr.get("tabToday")) + " " + d.dateStr;
		else if (d.isTomorrow) lbl = std::string(tr.get("tabTomorrow")) + " " + d.dateStr;
		dayLabels.push_back(lbl);
		ImGui::PushFont(fontBold);
		float w = ImGui::CalcTextSize(lbl.c_str()).x + sc(26.0f);
		ImGui::PopFont();
		dayWidths.push_back(w);
		totalDayW += w + (i > 0 ? sc(6.0f) : 0.0f);
	}

	float rightDayX = ImGui::GetWindowContentRegionMax().x - totalDayW;
	if (rightDayX > hdrStartX + sc(200.0f))
	{
		ImGui::SetCursorPos(ImVec2(rightDayX, hdrStartY + std::floor((titleH - dayTabH) * 0.5f)));
	}
	for (size_t i = 0; i < data.days.size(); i++)
	{
		if (i > 0) ImGui::SameLine(0, sc(6.0f));
		bool active = ((int)i == selectedDayIndex);
		ImGui::PushStyleColor(ImGuiCol_Button, active ? palette.yellow : palette.bgSubtle);
		ImGui::PushStyleColor(ImGuiCol_ButtonHovered, active ? palette.yellowHover : palette.bgHover);
		ImGui::PushStyleColor(ImGuiCol_Text, active ? hexColor(0x16181d) : palette.textSecondary);
		ImGui::PushFont(fontBold);
		if (ImGui::Button((dayLabels[i] + "##mod_daytab_" + std::to_string(i)).c_str(), ImVec2(dayWidths[i], dayTabH)))
		{
			selectedDayIndex = (int)i;
		}
		ImGui::PopFont();
		ImGui::PopStyleColor(3);
	}

	// Optional multi-group filter pills
	if (data.hasMultipleGroups && data.groups.size() > 1)
	{
		ImGui::Spacing();
		std::string activeMode = getActiveDisplayMode(data, profile);
		auto drawGrpPill = [&](const std::string& key, const std::string& label, bool first)
		{
			if (!first) ImGui::SameLine(0, sc(6.0f));
			bool active = (key == activeMode);
			ImGui::PushStyleColor(ImGuiCol_Button, active ? palette.yellow : palette.bgSubtle);
			ImGui::PushStyleColor(ImGuiCol_ButtonHovered, active ? palette.yellowHover : palette.bgHover);
			ImGui::PushStyleColor(ImGuiCol_Text, active ? hexColor(0x16181d) : palette.textSecondary);
			if (ImGui::Button((label + "##mod_grp_" + key).c_str()))
			{
				if (cb.onSwitchDisplayGroup) cb.onSwitchDisplayGroup(key);
			}
			ImGui::PopStyleColor(3);
		};
		drawGrpPill("all", tr.get("groupModeAllShort"), true);
		for (size_t g = 0; g < data.groups.size(); g++)
		{
			std::string gLbl = ScheduleProcessor::formatGroupLabelForLang(data.groups[g].groupKey, data.groups[g].groupLabel, tr.getLanguage());
			drawGrpPill(data.groups[g].groupKey, gLbl, false);
		}
	}

	ImGui::Spacing();

	const DaySchedule& activeDay = data.days[(size_t)selectedDayIndex];
	std::vector<GroupSchedule> visibleGroups = getVisibleGroupSchedules(data, profile, activeDay);
	int currentHour = activeDay.isToday ? ScheduleProcessor::getCurrentKyivDateTime().hour : -1;

	// === 24-HOUR VERTICAL PILL-BAR VISUAL CHART ===
	float chartAvailW = ImGui::GetContentRegionAvail().x;
	float barGap = sc(4.0f);
	float barW = std::floor((chartAvailW - barGap * 23.0f) / 24.0f);
	if (barW < sc(16.0f)) barW = sc(16.0f);
	float barH = (visibleGroups.size() > 1) ? sc(56.0f) : sc(92.0f);
	float labelH = fontGrid->FontSize + sc(10.0f);
	float rad = sc(7.0f);
	ImDrawList* dl = ImGui::GetWindowDrawList();
	ImVec2 mousePos = ImGui::GetMousePos();
	std::string hoveredTooltip;

	bool isLight = (currentThemeName == "light");
	ImU32 colOnFill = toU32(isLight ? hexColor(0xd1fae5) : hexColor(0x0d2b22));
	ImU32 colOnCap = toU32(hexColor(0x10b981));
	ImU32 colOffFill = toU32(isLight ? hexColor(0xe2e8f0) : hexColor(0x283347));
	ImU32 colOffCap = toU32(isLight ? hexColor(0x94a3b8) : hexColor(0xf97316));
	ImU32 colMaybeFill = toU32(palette.slotMaybe);

	for (size_t g = 0; g < visibleGroups.size(); g++)
	{
		const GroupSchedule& gs = visibleGroups[g];
		std::string gName = ScheduleProcessor::formatGroupLabelForLang(gs.groupKey, gs.groupLabel, tr.getLanguage());
		if (visibleGroups.size() > 1)
		{
			ImGui::PushFont(fontSmall);
			ImGui::TextColored(palette.textSecondary, "%s", gName.c_str());
			ImGui::PopFont();
		}

		ImVec2 chartPos = ImGui::GetCursorScreenPos();
		chartPos.x = std::floor(chartPos.x);
		chartPos.y = std::floor(chartPos.y);

		for (int h = 0; h < 24 && h < (int)gs.slots.size(); h++)
		{
			const HourSlot& slot = gs.slots[(size_t)h];
			float x0 = chartPos.x + h * (barW + barGap);
			float x1 = x0 + barW;
			float xm = std::floor((x0 + x1) * 0.5f);
			float y0 = chartPos.y + sc(12.0f);
			float y1 = y0 + barH;
			bool isNow = (h == currentHour);
			bool hovered = (!modalOpen && mousePos.x >= x0 && mousePos.x <= x1 && mousePos.y >= y0 && mousePos.y <= y1 + labelH);

			// Current hour glowing dot above bar
			if (isNow)
			{
				ImVec2 dotC((x0 + x1) * 0.5f, chartPos.y + sc(4.0f));
				dl->AddCircleFilled(dotC, sc(4.0f), toU32(palette.currentHour));
			}

			// Draw vertical pill bar according to slot state (inset top accent pill -> zero corner clipping)
			float capInsetX = sc(4.0f);
			float capY0 = y0 + sc(5.0f);
			float capY1 = y0 + sc(8.5f);
			float capRad = sc(2.0f);
			if (slot.state == "no")
			{
				dl->AddRectFilled(ImVec2(x0, y0), ImVec2(x1, y1), colOffFill, rad);
				dl->AddRectFilled(ImVec2(x0 + capInsetX, capY0), ImVec2(x1 - capInsetX, capY1), colOffCap, capRad);
			}
			else if (slot.state == "first")
			{
				dl->AddRectFilled(ImVec2(x0, y0), ImVec2(xm, y1), colOffFill, rad, ImDrawFlags_RoundCornersLeft);
				dl->AddRectFilled(ImVec2(xm, y0), ImVec2(x1, y1), colOnFill, rad, ImDrawFlags_RoundCornersRight);
				dl->AddRectFilled(ImVec2(x0 + capInsetX, capY0), ImVec2(xm - sc(1.0f), capY1), toU32(palette.yellow), capRad);
				dl->AddRectFilled(ImVec2(xm + sc(1.0f), capY0), ImVec2(x1 - capInsetX, capY1), colOnCap, capRad);
			}
			else if (slot.state == "second")
			{
				dl->AddRectFilled(ImVec2(x0, y0), ImVec2(xm, y1), colOnFill, rad, ImDrawFlags_RoundCornersLeft);
				dl->AddRectFilled(ImVec2(xm, y0), ImVec2(x1, y1), colOffFill, rad, ImDrawFlags_RoundCornersRight);
				dl->AddRectFilled(ImVec2(x0 + capInsetX, capY0), ImVec2(xm - sc(1.0f), capY1), colOnCap, capRad);
				dl->AddRectFilled(ImVec2(xm + sc(1.0f), capY0), ImVec2(x1 - capInsetX, capY1), toU32(palette.yellow), capRad);
			}
			else if (slot.state == "maybe")
			{
				dl->AddRectFilled(ImVec2(x0, y0), ImVec2(x1, y1), colMaybeFill, rad);
			}
			else
			{
				dl->AddRectFilled(ImVec2(x0, y0), ImVec2(x1, y1), colOnFill, rad);
				dl->AddRectFilled(ImVec2(x0 + capInsetX, capY0), ImVec2(x1 - capInsetX, capY1), colOnCap, capRad);
			}

			// Icon inside bar
			drawSlotIcon(dl, ImVec2((x0 + x1) * 0.5f, (y0 + y1) * 0.5f + sc(2.0f)), sc(19.0f), slot.state);

			// Border (cyan highlight for current hour, subtle brighten on hover)
			ImU32 brC = isNow ? toU32(palette.currentHour) : (hovered ? toU32(palette.textMuted) : toU32(palette.border));
			dl->AddRect(ImVec2(x0, y0), ImVec2(x1, y1), brC, rad, 0, isNow ? 2.0f : (hovered ? 1.5f : 1.0f));

			// Hour label below bar
			std::string hLbl = ScheduleProcessor::pad2(h);
			ImVec2 hSz = fontGrid->CalcTextSizeA(fontGrid->FontSize, FLT_MAX, 0.0f, hLbl.c_str());
			ImU32 hCol = isNow ? toU32(palette.currentHour) : toU32(palette.textMuted);
			dl->AddText(fontGrid, fontGrid->FontSize, ImVec2(std::floor(x0 + (barW - hSz.x) * 0.5f), std::floor(y1 + sc(5.0f))), hCol, hLbl.c_str());

			if (hovered)
			{
				hoveredTooltip = gName + "  |  " + slot.startTime + " - " + slot.endTime + "  —  " + tr.getSlotStateLabel(slot.state);
			}
		}

		ImGui::Dummy(ImVec2(chartAvailW, sc(12.0f) + barH + labelH));
		if (!hoveredTooltip.empty() && ImGui::IsItemHovered())
		{
			ImGui::SetTooltip("%s", hoveredTooltip.c_str());
		}
		if (g + 1 < visibleGroups.size())
		{
			ImGui::Spacing();
		}
	}

	// Compact Legend row
	ImGui::Spacing();
	ImDrawList* legDl = ImGui::GetWindowDrawList();
	float legStartX = ImGui::GetCursorPosX();
	float legMaxX = ImGui::GetWindowContentRegionMax().x;
	float curLegX = legStartX;
	float curLegY = ImGui::GetCursorPosY();
	float dotD = sc(12.0f);

	auto drawModernLeg = [&](const char* label, ImU32 fillCol, ImU32 capCol)
	{
		ImGui::PushFont(fontSmall);
		ImVec2 ts = ImGui::CalcTextSize(label);
		float itemW = dotD + sc(7.0f) + ts.x;
		if (curLegX > legStartX && curLegX + itemW > legMaxX)
		{
			curLegX = legStartX;
			curLegY += std::max(dotD, ts.y) + sc(6.0f);
		}
		ImGui::SetCursorPos(ImVec2(curLegX, curLegY));
		ImVec2 p = ImGui::GetCursorScreenPos();
		legDl->AddRectFilled(ImVec2(p.x, p.y + sc(3.0f)), ImVec2(p.x + dotD, p.y + sc(3.0f) + dotD), fillCol, sc(4.0f));
		legDl->AddRect(ImVec2(p.x, p.y + sc(3.0f)), ImVec2(p.x + dotD, p.y + sc(3.0f) + dotD), capCol, sc(4.0f), 0, 1.5f);

		ImGui::SetCursorPos(ImVec2(curLegX + dotD + sc(7.0f), curLegY));
		ImGui::TextColored(palette.textMuted, "%s", label);
		ImGui::PopFont();
		curLegX += itemW + sc(18.0f);
	};

	drawModernLeg(tr.get("legendYes"), colOnFill, colOnCap);
	drawModernLeg(tr.get("legendNo"), colOffFill, colOffCap);
	drawModernLeg(tr.get("legendFirst"), colOffFill, toU32(palette.yellow));
	drawModernLeg(tr.get("legendSecond"), colOnFill, toU32(palette.yellow));
	ImGui::SetCursorPos(ImVec2(legStartX, curLegY + fontSmall->FontSize + sc(10.0f)));

	ImGui::Separator();
	ImGui::Spacing();

	// === OUTAGE PERIOD TIMELINE CHIPS ===
	ImGui::PushFont(fontGrid);
	ImGui::TextColored(palette.textMuted, "%s", tr.get("summaryIntervalsTitle"));
	ImGui::PopFont();
	ImGui::Spacing();

	for (size_t g = 0; g < visibleGroups.size(); g++)
	{
		const GroupSchedule& gs = visibleGroups[g];
		if (visibleGroups.size() > 1)
		{
			std::string gn = ScheduleProcessor::formatGroupLabelForLang(gs.groupKey, gs.groupLabel, tr.getLanguage());
			ImGui::PushFont(fontSmall);
			ImGui::TextColored(palette.textSecondary, "%s:", gn.c_str());
			ImGui::PopFont();
		}
		if (gs.outageIntervals.empty())
		{
			ImGui::TextColored(hexColor(0x10b981), "%s", tr.get("summaryNoOutagesDay"));
		}
		else
		{
			for (size_t k = 0; k < gs.outageIntervals.size(); k++)
			{
				const OutageInterval& iv = gs.outageIntervals[k];
				std::string chip = "   " + iv.start + " – " + iv.end + "  (" + tr.formatDuration(iv.durationMinutes) + ")";
				float chipW = ImGui::CalcTextSize(chip.c_str()).x + sc(28.0f);
				if (k > 0 && ImGui::GetContentRegionAvail().x > chipW + sc(16.0f))
				{
					ImGui::SameLine(0, sc(8.0f));
				}
				ImVec2 cp = ImGui::GetCursorScreenPos();
				float ch = ImGui::GetFrameHeight() + sc(4.0f);
				ImGui::PushStyleColor(ImGuiCol_Button, palette.bgSubtle);
				ImGui::PushStyleColor(ImGuiCol_ButtonHovered, palette.bgElevated);
				ImGui::PushStyleColor(ImGuiCol_ButtonActive, palette.bgElevated);
				ImGui::PushStyleColor(ImGuiCol_Border, palette.border);
				ImGui::Button((chip + "##miv_" + std::to_string(g) + "_" + std::to_string(k)).c_str(), ImVec2(chipW, ch));
				ImGui::PopStyleColor(4);
				ImGui::GetWindowDrawList()->AddCircleFilled(ImVec2(cp.x + sc(12.0f), cp.y + ch * 0.5f), sc(3.8f), toU32(hexColor(0xf97316)));
			}
		}
	}

	ImGui::EndChild();
	ImGui::PopStyleVar();
	ImGui::PopStyleColor();
}

void UiRenderer::renderModernLayout(const AppSettings& cfg, const std::map<std::string, ScheduleData>& schedulesById, const ScheduleData& activeData, Translator& tr, bool isBusy, bool hasConfig, const UiCallbacks& cb)
{
	const AddressProfile& activeAddr = cfg.activeAddress();
	float totalH = ImGui::GetContentRegionAvail().y;
	float totalW = ImGui::GetContentRegionAvail().x;
	float sidebarW = std::floor(std::min(sc(256.0f), std::max(sc(215.0f), totalW * 0.24f)));

	ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(sc(8.0f), 0.0f));
	if (ImGui::BeginTable("##mod_shell_tbl", 2, ImGuiTableFlags_SizingFixedFit))
	{
		ImGui::TableSetupColumn("##ms_col_sb", ImGuiTableColumnFlags_WidthFixed, sidebarW);
		ImGui::TableSetupColumn("##ms_col_main", ImGuiTableColumnFlags_WidthStretch);
		ImGui::TableNextRow();

		// === FULL-HEIGHT LEFT SIDEBAR ===
		ImGui::TableSetColumnIndex(0);
		ImGui::BeginChild("##mod_sb_host", ImVec2(-1.0f, totalH), false, ImGuiWindowFlags_NoScrollbar);
		renderModernSidebar(cfg, schedulesById, tr, hasConfig, cb);
		ImGui::EndChild();

		// === MAIN DASHBOARD CANVAS ===
		ImGui::TableSetColumnIndex(1);
		ImGui::PushStyleColor(ImGuiCol_ChildBg, palette.bgPage);
		ImGui::BeginChild("##mod_main_host", ImVec2(-1.0f, totalH), false);

		// Dashboard Header: Big Address Name + Operator/Queue + Refresh Pill
		{
			float hdrY = ImGui::GetCursorPosY();
			std::string mainTitle = hasConfig ? activeAddr.getDisplayName() : std::string("DTEK Monitor");
			RegionInfo reg = ScheduleProcessor::getRegionById(!activeData.regionId.empty() ? activeData.regionId : activeAddr.region);
			std::string opStr = (tr.getLanguage() == "en") ? reg.operatorEn : reg.operatorUk;
			std::string subLine = hasConfig ? activeAddr.getFullAddress() : opStr;
			std::string queueStr;
			if (activeData.hasMultipleGroups && !activeData.groups.empty())
			{
				for (size_t i = 0; i < activeData.groups.size(); i++)
				{
					if (i > 0) queueStr += " / ";
					queueStr += ScheduleProcessor::formatGroupLabelForLang(activeData.groups[i].groupKey, activeData.groups[i].groupLabel, tr.getLanguage());
				}
			}
			else if (!activeData.groupKey.empty() || !activeAddr.fallbackGroup.empty())
			{
				queueStr = ScheduleProcessor::formatGroupLabelForLang(!activeData.groupKey.empty() ? activeData.groupKey : activeAddr.fallbackGroup, activeData.groupLabel, tr.getLanguage());
			}
			if (!queueStr.empty()) subLine += std::string(u8"  ·  ") + queueStr;

			ImGui::BeginGroup();
			ImGui::PushFont(fontHero);
			ImGui::TextUnformatted(mainTitle.c_str());
			ImGui::PopFont();
			ImGui::PushFont(fontSmall);
			ImGui::TextColored(palette.textMuted, "%s", subLine.c_str());
			ImGui::PopFont();
			ImGui::EndGroup();

			float hdrBlockH = ImGui::GetItemRectSize().y;

			// Refresh button on top right
			const char* lblRefresh = isBusy ? tr.get("btnRefreshing") : tr.get("btnRefresh");
			float wRef = ImGui::CalcTextSize(lblRefresh).x + sc(32.0f);
			float btnH = ImGui::GetFrameHeight() + sc(6.0f);
			float rx = ImGui::GetWindowContentRegionMax().x - wRef;
			ImGui::SetCursorPos(ImVec2(rx, hdrY + std::floor((hdrBlockH - btnH) * 0.5f)));

			ImGui::BeginDisabled(isBusy || !hasConfig);
			ImGui::PushStyleColor(ImGuiCol_Button, palette.yellow);
			ImGui::PushStyleColor(ImGuiCol_ButtonHovered, palette.yellowHover);
			ImGui::PushStyleColor(ImGuiCol_ButtonActive, palette.yellowHover);
			ImGui::PushStyleColor(ImGuiCol_Text, hexColor(0x16181d));
			ImGui::PushStyleColor(ImGuiCol_Border, hexColor(0xd9b500));
			ImGui::PushFont(fontBold);
			if (ImGui::Button((std::string(lblRefresh) + "##mod_ref").c_str(), ImVec2(wRef, btnH)))
			{
				if (cb.onRefresh) cb.onRefresh(true);
			}
			ImGui::PopFont();
			ImGui::PopStyleColor(5);
			ImGui::EndDisabled();

			ImGui::SetCursorPosY(hdrY + hdrBlockH + sc(12.0f));
		}

		renderModernBentoRow(activeAddr, activeData, tr, hasConfig);
		renderModernScheduleCard(activeAddr, activeData, tr, cb);
		renderFooter(cfg, activeAddr, activeData, tr);

		ImGui::EndChild();
		ImGui::PopStyleColor();

		ImGui::EndTable();
	}
	ImGui::PopStyleVar();
}

void UiRenderer::renderSettingsModal(const AppSettings& savedCfg, const std::map<std::string, ScheduleData>& schedulesById, Translator& tr, const UiCallbacks& cb)
{
	if (!modalOpen)
	{
		return;
	}

	editCfg.ensureAtLeastOneAddress();
	if (editAddrIndex < 0 || editAddrIndex >= (int)editCfg.addresses.size())
	{
		editAddrIndex = 0;
	}

	ImGui::OpenPopup("##settings_modal_popup");
	ImGuiIO& io = ImGui::GetIO();
	float mw = std::floor(660.0f * uiScale);
	if (mw > io.DisplaySize.x * 0.94f) mw = std::floor(io.DisplaySize.x * 0.94f);
	float mh = io.DisplaySize.y * 0.92f;
	float maxMh = std::floor(820.0f * uiScale);
	if (mh > maxMh) mh = maxMh;
	ImGui::SetNextWindowSize(ImVec2(mw, mh), ImGuiCond_Always);
	ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.5f), ImGuiCond_Always, ImVec2(0.5f, 0.5f));

	ImGuiWindowFlags flags = ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoTitleBar;
	ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, sc(12.0f));
	ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 1.0f);
	ImGui::PushStyleColor(ImGuiCol_PopupBg, palette.bgCard);

	if (ImGui::BeginPopupModal("##settings_modal_popup", nullptr, flags))
	{
		// Header
		float modalHdrY = ImGui::GetCursorPosY();
		ImGui::PushFont(fontTitle);
		ImGui::TextUnformatted(modalRequiredFirstRun ? tr.get("modalFirstRunTitle") : tr.get("modalSettingsTitle"));
		ImGui::PopFont();

		if (!modalRequiredFirstRun)
		{
			float closeSz = sc(28.0f);
			float closeX = ImGui::GetWindowContentRegionMax().x - closeSz;
			ImGui::SetCursorPos(ImVec2(closeX, modalHdrY));
			ImVec2 cPos = ImGui::GetCursorScreenPos();
			bool clicked = ImGui::InvisibleButton("##close_x", ImVec2(closeSz, closeSz));
			bool hovered = ImGui::IsItemHovered();
			ImDrawList* mdl = ImGui::GetWindowDrawList();
			mdl->AddRectFilled(cPos, ImVec2(cPos.x + closeSz, cPos.y + closeSz), toU32(hovered ? palette.bgHover : palette.bgSubtle), sc(6.0f));
			mdl->AddRect(cPos, ImVec2(cPos.x + closeSz, cPos.y + closeSz), toU32(palette.border), sc(6.0f));
			float cx = cPos.x + closeSz * 0.5f;
			float cy = cPos.y + closeSz * 0.5f;
			float xr = sc(5.0f);
			ImU32 xCol = toU32(hovered ? palette.textMain : palette.textSecondary);
			mdl->AddLine(ImVec2(cx - xr, cy - xr), ImVec2(cx + xr, cy + xr), xCol, 1.8f);
			mdl->AddLine(ImVec2(cx + xr, cy - xr), ImVec2(cx - xr, cy + xr), xCol, 1.8f);

			if (clicked)
			{
				tr.setLanguage(originalLang);
				queueTheme(originalTheme);
				if (editCfg.uiScalePercent != originalScalePercent && cb.onUiScalePreview)
				{
					cb.onUiScalePreview(originalScalePercent);
				}
				modalOpen = false;
				ImGui::CloseCurrentPopup();
				if (cb.onModalOpenChanged) cb.onModalOpenChanged(false);
			}
		}

		ImGui::PushFont(fontSmall);
		ImGui::TextColored(palette.textMuted, "%s", modalRequiredFirstRun ? tr.get("modalFirstRunSubtitle") : tr.get("modalSettingsSubtitle"));
		ImGui::PopFont();
		ImGui::Spacing();

		// Tabs: Settings / About
		float tabBtnH = ImGui::GetFrameHeight() + sc(4.0f);
		auto drawTabBtn = [&](int idx, const char* label)
		{
			bool active = (modalTab == idx);
			ImGui::PushStyleColor(ImGuiCol_Button, active ? palette.yellow : palette.bgSubtle);
			ImGui::PushStyleColor(ImGuiCol_ButtonHovered, active ? palette.yellowHover : palette.bgHover);
			ImGui::PushStyleColor(ImGuiCol_Text, active ? hexColor(0x16181d) : palette.textSecondary);
			float tw = std::max(sc(138.0f), ImGui::CalcTextSize(label).x + sc(28.0f));
			if (ImGui::Button(label, ImVec2(tw, tabBtnH)))
			{
				modalTab = idx;
			}
			ImGui::PopStyleColor(3);
		};

		drawTabBtn(0, tr.get("tabSettings"));
		ImGui::SameLine(0, sc(6.0f));
		drawTabBtn(1, tr.get("tabAbout"));
		ImGui::Separator();
		ImGui::Spacing();

		if (modalTab == 1)
		{
			// About Tab
			ImGui::Dummy(ImVec2(0, sc(16.0f)));
			float logoSz = sc(68.0f);
			float centerX = ImGui::GetContentRegionAvail().x * 0.5f;
			ImGui::SetCursorPosX(ImGui::GetCursorPosX() + centerX - logoSz * 0.5f);
			ImVec2 lp = ImGui::GetCursorScreenPos();
			drawLogoBadge(ImGui::GetWindowDrawList(), lp, logoSz);
			ImGui::Dummy(ImVec2(logoSz, logoSz + sc(8.0f)));

			ImGui::PushFont(fontTitle);
			std::string appHead = "DTEK Monitor v1.3.0";
			float hw = ImGui::CalcTextSize(appHead.c_str()).x;
			ImGui::SetCursorPosX((ImGui::GetWindowWidth() - hw) * 0.5f);
			ImGui::TextUnformatted(appHead.c_str());
			ImGui::PopFont();

			std::string credits = tr.get("aboutCreatedBy");
			float cw = ImGui::CalcTextSize(credits.c_str()).x;
			ImGui::SetCursorPosX((ImGui::GetWindowWidth() - cw) * 0.5f);
			ImGui::TextColored(palette.textSecondary, "%s", credits.c_str());

			ImGui::Dummy(ImVec2(0, sc(18.0f)));

			ImGui::PushStyleColor(ImGuiCol_ChildBg, palette.bgSubtle);
			ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(sc(18.0f), sc(14.0f)));
			ImGui::BeginChild("##about_meta", ImVec2(-1.0f, 0.0f), ImGuiChildFlags_Border | ImGuiChildFlags_AutoResizeY, ImGuiWindowFlags_NoScrollbar);
			{
				float rowY1 = ImGui::GetCursorPosY();
				ImGui::TextColored(palette.textMuted, "%s", tr.get("aboutVersionLabel"));
				ImGui::PushFont(fontBold);
				const char* verVal = "1.3.0";
				float vw1 = ImGui::CalcTextSize(verVal).x;
				ImGui::SetCursorPos(ImVec2(ImGui::GetWindowContentRegionMax().x - vw1, rowY1));
				ImGui::TextUnformatted(verVal);
				ImGui::PopFont();

				ImGui::Spacing();
				ImGui::Separator();
				ImGui::Spacing();

				float rowY2 = ImGui::GetCursorPosY();
				ImGui::TextColored(palette.textMuted, "%s", tr.get("aboutCompatLabel"));
				ImGui::PushFont(fontBold);
				const char* compatVal = tr.get("aboutCompatValue");
				float vw2 = ImGui::CalcTextSize(compatVal).x;
				ImGui::SetCursorPos(ImVec2(ImGui::GetWindowContentRegionMax().x - vw2, rowY2));
				ImGui::TextUnformatted(compatVal);
				ImGui::PopFont();
			}
			ImGui::EndChild();
			ImGui::PopStyleVar();
			ImGui::PopStyleColor();

			if (!modalRequiredFirstRun)
			{
				ImGui::Dummy(ImVec2(0, sc(18.0f)));
				float btnW = std::max(sc(120.0f), ImGui::CalcTextSize(tr.get("aboutBtnClose")).x + sc(32.0f));
				float btnH = ImGui::GetFrameHeight() + sc(6.0f);
				ImGui::SetCursorPosX(ImGui::GetWindowContentRegionMax().x - btnW);
				ImGui::PushStyleColor(ImGuiCol_Button, palette.yellow);
				ImGui::PushStyleColor(ImGuiCol_ButtonHovered, palette.yellowHover);
				ImGui::PushStyleColor(ImGuiCol_Text, hexColor(0x16181d));
				if (ImGui::Button(tr.get("aboutBtnClose"), ImVec2(btnW, btnH)))
				{
					modalOpen = false;
					ImGui::CloseCurrentPopup();
					if (cb.onModalOpenChanged) cb.onModalOpenChanged(false);
				}
				ImGui::PopStyleColor(3);
			}
		}
		else
		{
			// Scrollable Settings Body
			float footerReserve = ImGui::GetFrameHeight() + sc(24.0f);
			float bodyH = ImGui::GetContentRegionAvail().y - footerReserve;
			if (bodyH < sc(160.0f)) bodyH = sc(160.0f);
			ImGui::BeginChild("##settings_scroll", ImVec2(-1.0f, bodyH), false);

			// === SECTION 1: GLOBAL SETTINGS ===
			ImGui::PushStyleColor(ImGuiCol_ChildBg, palette.bgSubtle);
			ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(sc(14.0f), sc(12.0f)));
			ImGui::BeginChild("##global_section", ImVec2(-1.0f, 0.0f), ImGuiChildFlags_Border | ImGuiChildFlags_AutoResizeY, ImGuiWindowFlags_NoScrollbar);

			ImGui::PushFont(fontSmall);
			ImGui::TextColored(palette.textMuted, "%s", tr.get("sectionGlobalTitle"));
			ImGui::PopFont();
			ImGui::Spacing();

			// Row 1: Language, Theme & DPI Scale
			ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(sc(6.0f), sc(2.0f)));
			if (ImGui::BeginTable("##lang_theme_scale_tbl", 3, ImGuiTableFlags_SizingStretchSame))
			{
				ImGui::TableNextRow();
				ImGui::PushFont(fontSmall);
				ImGui::TableSetColumnIndex(0);
				ImGui::TextColored(palette.textSecondary, "%s", tr.get("labelLanguage"));
				ImGui::TableSetColumnIndex(1);
				ImGui::TextColored(palette.textSecondary, "%s", tr.get("labelTheme"));
				ImGui::TableSetColumnIndex(2);
				ImGui::TextColored(palette.textSecondary, "%s", tr.get("labelUiScale"));
				ImGui::PopFont();

				ImGui::TableNextRow();
				ImGui::TableSetColumnIndex(0);
				ImGui::SetNextItemWidth(-1.0f);
				const char* curLangLbl = (editCfg.language == "en") ? "English" : u8"Українська";
				if (ImGui::BeginCombo("##lang_combo", curLangLbl))
				{
					if (ImGui::Selectable(u8"Українська", editCfg.language == "uk"))
					{
						editCfg.language = "uk";
						tr.setLanguage("uk");
					}
					if (ImGui::Selectable("English", editCfg.language == "en"))
					{
						editCfg.language = "en";
						tr.setLanguage("en");
					}
					ImGui::EndCombo();
				}

				ImGui::TableSetColumnIndex(1);
				ImGui::SetNextItemWidth(-1.0f);
				const char* curThemeLbl = (editCfg.theme == "light") ? tr.get("themeLight") : tr.get("themeDark");
				if (ImGui::BeginCombo("##theme_combo", curThemeLbl))
				{
					if (ImGui::Selectable(tr.get("themeDark"), editCfg.theme == "dark"))
					{
						editCfg.theme = "dark";
						queueTheme("dark");
					}
					if (ImGui::Selectable(tr.get("themeLight"), editCfg.theme == "light"))
					{
						editCfg.theme = "light";
						queueTheme("light");
					}
					ImGui::EndCombo();
				}

				ImGui::TableSetColumnIndex(2);
				ImGui::SetNextItemWidth(-1.0f);
				std::string curScaleLbl = (editCfg.uiScalePercent == 0)
					? std::string(tr.get("uiScaleAuto"))
					: (std::to_string(editCfg.uiScalePercent) + "%");
				if (ImGui::BeginCombo("##scale_combo", curScaleLbl.c_str()))
				{
					int scaleOpts[9] = { 0, 80, 90, 100, 110, 125, 150, 175, 200 };
					for (int si = 0; si < 9; si++)
					{
						int optVal = scaleOpts[si];
						std::string optLbl = (optVal == 0) ? std::string(tr.get("uiScaleAuto")) : (std::to_string(optVal) + "%");
						if (ImGui::Selectable(optLbl.c_str(), editCfg.uiScalePercent == optVal))
						{
							editCfg.uiScalePercent = optVal;
							if (cb.onUiScalePreview)
							{
								cb.onUiScalePreview(optVal);
							}
						}
					}
					ImGui::EndCombo();
				}
				ImGui::EndTable();
			}
			ImGui::PopStyleVar();

			ImGui::Spacing();
			ImGui::PushFont(fontSmall);
			ImGui::AlignTextToFramePadding();
			ImGui::TextColored(palette.textSecondary, "%s:", tr.get("labelRefreshMins"));
			ImGui::PopFont();
			ImGui::SameLine(0, sc(10.0f));
			ImGui::SetNextItemWidth(sc(110.0f));
			ImGui::InputInt("##inp_refresh", &editCfg.refreshMinutes, 1, 5);
			if (editCfg.refreshMinutes < 2) editCfg.refreshMinutes = 2;
			if (editCfg.refreshMinutes > 120) editCfg.refreshMinutes = 120;

			ImGui::Checkbox(tr.get("toggleMinimizeTray"), &editCfg.minimizeToTray);
			ImGui::Checkbox(tr.get("toggleAutoStart"), &editCfg.autoStart);

			ImGui::EndChild();
			ImGui::PopStyleVar();
			ImGui::PopStyleColor();

			ImGui::Spacing();

			// === SECTION 2: MULTI-ADDRESS SELECTOR ===
			ImGui::PushFont(fontSmall);
			ImGui::TextColored(palette.textMuted, "%s", tr.get("sectionAddressesTitle"));
			ImGui::PopFont();

			// Address tabs strip
			for (size_t i = 0; i < editCfg.addresses.size(); i++)
			{
				const AddressProfile& p = editCfg.addresses[i];
				std::string tabLbl = std::to_string(i + 1) + ". " + ((int)i == editAddrIndex
					? (ScheduleProcessor::trim(labelBuf).empty()
						? (ScheduleProcessor::trim(streetBuf).empty() ? std::string(u8"Нова адреса") : (ScheduleProcessor::trim(streetBuf) + (ScheduleProcessor::trim(houseBuf).empty() ? "" : (", " + ScheduleProcessor::trim(houseBuf)))))
						: ScheduleProcessor::trim(labelBuf))
					: p.getDisplayName());

				float tw = ImGui::CalcTextSize(tabLbl.c_str()).x + sc(22.0f);
				if (i > 0 && ImGui::GetContentRegionAvail().x > tw + sc(6.0f))
				{
					ImGui::SameLine(0, sc(6.0f));
				}
				bool sel = ((int)i == editAddrIndex);
				ImGui::PushStyleColor(ImGuiCol_Button, sel ? palette.yellow : palette.bgSubtle);
				ImGui::PushStyleColor(ImGuiCol_ButtonHovered, sel ? palette.yellowHover : palette.bgHover);
				ImGui::PushStyleColor(ImGuiCol_Text, sel ? hexColor(0x16181d) : palette.textSecondary);
				if (ImGui::Button((tabLbl + "##ed_addr_" + std::to_string(i)).c_str()))
				{
					if ((int)i != editAddrIndex)
					{
						commitBuffersToEditAddress();
						editAddrIndex = (int)i;
						syncBuffersFromEditAddress(schedulesById, cb);
					}
				}
				ImGui::PopStyleColor(3);
			}

			// + Add Address button
			{
				float addW = ImGui::CalcTextSize(tr.get("btnAddAddress")).x + sc(20.0f);
				if (ImGui::GetContentRegionAvail().x > addW + sc(6.0f))
				{
					ImGui::SameLine(0, sc(6.0f));
				}
				ImGui::PushStyleColor(ImGuiCol_Button, palette.bgElevated);
				ImGui::PushStyleColor(ImGuiCol_ButtonHovered, palette.bgHover);
				ImGui::PushStyleColor(ImGuiCol_Text, palette.yellow);
				if (ImGui::Button(tr.get("btnAddAddress")))
				{
					commitBuffersToEditAddress();
					AddressProfile np;
					np.id = editCfg.generateNextAddressId();
					np.region = editCfg.addresses[(size_t)editAddrIndex].region;
					np.city = editCfg.addresses[(size_t)editAddrIndex].city;
					editCfg.addresses.push_back(np);
					editAddrIndex = (int)editCfg.addresses.size() - 1;
					syncBuffersFromEditAddress(schedulesById, cb);
				}
				ImGui::PopStyleColor(3);
			}

			// Delete current address button (only when 2+ addresses)
			if (editCfg.addresses.size() > 1)
			{
				float delW = ImGui::CalcTextSize(tr.get("btnDeleteAddress")).x + sc(20.0f);
				if (ImGui::GetContentRegionAvail().x > delW + sc(6.0f))
				{
					ImGui::SameLine(0, sc(6.0f));
				}
				ImGui::PushStyleColor(ImGuiCol_Button, palette.errorBg);
				ImGui::PushStyleColor(ImGuiCol_ButtonHovered, palette.errorBorder);
				ImGui::PushStyleColor(ImGuiCol_Border, palette.errorBorder);
				ImGui::PushStyleColor(ImGuiCol_Text, palette.errorText);
				if (ImGui::Button(tr.get("btnDeleteAddress")))
				{
					editCfg.addresses.erase(editCfg.addresses.begin() + editAddrIndex);
					if (editAddrIndex >= (int)editCfg.addresses.size())
					{
						editAddrIndex = (int)editCfg.addresses.size() - 1;
					}
					if (editCfg.activeAddressIndex >= (int)editCfg.addresses.size())
					{
						editCfg.activeAddressIndex = 0;
					}
					syncBuffersFromEditAddress(schedulesById, cb);
				}
				ImGui::PopStyleColor(4);
			}

			ImGui::Spacing();

			// === ACTIVE ADDRESS EDITOR ===
			AddressProfile& curAddr = editCfg.addresses[(size_t)editAddrIndex];
			ScheduleData curAddrSched;
			auto curSchedIt = schedulesById.find(curAddr.id);
			if (curSchedIt != schedulesById.end()) curAddrSched = curSchedIt->second;

			// Custom label input
			ImGui::PushFont(fontSmall);
			ImGui::TextColored(palette.textSecondary, "%s", tr.get("labelAddressName"));
			ImGui::PopFont();
			ImGui::SetNextItemWidth(-1.0f);
			ImGui::InputTextWithHint("##inp_addr_label", tr.get("placeholderAddressName"), labelBuf, sizeof(labelBuf));

			// Region dropdown
			std::vector<RegionInfo> regions = ScheduleProcessor::getRegions();
			RegionInfo curReg = ScheduleProcessor::getRegionById(curAddr.region);
			std::string curRegDisp = (tr.getLanguage() == "en")
				? (curReg.nameEn + " (" + curReg.operatorEn + ")")
				: (curReg.nameUk + " (" + curReg.operatorUk + ")");

			ImGui::PushFont(fontSmall);
			ImGui::TextColored(palette.textSecondary, "%s", tr.get("labelRegion"));
			ImGui::PopFont();
			ImGui::SetNextItemWidth(-1.0f);
			if (ImGui::BeginCombo("##region_combo", curRegDisp.c_str()))
			{
				for (size_t i = 0; i < regions.size(); i++)
				{
					std::string disp = (tr.getLanguage() == "en")
						? (regions[i].nameEn + " (" + regions[i].operatorEn + ")")
						: (regions[i].nameUk + " (" + regions[i].operatorUk + ")");
					bool sel = (regions[i].id == curAddr.region);
					if (ImGui::Selectable(disp.c_str(), sel))
					{
						curAddr.region = regions[i].id;
						std::memset(cityBuf, 0, sizeof(cityBuf));
						std::memset(streetBuf, 0, sizeof(streetBuf));
						std::memset(houseBuf, 0, sizeof(houseBuf));
						if (!regions[i].hasCity)
						{
							strncpy_s(cityBuf, regions[i].fixedCity.c_str(), sizeof(cityBuf) - 1);
						}
						housesLoadedKey.clear();
						housesList.clear();
						housesGroups.clear();
						detectedGroups.clear();
						dirStatusRegion = curAddr.region;
						if (dirCache.find(curAddr.region) != dirCache.end() && dirCache[curAddr.region].loaded)
						{
							dirStatusState = "ready";
						}
						else
						{
							dirStatusState = "loading";
							if (cb.onRequestDirectory) cb.onRequestDirectory(curAddr.region, false);
						}
					}
				}
				ImGui::EndCombo();
			}

			// Directory status banner
			{
				bool isReady = (dirStatusState == "ready" && dirCache.find(curAddr.region) != dirCache.end());
				bool isErr = (dirStatusState == "error");
				ImVec4 bg = isReady ? palette.okBg : (isErr ? palette.outageBg : palette.syncBg);
				ImVec4 br = isReady ? palette.okBorder : (isErr ? palette.outageBorder : palette.syncBorder);
				ImVec4 tx = isReady ? palette.okText : (isErr ? palette.outageText : palette.syncText);

				std::string dirTxt;
				std::string regName = (tr.getLanguage() == "en") ? curReg.nameEn : curReg.nameUk;
				if (isReady)
				{
					const AddressDirectory& d = dirCache[curAddr.region];
					size_t cnt = curReg.hasCity ? d.cities.size() : (d.streetsByCity.count(curReg.fixedCity) ? d.streetsByCity.at(curReg.fixedCity).size() : 0);
					const char* unit = curReg.hasCity ? tr.get("dirCitiesUnit") : tr.get("dirStreetsUnit");
					dirTxt = regName + ": " + tr.get("dirLoaded") + " (" + std::to_string(cnt) + " " + unit + ")";
				}
				else if (isErr)
				{
					dirTxt = tr.get("dirError");
				}
				else
				{
					dirTxt = std::string(tr.get("dirLoading")) + " " + regName + "...";
				}

				float dirH = ImGui::GetFrameHeight() + sc(4.0f);
				ImGui::PushStyleColor(ImGuiCol_ChildBg, bg);
				ImGui::PushStyleColor(ImGuiCol_Border, br);
				ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(sc(12.0f), 0.0f));
				ImGui::BeginChild("##dir_stat", ImVec2(-1.0f, dirH), true, ImGuiWindowFlags_NoScrollbar);
				ImGui::PushFont(fontSmall);
				ImVec2 dts = ImGui::CalcTextSize(dirTxt.c_str());
				ImGui::SetCursorPosY(std::floor((dirH - dts.y) * 0.5f));
				ImGui::TextColored(tx, "%s", dirTxt.c_str());
				ImGui::PopFont();
				ImGui::EndChild();
				ImGui::PopStyleVar();
				ImGui::PopStyleColor(2);
			}

			// City input + autocomplete
			if (curReg.hasCity)
			{
				ImGui::PushFont(fontSmall);
				ImGui::TextColored(palette.textSecondary, "%s", tr.get("labelInputCity"));
				ImGui::PopFont();
				ImGui::SetNextItemWidth(-1.0f);
				bool cityEdited = ImGui::InputTextWithHint("##inp_city", tr.get("placeholderCity"), cityBuf, sizeof(cityBuf));
				if (ImGui::IsItemActivated() || cityEdited)
				{
					cityDropdownOpen = true;
					streetDropdownOpen = false;
					houseDropdownOpen = false;
				}
				if (cityDropdownOpen && dirCache.find(curAddr.region) != dirCache.end())
				{
					std::vector<std::string> sugg = ScheduleProcessor::filterSuggestions(dirCache[curAddr.region].cities, cityBuf, 40);
					if (!sugg.empty())
					{
						float rowH = ImGui::GetTextLineHeightWithSpacing();
						float dh = std::min(sc(180.0f), (float)sugg.size() * rowH + sc(14.0f));
						ImGui::PushStyleColor(ImGuiCol_ChildBg, palette.bgSubtle);
						ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(sc(8.0f), sc(6.0f)));
						ImGui::BeginChild("##ac_city", ImVec2(-1.0f, dh), true);
						for (size_t i = 0; i < sugg.size(); i++)
						{
							if (ImGui::Selectable((sugg[i] + "##ac_c_" + std::to_string(i)).c_str()))
							{
								strncpy_s(cityBuf, sugg[i].c_str(), sizeof(cityBuf) - 1);
								std::memset(streetBuf, 0, sizeof(streetBuf));
								std::memset(houseBuf, 0, sizeof(houseBuf));
								housesLoadedKey.clear();
								housesList.clear();
								housesGroups.clear();
								detectedGroups.clear();
								cityDropdownOpen = false;
							}
						}
						ImGui::EndChild();
						ImGui::PopStyleVar();
						ImGui::PopStyleColor();
					}
				}
			}

			// Street input + autocomplete
			ImGui::PushFont(fontSmall);
			ImGui::TextColored(palette.textSecondary, "%s", tr.get("labelInputStreet"));
			ImGui::PopFont();
			ImGui::SetNextItemWidth(-1.0f);
			const char* stPlaceholder = curReg.hasCity
				? (ScheduleProcessor::trim(cityBuf).empty() ? tr.get("placeholderStreetSelectCity") : tr.get("placeholderStreetType"))
				: tr.get("placeholderStreetKyiv");
			bool streetEdited = ImGui::InputTextWithHint("##inp_street", stPlaceholder, streetBuf, sizeof(streetBuf));
			if (ImGui::IsItemActivated() || streetEdited)
			{
				streetDropdownOpen = true;
				cityDropdownOpen = false;
				houseDropdownOpen = false;
			}
			if (streetDropdownOpen && dirCache.find(curAddr.region) != dirCache.end())
			{
				const AddressDirectory& d = dirCache[curAddr.region];
				std::string cKey = curReg.hasCity ? ScheduleProcessor::trim(cityBuf) : curReg.fixedCity;
				auto stIt = d.streetsByCity.find(cKey);
				if (stIt != d.streetsByCity.end())
				{
					std::vector<std::string> sugg = ScheduleProcessor::filterSuggestions(stIt->second, streetBuf, 40);
					if (!sugg.empty())
					{
						float rowH = ImGui::GetTextLineHeightWithSpacing();
						float dh = std::min(sc(180.0f), (float)sugg.size() * rowH + sc(14.0f));
						ImGui::PushStyleColor(ImGuiCol_ChildBg, palette.bgSubtle);
						ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(sc(8.0f), sc(6.0f)));
						ImGui::BeginChild("##ac_street", ImVec2(-1.0f, dh), true);
						for (size_t i = 0; i < sugg.size(); i++)
						{
							if (ImGui::Selectable((sugg[i] + "##ac_s_" + std::to_string(i)).c_str()))
							{
								strncpy_s(streetBuf, sugg[i].c_str(), sizeof(streetBuf) - 1);
								std::memset(houseBuf, 0, sizeof(houseBuf));
								housesLoadedKey.clear();
								detectedGroups.clear();
								streetDropdownOpen = false;
								triggerHousesIfReady(cb);
							}
						}
						ImGui::EndChild();
						ImGui::PopStyleVar();
						ImGui::PopStyleColor();
					}
				}
			}

			// House input
			ImGui::PushFont(fontSmall);
			ImGui::TextColored(palette.textSecondary, "%s", tr.get("labelInputHouse"));
			ImGui::PopFont();
			ImGui::SetNextItemWidth(-1.0f);
			bool houseEdited = ImGui::InputTextWithHint("##inp_house", tr.get("placeholderHouse"), houseBuf, sizeof(houseBuf));
			if (ImGui::IsItemActivated())
			{
				houseDropdownOpen = true;
				cityDropdownOpen = false;
				streetDropdownOpen = false;
				triggerHousesIfReady(cb);
			}
			if (houseEdited)
			{
				houseDropdownOpen = true;
				updateDetectedGroupsFromHouse(curAddrSched);
			}

			ImGui::PushFont(fontSmall);
			if (housesLoading)
			{
				ImGui::TextColored(palette.textMuted, "%s", tr.get("housesLoadingHint"));
			}
			else if (!housesList.empty())
			{
				ImGui::TextColored(palette.textMuted, "%s %zu", tr.get("housesFoundHint"), housesList.size());
			}
			ImGui::PopFont();

			if (houseDropdownOpen && !housesList.empty())
			{
				std::vector<std::string> sugg = ScheduleProcessor::filterSuggestions(housesList, houseBuf, 40);
				if (!sugg.empty())
				{
					float rowH = ImGui::GetTextLineHeightWithSpacing();
					float dh = std::min(sc(180.0f), (float)sugg.size() * rowH + sc(14.0f));
					ImGui::PushStyleColor(ImGuiCol_ChildBg, palette.bgSubtle);
					ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(sc(8.0f), sc(6.0f)));
					ImGui::BeginChild("##ac_house", ImVec2(-1.0f, dh), true);
					for (size_t i = 0; i < sugg.size(); i++)
					{
						std::string rowLbl = sugg[i];
						auto git = housesGroups.find(sugg[i]);
						if (git != housesGroups.end())
						{
							rowLbl += std::string(u8"  ·  ") + git->second.groupLabel;
						}
						if (ImGui::Selectable((rowLbl + "##ac_h_" + std::to_string(i)).c_str()))
						{
							strncpy_s(houseBuf, sugg[i].c_str(), sizeof(houseBuf) - 1);
							houseDropdownOpen = false;
							updateDetectedGroupsFromHouse(curAddrSched);
						}
					}
					ImGui::EndChild();
					ImGui::PopStyleVar();
					ImGui::PopStyleColor();
				}
			}

			// Detected queue preview
			if (!detectedGroups.empty())
			{
				std::string gListStr;
				for (size_t i = 0; i < detectedGroups.size(); i++)
				{
					if (i > 0) gListStr += " / ";
					gListStr += ScheduleProcessor::formatGroupLabelForLang(detectedGroups[i].groupKey, detectedGroups[i].groupLabel, tr.getLanguage());
				}
				float detH = ImGui::GetFrameHeight() + sc(4.0f);
				ImGui::PushStyleColor(ImGuiCol_ChildBg, palette.outageBg);
				ImGui::PushStyleColor(ImGuiCol_Border, palette.outageBorder);
				ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(sc(12.0f), 0.0f));
				ImGui::BeginChild("##det_q", ImVec2(-1.0f, detH), true, ImGuiWindowFlags_NoScrollbar);
				const char* pref = detectedGroups.size() > 1 ? tr.get("detectedGroupsMultiPrefix") : tr.get("detectedQueuePrefix");
				std::string detFull = std::string(pref) + " " + gListStr;
				ImVec2 detSz = ImGui::CalcTextSize(detFull.c_str());
				ImGui::SetCursorPosY(std::floor((detH - detSz.y) * 0.5f));
				ImGui::TextColored(palette.outageText, "%s", detFull.c_str());
				ImGui::EndChild();
				ImGui::PopStyleVar();
				ImGui::PopStyleColor(2);
			}

			// Multi-group Display Selector
			if (detectedGroups.size() > 1)
			{
				ImGui::PushFont(fontSmall);
				ImGui::TextColored(palette.textSecondary, "%s", tr.get("labelDisplayGroupMode"));
				ImGui::PopFont();
				std::string curDisp = (curAddr.displayGroupMode == "all")
					? std::string(tr.get("groupModeAllLabel"))
					: (std::string(tr.get("groupModeSinglePrefix")) + " " + ScheduleProcessor::formatGroupLabelForLang(curAddr.displayGroupMode, "", tr.getLanguage()));
				ImGui::SetNextItemWidth(-1.0f);
				if (ImGui::BeginCombo("##disp_grp_combo", curDisp.c_str()))
				{
					if (ImGui::Selectable(tr.get("groupModeAllLabel"), curAddr.displayGroupMode == "all"))
					{
						curAddr.displayGroupMode = "all";
					}
					for (size_t i = 0; i < detectedGroups.size(); i++)
					{
						std::string opt = std::string(tr.get("groupModeSinglePrefix")) + " " + ScheduleProcessor::formatGroupLabelForLang(detectedGroups[i].groupKey, detectedGroups[i].groupLabel, tr.getLanguage());
						if (ImGui::Selectable(opt.c_str(), curAddr.displayGroupMode == detectedGroups[i].groupKey))
						{
							curAddr.displayGroupMode = detectedGroups[i].groupKey;
						}
					}
					ImGui::EndCombo();
				}
			}

			ImGui::Spacing();

			// === PER-ADDRESS NOTIFICATIONS & SOUND ===
			ImGui::PushStyleColor(ImGuiCol_ChildBg, palette.bgSubtle);
			ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(sc(14.0f), sc(12.0f)));
			ImGui::BeginChild("##sys_section", ImVec2(-1.0f, 0.0f), ImGuiChildFlags_Border | ImGuiChildFlags_AutoResizeY, ImGuiWindowFlags_NoScrollbar);

			ImGui::PushFont(fontSmall);
			ImGui::TextColored(palette.textMuted, "%s", tr.get("sectionAddrNotifyTitle"));
			ImGui::PopFont();
			ImGui::Spacing();

			auto makePreviewProfile = [&]() -> AddressProfile
			{
				AddressProfile prev = curAddr;
				prev.label = ScheduleProcessor::trim(labelBuf);
				prev.city = curReg.hasCity ? ScheduleProcessor::trim(cityBuf) : curReg.fixedCity;
				prev.street = ScheduleProcessor::trim(streetBuf);
				prev.house = ScheduleProcessor::trim(houseBuf);
				return prev;
			};

			// 1. Outage notifications
			ImGui::Checkbox(tr.get("toggleNotify"), &curAddr.notificationsEnabled);
			if (curAddr.notificationsEnabled)
			{
				ImGui::Indent(sc(22.0f));
				ImGui::PushFont(fontSmall);
				ImGui::TextColored(palette.textSecondary, "%s", tr.get("labelNotifyLead"));
				ImGui::PopFont();
				int presets[4] = { 5, 10, 15, 30 };
				for (int p = 0; p < 4; p++)
				{
					if (p > 0) ImGui::SameLine(0, sc(5.0f));
					bool sel = (curAddr.notifyMinutesBefore == presets[p]);
					ImGui::PushStyleColor(ImGuiCol_Button, sel ? palette.yellow : palette.bgCard);
					ImGui::PushStyleColor(ImGuiCol_Text, sel ? hexColor(0x16181d) : palette.textSecondary);
					std::string cLbl = std::to_string(presets[p]) + " " + tr.get("unitMin") + "##off_p_" + std::to_string(p);
					if (ImGui::Button(cLbl.c_str()))
					{
						curAddr.notifyMinutesBefore = presets[p];
					}
					ImGui::PopStyleColor(2);
				}
				ImGui::SameLine(0, sc(8.0f));
				ImGui::SetNextItemWidth(sc(76.0f));
				ImGui::InputInt("##off_mins", &curAddr.notifyMinutesBefore, 0, 0);
				if (curAddr.notifyMinutesBefore < 1) curAddr.notifyMinutesBefore = 1;
				if (curAddr.notifyMinutesBefore > 180) curAddr.notifyMinutesBefore = 180;

				if (detectedGroups.size() > 1)
				{
					ImGui::PushFont(fontSmall);
					ImGui::TextColored(palette.textSecondary, "%s", tr.get("labelNotifyGroupMode"));
					ImGui::PopFont();
					std::string curN = (curAddr.notifyGroupMode == "all")
						? std::string(tr.get("notifyGroupAllOption"))
						: (std::string(tr.get("groupModeSinglePrefix")) + " " + ScheduleProcessor::formatGroupLabelForLang(curAddr.notifyGroupMode, "", tr.getLanguage()));
					ImGui::SetNextItemWidth(sc(240.0f));
					if (ImGui::BeginCombo("##notif_grp_combo", curN.c_str()))
					{
						if (ImGui::Selectable(tr.get("notifyGroupAllOption"), curAddr.notifyGroupMode == "all")) curAddr.notifyGroupMode = "all";
						for (size_t i = 0; i < detectedGroups.size(); i++)
						{
							std::string opt = std::string(tr.get("groupModeSinglePrefix")) + " " + ScheduleProcessor::formatGroupLabelForLang(detectedGroups[i].groupKey, detectedGroups[i].groupLabel, tr.getLanguage());
							if (ImGui::Selectable(opt.c_str(), curAddr.notifyGroupMode == detectedGroups[i].groupKey)) curAddr.notifyGroupMode = detectedGroups[i].groupKey;
						}
						ImGui::EndCombo();
					}
				}

				ImGui::Checkbox(tr.get("toggleSound"), &curAddr.notifySoundEnabled);
				if (curAddr.notifySoundEnabled)
				{
					std::string sName = curAddr.notifySoundFile.empty() ? std::string(tr.get("soundDefaultLabel")) : getFileBasename(curAddr.notifySoundFile);
					ImGui::AlignTextToFramePadding();
					ImGui::TextColored(palette.textMuted, "%s", sName.c_str());
					ImGui::SameLine(0, sc(8.0f));
					if (ImGui::SmallButton((std::string(tr.get("btnPickSound")) + "##pick_off").c_str()))
					{
						if (cb.onPickSoundFile)
						{
							std::string picked = cb.onPickSoundFile(editCfg.language);
							if (!picked.empty()) curAddr.notifySoundFile = picked;
						}
					}
					if (!curAddr.notifySoundFile.empty())
					{
						ImGui::SameLine(0, sc(6.0f));
						if (ImGui::SmallButton((std::string(tr.get("btnClearSound")) + "##clr_off").c_str()))
						{
							curAddr.notifySoundFile.clear();
						}
					}
				}

				if (ImGui::Button(tr.get("btnTestNotify")))
				{
					if (cb.onTestNotification) cb.onTestNotification(0, makePreviewProfile(), editCfg.language);
					testOutageFeedbackUntil = GetTickCount64() + 3000ULL;
				}
				if (GetTickCount64() < testOutageFeedbackUntil)
				{
					ImGui::SameLine(0, sc(10.0f));
					ImGui::TextColored(hexColor(0x22c55e), "%s", tr.get("testNotifySent"));
				}
				ImGui::Unindent(sc(22.0f));
			}

			ImGui::Spacing();
			ImGui::Separator();
			ImGui::Spacing();

			// 2. Separate Power-ON notifications
			ImGui::Checkbox(tr.get("toggleRestoreNotify"), &curAddr.restoreNotificationsEnabled);
			if (curAddr.restoreNotificationsEnabled)
			{
				ImGui::Indent(sc(22.0f));
				ImGui::PushFont(fontSmall);
				ImGui::TextColored(palette.textSecondary, "%s", tr.get("labelRestoreLead"));
				ImGui::PopFont();
				int rPresets[5] = { 0, 5, 10, 15, 30 };
				for (int p = 0; p < 5; p++)
				{
					if (p > 0) ImGui::SameLine(0, sc(5.0f));
					bool sel = (curAddr.restoreNotifyMinutesBefore == rPresets[p]);
					ImGui::PushStyleColor(ImGuiCol_Button, sel ? palette.yellow : palette.bgCard);
					ImGui::PushStyleColor(ImGuiCol_Text, sel ? hexColor(0x16181d) : palette.textSecondary);
					std::string cLbl = (rPresets[p] == 0 ? std::string(tr.get("restoreChipNow")) : (std::to_string(rPresets[p]) + " " + tr.get("unitMin"))) + "##on_p_" + std::to_string(p);
					if (ImGui::Button(cLbl.c_str()))
					{
						curAddr.restoreNotifyMinutesBefore = rPresets[p];
					}
					ImGui::PopStyleColor(2);
				}
				ImGui::SameLine(0, sc(8.0f));
				ImGui::SetNextItemWidth(sc(76.0f));
				ImGui::InputInt("##on_mins", &curAddr.restoreNotifyMinutesBefore, 0, 0);
				if (curAddr.restoreNotifyMinutesBefore < 0) curAddr.restoreNotifyMinutesBefore = 0;
				if (curAddr.restoreNotifyMinutesBefore > 180) curAddr.restoreNotifyMinutesBefore = 180;

				if (detectedGroups.size() > 1)
				{
					ImGui::PushFont(fontSmall);
					ImGui::TextColored(palette.textSecondary, "%s", tr.get("labelRestoreGroupMode"));
					ImGui::PopFont();
					std::string curR = (curAddr.restoreNotifyGroupMode == "all")
						? std::string(tr.get("notifyGroupAllOption"))
						: (std::string(tr.get("groupModeSinglePrefix")) + " " + ScheduleProcessor::formatGroupLabelForLang(curAddr.restoreNotifyGroupMode, "", tr.getLanguage()));
					ImGui::SetNextItemWidth(sc(240.0f));
					if (ImGui::BeginCombo("##restore_grp_combo", curR.c_str()))
					{
						if (ImGui::Selectable(tr.get("notifyGroupAllOption"), curAddr.restoreNotifyGroupMode == "all")) curAddr.restoreNotifyGroupMode = "all";
						for (size_t i = 0; i < detectedGroups.size(); i++)
						{
							std::string opt = std::string(tr.get("groupModeSinglePrefix")) + " " + ScheduleProcessor::formatGroupLabelForLang(detectedGroups[i].groupKey, detectedGroups[i].groupLabel, tr.getLanguage());
							if (ImGui::Selectable(opt.c_str(), curAddr.restoreNotifyGroupMode == detectedGroups[i].groupKey)) curAddr.restoreNotifyGroupMode = detectedGroups[i].groupKey;
						}
						ImGui::EndCombo();
					}
				}

				ImGui::Checkbox(tr.get("toggleRestoreSound"), &curAddr.restoreNotifySoundEnabled);
				if (curAddr.restoreNotifySoundEnabled)
				{
					std::string rsName = curAddr.restoreNotifySoundFile.empty() ? std::string(tr.get("soundRestoreDefaultLabel")) : getFileBasename(curAddr.restoreNotifySoundFile);
					ImGui::AlignTextToFramePadding();
					ImGui::TextColored(palette.textMuted, "%s", rsName.c_str());
					ImGui::SameLine(0, sc(8.0f));
					if (ImGui::SmallButton((std::string(tr.get("btnPickSound")) + "##pick_on").c_str()))
					{
						if (cb.onPickSoundFile)
						{
							std::string picked = cb.onPickSoundFile(editCfg.language);
							if (!picked.empty()) curAddr.restoreNotifySoundFile = picked;
						}
					}
					if (!curAddr.restoreNotifySoundFile.empty())
					{
						ImGui::SameLine(0, sc(6.0f));
						if (ImGui::SmallButton((std::string(tr.get("btnClearSound")) + "##clr_on").c_str()))
						{
							curAddr.restoreNotifySoundFile.clear();
						}
					}
				}

				if (ImGui::Button(tr.get("btnTestRestoreNotify")))
				{
					if (cb.onTestNotification) cb.onTestNotification(1, makePreviewProfile(), editCfg.language);
					testRestoreFeedbackUntil = GetTickCount64() + 3000ULL;
				}
				if (GetTickCount64() < testRestoreFeedbackUntil)
				{
					ImGui::SameLine(0, sc(10.0f));
					ImGui::TextColored(hexColor(0x22c55e), "%s", tr.get("testNotifySent"));
				}
				ImGui::Unindent(sc(22.0f));
			}

			ImGui::Spacing();
			ImGui::Separator();
			ImGui::Spacing();

			// 3. Schedule Change Notifications
			ImGui::Checkbox(tr.get("toggleScheduleChangeNotify"), &curAddr.scheduleChangeNotifyEnabled);
			if (curAddr.scheduleChangeNotifyEnabled)
			{
				ImGui::Indent(sc(22.0f));
				ImGui::Checkbox(tr.get("toggleScheduleChangeSound"), &curAddr.scheduleChangeSoundEnabled);
				if (curAddr.scheduleChangeSoundEnabled)
				{
					std::string csName = curAddr.scheduleChangeSoundFile.empty() ? std::string(tr.get("soundChangeDefaultLabel")) : getFileBasename(curAddr.scheduleChangeSoundFile);
					ImGui::AlignTextToFramePadding();
					ImGui::TextColored(palette.textMuted, "%s", csName.c_str());
					ImGui::SameLine(0, sc(8.0f));
					if (ImGui::SmallButton((std::string(tr.get("btnPickSound")) + "##pick_chg").c_str()))
					{
						if (cb.onPickSoundFile)
						{
							std::string picked = cb.onPickSoundFile(editCfg.language);
							if (!picked.empty()) curAddr.scheduleChangeSoundFile = picked;
						}
					}
					if (!curAddr.scheduleChangeSoundFile.empty())
					{
						ImGui::SameLine(0, sc(6.0f));
						if (ImGui::SmallButton((std::string(tr.get("btnClearSound")) + "##clr_chg").c_str()))
						{
							curAddr.scheduleChangeSoundFile.clear();
						}
					}
				}

				if (ImGui::Button(tr.get("btnTestChangeNotify")))
				{
					if (cb.onTestNotification) cb.onTestNotification(2, makePreviewProfile(), editCfg.language);
					testChangeFeedbackUntil = GetTickCount64() + 3000ULL;
				}
				if (GetTickCount64() < testChangeFeedbackUntil)
				{
					ImGui::SameLine(0, sc(10.0f));
					ImGui::TextColored(hexColor(0x22c55e), "%s", tr.get("testNotifySent"));
				}
				ImGui::Unindent(sc(22.0f));
			}

			ImGui::EndChild();
			ImGui::PopStyleVar();
			ImGui::PopStyleColor();

			ImGui::Spacing();
			ImGui::PushFont(fontSmall);
			ImGui::TextColored(palette.textMuted, "%s %s", tr.get("configFileLabel"), configPathDisplay.c_str());
			ImGui::PopFont();

			ImGui::EndChild(); // settings_scroll

			// Bottom Action Bar
			ImGui::Separator();
			ImGui::Spacing();

			const char* saveLbl = modalRequiredFirstRun ? tr.get("btnSaveFirstRun") : tr.get("btnSaveSettings");
			float saveW = ImGui::CalcTextSize(saveLbl).x + sc(32.0f);
			float cancelW = modalRequiredFirstRun ? 0.0f : (ImGui::CalcTextSize(tr.get("btnCancel")).x + sc(28.0f));
			float btnGap = sc(8.0f);
			float actBtnH = ImGui::GetFrameHeight() + sc(6.0f);
			float btnTotalW = saveW + (modalRequiredFirstRun ? 0.0f : (cancelW + btnGap));
			ImGui::SetCursorPosX(ImGui::GetWindowContentRegionMax().x - btnTotalW);

			if (!modalRequiredFirstRun)
			{
				if (ImGui::Button(tr.get("btnCancel"), ImVec2(cancelW, actBtnH)))
				{
					tr.setLanguage(originalLang);
					queueTheme(originalTheme);
					if (editCfg.uiScalePercent != originalScalePercent && cb.onUiScalePreview)
					{
						cb.onUiScalePreview(originalScalePercent);
					}
					modalOpen = false;
					ImGui::CloseCurrentPopup();
					if (cb.onModalOpenChanged) cb.onModalOpenChanged(false);
				}
				ImGui::SameLine(0, btnGap);
			}

			// Validate that current edited address (or at least one saved address) is complete
			bool curComplete = !ScheduleProcessor::trim(streetBuf).empty() &&
				!ScheduleProcessor::trim(houseBuf).empty() &&
				(!curReg.hasCity || !ScheduleProcessor::trim(cityBuf).empty());
			bool anyComplete = curComplete;
			if (!anyComplete)
			{
				for (size_t i = 0; i < editCfg.addresses.size(); i++)
				{
					if ((int)i != editAddrIndex && editCfg.addresses[i].isComplete())
					{
						anyComplete = true;
						break;
					}
				}
			}

			ImGui::BeginDisabled(!anyComplete);
			ImGui::PushStyleColor(ImGuiCol_Button, palette.yellow);
			ImGui::PushStyleColor(ImGuiCol_ButtonHovered, palette.yellowHover);
			ImGui::PushStyleColor(ImGuiCol_Text, hexColor(0x16181d));
			if (ImGui::Button(saveLbl, ImVec2(saveW, actBtnH)))
			{
				commitBuffersToEditAddress();
				// Remove any incomplete extra empty addresses if user clicked "+ Add" then saved without filling
				std::vector<AddressProfile> cleaned;
				for (size_t i = 0; i < editCfg.addresses.size(); i++)
				{
					if (editCfg.addresses[i].isComplete())
					{
						cleaned.push_back(editCfg.addresses[i]);
					}
				}
				if (!cleaned.empty())
				{
					editCfg.addresses = cleaned;
				}
				if (editAddrIndex < (int)editCfg.addresses.size() && editCfg.addresses[(size_t)editAddrIndex].isComplete())
				{
					editCfg.activeAddressIndex = editAddrIndex;
				}
				else
				{
					editCfg.activeAddressIndex = 0;
				}

				bool anyAddrChanged = modalRequiredFirstRun || (editCfg.addresses.size() != savedCfg.addresses.size());
				if (!anyAddrChanged)
				{
					for (size_t i = 0; i < editCfg.addresses.size(); i++)
					{
						if (editCfg.addresses[i].region != savedCfg.addresses[i].region ||
							editCfg.addresses[i].city != savedCfg.addresses[i].city ||
							editCfg.addresses[i].street != savedCfg.addresses[i].street ||
							editCfg.addresses[i].house != savedCfg.addresses[i].house)
						{
							anyAddrChanged = true;
							break;
						}
					}
				}

				modalOpen = false;
				modalRequiredFirstRun = false;
				ImGui::CloseCurrentPopup();
				if (cb.onModalOpenChanged) cb.onModalOpenChanged(false);
				if (cb.onSaveSettings) cb.onSaveSettings(editCfg, anyAddrChanged);
			}
			ImGui::PopStyleColor(3);
			ImGui::EndDisabled();
		}

		ImGui::EndPopup();
	}

	ImGui::PopStyleColor();
	ImGui::PopStyleVar(2);
}

void UiRenderer::render(const AppSettings& cfg, const std::map<std::string, ScheduleData>& schedulesById, Translator& tr, bool isBusy, bool hasConfig, const UiCallbacks& cb)
{
	if (!pendingThemeName.empty())
	{
		std::string t = pendingThemeName;
		pendingThemeName.clear();
		applyTheme(t);
	}

	ImGuiIO& io = ImGui::GetIO();
	ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f), ImGuiCond_Always);
	ImGui::SetNextWindowSize(io.DisplaySize, ImGuiCond_Always);

	const AddressProfile& activeAddr = cfg.activeAddress();
	ScheduleData activeData;
	auto sit = schedulesById.find(activeAddr.id);
	if (sit != schedulesById.end())
	{
		activeData = sit->second;
	}

	ImGuiWindowFlags rootFlags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoCollapse;
	ImGui::Begin("##dtek_root", nullptr, rootFlags);

	renderModernLayout(cfg, schedulesById, activeData, tr, isBusy, hasConfig, cb);
	renderSettingsModal(cfg, schedulesById, tr, cb);

	ImGui::End();
}
