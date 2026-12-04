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
	fontGrid = nullptr;
	uiScale = 1.0f;
	currentThemeName = "dark";
	originalScalePercent = 0;
	modalOpen = false;
	modalRequiredFirstRun = false;
	modalTab = 0;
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
	}

	if (!fontRegular)
	{
		fontRegular = io.Fonts->AddFontDefault();
	}
	if (!fontSmall) fontSmall = fontRegular;
	if (!fontGrid) fontGrid = fontSmall;
	if (!fontBold) fontBold = fontRegular;
	if (!fontTitle) fontTitle = fontBold;
}

void UiRenderer::applyTheme(const std::string& themeName)
{
	currentThemeName = (themeName == "light") ? "light" : "dark";
	bool light = (currentThemeName == "light");
	if (!light)
	{
		palette.bgPage = hexColor(0x11151d);
		palette.bgCard = hexColor(0x19202c);
		palette.bgSubtle = hexColor(0x141a24);
		palette.bgElevated = hexColor(0x212a3a);
		palette.bgHover = hexColor(0x273245);
		palette.textMain = hexColor(0xedf2f7);
		palette.textSecondary = hexColor(0xcbd5e1);
		palette.textMuted = hexColor(0x94a3b8);
		palette.border = hexColor(0x2b3648);
		palette.yellow = hexColor(0xffd500);
		palette.yellowHover = hexColor(0xf0c800);
		palette.outageBg = hexColor(0x332910);
		palette.outageBorder = hexColor(0x8f7020);
		palette.outageText = hexColor(0xfef3c7);
		palette.okBg = hexColor(0x112b20);
		palette.okBorder = hexColor(0x267352);
		palette.okText = hexColor(0xd1fae5);
		palette.slotOff = hexColor(0x3c475b);
		palette.slotOn = hexColor(0x192130);
		palette.slotMaybe = hexColor(0x2a3446);
		palette.slotIcon = hexColor(0xf1f5f9);
		palette.currentHour = hexColor(0x60a5fa);
		palette.currentHourBg = hexColor(0x1c2d4a);
		palette.syncBg = hexColor(0x17253e);
		palette.syncBorder = hexColor(0x2b4a7a);
		palette.syncText = hexColor(0xbfdbfe);
		palette.errorBg = hexColor(0x3b171c);
		palette.errorBorder = hexColor(0x8c2f3b);
		palette.errorText = hexColor(0xfecdd3);
		palette.pillBg = hexColor(0x1d2b45);
		palette.pillBorder = hexColor(0x334e7e);
		palette.pillText = hexColor(0xbfdbfe);
		palette.pillOffBg = hexColor(0x382c12);
		palette.pillOffBorder = hexColor(0x856822);
		palette.pillOffText = hexColor(0xfde68a);
	}
	else
	{
		palette.bgPage = hexColor(0xf3f5f8);
		palette.bgCard = hexColor(0xffffff);
		palette.bgSubtle = hexColor(0xf8fafc);
		palette.bgElevated = hexColor(0xf0f2f5);
		palette.bgHover = hexColor(0xe6eaef);
		palette.textMain = hexColor(0x1b2432);
		palette.textSecondary = hexColor(0x2c3748);
		palette.textMuted = hexColor(0x5f6c7b);
		palette.border = hexColor(0xdce2ea);
		palette.yellow = hexColor(0xffd500);
		palette.yellowHover = hexColor(0xf2c900);
		palette.outageBg = hexColor(0xfff8c9);
		palette.outageBorder = hexColor(0xedd774);
		palette.outageText = hexColor(0x2c3748);
		palette.okBg = hexColor(0xeaf9f0);
		palette.okBorder = hexColor(0x8fd6ae);
		palette.okText = hexColor(0x1b2432);
		palette.slotOff = hexColor(0xcfd5dd);
		palette.slotOn = hexColor(0xffffff);
		palette.slotMaybe = hexColor(0xe2e8f0);
		palette.slotIcon = hexColor(0x1f2937);
		palette.currentHour = hexColor(0x2563eb);
		palette.currentHourBg = hexColor(0xeff6ff);
		palette.syncBg = hexColor(0xe8f1ff);
		palette.syncBorder = hexColor(0xb6d4fe);
		palette.syncText = hexColor(0x184382);
		palette.errorBg = hexColor(0xfdecec);
		palette.errorBorder = hexColor(0xf5b5b5);
		palette.errorText = hexColor(0x842029);
		palette.pillBg = hexColor(0xeef2ff);
		palette.pillBorder = hexColor(0xc7d2fe);
		palette.pillText = hexColor(0x1e40af);
		palette.pillOffBg = hexColor(0xfef3c7);
		palette.pillOffBorder = hexColor(0xfde68a);
		palette.pillOffText = hexColor(0x92400e);
	}

	if (ImGui::GetCurrentContext() == nullptr)
	{
		return;
	}

	ImGuiStyle& st = ImGui::GetStyle();
	st.WindowRounding = 0.0f;
	st.ChildRounding = 10.0f * uiScale;
	st.FrameRounding = 7.0f * uiScale;
	st.PopupRounding = 8.0f * uiScale;
	st.ScrollbarRounding = 8.0f * uiScale;
	st.GrabRounding = 6.0f * uiScale;
	st.WindowBorderSize = 0.0f;
	st.ChildBorderSize = 1.0f;
	st.FrameBorderSize = 1.0f;
	st.PopupBorderSize = 1.0f;
	st.WindowPadding = ImVec2(std::floor(20.0f * uiScale), std::floor(16.0f * uiScale));
	st.FramePadding = ImVec2(std::floor(10.0f * uiScale), std::floor(7.0f * uiScale));
	st.ItemSpacing = ImVec2(std::floor(10.0f * uiScale), std::floor(9.0f * uiScale));
	st.ScrollbarSize = std::floor(14.0f * uiScale);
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

	dl->AddQuadFilled(top, innerRight, innerLeft, midLeft, color);
	dl->AddQuadFilled(innerRight, midRight, bot, innerLeft, color);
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
	ImVec2 br(pos.x + size, pos.y + size);
	dl->AddRectFilled(pos, br, toU32(hexColor(0x1f2430)), size * 0.24f);
	dl->AddRect(pos, br, toU32(palette.border), size * 0.24f, 0, 1.0f);
	drawLightningBolt(dl, ImVec2(pos.x + size * 0.5f, pos.y + size * 0.5f), size * 0.65f, toU32(palette.yellow));
}

std::string UiRenderer::getActiveDisplayMode(const ScheduleData& data, const AppSettings& cfg) const
{
	if (!data.hasMultipleGroups || data.groups.size() <= 1)
	{
		return "all";
	}
	if (cfg.displayGroupMode == "all" || cfg.displayGroupMode.empty())
	{
		return "all";
	}
	for (size_t i = 0; i < data.groups.size(); i++)
	{
		if (data.groups[i].groupKey == cfg.displayGroupMode)
		{
			return cfg.displayGroupMode;
		}
	}
	return "all";
}

std::vector<GroupSchedule> UiRenderer::getVisibleGroupSchedules(const ScheduleData& data, const AppSettings& cfg, const DaySchedule& day) const
{
	std::string mode = getActiveDisplayMode(data, cfg);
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

TransitionInfo UiRenderer::getEffectiveTransition(const ScheduleData& data, const AppSettings& cfg) const
{
	std::string mode = getActiveDisplayMode(data, cfg);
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
		editCfg.fallbackGroup = detectedGroups[0].groupKey;
	}
	else if (data.hasMultipleGroups && data.house == h && data.street == ScheduleProcessor::trim(streetBuf))
	{
		detectedGroups = data.groups;
	}
}

void UiRenderer::triggerHousesIfReady(const UiCallbacks& cb)
{
	RegionInfo reg = ScheduleProcessor::getRegionById(editCfg.region);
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

void UiRenderer::openSettingsModal(const AppSettings& currentCfg, const ScheduleData& data, bool requiredFirstRun, const UiCallbacks& cb)
{
	modalOpen = true;
	modalRequiredFirstRun = requiredFirstRun;
	modalTab = 0;
	editCfg = currentCfg;
	originalLang = currentCfg.language;
	originalTheme = currentCfg.theme;
	originalScalePercent = currentCfg.uiScalePercent;

	strncpy_s(cityBuf, editCfg.city.c_str(), sizeof(cityBuf) - 1);
	strncpy_s(streetBuf, editCfg.street.c_str(), sizeof(streetBuf) - 1);
	strncpy_s(houseBuf, editCfg.house.c_str(), sizeof(houseBuf) - 1);

	cityDropdownOpen = false;
	streetDropdownOpen = false;
	houseDropdownOpen = false;
	housesLoadedKey.clear();
	housesList.clear();
	housesGroups.clear();
	detectedGroups = data.hasMultipleGroups ? data.groups : std::vector<GroupInfo>();
	testOutageFeedbackUntil = 0;
	testRestoreFeedbackUntil = 0;
	testChangeFeedbackUntil = 0;

	if (cb.onModalOpenChanged)
	{
		cb.onModalOpenChanged(true);
	}

	dirStatusRegion = editCfg.region;
	if (dirCache.find(editCfg.region) != dirCache.end() && dirCache[editCfg.region].loaded)
	{
		dirStatusState = "ready";
	}
	else
	{
		dirStatusState = "loading";
		if (cb.onRequestDirectory)
		{
			cb.onRequestDirectory(editCfg.region, false);
		}
	}

	if (!editCfg.street.empty())
	{
		triggerHousesIfReady(cb);
	}
}

bool UiRenderer::isModalOpen() const
{
	return modalOpen;
}

void UiRenderer::renderTopBar(const AppSettings& cfg, const ScheduleData& data, const Translator& tr, bool isBusy, bool hasConfig, const UiCallbacks& cb)
{
	ImDrawList* dl = ImGui::GetWindowDrawList();
	float topStartX = ImGui::GetCursorPosX();
	float topStartY = ImGui::GetCursorPosY();
	ImVec2 startScreenPos = ImGui::GetCursorScreenPos();
	float logoSz = sc(44.0f);
	drawLogoBadge(dl, startScreenPos, logoSz);

	ImGui::SetCursorPos(ImVec2(topStartX + logoSz + sc(12.0f), topStartY));
	ImGui::BeginGroup();
	ImGui::PushFont(fontTitle);
	ImGui::TextUnformatted("DTEK Monitor");
	ImGui::PopFont();

	std::string regId = !data.regionId.empty() ? data.regionId : cfg.region;
	RegionInfo reg = ScheduleProcessor::getRegionById(regId);
	std::string sub = hasConfig
		? (tr.getLanguage() == "en" ? reg.operatorEn : reg.operatorUk)
		: std::string(tr.get("brandSubtitleDefault"));
	ImGui::PushFont(fontSmall);
	ImGui::TextColored(palette.textMuted, "%s", sub.c_str());
	ImGui::PopFont();
	ImGui::EndGroup();

	float brandH = ImGui::GetItemRectSize().y;
	float brandRightX = ImGui::GetItemRectMax().x - ImGui::GetWindowPos().x;
	float headerH = std::max(logoSz, brandH);

	// Right-aligned buttons dynamically sized to current font + FramePadding (zero clipping at any DPI)
	const char* lblRefresh = isBusy ? tr.get("btnRefreshing") : tr.get("btnRefresh");
	const char* lblSite = tr.get("btnOpenSite");
	const char* lblSettings = tr.get("btnSettings");

	float wRefresh = ImGui::CalcTextSize(lblRefresh).x + sc(28.0f);
	float wSite = ImGui::CalcTextSize(lblSite).x + sc(26.0f);
	float wSet = ImGui::CalcTextSize(lblSettings).x + sc(26.0f);
	float btnGap = sc(8.0f);
	float btnH = ImGui::GetFrameHeight() + sc(4.0f);
	float btnY = topStartY + std::floor((headerH - btnH) * 0.5f);
	float totalW = wRefresh + wSite + wSet + btnGap * 2.0f;
	float rightX = ImGui::GetWindowContentRegionMax().x - totalW;
	if (rightX < brandRightX + sc(12.0f))
	{
		rightX = brandRightX + sc(12.0f);
	}

	ImGui::SetCursorPos(ImVec2(rightX, btnY));
	ImGui::BeginDisabled(isBusy || !hasConfig);
	ImGui::PushStyleColor(ImGuiCol_Button, palette.yellow);
	ImGui::PushStyleColor(ImGuiCol_ButtonHovered, palette.yellowHover);
	ImGui::PushStyleColor(ImGuiCol_ButtonActive, palette.yellowHover);
	ImGui::PushStyleColor(ImGuiCol_Text, hexColor(0x16181d));
	ImGui::PushStyleColor(ImGuiCol_Border, hexColor(0xd9b500));
	if (ImGui::Button(lblRefresh, ImVec2(wRefresh, btnH)))
	{
		if (cb.onRefresh) cb.onRefresh(true);
	}
	ImGui::PopStyleColor(5);
	ImGui::EndDisabled();

	ImGui::SetCursorPos(ImVec2(rightX + wRefresh + btnGap, btnY));
	if (ImGui::Button(lblSite, ImVec2(wSite, btnH)))
	{
		if (cb.onOpenSite) cb.onOpenSite(regId);
	}

	ImGui::SetCursorPos(ImVec2(rightX + wRefresh + btnGap + wSite + btnGap, btnY));
	ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0, 0, 0));
	ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0, 0, 0, 0));
	if (ImGui::Button(lblSettings, ImVec2(wSet, btnH)))
	{
		openSettingsModal(cfg, data, !hasConfig, cb);
	}
	ImGui::PopStyleColor(2);

	ImGui::SetCursorPos(ImVec2(topStartX, topStartY + std::max(headerH, btnH) + sc(12.0f)));
}

void UiRenderer::renderAddressBar(const AppSettings& cfg, const ScheduleData& data, const Translator& tr)
{
	std::string cityVal = !data.city.empty() ? data.city : (cfg.city.empty() ? u8"—" : cfg.city);
	std::string streetVal = !data.street.empty() ? data.street : (cfg.street.empty() ? u8"—" : cfg.street);
	std::string houseVal = !data.house.empty() ? data.house : (cfg.house.empty() ? u8"—" : cfg.house);

	std::string queueVal = u8"—";
	if (data.hasMultipleGroups && !data.groups.empty())
	{
		std::string mode = getActiveDisplayMode(data, cfg);
		if (mode == "all")
		{
			queueVal.clear();
			for (size_t i = 0; i < data.groups.size(); i++)
			{
				if (i > 0) queueVal += " / ";
				queueVal += ScheduleProcessor::formatGroupLabelForLang(data.groups[i].groupKey, data.groups[i].groupLabel, tr.getLanguage());
			}
		}
		else
		{
			queueVal = ScheduleProcessor::formatGroupLabelForLang(mode, "", tr.getLanguage());
		}
	}
	else if (!data.groupKey.empty() || !cfg.fallbackGroup.empty())
	{
		queueVal = ScheduleProcessor::formatGroupLabelForLang(!data.groupKey.empty() ? data.groupKey : cfg.fallbackGroup, data.groupLabel, tr.getLanguage());
	}

	float boxH = ImGui::GetFrameHeight() + sc(4.0f);
	float padX = sc(12.0f);

	auto drawCellBox = [&](const char* id, const std::string& val, bool isQueue)
	{
		ImGui::PushStyleColor(ImGuiCol_ChildBg, isQueue ? palette.bgElevated : palette.bgCard);
		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(padX, 0.0f));
		ImGui::BeginChild(id, ImVec2(-1.0f, boxH), true, ImGuiWindowFlags_NoScrollbar);
		if (isQueue)
		{
			ImGui::PushFont(fontBold);
			ImVec2 ts = ImGui::CalcTextSize(val.c_str());
			float cw = ImGui::GetContentRegionAvail().x;
			float tx = ImGui::GetCursorPosX() + (cw > ts.x ? std::floor((cw - ts.x) * 0.5f) : 0.0f);
			float ty = std::floor((boxH - ts.y) * 0.5f);
			ImGui::SetCursorPos(ImVec2(tx, ty));
			ImGui::TextUnformatted(val.c_str());
			ImGui::PopFont();
			if (ImGui::IsWindowHovered() && ts.x > cw)
			{
				ImGui::SetTooltip("%s", val.c_str());
			}
		}
		else
		{
			ImVec2 ts = ImGui::CalcTextSize(val.c_str());
			float cw = ImGui::GetContentRegionAvail().x;
			ImGui::SetCursorPosY(std::floor((boxH - ts.y) * 0.5f));
			ImGui::TextUnformatted(val.c_str());
			if (ImGui::IsWindowHovered() && ts.x > cw)
			{
				ImGui::SetTooltip("%s", val.c_str());
			}
		}
		ImGui::EndChild();
		ImGui::PopStyleVar();
		ImGui::PopStyleColor();
	};

	ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(sc(6.0f), sc(2.0f)));
	if (ImGui::BeginTable("##addr_bar_tbl", 4, ImGuiTableFlags_SizingStretchProp))
	{
		ImGui::TableSetupColumn("##c0", ImGuiTableColumnFlags_WidthStretch, 0.21f);
		ImGui::TableSetupColumn("##c1", ImGuiTableColumnFlags_WidthStretch, 0.37f);
		ImGui::TableSetupColumn("##c2", ImGuiTableColumnFlags_WidthStretch, 0.12f);
		ImGui::TableSetupColumn("##c3", ImGuiTableColumnFlags_WidthStretch, 0.30f);

		ImGui::TableNextRow();
		ImGui::PushFont(fontSmall);
		ImGui::TableSetColumnIndex(0);
		ImGui::TextColored(palette.textMuted, "%s", tr.get("labelCity"));
		ImGui::TableSetColumnIndex(1);
		ImGui::TextColored(palette.textMuted, "%s", tr.get("labelStreet"));
		ImGui::TableSetColumnIndex(2);
		ImGui::TextColored(palette.textMuted, "%s", tr.get("labelHouse"));
		ImGui::TableSetColumnIndex(3);
		ImGui::TextColored(palette.textMuted, "%s", tr.get("labelQueue"));
		ImGui::PopFont();

		ImGui::TableNextRow();
		ImGui::TableSetColumnIndex(0);
		drawCellBox("##addr_city", cityVal, false);
		ImGui::TableSetColumnIndex(1);
		drawCellBox("##addr_street", streetVal, false);
		ImGui::TableSetColumnIndex(2);
		drawCellBox("##addr_house", houseVal, false);
		ImGui::TableSetColumnIndex(3);
		drawCellBox("##addr_queue", queueVal, true);

		ImGui::EndTable();
	}
	ImGui::PopStyleVar();
	ImGui::Spacing();
}

void UiRenderer::renderStatusCard(const AppSettings& cfg, const ScheduleData& data, const Translator& tr, bool hasConfig)
{
	// Sync banner if loading / verification / error
	if (!syncStage.empty() && syncStage != "ready")
	{
		ImVec4 bg = (syncStage == "error") ? palette.errorBg : (syncStage == "verification" ? palette.outageBg : palette.syncBg);
		ImVec4 br = (syncStage == "error") ? palette.errorBorder : (syncStage == "verification" ? palette.outageBorder : palette.syncBorder);
		ImVec4 tx = (syncStage == "error") ? palette.errorText : (syncStage == "verification" ? palette.outageText : palette.syncText);

		float syncH = ImGui::GetFrameHeight() + sc(6.0f);
		ImGui::PushStyleColor(ImGuiCol_ChildBg, bg);
		ImGui::PushStyleColor(ImGuiCol_Border, br);
		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(sc(14.0f), 0.0f));
		ImGui::BeginChild("##sync_banner", ImVec2(-1.0f, syncH), true, ImGuiWindowFlags_NoScrollbar);
		ImVec2 bts = ImGui::CalcTextSize(syncMessage.c_str());
		ImGui::SetCursorPosY(std::floor((syncH - bts.y) * 0.5f));
		ImGui::TextColored(tx, "%s", syncMessage.c_str());
		ImGui::EndChild();
		ImGui::PopStyleVar();
		ImGui::PopStyleColor(2);
		ImGui::Spacing();
	}

	TransitionInfo trans = getEffectiveTransition(data, cfg);
	bool isOutage = data.ok && data.currentOutage.isOutage;
	bool isSchedOffNow = data.ok && !isOutage && trans.valid && trans.schedulePowerOffNow;

	ImVec4 cardBg = palette.bgCard;
	ImVec4 cardBorder = palette.border;
	ImVec4 titleCol = palette.textMain;
	if (hasConfig && data.ok)
	{
		if (isOutage || isSchedOffNow)
		{
			cardBg = palette.outageBg;
			cardBorder = palette.outageBorder;
			titleCol = palette.outageText;
		}
		else
		{
			cardBg = palette.okBg;
			cardBorder = palette.okBorder;
			titleCol = palette.okText;
		}
	}

	ImGui::PushStyleColor(ImGuiCol_ChildBg, cardBg);
	ImGui::PushStyleColor(ImGuiCol_Border, cardBorder);
	ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(sc(18.0f), sc(14.0f)));
	ImGui::BeginChild("##status_card", ImVec2(-1.0f, 0.0f), ImGuiChildFlags_Border | ImGuiChildFlags_AutoResizeY, ImGuiWindowFlags_NoScrollbar);
	ImGui::PushTextWrapPos(0.0f);

	if (!hasConfig)
	{
		ImGui::PushFont(fontBold);
		ImGui::TextColored(titleCol, "%s", tr.get("statusNeedAddressTitle"));
		ImGui::PopFont();
		ImGui::TextWrapped("%s", tr.get("statusNeedAddressBody"));
	}
	else if (!data.ok)
	{
		ImGui::PushFont(fontBold);
		ImGui::TextColored(titleCol, "%s", tr.get("statusLoadingTitle"));
		ImGui::PopFont();
		ImGui::TextWrapped("%s", tr.get("statusLoadingBody"));
	}
	else if (isOutage)
	{
		ImGui::PushFont(fontBold);
		ImGui::TextColored(titleCol, "%s", tr.get("statusOutageTitle"));
		ImGui::PopFont();

		if (!data.currentOutage.reason.empty())
		{
			ImGui::TextColored(titleCol, "%s %s", tr.get("statusReason"), data.currentOutage.reason.c_str());
		}
		if (!data.currentOutage.startDate.empty())
		{
			ImGui::TextColored(titleCol, "%s %s", tr.get("statusStartTime"), data.currentOutage.startDate.c_str());
		}
		if (!data.currentOutage.endDate.empty())
		{
			ImGui::TextColored(titleCol, "%s %s", tr.get("statusRestoreTime"), data.currentOutage.endDate.c_str());
		}
		else if (trans.valid && !trans.nextChangeTime.empty() && trans.nextAction == "restore")
		{
			ImGui::TextColored(titleCol, "%s %s", tr.get("statusRestoreBySchedule"), trans.nextChangeTime.c_str());
		}
		if (!data.currentOutage.updateTimestamp.empty())
		{
			ImGui::Spacing();
			ImGui::PushFont(fontSmall);
			ImGui::TextColored(palette.textMuted, "%s %s", tr.get("statusUpdatedAt"), data.currentOutage.updateTimestamp.c_str());
			ImGui::PopFont();
		}
	}
	else
	{
		ImGui::PushFont(fontBold);
		ImGui::TextColored(titleCol, "%s", tr.get("statusOkTitle"));
		ImGui::PopFont();

		if (isSchedOffNow)
		{
			std::string msg;
			if (!trans.nextChangeTime.empty())
			{
				std::map<std::string, std::string> v;
				v["time"] = trans.nextChangeTime;
				msg = tr.format("statusScheduleOffNow", v);
			}
			else
			{
				msg = tr.get("statusScheduleOffNowNoEnd");
			}
			ImGui::TextColored(titleCol, "%s", msg.c_str());
			if (!trans.nextOutageTime.empty())
			{
				std::string dayHint = trans.nextOutageIsTomorrow ? tr.get("statusTomorrowWord") : "";
				std::string line = std::string(tr.get("statusFollowingOutage")) + " " + tr.get("statusAt") + " " +
					trans.nextOutageTime + dayHint + " (" + tr.get("statusIn") + " " + tr.formatDuration(trans.minutesUntilNextOutage) + ")";
				ImGui::TextColored(titleCol, "%s", line.c_str());
			}
		}
		else if (trans.valid && !trans.nextChangeTime.empty() && trans.nextAction == "outage")
		{
			std::string dayHint = trans.nextChangeIsTomorrow ? tr.get("statusTomorrowWord") : "";
			std::string line = std::string(tr.get("statusNextOutage")) + " " + tr.get("statusAt") + " " +
				trans.nextChangeTime + dayHint + " (" + tr.get("statusIn") + " " + tr.formatDuration(trans.minutesUntilChange) + ")";
			ImGui::TextColored(titleCol, "%s", line.c_str());
		}
		else
		{
			ImGui::TextColored(titleCol, "%s", tr.get("statusNoOutagesSoon"));
		}

		if (!data.currentOutage.updateTimestamp.empty())
		{
			ImGui::Spacing();
			ImGui::PushFont(fontSmall);
			ImGui::TextColored(palette.textMuted, "%s %s", tr.get("statusUpdatedAt"), data.currentOutage.updateTimestamp.c_str());
			ImGui::PopFont();
		}
	}

	ImGui::PopTextWrapPos();
	ImGui::EndChild();
	ImGui::PopStyleVar();
	ImGui::PopStyleColor(2);
	ImGui::Spacing();
}

void UiRenderer::renderScheduleCard(const AppSettings& cfg, const ScheduleData& data, const Translator& tr, const UiCallbacks& cb)
{
	ImGui::PushStyleColor(ImGuiCol_ChildBg, palette.bgCard);
	ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(sc(18.0f), sc(16.0f)));
	ImGui::BeginChild("##schedule_card", ImVec2(-1.0f, 0.0f), ImGuiChildFlags_Border | ImGuiChildFlags_AutoResizeY, ImGuiWindowFlags_NoScrollbar);

	// Header row: title + optional multi-group switcher + right countdown pill (auto-wraps cleanly)
	float hdrStartX = ImGui::GetCursorPosX();
	float hdrStartY = ImGui::GetCursorPosY();
	ImGui::PushFont(fontTitle);
	float titleH = ImGui::CalcTextSize(tr.get("scheduleTitle")).y;
	ImGui::TextUnformatted(tr.get("scheduleTitle"));
	ImGui::PopFont();

	float curRowMaxY = hdrStartY + titleH;

	if (data.hasMultipleGroups && data.groups.size() > 1)
	{
		std::string activeMode = getActiveDisplayMode(data, cfg);
		ImGui::SameLine(0, sc(14.0f));

		auto drawGrpBtn = [&](const std::string& key, const std::string& label, bool firstBtn)
		{
			if (!firstBtn)
			{
				float bw = ImGui::CalcTextSize(label.c_str()).x + sc(22.0f);
				if (ImGui::GetContentRegionAvail().x > bw)
				{
					ImGui::SameLine(0, sc(5.0f));
				}
			}
			bool active = (key == activeMode);
			ImGui::PushStyleColor(ImGuiCol_Button, active ? palette.yellow : palette.bgSubtle);
			ImGui::PushStyleColor(ImGuiCol_ButtonHovered, active ? palette.yellowHover : palette.bgHover);
			ImGui::PushStyleColor(ImGuiCol_Text, active ? hexColor(0x16181d) : palette.textSecondary);
			if (ImGui::Button(label.c_str()))
			{
				if (cb.onSwitchDisplayGroup) cb.onSwitchDisplayGroup(key);
			}
			ImGui::PopStyleColor(3);
			float bBot = ImGui::GetItemRectMax().y - ImGui::GetWindowPos().y + ImGui::GetScrollY();
			if (bBot > curRowMaxY) curRowMaxY = bBot;
		};

		drawGrpBtn("all", tr.get("groupModeAllShort"), true);
		for (size_t g = 0; g < data.groups.size(); g++)
		{
			std::string gLbl = ScheduleProcessor::formatGroupLabelForLang(data.groups[g].groupKey, data.groups[g].groupLabel, tr.getLanguage());
			drawGrpBtn(data.groups[g].groupKey, gLbl, false);
		}
	}

	// Next transition pill on the right (or cleanly below if multi-group buttons took the full width)
	TransitionInfo trans = getEffectiveTransition(data, cfg);
	if (data.ok && trans.valid && !trans.nextChangeTime.empty())
	{
		std::string pillText;
		if (trans.schedulePowerOffNow)
		{
			pillText = std::string(tr.get("pillRestoreAt")) + " " + trans.nextChangeTime + " (" + tr.get("statusIn") + " " + tr.formatDuration(trans.minutesUntilChange) + ")";
		}
		else
		{
			std::string tom = trans.nextChangeIsTomorrow ? tr.get("statusTomorrowWord") : "";
			pillText = std::string(tr.get("pillNextOutageAt")) + " " + trans.nextChangeTime + tom + " (" + tr.get("statusIn") + " " + tr.formatDuration(trans.minutesUntilChange) + ")";
		}

		ImGui::PushFont(fontSmall);
		ImVec2 pillTs = ImGui::CalcTextSize(pillText.c_str());
		float pw = pillTs.x + sc(24.0f);
		float ph = pillTs.y + sc(12.0f);
		float prevItemRight = ImGui::GetItemRectMax().x - ImGui::GetWindowPos().x;
		float rightX = ImGui::GetWindowContentRegionMax().x - pw;
		float pillY = hdrStartY + std::floor((std::max(titleH, ph) - ph) * 0.5f);
		if (rightX > prevItemRight + sc(12.0f))
		{
			ImGui::SetCursorPos(ImVec2(rightX, pillY));
		}
		else
		{
			pillY = curRowMaxY + sc(6.0f);
			ImGui::SetCursorPos(ImVec2(hdrStartX, pillY));
		}
		ImVec2 pPos = ImGui::GetCursorScreenPos();
		ImDrawList* dl = ImGui::GetWindowDrawList();
		ImVec4 pBg = trans.schedulePowerOffNow ? palette.pillOffBg : palette.pillBg;
		ImVec4 pBr = trans.schedulePowerOffNow ? palette.pillOffBorder : palette.pillBorder;
		ImVec4 pTx = trans.schedulePowerOffNow ? palette.pillOffText : palette.pillText;
		dl->AddRectFilled(pPos, ImVec2(pPos.x + pw, pPos.y + ph), toU32(pBg), ph * 0.5f);
		dl->AddRect(pPos, ImVec2(pPos.x + pw, pPos.y + ph), toU32(pBr), ph * 0.5f);
		ImGui::SetCursorScreenPos(ImVec2(pPos.x + sc(12.0f), pPos.y + std::floor((ph - pillTs.y) * 0.5f)));
		ImGui::TextColored(pTx, "%s", pillText.c_str());
		ImGui::PopFont();
		if (pillY + ph > curRowMaxY) curRowMaxY = pillY + ph;
	}
	ImGui::SetCursorPos(ImVec2(hdrStartX, curRowMaxY + sc(8.0f)));

	ImGui::Spacing();

	if (data.days.empty())
	{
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

	// Day tabs (Today / Tomorrow)
	float tabAvailW = ImGui::GetContentRegionAvail().x;
	float tabW = (tabAvailW - (float)(data.days.size() - 1) * 6.0f) / (float)data.days.size();
	for (size_t i = 0; i < data.days.size(); i++)
	{
		if (i > 0) ImGui::SameLine(0, 6.0f);
		const DaySchedule& d = data.days[i];
		std::string lbl = d.dateStr;
		if (d.isToday) lbl = std::string(tr.get("tabToday")) + " " + d.dateStr;
		else if (d.isTomorrow) lbl = std::string(tr.get("tabTomorrow")) + " " + d.dateStr;

		bool active = ((int)i == selectedDayIndex);
		ImGui::PushStyleColor(ImGuiCol_Button, active ? palette.yellow : palette.bgSubtle);
		ImGui::PushStyleColor(ImGuiCol_ButtonHovered, active ? palette.yellowHover : palette.bgHover);
		ImGui::PushStyleColor(ImGuiCol_Text, active ? hexColor(0x16181d) : palette.textSecondary);
		ImGui::PushFont(fontBold);
		float tabH = ImGui::GetFrameHeight() + sc(8.0f);
		if (ImGui::Button((lbl + "##daytab_" + std::to_string(i)).c_str(), ImVec2(tabW, tabH)))
		{
			selectedDayIndex = (int)i;
		}
		ImGui::PopFont();
		ImGui::PopStyleColor(3);
	}

	ImGui::Spacing();
	ImGui::PushFont(fontSmall);
	ImGui::TextColored(palette.textMuted, "%s %s", tr.get("scheduleUpdatedPrefix"), data.factUpdatedAt.empty() ? u8"—" : data.factUpdatedAt.c_str());
	ImGui::PopFont();
	ImGui::Spacing();

	// 24-Hour Custom Visual Grid (exact match to Electron UI)
	const DaySchedule& activeDay = data.days[selectedDayIndex];
	std::vector<GroupSchedule> visibleGroups = getVisibleGroupSchedules(data, cfg, activeDay);
	int currentHour = activeDay.isToday ? ScheduleProcessor::getCurrentKyivDateTime().hour : -1;

	float gridAvailW = ImGui::GetContentRegionAvail().x;
	float labelColW = std::floor(std::max(104.0f * uiScale, fontGrid->CalcTextSizeA(fontGrid->FontSize, FLT_MAX, 0.0f, tr.get("colTimeSlots")).x + sc(18.0f)));
	float minCellW = std::floor(24.0f * uiScale);
	float cellW = (gridAvailW - labelColW) / 24.0f;
	bool needHScroll = false;
	if (cellW < minCellW)
	{
		cellW = minCellW;
		needHScroll = true;
	}
	float headH = std::floor(52.0f * uiScale);
	float rowH = std::floor(46.0f * uiScale);
	float totalGridH = headH + rowH * (float)visibleGroups.size();
	float totalGridW = labelColW + cellW * 24.0f;

	if (needHScroll)
	{
		ImGui::BeginChild("##grid_hscroll", ImVec2(-1.0f, totalGridH + ImGui::GetStyle().ScrollbarSize + sc(4.0f)), false, ImGuiWindowFlags_HorizontalScrollbar);
	}

	ImVec2 gridPos = ImGui::GetCursorScreenPos();
	gridPos.x = std::floor(gridPos.x);
	gridPos.y = std::floor(gridPos.y);
	ImDrawList* dl = ImGui::GetWindowDrawList();
	ImU32 borderCol = toU32(palette.border);

	// Header label cell (native fontGrid size -> crisp pixel-aligned text)
	dl->AddRectFilled(gridPos, ImVec2(gridPos.x + labelColW, gridPos.y + headH), toU32(palette.bgSubtle));
	dl->AddRect(gridPos, ImVec2(gridPos.x + labelColW, gridPos.y + headH), borderCol);
	ImGui::PushFont(fontGrid);
	ImVec2 lblSz = fontGrid->CalcTextSizeA(fontGrid->FontSize, FLT_MAX, 0.0f, tr.get("colTimeSlots"));
	dl->AddText(
		fontGrid,
		fontGrid->FontSize,
		ImVec2(std::floor(gridPos.x + (labelColW - lblSz.x) * 0.5f), std::floor(gridPos.y + (headH - lblSz.y) * 0.5f)),
		toU32(palette.textSecondary),
		tr.get("colTimeSlots")
	);

	// 24 hour column headers with crisp "-" divider between start and end hour
	for (int h = 0; h < 24; h++)
	{
		float x0 = std::floor(gridPos.x + labelColW + h * cellW);
		float x1 = std::floor(gridPos.x + labelColW + (h + 1) * cellW);
		float cw = x1 - x0;
		bool isNow = (h == currentHour);
		dl->AddRectFilled(ImVec2(x0, gridPos.y), ImVec2(x1, gridPos.y + headH), toU32(isNow ? palette.currentHourBg : palette.bgCard));
		if (isNow)
		{
			dl->AddRectFilled(ImVec2(x0, gridPos.y), ImVec2(x1, gridPos.y + std::floor(3.0f * uiScale)), toU32(palette.currentHour));
		}
		dl->AddRect(ImVec2(x0, gridPos.y), ImVec2(x1, gridPos.y + headH), borderCol);

		std::string hStart = ScheduleProcessor::pad2(h);
		std::string hEnd = ScheduleProcessor::pad2(h + 1);
		ImVec2 s1 = fontGrid->CalcTextSizeA(fontGrid->FontSize, FLT_MAX, 0.0f, hStart.c_str());
		ImVec2 s2 = fontGrid->CalcTextSizeA(fontGrid->FontSize, FLT_MAX, 0.0f, hEnd.c_str());
		ImU32 txtCol = toU32(isNow ? palette.currentHour : palette.textSecondary);
		ImU32 dashCol = toU32(isNow ? palette.currentHour : palette.textMuted);

		float topY = std::floor(gridPos.y + 5.0f * uiScale);
		float midY = std::floor(gridPos.y + headH * 0.5f);
		float botY = std::floor(gridPos.y + headH - s2.y - 5.0f * uiScale);
		float midX = std::floor(x0 + cw * 0.5f);
		float dashHalf = std::floor(4.0f * uiScale);

		dl->AddText(fontGrid, fontGrid->FontSize, ImVec2(std::floor(x0 + (cw - s1.x) * 0.5f), topY), txtCol, hStart.c_str());
		dl->AddLine(ImVec2(midX - dashHalf, midY), ImVec2(midX + dashHalf, midY), dashCol, 1.2f);
		dl->AddText(fontGrid, fontGrid->FontSize, ImVec2(std::floor(x0 + (cw - s2.x) * 0.5f), botY), txtCol, hEnd.c_str());
	}

	// Rows (1 row for single group, 2 rows when both groups shown)
	ImVec2 mousePos = ImGui::GetMousePos();
	std::string hoveredTooltip;

	for (size_t g = 0; g < visibleGroups.size(); g++)
	{
		const GroupSchedule& gs = visibleGroups[g];
		float y0 = std::floor(gridPos.y + headH + (float)g * rowH);
		float y1 = y0 + rowH;

		std::string gName = ScheduleProcessor::formatGroupLabelForLang(gs.groupKey, gs.groupLabel, tr.getLanguage());
		dl->AddRectFilled(ImVec2(gridPos.x, y0), ImVec2(gridPos.x + labelColW, y1), toU32(palette.bgSubtle));
		dl->AddRect(ImVec2(gridPos.x, y0), ImVec2(gridPos.x + labelColW, y1), borderCol);
		ImVec2 gSz = fontGrid->CalcTextSizeA(fontGrid->FontSize, FLT_MAX, 0.0f, gName.c_str());
		dl->AddText(
			fontGrid,
			fontGrid->FontSize,
			ImVec2(std::floor(gridPos.x + (labelColW - gSz.x) * 0.5f), std::floor(y0 + (rowH - gSz.y) * 0.5f)),
			toU32(palette.textMain),
			gName.c_str()
		);

		for (int h = 0; h < 24 && h < (int)gs.slots.size(); h++)
		{
			const HourSlot& slot = gs.slots[h];
			float x0 = std::floor(gridPos.x + labelColW + h * cellW);
			float x1 = std::floor(gridPos.x + labelColW + (h + 1) * cellW);
			float xm = std::floor((x0 + x1) * 0.5f);
			bool isNow = (h == currentHour);

			if (slot.state == "no")
			{
				dl->AddRectFilled(ImVec2(x0, y0), ImVec2(x1, y1), toU32(palette.slotOff));
			}
			else if (slot.state == "first")
			{
				dl->AddRectFilled(ImVec2(x0, y0), ImVec2(xm, y1), toU32(palette.slotOff));
				dl->AddRectFilled(ImVec2(xm, y0), ImVec2(x1, y1), toU32(palette.slotOn));
			}
			else if (slot.state == "second")
			{
				dl->AddRectFilled(ImVec2(x0, y0), ImVec2(xm, y1), toU32(palette.slotOn));
				dl->AddRectFilled(ImVec2(xm, y0), ImVec2(x1, y1), toU32(palette.slotOff));
			}
			else if (slot.state == "maybe")
			{
				dl->AddRectFilled(ImVec2(x0, y0), ImVec2(x1, y1), toU32(palette.slotMaybe));
			}
			else
			{
				dl->AddRectFilled(ImVec2(x0, y0), ImVec2(x1, y1), toU32(palette.slotOn));
			}

			drawSlotIcon(dl, ImVec2((x0 + x1) * 0.5f, y0 + rowH * 0.5f), 20.0f * uiScale, slot.state);

			if (isNow)
			{
				dl->AddRectFilled(ImVec2(x0, y1 - std::floor(3.0f * uiScale)), ImVec2(x1, y1), toU32(palette.currentHour));
			}
			dl->AddRect(ImVec2(x0, y0), ImVec2(x1, y1), borderCol);

			if (!modalOpen && mousePos.x >= x0 && mousePos.x < x1 && mousePos.y >= y0 && mousePos.y < y1)
			{
				hoveredTooltip = gName + " | " + slot.startTime + " - " + slot.endTime + ": " + tr.getSlotStateLabel(slot.state);
			}
		}
	}
	ImGui::PopFont();

	ImGui::Dummy(ImVec2(totalGridW, totalGridH));
	if (!hoveredTooltip.empty() && ImGui::IsItemHovered())
	{
		ImGui::SetTooltip("%s", hoveredTooltip.c_str());
	}
	if (needHScroll)
	{
		ImGui::EndChild();
	}

	ImGui::Spacing();

	// Legend row (auto-wraps cleanly on high DPI / narrow windows)
	ImDrawList* legDl = ImGui::GetWindowDrawList();
	float legStartX = ImGui::GetCursorPosX();
	float legMaxX = ImGui::GetWindowContentRegionMax().x;
	float curLegX = legStartX;
	float curLegY = ImGui::GetCursorPosY();
	float sw = sc(20.0f);

	auto drawLegendItem = [&](const char* label, const std::string& state)
	{
		ImGui::PushFont(fontSmall);
		ImVec2 ts = ImGui::CalcTextSize(label);
		float itemW = sw + sc(7.0f) + ts.x;
		if (curLegX > legStartX && curLegX + itemW > legMaxX)
		{
			curLegX = legStartX;
			curLegY += std::max(sw, ts.y) + sc(8.0f);
		}

		ImGui::SetCursorPos(ImVec2(curLegX, curLegY));
		ImVec2 p = ImGui::GetCursorScreenPos();
		float rad = sc(3.0f);
		if (state == "no")
		{
			legDl->AddRectFilled(p, ImVec2(p.x + sw, p.y + sw), toU32(palette.slotOff), rad);
		}
		else if (state == "first")
		{
			legDl->AddRectFilled(p, ImVec2(p.x + sw * 0.5f, p.y + sw), toU32(palette.slotOff), rad, ImDrawFlags_RoundCornersLeft);
			legDl->AddRectFilled(ImVec2(p.x + sw * 0.5f, p.y), ImVec2(p.x + sw, p.y + sw), toU32(palette.slotOn), rad, ImDrawFlags_RoundCornersRight);
		}
		else if (state == "second")
		{
			legDl->AddRectFilled(p, ImVec2(p.x + sw * 0.5f, p.y + sw), toU32(palette.slotOn), rad, ImDrawFlags_RoundCornersLeft);
			legDl->AddRectFilled(ImVec2(p.x + sw * 0.5f, p.y), ImVec2(p.x + sw, p.y + sw), toU32(palette.slotOff), rad, ImDrawFlags_RoundCornersRight);
		}
		else
		{
			legDl->AddRectFilled(p, ImVec2(p.x + sw, p.y + sw), toU32(palette.slotOn), rad);
		}
		legDl->AddRect(p, ImVec2(p.x + sw, p.y + sw), borderCol, rad);
		drawSlotIcon(legDl, ImVec2(p.x + sw * 0.5f, p.y + sw * 0.5f), sc(14.0f), state);

		ImGui::SetCursorPos(ImVec2(curLegX + sw + sc(7.0f), curLegY + std::floor((sw - ts.y) * 0.5f)));
		ImGui::TextColored(palette.textMuted, "%s", label);
		ImGui::PopFont();

		curLegX += itemW + sc(20.0f);
	};

	drawLegendItem(tr.get("legendYes"), "yes");
	drawLegendItem(tr.get("legendNo"), "no");
	drawLegendItem(tr.get("legendFirst"), "first");
	drawLegendItem(tr.get("legendSecond"), "second");
	ImGui::SetCursorPos(ImVec2(legStartX, curLegY + sw + sc(8.0f)));

	ImGui::Spacing();
	ImGui::Separator();
	ImGui::Spacing();

	// Summary panels: Outage intervals & Daily stats (table layout + AutoResizeY for 1..N groups!)
	ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(sc(7.0f), 0.0f));
	if (ImGui::BeginTable("##summary_tbl", 2, ImGuiTableFlags_SizingStretchProp))
	{
		ImGui::TableSetupColumn("##sum_c0", ImGuiTableColumnFlags_WidthStretch, 0.58f);
		ImGui::TableSetupColumn("##sum_c1", ImGuiTableColumnFlags_WidthStretch, 0.42f);
		ImGui::TableNextRow();

		ImGui::TableSetColumnIndex(0);
		ImGui::PushStyleColor(ImGuiCol_ChildBg, palette.bgSubtle);
		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(sc(14.0f), sc(12.0f)));
		ImGui::BeginChild("##sum_intervals", ImVec2(-1.0f, 0.0f), ImGuiChildFlags_Border | ImGuiChildFlags_AutoResizeY, ImGuiWindowFlags_NoScrollbar);
		ImGui::PushFont(fontSmall);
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
				ImGui::TextColored(hexColor(0x22c55e), "%s", tr.get("summaryNoOutagesDay"));
			}
			else
			{
				for (size_t k = 0; k < gs.outageIntervals.size(); k++)
				{
					const OutageInterval& iv = gs.outageIntervals[k];
					std::string chip = iv.start + " - " + iv.end + " (" + tr.formatDuration(iv.durationMinutes) + ")";
					if (k > 0)
					{
						float nextW = ImGui::CalcTextSize(chip.c_str()).x + sc(26.0f);
						if (ImGui::GetContentRegionAvail().x > nextW)
						{
							ImGui::SameLine(0, sc(8.0f));
						}
					}
					ImGui::PushStyleColor(ImGuiCol_Button, palette.bgCard);
					ImGui::PushStyleColor(ImGuiCol_ButtonHovered, palette.bgCard);
					ImGui::PushStyleColor(ImGuiCol_ButtonActive, palette.bgCard);
					ImGui::Button((chip + "##iv_" + std::to_string(g) + "_" + std::to_string(k)).c_str());
					ImGui::PopStyleColor(3);
				}
			}
		}
		ImGui::EndChild();
		ImGui::PopStyleVar();
		ImGui::PopStyleColor();

		ImGui::TableSetColumnIndex(1);
		ImGui::PushStyleColor(ImGuiCol_ChildBg, palette.bgSubtle);
		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(sc(14.0f), sc(12.0f)));
		ImGui::BeginChild("##sum_stats", ImVec2(-1.0f, 0.0f), ImGuiChildFlags_Border | ImGuiChildFlags_AutoResizeY, ImGuiWindowFlags_NoScrollbar);
		ImGui::PushFont(fontSmall);
		ImGui::TextColored(palette.textMuted, "%s", tr.get("summaryDailyTitle"));
		ImGui::PopFont();
		ImGui::Spacing();

		std::string onStr;
		std::string offStr;
		if (visibleGroups.size() == 1)
		{
			onStr = tr.formatDuration(visibleGroups[0].stats.onMinutes);
			offStr = tr.formatDuration(visibleGroups[0].stats.offMinutes);
		}
		else
		{
			for (size_t g = 0; g < visibleGroups.size(); g++)
			{
				if (g > 0)
				{
					onStr += "\n";
					offStr += "\n";
				}
				std::string shortG = visibleGroups[g].groupKey;
				if (shortG.rfind("GPV", 0) == 0) shortG = shortG.substr(3);
				onStr += shortG + ": " + tr.formatDuration(visibleGroups[g].stats.onMinutes);
				offStr += shortG + ": " + tr.formatDuration(visibleGroups[g].stats.offMinutes);
			}
		}

		ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(sc(5.0f), 0.0f));
		if (ImGui::BeginTable("##stats_inner_tbl", 2, ImGuiTableFlags_SizingStretchSame))
		{
			ImGui::TableNextRow();
			ImGui::PushStyleColor(ImGuiCol_ChildBg, palette.bgCard);
			ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(sc(12.0f), sc(10.0f)));

			ImGui::TableSetColumnIndex(0);
			ImGui::BeginChild("##stat_on", ImVec2(-1.0f, 0.0f), ImGuiChildFlags_Border | ImGuiChildFlags_AutoResizeY, ImGuiWindowFlags_NoScrollbar);
			ImGui::PushFont(fontSmall);
			ImGui::TextColored(hexColor(0x22c55e), "%s", tr.get("statOn"));
			ImGui::PopFont();
			ImGui::PushFont(visibleGroups.size() > 1 ? fontSmall : fontBold);
			ImGui::TextUnformatted(onStr.c_str());
			ImGui::PopFont();
			ImGui::EndChild();

			ImGui::TableSetColumnIndex(1);
			ImGui::BeginChild("##stat_off", ImVec2(-1.0f, 0.0f), ImGuiChildFlags_Border | ImGuiChildFlags_AutoResizeY, ImGuiWindowFlags_NoScrollbar);
			ImGui::PushFont(fontSmall);
			ImGui::TextColored(palette.textMuted, "%s", tr.get("statOff"));
			ImGui::PopFont();
			ImGui::PushFont(visibleGroups.size() > 1 ? fontSmall : fontBold);
			ImGui::TextUnformatted(offStr.c_str());
			ImGui::PopFont();
			ImGui::EndChild();

			ImGui::PopStyleVar();
			ImGui::PopStyleColor();
			ImGui::EndTable();
		}
		ImGui::PopStyleVar();

		ImGui::EndChild();
		ImGui::PopStyleVar();
		ImGui::PopStyleColor();

		ImGui::EndTable();
	}
	ImGui::PopStyleVar();

	ImGui::EndChild();
	ImGui::PopStyleVar();
	ImGui::PopStyleColor();
}

void UiRenderer::renderFooter(const AppSettings& cfg, const ScheduleData& data, const Translator& tr)
{
	ImGui::Spacing();
	ImGui::PushFont(fontSmall);
	std::string left = std::string(tr.get("footerLastSync")) + " " + (data.fetchedAtDisplay.empty() ? u8"—" : data.fetchedAtDisplay);
	ImGui::TextColored(palette.textMuted, "%s", left.c_str());

	std::string right = std::string(tr.get("footerAutoRefresh")) + " " + std::to_string(cfg.refreshMinutes) + " " + tr.get("unitMin");
	if (cfg.notificationsEnabled)
	{
		right += std::string(" | ") + tr.get("footerNotifyOn") + " " + std::to_string(cfg.notifyMinutesBefore) + " " + tr.get("unitMin");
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

void UiRenderer::renderSettingsModal(const AppSettings& savedCfg, const ScheduleData& data, Translator& tr, const UiCallbacks& cb)
{
	if (!modalOpen)
	{
		return;
	}

	ImGui::OpenPopup("##settings_modal_popup");
	ImGuiIO& io = ImGui::GetIO();
	float mw = std::floor(600.0f * uiScale);
	if (mw > io.DisplaySize.x * 0.94f) mw = std::floor(io.DisplaySize.x * 0.94f);
	float mh = io.DisplaySize.y * 0.90f;
	float maxMh = std::floor(780.0f * uiScale);
	if (mh > maxMh) mh = maxMh;
	ImGui::SetNextWindowSize(ImVec2(mw, mh), ImGuiCond_Always);
	ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.5f), ImGuiCond_Always, ImVec2(0.5f, 0.5f));

	ImGuiWindowFlags flags = ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoTitleBar;
	ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 12.0f);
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
			float closeSz = std::floor(28.0f * uiScale);
			float closeX = ImGui::GetWindowContentRegionMax().x - closeSz;
			ImGui::SetCursorPos(ImVec2(closeX, modalHdrY));
			ImVec2 cPos = ImGui::GetCursorScreenPos();
			bool clicked = ImGui::InvisibleButton("##close_x", ImVec2(closeSz, closeSz));
			bool hovered = ImGui::IsItemHovered();
			ImDrawList* mdl = ImGui::GetWindowDrawList();
			mdl->AddRectFilled(cPos, ImVec2(cPos.x + closeSz, cPos.y + closeSz), toU32(hovered ? palette.bgHover : palette.bgSubtle), 6.0f * uiScale);
			mdl->AddRect(cPos, ImVec2(cPos.x + closeSz, cPos.y + closeSz), toU32(palette.border), 6.0f * uiScale);
			float cx = cPos.x + closeSz * 0.5f;
			float cy = cPos.y + closeSz * 0.5f;
			float xr = std::floor(5.0f * uiScale);
			ImU32 xCol = toU32(hovered ? palette.textMain : palette.textSecondary);
			mdl->AddLine(ImVec2(cx - xr, cy - xr), ImVec2(cx + xr, cy + xr), xCol, 1.8f);
			mdl->AddLine(ImVec2(cx + xr, cy - xr), ImVec2(cx - xr, cy + xr), xCol, 1.8f);

			if (clicked)
			{
				tr.setLanguage(originalLang);
				applyTheme(originalTheme);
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
			// About Tab (clean & minimal)
			ImGui::Dummy(ImVec2(0, sc(16.0f)));
			float logoSz = sc(68.0f);
			float centerX = ImGui::GetContentRegionAvail().x * 0.5f;
			ImGui::SetCursorPosX(ImGui::GetCursorPosX() + centerX - logoSz * 0.5f);
			ImVec2 lp = ImGui::GetCursorScreenPos();
			drawLogoBadge(ImGui::GetWindowDrawList(), lp, logoSz);
			ImGui::Dummy(ImVec2(logoSz, logoSz + sc(8.0f)));

			ImGui::PushFont(fontTitle);
			std::string appHead = "DTEK Monitor  v1.2.1";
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
				const char* verVal = "1.2.1";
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

			// Region dropdown
			std::vector<RegionInfo> regions = ScheduleProcessor::getRegions();
			RegionInfo curReg = ScheduleProcessor::getRegionById(editCfg.region);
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
					bool sel = (regions[i].id == editCfg.region);
					if (ImGui::Selectable(disp.c_str(), sel))
					{
						editCfg.region = regions[i].id;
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
						dirStatusRegion = editCfg.region;
						if (dirCache.find(editCfg.region) != dirCache.end() && dirCache[editCfg.region].loaded)
						{
							dirStatusState = "ready";
						}
						else
						{
							dirStatusState = "loading";
							if (cb.onRequestDirectory) cb.onRequestDirectory(editCfg.region, false);
						}
					}
				}
				ImGui::EndCombo();
			}

			// Language, Theme & DPI Scale row (2 separate table rows -> exact Y alignment)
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
						applyTheme("dark");
					}
					if (ImGui::Selectable(tr.get("themeLight"), editCfg.theme == "light"))
					{
						editCfg.theme = "light";
						applyTheme("light");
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

			// Directory status banner (auto-retries up to 5 times, no manual Retry button)
			{
				bool isReady = (dirStatusState == "ready" && dirCache.find(editCfg.region) != dirCache.end());
				bool isErr = (dirStatusState == "error");
				ImVec4 bg = isReady ? palette.okBg : (isErr ? palette.outageBg : palette.syncBg);
				ImVec4 br = isReady ? palette.okBorder : (isErr ? palette.outageBorder : palette.syncBorder);
				ImVec4 tx = isReady ? palette.okText : (isErr ? palette.outageText : palette.syncText);

				std::string dirTxt;
				std::string regName = (tr.getLanguage() == "en") ? curReg.nameEn : curReg.nameUk;
				if (isReady)
				{
					const AddressDirectory& d = dirCache[editCfg.region];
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

			// City input + autocomplete (only if region hasCity)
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
				if (cityDropdownOpen && dirCache.find(editCfg.region) != dirCache.end())
				{
					std::vector<std::string> sugg = ScheduleProcessor::filterSuggestions(dirCache[editCfg.region].cities, cityBuf, 40);
					if (!sugg.empty())
					{
						float dh = std::min(150.0f, (float)sugg.size() * 26.0f + 10.0f);
						ImGui::PushStyleColor(ImGuiCol_ChildBg, palette.bgSubtle);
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
			if (streetDropdownOpen && dirCache.find(editCfg.region) != dirCache.end())
			{
				const AddressDirectory& d = dirCache[editCfg.region];
				std::string cKey = curReg.hasCity ? ScheduleProcessor::trim(cityBuf) : curReg.fixedCity;
				auto stIt = d.streetsByCity.find(cKey);
				if (stIt != d.streetsByCity.end())
				{
					std::vector<std::string> sugg = ScheduleProcessor::filterSuggestions(stIt->second, streetBuf, 40);
					if (!sugg.empty())
					{
						float dh = std::min(150.0f, (float)sugg.size() * 26.0f + 10.0f);
						ImGui::PushStyleColor(ImGuiCol_ChildBg, palette.bgSubtle);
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
						ImGui::PopStyleColor();
					}
				}
			}

			// House + Refresh row (2 separate table rows -> exact Y alignment)
			float houseW = ImGui::GetContentRegionAvail().x - std::floor(140.0f * uiScale);
			ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(6.0f * uiScale, 2.0f * uiScale));
			if (ImGui::BeginTable("##house_refresh_tbl", 2, ImGuiTableFlags_SizingFixedFit))
			{
				ImGui::TableSetupColumn("##col_house", ImGuiTableColumnFlags_WidthStretch);
				ImGui::TableSetupColumn("##col_refresh", ImGuiTableColumnFlags_WidthFixed, std::floor(132.0f * uiScale));

				ImGui::TableNextRow();
				ImGui::TableSetColumnIndex(0);
				ImGui::PushFont(fontSmall);
				ImGui::TextColored(palette.textSecondary, "%s", tr.get("labelInputHouse"));
				ImGui::PopFont();

				ImGui::TableSetColumnIndex(1);
				ImGui::PushFont(fontSmall);
				ImGui::TextColored(palette.textSecondary, "%s", tr.get("labelRefreshMins"));
				ImGui::PopFont();

				ImGui::TableNextRow();
				ImGui::TableSetColumnIndex(0);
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
					updateDetectedGroupsFromHouse(data);
				}

				ImGui::TableSetColumnIndex(1);
				ImGui::SetNextItemWidth(-1.0f);
				ImGui::InputInt("##inp_refresh", &editCfg.refreshMinutes, 1, 5);
				if (editCfg.refreshMinutes < 2) editCfg.refreshMinutes = 2;
				if (editCfg.refreshMinutes > 120) editCfg.refreshMinutes = 120;

				ImGui::EndTable();
			}
			ImGui::PopStyleVar();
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
					float dh = std::min(140.0f, (float)sugg.size() * 26.0f + 10.0f);
					ImGui::PushStyleColor(ImGuiCol_ChildBg, palette.bgSubtle);
					ImGui::BeginChild("##ac_house", ImVec2(houseW, dh), true);
					for (size_t i = 0; i < sugg.size(); i++)
					{
						std::string rowLbl = sugg[i];
						auto git = housesGroups.find(sugg[i]);
						if (git != housesGroups.end())
						{
							rowLbl += "   [" + git->second.groupLabel + "]";
						}
						if (ImGui::Selectable((rowLbl + "##ac_h_" + std::to_string(i)).c_str()))
						{
							strncpy_s(houseBuf, sugg[i].c_str(), sizeof(houseBuf) - 1);
							houseDropdownOpen = false;
							updateDetectedGroupsFromHouse(data);
						}
					}
					ImGui::EndChild();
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

			// Multi-group Display Selector (ONLY when 2+ groups!)
			if (detectedGroups.size() > 1)
			{
				ImGui::PushFont(fontSmall);
				ImGui::TextColored(palette.textSecondary, "%s", tr.get("labelDisplayGroupMode"));
				ImGui::PopFont();
				std::string curDisp = (editCfg.displayGroupMode == "all")
					? std::string(tr.get("groupModeAllLabel"))
					: (std::string(tr.get("groupModeSinglePrefix")) + " " + ScheduleProcessor::formatGroupLabelForLang(editCfg.displayGroupMode, "", tr.getLanguage()));
				ImGui::SetNextItemWidth(-1.0f);
				if (ImGui::BeginCombo("##disp_grp_combo", curDisp.c_str()))
				{
					if (ImGui::Selectable(tr.get("groupModeAllLabel"), editCfg.displayGroupMode == "all"))
					{
						editCfg.displayGroupMode = "all";
					}
					for (size_t i = 0; i < detectedGroups.size(); i++)
					{
						std::string opt = std::string(tr.get("groupModeSinglePrefix")) + " " + ScheduleProcessor::formatGroupLabelForLang(detectedGroups[i].groupKey, detectedGroups[i].groupLabel, tr.getLanguage());
						if (ImGui::Selectable(opt.c_str(), editCfg.displayGroupMode == detectedGroups[i].groupKey))
						{
							editCfg.displayGroupMode = detectedGroups[i].groupKey;
						}
					}
					ImGui::EndCombo();
				}
			}

			ImGui::Spacing();

			// Notifications, Tray & Autostart Section
			ImGui::PushStyleColor(ImGuiCol_ChildBg, palette.bgSubtle);
			ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(14.0f, 12.0f));
			ImGui::BeginChild("##sys_section", ImVec2(-1.0f, 0.0f), ImGuiChildFlags_Border | ImGuiChildFlags_AutoResizeY, ImGuiWindowFlags_NoScrollbar);

			ImGui::PushFont(fontSmall);
			ImGui::TextColored(palette.textMuted, "%s", tr.get("sectionSystemTitle"));
			ImGui::PopFont();
			ImGui::Spacing();

			// 1. Outage notifications
			ImGui::Checkbox(tr.get("toggleNotify"), &editCfg.notificationsEnabled);
			if (editCfg.notificationsEnabled)
			{
				ImGui::Indent(22.0f);
				ImGui::PushFont(fontSmall);
				ImGui::TextColored(palette.textSecondary, "%s", tr.get("labelNotifyLead"));
				ImGui::PopFont();
				int presets[4] = { 5, 10, 15, 30 };
				for (int p = 0; p < 4; p++)
				{
					if (p > 0) ImGui::SameLine(0, 5.0f);
					bool sel = (editCfg.notifyMinutesBefore == presets[p]);
					ImGui::PushStyleColor(ImGuiCol_Button, sel ? palette.yellow : palette.bgCard);
					ImGui::PushStyleColor(ImGuiCol_Text, sel ? hexColor(0x16181d) : palette.textSecondary);
					std::string cLbl = std::to_string(presets[p]) + " " + tr.get("unitMin") + "##off_p_" + std::to_string(p);
					if (ImGui::Button(cLbl.c_str()))
					{
						editCfg.notifyMinutesBefore = presets[p];
					}
					ImGui::PopStyleColor(2);
				}
				ImGui::SameLine(0, 8.0f);
				ImGui::SetNextItemWidth(76.0f);
				ImGui::InputInt("##off_mins", &editCfg.notifyMinutesBefore, 0, 0);
				if (editCfg.notifyMinutesBefore < 1) editCfg.notifyMinutesBefore = 1;
				if (editCfg.notifyMinutesBefore > 180) editCfg.notifyMinutesBefore = 180;

				if (detectedGroups.size() > 1)
				{
					ImGui::PushFont(fontSmall);
					ImGui::TextColored(palette.textSecondary, "%s", tr.get("labelNotifyGroupMode"));
					ImGui::PopFont();
					std::string curN = (editCfg.notifyGroupMode == "all")
						? std::string(tr.get("notifyGroupAllOption"))
						: (std::string(tr.get("groupModeSinglePrefix")) + " " + ScheduleProcessor::formatGroupLabelForLang(editCfg.notifyGroupMode, "", tr.getLanguage()));
					ImGui::SetNextItemWidth(240.0f);
					if (ImGui::BeginCombo("##notif_grp_combo", curN.c_str()))
					{
						if (ImGui::Selectable(tr.get("notifyGroupAllOption"), editCfg.notifyGroupMode == "all")) editCfg.notifyGroupMode = "all";
						for (size_t i = 0; i < detectedGroups.size(); i++)
						{
							std::string opt = std::string(tr.get("groupModeSinglePrefix")) + " " + ScheduleProcessor::formatGroupLabelForLang(detectedGroups[i].groupKey, detectedGroups[i].groupLabel, tr.getLanguage());
							if (ImGui::Selectable(opt.c_str(), editCfg.notifyGroupMode == detectedGroups[i].groupKey)) editCfg.notifyGroupMode = detectedGroups[i].groupKey;
						}
						ImGui::EndCombo();
					}
				}

				ImGui::Checkbox(tr.get("toggleSound"), &editCfg.notifySoundEnabled);
				if (editCfg.notifySoundEnabled)
				{
					std::string sName = editCfg.notifySoundFile.empty() ? std::string(tr.get("soundDefaultLabel")) : getFileBasename(editCfg.notifySoundFile);
					ImGui::TextColored(palette.textMuted, "%s", sName.c_str());
					ImGui::SameLine(0, 8.0f);
					if (ImGui::SmallButton((std::string(tr.get("btnPickSound")) + "##pick_off").c_str()))
					{
						if (cb.onPickSoundFile)
						{
							std::string picked = cb.onPickSoundFile(editCfg.language);
							if (!picked.empty()) editCfg.notifySoundFile = picked;
						}
					}
					if (!editCfg.notifySoundFile.empty())
					{
						ImGui::SameLine(0, 6.0f);
						if (ImGui::SmallButton((std::string(tr.get("btnClearSound")) + "##clr_off").c_str()))
						{
							editCfg.notifySoundFile.clear();
						}
					}
				}

				if (ImGui::Button(tr.get("btnTestNotify")))
				{
					AppSettings preview = editCfg;
					preview.city = curReg.hasCity ? ScheduleProcessor::trim(cityBuf) : curReg.fixedCity;
					preview.street = ScheduleProcessor::trim(streetBuf);
					preview.house = ScheduleProcessor::trim(houseBuf);
					if (cb.onTestNotification) cb.onTestNotification(0, preview);
					testOutageFeedbackUntil = GetTickCount64() + 3000ULL;
				}
				if (GetTickCount64() < testOutageFeedbackUntil)
				{
					ImGui::SameLine(0, 10.0f);
					ImGui::TextColored(hexColor(0x22c55e), "%s", tr.get("testNotifySent"));
				}
				ImGui::Unindent(22.0f);
			}

			ImGui::Spacing();
			ImGui::Separator();
			ImGui::Spacing();

			// 2. Separate Power-ON notifications
			ImGui::Checkbox(tr.get("toggleRestoreNotify"), &editCfg.restoreNotificationsEnabled);
			if (editCfg.restoreNotificationsEnabled)
			{
				ImGui::Indent(22.0f);
				ImGui::PushFont(fontSmall);
				ImGui::TextColored(palette.textSecondary, "%s", tr.get("labelRestoreLead"));
				ImGui::PopFont();
				int rPresets[5] = { 0, 5, 10, 15, 30 };
				for (int p = 0; p < 5; p++)
				{
					if (p > 0) ImGui::SameLine(0, 5.0f);
					bool sel = (editCfg.restoreNotifyMinutesBefore == rPresets[p]);
					ImGui::PushStyleColor(ImGuiCol_Button, sel ? palette.yellow : palette.bgCard);
					ImGui::PushStyleColor(ImGuiCol_Text, sel ? hexColor(0x16181d) : palette.textSecondary);
					std::string cLbl = (rPresets[p] == 0 ? std::string(tr.get("restoreChipNow")) : (std::to_string(rPresets[p]) + " " + tr.get("unitMin"))) + "##on_p_" + std::to_string(p);
					if (ImGui::Button(cLbl.c_str()))
					{
						editCfg.restoreNotifyMinutesBefore = rPresets[p];
					}
					ImGui::PopStyleColor(2);
				}
				ImGui::SameLine(0, 8.0f);
				ImGui::SetNextItemWidth(76.0f);
				ImGui::InputInt("##on_mins", &editCfg.restoreNotifyMinutesBefore, 0, 0);
				if (editCfg.restoreNotifyMinutesBefore < 0) editCfg.restoreNotifyMinutesBefore = 0;
				if (editCfg.restoreNotifyMinutesBefore > 180) editCfg.restoreNotifyMinutesBefore = 180;

				if (detectedGroups.size() > 1)
				{
					ImGui::PushFont(fontSmall);
					ImGui::TextColored(palette.textSecondary, "%s", tr.get("labelRestoreGroupMode"));
					ImGui::PopFont();
					std::string curR = (editCfg.restoreNotifyGroupMode == "all")
						? std::string(tr.get("notifyGroupAllOption"))
						: (std::string(tr.get("groupModeSinglePrefix")) + " " + ScheduleProcessor::formatGroupLabelForLang(editCfg.restoreNotifyGroupMode, "", tr.getLanguage()));
					ImGui::SetNextItemWidth(240.0f);
					if (ImGui::BeginCombo("##restore_grp_combo", curR.c_str()))
					{
						if (ImGui::Selectable(tr.get("notifyGroupAllOption"), editCfg.restoreNotifyGroupMode == "all")) editCfg.restoreNotifyGroupMode = "all";
						for (size_t i = 0; i < detectedGroups.size(); i++)
						{
							std::string opt = std::string(tr.get("groupModeSinglePrefix")) + " " + ScheduleProcessor::formatGroupLabelForLang(detectedGroups[i].groupKey, detectedGroups[i].groupLabel, tr.getLanguage());
							if (ImGui::Selectable(opt.c_str(), editCfg.restoreNotifyGroupMode == detectedGroups[i].groupKey)) editCfg.restoreNotifyGroupMode = detectedGroups[i].groupKey;
						}
						ImGui::EndCombo();
					}
				}

				ImGui::Checkbox(tr.get("toggleRestoreSound"), &editCfg.restoreNotifySoundEnabled);
				if (editCfg.restoreNotifySoundEnabled)
				{
					std::string rsName = editCfg.restoreNotifySoundFile.empty() ? std::string(tr.get("soundRestoreDefaultLabel")) : getFileBasename(editCfg.restoreNotifySoundFile);
					ImGui::TextColored(palette.textMuted, "%s", rsName.c_str());
					ImGui::SameLine(0, 8.0f);
					if (ImGui::SmallButton((std::string(tr.get("btnPickSound")) + "##pick_on").c_str()))
					{
						if (cb.onPickSoundFile)
						{
							std::string picked = cb.onPickSoundFile(editCfg.language);
							if (!picked.empty()) editCfg.restoreNotifySoundFile = picked;
						}
					}
					if (!editCfg.restoreNotifySoundFile.empty())
					{
						ImGui::SameLine(0, 6.0f);
						if (ImGui::SmallButton((std::string(tr.get("btnClearSound")) + "##clr_on").c_str()))
						{
							editCfg.restoreNotifySoundFile.clear();
						}
					}
				}

				if (ImGui::Button(tr.get("btnTestRestoreNotify")))
				{
					AppSettings preview = editCfg;
					preview.city = curReg.hasCity ? ScheduleProcessor::trim(cityBuf) : curReg.fixedCity;
					preview.street = ScheduleProcessor::trim(streetBuf);
					preview.house = ScheduleProcessor::trim(houseBuf);
					if (cb.onTestNotification) cb.onTestNotification(1, preview);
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
			ImGui::Checkbox(tr.get("toggleScheduleChangeNotify"), &editCfg.scheduleChangeNotifyEnabled);
			if (editCfg.scheduleChangeNotifyEnabled)
			{
				ImGui::Indent(sc(22.0f));
				ImGui::Checkbox(tr.get("toggleScheduleChangeSound"), &editCfg.scheduleChangeSoundEnabled);
				if (editCfg.scheduleChangeSoundEnabled)
				{
					std::string csName = editCfg.scheduleChangeSoundFile.empty() ? std::string(tr.get("soundChangeDefaultLabel")) : getFileBasename(editCfg.scheduleChangeSoundFile);
					ImGui::AlignTextToFramePadding();
					ImGui::TextColored(palette.textMuted, "%s", csName.c_str());
					ImGui::SameLine(0, sc(8.0f));
					if (ImGui::SmallButton((std::string(tr.get("btnPickSound")) + "##pick_chg").c_str()))
					{
						if (cb.onPickSoundFile)
						{
							std::string picked = cb.onPickSoundFile(editCfg.language);
							if (!picked.empty()) editCfg.scheduleChangeSoundFile = picked;
						}
					}
					if (!editCfg.scheduleChangeSoundFile.empty())
					{
						ImGui::SameLine(0, sc(6.0f));
						if (ImGui::SmallButton((std::string(tr.get("btnClearSound")) + "##clr_chg").c_str()))
						{
							editCfg.scheduleChangeSoundFile.clear();
						}
					}
				}

				if (ImGui::Button(tr.get("btnTestChangeNotify")))
				{
					AppSettings preview = editCfg;
					preview.city = curReg.hasCity ? ScheduleProcessor::trim(cityBuf) : curReg.fixedCity;
					preview.street = ScheduleProcessor::trim(streetBuf);
					preview.house = ScheduleProcessor::trim(houseBuf);
					if (cb.onTestNotification) cb.onTestNotification(2, preview);
					testChangeFeedbackUntil = GetTickCount64() + 3000ULL;
				}
				if (GetTickCount64() < testChangeFeedbackUntil)
				{
					ImGui::SameLine(0, sc(10.0f));
					ImGui::TextColored(hexColor(0x22c55e), "%s", tr.get("testNotifySent"));
				}
				ImGui::Unindent(sc(22.0f));
			}

			ImGui::Spacing();
			ImGui::Separator();
			ImGui::Spacing();

			// 4. Tray & Autostart
			ImGui::Checkbox(tr.get("toggleMinimizeTray"), &editCfg.minimizeToTray);
			ImGui::Checkbox(tr.get("toggleAutoStart"), &editCfg.autoStart);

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
					applyTheme(originalTheme);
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

			bool canSave = !ScheduleProcessor::trim(streetBuf).empty() &&
				!ScheduleProcessor::trim(houseBuf).empty() &&
				(!curReg.hasCity || !ScheduleProcessor::trim(cityBuf).empty());

			ImGui::BeginDisabled(!canSave);
			ImGui::PushStyleColor(ImGuiCol_Button, palette.yellow);
			ImGui::PushStyleColor(ImGuiCol_ButtonHovered, palette.yellowHover);
			ImGui::PushStyleColor(ImGuiCol_Text, hexColor(0x16181d));
			if (ImGui::Button(saveLbl, ImVec2(saveW, actBtnH)))
			{
				editCfg.city = curReg.hasCity ? ScheduleProcessor::trim(cityBuf) : curReg.fixedCity;
				editCfg.street = ScheduleProcessor::trim(streetBuf);
				editCfg.house = ScheduleProcessor::trim(houseBuf);
				if (detectedGroups.size() <= 1)
				{
					editCfg.displayGroupMode = "all";
					editCfg.notifyGroupMode = "all";
					editCfg.restoreNotifyGroupMode = "all";
				}

				bool addrChanged = (editCfg.region != savedCfg.region) ||
					(editCfg.city != savedCfg.city) ||
					(editCfg.street != savedCfg.street) ||
					(editCfg.house != savedCfg.house) ||
					modalRequiredFirstRun;

				modalOpen = false;
				modalRequiredFirstRun = false;
				ImGui::CloseCurrentPopup();
				if (cb.onModalOpenChanged) cb.onModalOpenChanged(false);
				if (cb.onSaveSettings) cb.onSaveSettings(editCfg, addrChanged);
			}
			ImGui::PopStyleColor(3);
			ImGui::EndDisabled();
		}

		ImGui::EndPopup();
	}

	ImGui::PopStyleColor();
	ImGui::PopStyleVar(2);
}

void UiRenderer::render(const AppSettings& cfg, const ScheduleData& data, Translator& tr, bool isBusy, bool hasConfig, const UiCallbacks& cb)
{
	ImGuiIO& io = ImGui::GetIO();
	ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f), ImGuiCond_Always);
	ImGui::SetNextWindowSize(io.DisplaySize, ImGuiCond_Always);

	ImGuiWindowFlags rootFlags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoCollapse;
	ImGui::Begin("##dtek_root", nullptr, rootFlags);

	renderTopBar(cfg, data, tr, isBusy, hasConfig, cb);
	renderAddressBar(cfg, data, tr);
	renderStatusCard(cfg, data, tr, hasConfig);
	renderScheduleCard(cfg, data, tr, cb);
	renderFooter(cfg, data, tr);
	renderSettingsModal(cfg, data, tr, cb);

	ImGui::End();
}
