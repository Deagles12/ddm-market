# DDM Market

**Standalone dynamic trading and economy mod for DayZ (Enforce Script).** No CF or Expansion dependency is required by the mod itself. Features include dynamic pricing, stock management, trader configuration, transaction recovery, inventory-aware selling, community orders and an in-game editor.

**Development preview / source code only.** The project still requires exact-source compilation and dedicated-server runtime QA before production deployment. Back up player storage and the market profile before testing migrations. See [runtime checklist](tests/RUNTIME_CHECKLIST.md), [changelog](CHANGELOG.md) and [editor documentation](MARKET_EDITOR.md).

## Build and install on a private test server

1. Use a clean checkout, Python 3.11+ and DayZ Tools. Run the checks below. Stop the test server and back up its mission storage and entire market profile together.
2. Build **only** the top-level `DDM_Market/` folder in Addon Builder or DayZ Mod Studio. Use prefix `DDM_Market`, pack-only mode, and include scripts, layouts, styles, imagesets, both EDDS scales, CSV and XML. The older `addons/DDM_Market/` copy was removed. Point any old build presets at the top-level folder.
3. Place the PBO at `@DDM_Market/Addons/DDM_Market.pbo` with `mod.cpp` at the mod root. Use the **same build** on server and client via `-mod=@DDM_Market`. Follow your server's signature policy; never distribute private signing keys.
4. Start once on a disposable profile, then stop. Review `$profile:DDM_Market/Config.json`, including zones, enabled products and balances. Validate actual class names on the target DayZ build. Set `Enabled` only after review. Restart, check script logs, then test a purchase, single sale and Sell all across a clean restart.
5. Do not mix this 15-row build with a different UI/protocol branch. A packed PBO is not proof of Enforce compilation or persistent inventory correctness.

## Recovery and validation

A pending journal or its stage locks trading on startup. Stop the server, preserve the whole profile, logs and mission storage. Reconcile the affected account, stock and inventory together before reopening. Never infer a refund from an offline player's inventory, replay a purchase, or simply discard a journal. If necessary, restore a known consistent backup of both stores. JSON and the game database do not form one atomic transaction.

```sh
python verify_structure.py
python tools/check_config.py examples/Config.json
python tests/check_source.py
python -m unittest discover -s tests
```

Host checks cover source contracts and offline models only. Use the [runtime checklist](tests/RUNTIME_CHECKLIST.md) for server acceptance. The [Lucide notices](tools/lucide/LICENSE.txt) cover the bundled icons, not the project's source. No new source license is granted here.

## Документація українською

Незалежний торговий мод для DayZ, Enforce Script, без CF / Expansion. Вихідний код, не готовий PBO. Не встановлювати на production-сервер до exact-source compile та runtime QA.

## Поточна тестова збірка

DayZ Mod Studio збирає PBO для DayZ 1.30. Локальна перевірка використовує Sakhal, CF, VPP Admin Tools і DDM Market. Для встановлення онови сервер та клієнтів разом, бо змінився формат RPC.

- Config 5 приймає попередні версії конфігу. Ledger 1 оновлюється до версії 2 зі збереженням наявних рахунків і запасів. Перед оновленням зупини сервер і зроби копію профілю та ванільного сховища.
- `SmartInventory` додає оцінку всіх предметів каталогу, які несе персонаж, за поточною ціною продажу. Кнопка Inventory показує наявні предмети в каталозі торговця та кількість, яку можна безпечно продати. `SELECT LOOT` позначає клас для окремого списку продажу. Масовий продаж приймає лише порожні предмети Pristine у вантажі й чекає серверного підтвердження їх видалення. `ProtectedClasses` блокує вибрані класи.
- `CommunityOrders` формує спільне замовлення за дефіцитом запасів. Розмір обмежено `OrderTarget` і вільним місцем на складі. Бонус за підтверджену одиницю пропорційний внеску, обмежений торговим спредом і записується разом із продажем. `OrderIntervalMinutes` задає інтервал за ігровим часом, `OrderRewardPerItem` задає верхній ліміт бонусу.
- `MarketIntelligence` зберігає до 12 проб цін купівлі для кожного класу. Картка товару показує їх від найстарішої до найновішої. Каталог показує напрям зміни між останніми двома пробами. `HistoryIntervalMinutes` задає інтервал за ігровим часом. Поточний запас і місткість видно в каталозі.
- У відкритому меню кошик зберігається між сторінками та пошуком. Показана сума є оцінкою, сервер розраховує фактичну ціну. Позначки обраного зберігаються у клієнтському профілі. Кнопка Favorites фільтрує поточну сторінку. Сервер може приховати обране через `Favorites: false`. Сортування застосовується перед поділом результату на сторінки. Режими Price, Demand і CR/SLOT використовують відповідно ціну купівлі, дефіцит і виручку за комірку. Demand дає перевагу активному колективному замовленню. Як оцінка виручки CR/SLOT застосовує ціну продажу, поділену на площу предмета в сітці інвентарю.

Smart Inventory, Community Orders і Market Intelligence вимкнені в стандартному [прикладі конфігурації](examples/Config.json). Після редагування профілю перевір JSON через `python tools/check_config.py <шлях>` і перезапусти сервер. Повний сценарій торгівлі та відновлення після збою описаний у `tests/RUNTIME_CHECKLIST.md`.

## Зміни 0.4.0 (історія)
- Кошик до 8 окремих предметів з поточної сторінки котировки. Додай потрібні предмети кнопкою ADD TO BASKET (кількість збільшується повторним натисканням), перевір суму та натисни CHECKOUT. CLEAR очищає весь кошик. При пошуку, зміні сторінки, запиті чи новій відповіді кошик очищається. Немає автоматичних повторів checkout після таймауту.
- Сервер відхиляє невідомі, не процитовані та заборонені класи, перевищення запасів і бюджету перед будь-якою зміною інвентарю. Повторні покупки одного класу мають послідовно перераховану ціну. Вартість з клієнта не приймається; спільна формула DDMPrice використовується для оцінки UI і розрахунку сервером. RPC обмежений 8 класами по 80 символів; нові ID, оновити сервер і клієнти разом.
- Один journal/backup та commit на весь кошик. **Часткова видача дозволена:** якщо предмет не вмістився, видача припиняється, оплата і залишок змінюються лише за успішно створені предмети. Немає атомарного rollback між DayZ persistence та JSON; при неоднозначному збої market блокується. Не повторювати checkout автоматично після втрати відповіді. RPT містить заплановані класи/ціни та рядки CART DELIVERED; лог не є гарантією durable запису.
- Фізичні торгові термінали (експериментально). `UseTerminal: true` у зоні створює статичний `DDM_TradeTerminal` з ванільною моделлю шафки; `Orientation: [yaw,pitch,roll]` задає поворот. Підійди, наведи приціл і вибери дію Trade. F6 залишається резервним способом. Сервер в обох випадках перевіряє свою торгову зону та існування створеного термінала. За перекриття зон застосовується найближча, а не обов'язково та, на яку наведено приціл. Термінал не є NPC; перевірити реплікацію, колізію, action та відсутність дублювання після рестарту.
- `examples/Config.terminals.json` — вимкнений приклад. Config Version 4, Ledger Version 1; старі 1/2/3 приймаються в пам'яті без автоматичного переписування. Нові поля опційні. `python tools/check_config.py examples/Config.terminals.json` перевіряє структуру. 44 офлайн-тести (28 старих + 16 нових). Тести — модель алгоритму і статичні контракти, не компіляція чи запуск.

## Зміни 0.3.0 (історія)
- Профілі торговців на основі зон: власні назва, категорії, дозволи купівлі/продажу. Порожній список категорій = усі товари. Найближча доступна зона визначається сервером; при однаковій відстані перша в конфігурації. Котировка прив'язана до зони та повторно перевіряється при операції. Ціни, залишки та рахунки залишаються спільними.
- Розширений UI: назва торговця, окремі кнопки з урахуванням дозволів, панель 3D-прев'ю. Модель створюється тільки при натисканні LOAD 3D PREVIEW локально на клієнті, не як мережевий товар, очищається при зміні вибору/запиті/закритті. API звірений з опублікованими скриптами DayZ; поведінка у retail 1.30 не перевірена. Не використовувати до перевірки життєвого циклу локальних об'єктів.
- Офлайн-міграція каталогу `tools/migrate_ledger.py`: збереження балансів та залишків існуючих класів, стартові залишки для нових класів, явний дозвіл на видалення товару/зменшення залишку. Dry-run за замовчуванням; вихід лише в новий файл. Не змінює ванільне storage. Не є засобом відновлення незавершених транзакцій.
- RPC ID змінено, сервер та всі клієнти повинні одночасно оновитися. Config Version 3, Ledger Version 1. Старі config 1/2 допускаються в пам'яті; перевірити поля за новим прикладом. 28 офлайн-перевірок (15 попередніх + 13 нових), не Enforce runtime.

### Конфігурація спеціалізованих торговців
`examples/Config.specialists.json` містить два умовні профілі, вимкнені за замовчуванням. Перенеси потрібні поля у свій Config.json, постав реальні координати, перевір валідатором, увімкни і перезапусти сервер. Поля `Categories`, `AllowBuy`, `AllowSell` необов'язкові для legacy-зони; новий конфіг рекомендується явно заповнювати. На v0.3.0 був лише вхід через F6; v0.4.0 додає термінали й кошик.

### Зміна набору товарів без обнулення балансів
На зупиненому тестовому сервері зроби окрему резервну копію профілю і ванільного storage. Переконайся, що немає Pending.json і поле Pending порожнє. Працюй з копіями.

```powershell
python tools/check_config.py Config.new.json
python tools/migrate_ledger.py Config.new.json Ledger.json
python tools/migrate_ledger.py Config.new.json Ledger.json --output Ledger.candidate.json
```

Якщо сухий прогін повідомляє про видалення або перевищення нової місткості, перевір наслідки; лише свідомо додай `--allow-remove` або `--allow-clamp`. Звір кандидат і баланси, після чого вручну встанови узгоджену пару Config.json/Ledger.json на вимкненому сервері. Не видаляй pending-файли для обходу перевірок.

Якщо редактор F7 створив `Items.json`, тримай його копію поруч із копією `Ledger.json`: міграція автоматично застосує цей каталог замість `Products` з `Config.json`, як і сервер. Для зміненого каталогу передай `--items Items.new.json` і встанови перевірений каталог разом із новими конфігом та ledger. Якщо поруч із ledger є лише `Items.json.bak`, міграція зупиниться: звір каталог або явно передай підготовлений файл через `--items`.

## Історія змін 0.2.0
- До 2048 позицій у конфігурації, по 32 позиції у серверній відповіді. Серверний пошук по назві, classname, категорії; затримка 550 мс після введення. Сторінки PREV/NEXT, лічильник результатів, збереження вибраного предмета, блокування продажу в UI якщо потрібного предмета немає в руках.
- До 64 торгових зон; спільний каталог, залишки, ціни та рахунки. Це не незалежні регіональні ринки. Зона перевіряється на сервері при кожній операції.
- Індекси map для класів, складу та рахунків, кешовані пошукові ключі. Лінійний пошук по каталогу лишився; не сканується інвентар гравця.
- Серверні котировки обмежені класами поточної сторінки, одноразовим токеном, TTL та ревізією. Глобальна ревізія все ще інвалідує котировки всіх гравців після успішної операції.
- Окремий Pending.json, запис і повторне читання до зміни інвентарю; зняття маркера після успішного збереження ledger. Ledger.previous.json зберігає попередній стан перед операцією. Якщо є pending або ledger відсутній при наявному backup, запуск блокується.
- Валідація конфігурації без DayZ: `python tools/check_config.py examples/Config.json`. Каталог класів перевіряється додатково в DayZ.
- 15 host-side перевірок: `python -m unittest discover -s tests -p "*.py" -v`. Це структурні тести і модель алгоритмів на Python, не тестування Enforce runtime.

## Чистий запуск на тестовому dedicated server
1. Скопіюй `DDM_Market/` у `P:\DDM_Market`. PBO prefix: `DDM_Market`. Збери через DayZ Tools / Addon Builder або DayZ Mod Studio. Включи `.c`, `.layout`, `.xml`, `.csv` в direct-copy filters. За потреби підпиши PBO.
2. Створи `@DDM_Market/addons/`, скопіюй PBO; `mod.cpp` — в корінь @DDM_Market. Додай `-mod=@DDM_Market` на сервері і клієнті. Не лише `-serverMod`. Не запускай одночасно різні версії; RPC-протокол змінено.
3. Перший запуск генерує `$profile:DDM_Market/Config.json`, вимкнено за замовчуванням. Зупини сервер. Вкажи `Enabled: true` і `Position: [x,y,z]` (x, висота, z) для однієї зони або заповни `Zones`. Якщо Zones непорожній, стара Position не використовується.
4. Приклад поля `Zones`: `[{"Name":"North","Position":[1000,10,1000],"Radius":8},{"Name":"South","Position":[2000,10,2000],"Radius":8}]`. Координати умовні, заміни реальними доступними точками своєї карти. Перевір конфіг офлайн, перезапусти сервер.
5. Підійди до зони й натисни F6. Обери категорію ліворуч або знайди предмет через пошук, потім вибери його картку. Праворуч відкриються 3D-прев’ю, характеристики й доступні дії. Стрілки під картками перемикають сторінки, а кошик доступний унизу торгових вкладок. Початковий баланс 500 credits. Для продажу тримай відповідний Pristine предмет у руках, без вкладень/вантажу. Якщо сервер не відповів, натисни кнопку оновлення.

Клієнт і сервер мають використовувати однаковий PBO. Сітка показує 12 пропозицій на сторінці (3 × 4); не змішуй клієнт і сервер зі старою сіткою на шість, а список категорій формується на сервері з асортименту поточного продавця. Вкладки Market, Inventory та Favorites використовують картки. Overview і Orders показують зведення та замовлення.
6. Перевір `[DDM] Ready`, `BEGIN`, `COMMIT` у script/RPT logs; пройди `tests/RUNTIME_CHECKLIST.md` на двох клієнтах.

## Оновлення з 0.1.0
- Повністю зупини сервер. Зроби незалежний backup усієї `$profile:DDM_Market` та ванільного storage персонажів.
- Старі Config Version 1 і Ledger Version 1 підтримуються при незміненому наборі класів та допустимих залишках. Config може бути оновлений вручну до Version 4, додай Zones та Category за потреби. Мод не переписує старий файл автоматично.
- Якщо Pending не порожній у старому ledger, спочатку розберися із незавершеною операцією. Не очищай вручну до звірки інвентарю, журналів, стану і backup.
- Зміна набору товарів у наявному ledger потребує узгодженої офлайн-міграції (дивись migrate_ledger.py); не видаляй ledger, інакше втратиш баланси.

## Під час збою
`Pending.json` означає неоднозначний стан, а не автоматичний rollback. Зупини сервер, скопіюй Pending.json, Ledger.json, Ledger.previous.json та script logs; зістав з vanilla storage і фактичним інвентарем. Лише після ручної звірки відновлюй узгоджений стан. Ніколи не видаляй marker механічно. Резервна копія не гарантує відновлення ванільного інвентарю і не є незалежною disaster recovery backup.

## Обмеження
- JSON ledger і vanilla inventory persistence не атомарні між собою; відсутня гарантія fsync або атомарного запису. Маркер/backup зменшують ризик непоміченого збою, не гарантують відсутність дюпів. Повний ledger записується синхронно; копіювання додає I/O, потрібен benchmark. Продаж через DeleteSafe блокує торгівлю всього ринку на час підтвердження; потрібна перевірка callback на реальному сервері.
- Тільки окремі прості предмети без стеків/вмісту; віртуальна валюта; одна глобальна транзакція за раз. Кошик для купівлі в межах поточного торговця, максимум 8 предметів, з частковим виконанням. NPC-трейдери й термінали доступні в редакторі та використовують спільні запаси. Торгівля транспортом, банки, незалежні ринки та автоматичне відновлення не реалізовані. Англомовний UI.
- Повний сценарій торгівлі, UI, конкурентні транзакції та відновлення потребують окремої перевірки з гравцями. 2048/64 — межі конфігурації.

## API references
- https://github.com/BohemiaInteractive/DayZ-Script-Diff
- https://dayzexplorer.zeroy.com/ensystem_8c_source.html
- https://dayzexplorer.zeroy.com/jsonfileloader_8c_source.html
- https://dayzexplorer.zeroy.com/scriptconsoleitemstab_8c_source.html (preview API pattern)
- https://dayzexplorer.zeroy.com/class_item_preview_widget.html

## Далі
Пріоритети перевірки в DayZ: редактор трейдерів на клієнті, міжсторінковий кошик, продаж з інвентарю, конкурентні операції та збої запису ledger. Сценарії наведено в [runtime checklist](tests/RUNTIME_CHECKLIST.md).

Додаткові API-посилання для v0.4: https://dayzexplorer.zeroy.com/actioninteractbase_8c_source.html ; https://dayzexplorer.zeroy.com/actionconstructor_8c_source.html ; https://dayzexplorer.zeroy.com/playerbase_8c_source.html ; https://diff.yadz.app/files/3_Game/CE/CentralEconomy.c/ .

## Rename notice

The PBO prefix and profile folder are now `DDM_Market`; existing installations must back up both player storage and the old market profile before migrating. Do not run both mods together (RPC IDs unchanged).

## Market Editor

The in-game editor opens with F7. It uses the dedicated SteamID64 allowlist and supports creating, moving, duplicating and editing traders during a live session. See [Market Editor setup and usage](MARKET_EDITOR.md).
