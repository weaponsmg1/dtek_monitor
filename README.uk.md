<p align="left">
  <img src="assets/icon.png" alt="DTEK Monitor" width="64" height="64" />
</p>

# DTEK Monitor

[English](README.md) | **Українська**

Легка нативна C++ програма для Windows (Dear ImGui + DirectX 11 + WebView2), яка тягне графіки відключень прямо з сайту ДТЕК і показує їх у зручному вікні без браузера. Важить ~1 МБ і споживає ~15–20 МБ оперативки в простої. Працює на **Windows 7 / 8 / 10 / 11**.

> Попередня версія на Electron / Node.js збережена у гілці [`node.js`](https://github.com/weaponsmg1/dtek_monitor/tree/node.js).

![DTEK Monitor](assets/screenshots/main-dark.png)

![DTEK Monitor Light & Multi-Group](assets/screenshots/main-light.png)

![DTEK Monitor Settings](assets/screenshots/settings-dark.png)

## Де скачати

Готовий портативний `.exe` лежить у [Releases](https://github.com/weaponsmg1/dtek_monitor/releases) — просто качаєш, кидаєш у будь-яку папку і запускаєш. Нічого встановлювати не треба.

## Що вміє

- Нативний C++17 зі статичним рантаймом (~1 МБ один `.exe`, мінімальне споживання ОЗП).
- Працює по всіх регіонах ДТЕК: Київ, Київська область, Одеська, Дніпропетровська та Донецька області.
- При першому запуску просить обрати регіон, місто, вулицю й будинок із підказками як на сайті ДТЕК і зберігає все у `dtek_monitor_settings.json` поруч із `.exe`.
- Якщо за адресою одразу дві групи — можна показувати обидві або обрати одну, і так само налаштувати сповіщення.
- Показує графік на сьогодні й на завтра (коли ДТЕК його викладає) та сама оновлюється опівночі.
- Окремі сповіщення Windows про вимкнення та увімкнення світла (вчасно або за 5, 10, 15 хв чи скільки впишеш), для кожного можна поставити окремий стандартний або свій звук.
- Згортається в трей, вміє додаватись в автозапуск, має темну та світлу тему й українську / англійську мову.

## Збірка із коду

Відкрий `C++/Dtek Monitor/Dtek Monitor.sln` у **Visual Studio 2022** (компонент «Розробка класичних програм на C++»). Усі бібліотеки (`Dear ImGui`, `nlohmann/json`, `WebView2`) вже лежать у папці `vendor/`.

Зібрати портативний `.exe` (64-bit):

- Обери `Release | x64` і натисни Build -> `C++/Dtek Monitor/x64/Release/DTEK Monitor.exe`

Для 32-бітної версії (x86):

- Обери `Release | x86` і натисни Build -> `C++/Dtek Monitor/Release/DTEK Monitor.exe`
