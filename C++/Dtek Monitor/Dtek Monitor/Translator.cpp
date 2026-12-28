#include "Translator.h"

Translator::Translator()
{
	currentLang = "uk";
	initDictionaries();
}

void Translator::setLanguage(const std::string& lang)
{
	currentLang = (lang == "en") ? "en" : "uk";
}

std::string Translator::getLanguage() const
{
	return currentLang;
}

const char* Translator::get(const std::string& key) const
{
	const std::map<std::string, std::string>& dict = (currentLang == "en") ? enDict : ukDict;
	auto it = dict.find(key);
	if (it != dict.end())
	{
		return it->second.c_str();
	}
	auto fallback = ukDict.find(key);
	if (fallback != ukDict.end())
	{
		return fallback->second.c_str();
	}
	return key.c_str();
}

std::string Translator::format(const std::string& key, const std::map<std::string, std::string>& vars) const
{
	std::string out = get(key);
	for (auto it = vars.begin(); it != vars.end(); ++it)
	{
		std::string token = "{" + it->first + "}";
		size_t pos = 0;
		while ((pos = out.find(token, pos)) != std::string::npos)
		{
			out.replace(pos, token.size(), it->second);
			pos += it->second.size();
		}
	}
	return out;
}

std::string Translator::formatDuration(int minutes) const
{
	int total = minutes < 0 ? 0 : minutes;
	int h = total / 60;
	int m = total % 60;
	std::string uH = get("unitHour");
	std::string uM = get("unitMin");
	if (h > 0 && m > 0)
	{
		return std::to_string(h) + " " + uH + " " + std::to_string(m) + " " + uM;
	}
	if (h > 0)
	{
		return std::to_string(h) + " " + uH;
	}
	return std::to_string(m) + " " + uM;
}

std::string Translator::getSlotStateLabel(const std::string& slotState) const
{
	if (slotState == "yes") return get("stateYes");
	if (slotState == "no") return get("stateNo");
	if (slotState == "first") return get("stateFirst");
	if (slotState == "second") return get("stateSecond");
	if (slotState == "maybe") return get("stateMaybe");
	if (slotState == "mfirst") return get("stateMfirst");
	if (slotState == "msecond") return get("stateMsecond");
	return get("stateUnknown");
}

void Translator::initDictionaries()
{
	// Ukrainian
	ukDict["brandSubtitleDefault"] = u8"Монітор графіка погодинних відключень";
	ukDict["btnRefresh"] = u8"Оновити";
	ukDict["btnRefreshing"] = u8"Оновлення...";
	ukDict["btnOpenSite"] = u8"Сайт ДТЕК";
	ukDict["btnSettings"] = u8"Налаштування";
	ukDict["labelCity"] = u8"Нас. пункт";
	ukDict["labelStreet"] = u8"Вулиця";
	ukDict["labelHouse"] = u8"Будинок";
	ukDict["labelQueue"] = u8"Група";
	ukDict["statusNeedAddressTitle"] = u8"Потрібно вказати адресу";
	ukDict["statusNeedAddressBody"] = u8"Оберіть регіон ДТЕК, населений пункт, вулицю та номер будинку — налаштування збережуться у dtek_monitor_settings.json.";
	ukDict["statusLoadingTitle"] = u8"Завантаження даних із сайту ДТЕК...";
	ukDict["statusLoadingBody"] = u8"Отримуємо актуальний статус та погодинний графік для обраної адреси.";
	ukDict["statusOutageTitle"] = u8"За вашою адресою в даний момент відсутня електроенергія";
	ukDict["statusSchedOffTitle"] = u8"За графіком зараз відключення електроенергії";
	ukDict["statusOkTitle"] = u8"За вашою адресою наразі є електроенергія";
	ukDict["statusReason"] = u8"Причина:";
	ukDict["statusStartTime"] = u8"Час початку –";
	ukDict["statusRestoreTime"] = u8"Орієнтовний час відновлення електроенергії – до";
	ukDict["statusRestoreBySchedule"] = u8"Орієнтовне відновлення за графіком –";
	ukDict["statusUpdatedAt"] = u8"Дата оновлення інформації –";
	ukDict["statusNextOutage"] = u8"Наступне планове відключення за графіком:";
	ukDict["statusAt"] = u8"о";
	ukDict["statusTomorrowWord"] = u8" завтра";
	ukDict["statusIn"] = u8"через";
	ukDict["statusNoOutagesSoon"] = u8"Найближчим часом відключень за графіком не заплановано.";
	ukDict["statusScheduleOffNow"] = u8"За графіком зараз період відключення (орієнтовно до {time}), хоча в онлайн-статусі ДТЕК відключення по адресі не зафіксовано.";
	ukDict["statusScheduleOffNowNoEnd"] = u8"За графіком зараз період відключення, хоча в онлайн-статусі ДТЕК відключення по адресі не зафіксовано.";
	ukDict["statusFollowingOutage"] = u8"Наступне відключення за графіком:";
	ukDict["pillRestoreAt"] = u8"Світло за графіком о";
	ukDict["pillNextOutageAt"] = u8"Наступне відключення о";
	ukDict["scheduleTitle"] = u8"Графік відключень:";
	ukDict["tabToday"] = u8"на сьогодні";
	ukDict["tabTomorrow"] = u8"на завтра";
	ukDict["scheduleUpdatedPrefix"] = u8"Дата та час останнього оновлення інформації на графіку:";
	ukDict["colTimeSlots"] = u8"Часові проміжки";
	ukDict["legendYes"] = u8"Світло є";
	ukDict["legendNo"] = u8"Світла немає";
	ukDict["legendFirst"] = u8"Світла не буде перші 30 хв.";
	ukDict["legendSecond"] = u8"Світла не буде другі 30 хв.";
	ukDict["stateYes"] = u8"Світло є";
	ukDict["stateNo"] = u8"Світла немає";
	ukDict["stateFirst"] = u8"Світла не буде перші 30 хв.";
	ukDict["stateSecond"] = u8"Світла не буде другі 30 хв.";
	ukDict["stateMaybe"] = u8"Можливе відключення";
	ukDict["stateMfirst"] = u8"Можливе відключення перші 30 хв.";
	ukDict["stateMsecond"] = u8"Можливе відключення другі 30 хв.";
	ukDict["stateUnknown"] = u8"Невідомо";
	ukDict["summaryIntervalsTitle"] = u8"ПЕРІОДИ ВІДКЛЮЧЕНЬ ЗА ГРАФІКОМ";
	ukDict["summaryDailyTitle"] = u8"ПІДСУМОК ЗА ДОБУ";
	ukDict["summaryNoData"] = u8"Немає даних";
	ukDict["summaryNoOutagesDay"] = u8"Відключень на цей день не заплановано";
	ukDict["statOn"] = u8"Світло є";
	ukDict["statOff"] = u8"Світла немає";
	ukDict["unitHour"] = u8"год";
	ukDict["unitMin"] = u8"хв";
	ukDict["footerLastSync"] = u8"Останнє опитування:";
	ukDict["footerAutoRefresh"] = u8"Автооновлення кожні";
	ukDict["footerNotifyOn"] = u8"Сповіщення за";
	ukDict["footerNotifyOff"] = u8"Сповіщення вимкн.";
	ukDict["footerTrayOn"] = u8"Трей увімкн.";
	ukDict["footerAutoStartOn"] = u8"Автозапуск увімкн.";
	ukDict["groupModeAllShort"] = u8"Усі групи";
	ukDict["groupModeAllLabel"] = u8"Показувати всі групи";
	ukDict["groupModeSinglePrefix"] = u8"Тільки";
	ukDict["labelDisplayGroupMode"] = u8"Відображення груп (за цією адресою їх кілька)";
	ukDict["labelNotifyGroupMode"] = u8"Сповіщення для груп:";
	ukDict["notifyGroupAllOption"] = u8"Для всіх груп адреси";
	ukDict["detectedQueuePrefix"] = u8"Визначена група ДТЕК:";
	ukDict["detectedGroupsMultiPrefix"] = u8"За цією адресою кілька груп ДТЕК:";
	ukDict["modalFirstRunTitle"] = u8"Перший запуск — DTEK Monitor";
	ukDict["modalFirstRunSubtitle"] = u8"Файл dtek_monitor_settings.json не знайдено. Оберіть регіон ДТЕК та вашу адресу.";
	ukDict["modalSettingsTitle"] = u8"Налаштування DTEK Monitor";
	ukDict["modalSettingsSubtitle"] = u8"Усі зміни зберігаються у файл dtek_monitor_settings.json.";
	ukDict["tabSettings"] = u8"Налаштування";
	ukDict["tabAbout"] = u8"Про програму";
	ukDict["labelRegion"] = u8"Регіон ДТЕК";
	ukDict["labelLanguage"] = u8"Мова інтерфейсу";
	ukDict["labelTheme"] = u8"Тема оформлення";
	ukDict["labelUiScale"] = u8"Масштаб (DPI)";
	ukDict["uiScaleAuto"] = u8"Авто (система)";
	ukDict["themeDark"] = u8"Темна";
	ukDict["themeLight"] = u8"Світла";
	ukDict["sectionGlobalTitle"] = u8"ЗАГАЛЬНІ НАЛАШТУВАННЯ";
	ukDict["sectionAddressesTitle"] = u8"МОЇ АДРЕСИ (ВУЛИЦІ)";
	ukDict["btnAddAddress"] = u8"+ Додати адресу";
	ukDict["btnDeleteAddress"] = u8"Видалити";
	ukDict["labelAddressName"] = u8"Назва адреси (необов'язково, напр. Дім / Робота)";
	ukDict["placeholderAddressName"] = u8"Напр.: Дім, Робота, Батьки...";
	ukDict["sectionAddrNotifyTitle"] = u8"СПОВІЩЕННЯ ТА ЗВУК ДЛЯ ЦІЄЇ АДРЕСИ";
	ukDict["sidebarAddresses"] = u8"АДРЕСИ";
	ukDict["sidebarPowerOn"] = u8"Світло є";
	ukDict["sidebarPowerOff"] = u8"Немає світла";
	ukDict["sidebarLoading"] = u8"Оновлення...";
	ukDict["modernTimelineTitle"] = u8"Шкала доби (00:00 – 24:00)";
	ukDict["modernUntil"] = u8"до";
	ukDict["modernNow"] = u8"Зараз";
	ukDict["modernStatusOn"] = u8"Світло є";
	ukDict["modernStatusOff"] = u8"Світла немає";
	ukDict["modernUntilOutage"] = u8"ДО ВІДКЛЮЧЕННЯ";
	ukDict["modernUntilRestore"] = u8"ДО УВІМКНЕННЯ";
	ukDict["modernAllDayOn"] = u8"Весь день зі світлом";
	ukDict["modernTodayPower"] = u8"СВІТЛО ЗА ДОБУ";
	ukDict["modernKyivTime"] = u8"Київ";
	ukDict["labelInputCity"] = u8"Введіть нас. пункт";
	ukDict["placeholderCity"] = u8"Почніть вводити назву населеного пункту";
	ukDict["labelInputStreet"] = u8"Введіть вулицю";
	ukDict["placeholderStreetSelectCity"] = u8"Спочатку оберіть населений пункт";
	ukDict["placeholderStreetType"] = u8"Почніть вводити назву вулиці";
	ukDict["placeholderStreetKyiv"] = u8"Почніть вводити назву вулиці";
	ukDict["labelInputHouse"] = u8"Номер будинку";
	ukDict["placeholderHouse"] = u8"Оберіть будинок";
	ukDict["labelRefreshMins"] = u8"Оновлення (хв)";
	ukDict["btnRetryDir"] = u8"Повторити";
	ukDict["dirLoading"] = u8"Завантаження довідника:";
	ukDict["dirLoaded"] = u8"завантажено";
	ukDict["dirCitiesUnit"] = u8"нас. пунктів";
	ukDict["dirStreetsUnit"] = u8"вулиць";
	ukDict["dirError"] = u8"Підказки тимчасово недоступні (можна ввести адресу вручну).";
	ukDict["housesLoadingHint"] = u8"Завантаження списку будинків...";
	ukDict["housesFoundHint"] = u8"Знайдено будинків:";
	ukDict["sectionSystemTitle"] = u8"СПОВІЩЕННЯ WINDOWS, ТРЕЙ ТА АВТОЗАПУСК";
	ukDict["toggleNotify"] = u8"Попереджати сповіщенням Windows перед відключенням світла";
	ukDict["labelNotifyLead"] = u8"За скільки хвилин:";
	ukDict["toggleSound"] = u8"Звуковий сигнал при сповіщенні (необов'язково)";
	ukDict["soundDefaultLabel"] = u8"Стандартний сигнал";
	ukDict["btnPickSound"] = u8"Обрати звук...";
	ukDict["btnClearSound"] = u8"Скинути";
	ukDict["btnTestNotify"] = u8"Тест сповіщення";
	ukDict["testNotifySent"] = u8"Сповіщення надіслано!";
	ukDict["toggleRestoreNotify"] = u8"Сповіщення Windows про увімкнення світла";
	ukDict["labelRestoreLead"] = u8"За скільки хвилин (0 = в момент увімкнення):";
	ukDict["restoreChipNow"] = u8"Вчасно (0)";
	ukDict["toggleRestoreSound"] = u8"Окремий звук для увімкнення світла (необов'язково)";
	ukDict["soundRestoreDefaultLabel"] = u8"Стандартний сигнал (увімкнення)";
	ukDict["labelRestoreGroupMode"] = u8"Сповіщення про увімкнення для груп:";
	ukDict["btnTestRestoreNotify"] = u8"Тест увімкнення";
	ukDict["toggleScheduleChangeNotify"] = u8"Повідомляти сповіщенням Windows, коли графік змінився";
	ukDict["toggleScheduleChangeSound"] = u8"Звуковий сигнал при зміні графіка (необов'язково)";
	ukDict["soundChangeDefaultLabel"] = u8"Стандартний сигнал (зміна графіка)";
	ukDict["btnTestChangeNotify"] = u8"Тест зміни графіка";
	ukDict["notifChangeTodayTitle"] = u8"DTEK Monitor — Графік змінився";
	ukDict["notifChangeTodayBody"] = u8"Оновлено графік на сьогодні ({addr}).\nВідключення: {intervals}";
	ukDict["notifChangeTomorrowTitle"] = u8"DTEK Monitor — Графік на завтра";
	ukDict["notifChangeTomorrowNewBody"] = u8"ДТЕК опублікував графік на завтра ({addr}).\nВідключення: {intervals}";
	ukDict["notifChangeTomorrowUpdatedBody"] = u8"Оновлено графік на завтра ({addr}).\nВідключення: {intervals}";
	ukDict["notifChangeNoOutages"] = u8"відключень не заплановано";
	ukDict["notifChangeTestBody"] = u8"Так виглядатиме сповіщення, коли ДТЕК змінить графік ({addr}).";
	ukDict["toggleMinimizeTray"] = u8"Після закриття вікна залишати програму в треї";
	ukDict["toggleAutoStart"] = u8"Запускати програму автоматично разом із Windows";
	ukDict["configFileLabel"] = u8"Файл налаштувань:";
	ukDict["btnCancel"] = u8"Скасувати";
	ukDict["btnSaveFirstRun"] = u8"Зберегти та показати графік";
	ukDict["btnSaveSettings"] = u8"Зберегти й оновити";
	ukDict["aboutVersionLabel"] = u8"Версія";
	ukDict["aboutCompatLabel"] = u8"Сумісність";
	ukDict["aboutCompatValue"] = u8"Windows 7 / 8 / 10 / 11";
	ukDict["aboutCreatedBy"] = u8"by weapon_smg1 & Antigravity (Gemini)";
	ukDict["aboutBtnClose"] = u8"Закрити";
	ukDict["trayOpen"] = u8"Відкрити DTEK Monitor";
	ukDict["trayRefresh"] = u8"Оновити графік зараз";
	ukDict["traySettings"] = u8"Налаштування";
	ukDict["trayQuit"] = u8"Вийти";
	ukDict["trayBalloonTitle"] = u8"DTEK Monitor працює у треї";
	ukDict["trayBalloonBody"] = u8"Програма продовжує стежити за графіком. Клікніть іконку в треї, щоб відкрити вікно.";
	ukDict["trayPowerOff"] = u8"Світла немає";
	ukDict["trayPowerOn"] = u8"Світло є";
	ukDict["notifOutageTitle"] = u8"DTEK Monitor — Скоро відключення!";
	ukDict["notifOutageBody"] = u8"Через {mins} хв (о {start}) заплановано відключення світла до {end}.\n{addr}{group}";
	ukDict["notifTestTitle"] = u8"DTEK Monitor — Тестове сповіщення";
	ukDict["notifTestBody"] = u8"Так виглядатиме попередження за {mins} хв до відключення світла ({addr}).";
	ukDict["notifRestoreTitle"] = u8"DTEK Monitor — Скоро буде світло!";
	ukDict["notifRestoreBody"] = u8"Через {mins} хв (о {time}) за графіком має з'явитися світло.\n{addr}{group}";
	ukDict["notifRestoreNowTitle"] = u8"DTEK Monitor — Світло за графіком!";
	ukDict["notifRestoreNowBody"] = u8"О {time} за графіком має увімкнутися електроенергія.\n{addr}{group}";
	ukDict["notifRestoreTestTitle"] = u8"DTEK Monitor — Тест (увімкнення світла)";
	ukDict["notifRestoreTestBody"] = u8"Так виглядатиме сповіщення за {mins} хв до увімкнення світла ({addr}).";
	ukDict["notifRestoreTestNowBody"] = u8"Так виглядатиме сповіщення в момент увімкнення світла ({addr}).";
	ukDict["notifYourAddress"] = u8"вашою адресою";

	// English
	enDict["brandSubtitleDefault"] = "Power outage schedule monitor";
	enDict["btnRefresh"] = "Refresh";
	enDict["btnRefreshing"] = "Refreshing...";
	enDict["btnOpenSite"] = "DTEK Site";
	enDict["btnSettings"] = "Settings";
	enDict["labelCity"] = "City / Town";
	enDict["labelStreet"] = "Street";
	enDict["labelHouse"] = "Building";
	enDict["labelQueue"] = "Queue";
	enDict["statusNeedAddressTitle"] = "Address setup required";
	enDict["statusNeedAddressBody"] = "Select your DTEK region, city, street, and building — settings will be saved to dtek_monitor_settings.json.";
	enDict["statusLoadingTitle"] = "Loading data from DTEK website...";
	enDict["statusLoadingBody"] = "Fetching current power status and hourly outage schedule for your address.";
	enDict["statusOutageTitle"] = "Power is currently OUT at your address";
	enDict["statusSchedOffTitle"] = "Scheduled power outage is currently active";
	enDict["statusOkTitle"] = "Power is currently ON at your address";
	enDict["statusReason"] = "Reason:";
	enDict["statusStartTime"] = "Started at -";
	enDict["statusRestoreTime"] = "Estimated restoration - until";
	enDict["statusRestoreBySchedule"] = "Estimated restoration by schedule -";
	enDict["statusUpdatedAt"] = "Info updated at -";
	enDict["statusNextOutage"] = "Next scheduled outage:";
	enDict["statusAt"] = "at";
	enDict["statusTomorrowWord"] = " tomorrow";
	enDict["statusIn"] = "in";
	enDict["statusNoOutagesSoon"] = "No scheduled outages in the near future.";
	enDict["statusScheduleOffNow"] = "According to the schedule, this is currently an outage window (until {time}), although DTEK live status does not report an active outage.";
	enDict["statusScheduleOffNowNoEnd"] = "According to the schedule, this is currently an outage window, although DTEK live status does not report an active outage.";
	enDict["statusFollowingOutage"] = "Next scheduled outage:";
	enDict["pillRestoreAt"] = "Power back by schedule at";
	enDict["pillNextOutageAt"] = "Next outage at";
	enDict["scheduleTitle"] = "Outage schedule:";
	enDict["tabToday"] = "Today";
	enDict["tabTomorrow"] = "Tomorrow";
	enDict["scheduleUpdatedPrefix"] = "Schedule last updated:";
	enDict["colTimeSlots"] = "Time slots";
	enDict["legendYes"] = "Power ON";
	enDict["legendNo"] = "Power OFF";
	enDict["legendFirst"] = "No power first 30 min";
	enDict["legendSecond"] = "No power second 30 min";
	enDict["stateYes"] = "Power ON";
	enDict["stateNo"] = "Power OFF";
	enDict["stateFirst"] = "No power first 30 min";
	enDict["stateSecond"] = "No power second 30 min";
	enDict["stateMaybe"] = "Possible outage";
	enDict["stateMfirst"] = "Possible outage first 30 min";
	enDict["stateMsecond"] = "Possible outage second 30 min";
	enDict["stateUnknown"] = "Unknown";
	enDict["summaryIntervalsTitle"] = "SCHEDULED OUTAGE PERIODS";
	enDict["summaryDailyTitle"] = "DAILY SUMMARY";
	enDict["summaryNoData"] = "No data";
	enDict["summaryNoOutagesDay"] = "No outages scheduled for this day";
	enDict["statOn"] = "Power ON";
	enDict["statOff"] = "Power OFF";
	enDict["unitHour"] = "h";
	enDict["unitMin"] = "min";
	enDict["footerLastSync"] = "Last checked:";
	enDict["footerAutoRefresh"] = "Auto-refresh every";
	enDict["footerNotifyOn"] = "Alert before";
	enDict["footerNotifyOff"] = "Alerts off";
	enDict["footerTrayOn"] = "Tray enabled";
	enDict["footerAutoStartOn"] = "Autostart on";
	enDict["groupModeAllShort"] = "All groups";
	enDict["groupModeAllLabel"] = "Show all groups";
	enDict["groupModeSinglePrefix"] = "Only";
	enDict["labelDisplayGroupMode"] = "Display groups (this address has multiple)";
	enDict["labelNotifyGroupMode"] = "Notifications for groups:";
	enDict["notifyGroupAllOption"] = "All groups of this address";
	enDict["detectedQueuePrefix"] = "Detected DTEK queue:";
	enDict["detectedGroupsMultiPrefix"] = "Multiple DTEK groups for this address:";
	enDict["modalFirstRunTitle"] = "First Launch - DTEK Monitor";
	enDict["modalFirstRunSubtitle"] = "File dtek_monitor_settings.json not found. Choose your DTEK region and enter your address (in Ukrainian, as on DTEK website).";
	enDict["modalSettingsTitle"] = "DTEK Monitor Settings";
	enDict["modalSettingsSubtitle"] = "All changes are saved automatically to dtek_monitor_settings.json.";
	enDict["tabSettings"] = "Settings";
	enDict["tabAbout"] = "About";
	enDict["labelRegion"] = "DTEK Region";
	enDict["labelLanguage"] = "Interface language";
	enDict["labelTheme"] = "Theme";
	enDict["labelUiScale"] = "UI Scale (DPI)";
	enDict["uiScaleAuto"] = "Auto (system)";
	enDict["themeDark"] = "Dark";
	enDict["themeLight"] = "Light";
	enDict["sectionGlobalTitle"] = "GENERAL SETTINGS";
	enDict["sectionAddressesTitle"] = "MY ADDRESSES (STREETS)";
	enDict["btnAddAddress"] = "+ Add Address";
	enDict["btnDeleteAddress"] = "Delete";
	enDict["labelAddressName"] = "Address label (optional, e.g. Home / Work)";
	enDict["placeholderAddressName"] = "e.g. Home, Office, Parents...";
	enDict["sectionAddrNotifyTitle"] = "NOTIFICATIONS & SOUND FOR THIS ADDRESS";
	enDict["sidebarAddresses"] = "ADDRESSES";
	enDict["sidebarPowerOn"] = "Power ON";
	enDict["sidebarPowerOff"] = "Power OFF";
	enDict["sidebarLoading"] = "Updating...";
	enDict["modernTimelineTitle"] = "24-hour timeline (00:00 - 24:00)";
	enDict["modernUntil"] = "until";
	enDict["modernNow"] = "Now";
	enDict["modernStatusOn"] = "Power is ON";
	enDict["modernStatusOff"] = "Power is OFF";
	enDict["modernUntilOutage"] = "UNTIL OUTAGE";
	enDict["modernUntilRestore"] = "UNTIL RESTORE";
	enDict["modernAllDayOn"] = "Power ON all day";
	enDict["modernTodayPower"] = "DAILY POWER";
	enDict["modernKyivTime"] = "Kyiv";
	enDict["labelInputCity"] = "City / Settlement (type in Ukrainian)";
	enDict["placeholderCity"] = "Start typing city or settlement name in Ukrainian";
	enDict["labelInputStreet"] = "Street (type in Ukrainian)";
	enDict["placeholderStreetSelectCity"] = "Select a city first";
	enDict["placeholderStreetType"] = "Start typing street name in Ukrainian";
	enDict["placeholderStreetKyiv"] = "Start typing street name in Ukrainian";
	enDict["labelInputHouse"] = "Building number";
	enDict["placeholderHouse"] = "Select building";
	enDict["labelRefreshMins"] = "Refresh (min)";
	enDict["btnRetryDir"] = "Retry";
	enDict["dirLoading"] = "Loading DTEK directory:";
	enDict["dirLoaded"] = "loaded";
	enDict["dirCitiesUnit"] = "settlements";
	enDict["dirStreetsUnit"] = "streets";
	enDict["dirError"] = "Suggestions temporarily unavailable (you can type address in Ukrainian manually).";
	enDict["housesLoadingHint"] = "Loading building numbers...";
	enDict["housesFoundHint"] = "Buildings found:";
	enDict["sectionSystemTitle"] = "WINDOWS NOTIFICATIONS, TRAY & STARTUP";
	enDict["toggleNotify"] = "Show Windows notification before scheduled power outage";
	enDict["labelNotifyLead"] = "Notify before:";
	enDict["toggleSound"] = "Play sound with notification (optional)";
	enDict["soundDefaultLabel"] = "Built-in chime";
	enDict["btnPickSound"] = "Choose sound...";
	enDict["btnClearSound"] = "Reset";
	enDict["btnTestNotify"] = "Test notification";
	enDict["testNotifySent"] = "Notification sent!";
	enDict["toggleRestoreNotify"] = "Show Windows notification when power turns back ON";
	enDict["labelRestoreLead"] = "Notify before (0 = right on restore):";
	enDict["restoreChipNow"] = "On time (0)";
	enDict["toggleRestoreSound"] = "Separate sound for power-ON alert (optional)";
	enDict["soundRestoreDefaultLabel"] = "Built-in restore chime";
	enDict["labelRestoreGroupMode"] = "Power-ON alerts for groups:";
	enDict["btnTestRestoreNotify"] = "Test power-ON alert";
	enDict["toggleScheduleChangeNotify"] = "Notify via Windows notification when the schedule changes";
	enDict["toggleScheduleChangeSound"] = "Play sound on schedule change (optional)";
	enDict["soundChangeDefaultLabel"] = "Default chime (schedule change)";
	enDict["btnTestChangeNotify"] = "Test schedule change";
	enDict["notifChangeTodayTitle"] = "DTEK Monitor - Schedule changed";
	enDict["notifChangeTodayBody"] = "Today's schedule was updated ({addr}).\nOutages: {intervals}";
	enDict["notifChangeTomorrowTitle"] = "DTEK Monitor - Tomorrow's schedule";
	enDict["notifChangeTomorrowNewBody"] = "DTEK published tomorrow's schedule ({addr}).\nOutages: {intervals}";
	enDict["notifChangeTomorrowUpdatedBody"] = "Tomorrow's schedule was updated ({addr}).\nOutages: {intervals}";
	enDict["notifChangeNoOutages"] = "no outages scheduled";
	enDict["notifChangeTestBody"] = "This is how your alert will look when DTEK updates the schedule ({addr}).";
	enDict["toggleMinimizeTray"] = "Keep app in system tray when closing window";
	enDict["toggleAutoStart"] = "Start automatically with Windows";
	enDict["configFileLabel"] = "Settings file:";
	enDict["btnCancel"] = "Cancel";
	enDict["btnSaveFirstRun"] = "Save & show schedule";
	enDict["btnSaveSettings"] = "Save & refresh";
	enDict["aboutVersionLabel"] = "Version";
	enDict["aboutCompatLabel"] = "Compatibility";
	enDict["aboutCompatValue"] = "Windows 7 / 8 / 10 / 11";
	enDict["aboutCreatedBy"] = "by weapon_smg1 & Antigravity (Gemini)";
	enDict["aboutBtnClose"] = "Close";
	enDict["trayOpen"] = "Open DTEK Monitor";
	enDict["trayRefresh"] = "Refresh schedule now";
	enDict["traySettings"] = "Settings";
	enDict["trayQuit"] = "Exit";
	enDict["trayBalloonTitle"] = "DTEK Monitor is running in tray";
	enDict["trayBalloonBody"] = "The app continues monitoring outages in the background. Click the tray icon to open.";
	enDict["trayPowerOff"] = "Power OFF";
	enDict["trayPowerOn"] = "Power ON";
	enDict["notifOutageTitle"] = "DTEK Monitor - Outage soon!";
	enDict["notifOutageBody"] = "Power outage scheduled in {mins} min (at {start}) until {end}.\n{addr}{group}";
	enDict["notifTestTitle"] = "DTEK Monitor - Test Notification";
	enDict["notifTestBody"] = "This is how your alert {mins} min before an outage will look ({addr}).";
	enDict["notifRestoreTitle"] = "DTEK Monitor - Power returning soon!";
	enDict["notifRestoreBody"] = "Power is scheduled to return in {mins} min (at {time}).\n{addr}{group}";
	enDict["notifRestoreNowTitle"] = "DTEK Monitor - Power ON by schedule!";
	enDict["notifRestoreNowBody"] = "Power is scheduled to be restored at {time}.\n{addr}{group}";
	enDict["notifRestoreTestTitle"] = "DTEK Monitor - Test (Power ON)";
	enDict["notifRestoreTestBody"] = "This is how your alert {mins} min before power restoration will look ({addr}).";
	enDict["notifRestoreTestNowBody"] = "This is how your alert at power restoration time will look ({addr}).";
	enDict["notifYourAddress"] = "your address";
}
