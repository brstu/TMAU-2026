<p align="center">Министерство образования Республики Беларусь<br>
Учреждение образования<br>
«Брестский государственный технический университет»<br>
Кафедра ИИТ</p>

<p align="center"><b>Практическая работа № 5</b><br>
по дисциплине «Теория и методы автоматического управления»</p>

<p align="center"><b>Методика настройки</b><br>
Подключение ChakraCore к Delphi и настройка проверок JavaScript</p>

<p align="right">Выполнила студентка 3 курса группы АС-67<br>
Петрова А. И.</p>

<p align="right">Проверил<br>
Дворанинович Д. А.</p>

<p align="center">Брест, 2026</p>

---

**[Репозиторий проекта ChakraCore-Delphi](https://github.com/skvqhz/ChakraCore-Delphi)** · [Исходные файлы](https://github.com/skvqhz/ChakraCore-Delphi/tree/main/source) · [Журналы и материалы запусков](https://github.com/skvqhz/ChakraCore-Delphi/tree/main/evidence)

**Цель работы.** Настроить исполнение JavaScript через JSRT, задать условия проверок в ChakraLab и проверить, как менять правило расчёта заказа без пересборки Delphi-приложения.

**Содержание**

- [1. Подготовка к запуску](#1-подготовка-к-запуску)
- [2. Инициализация JSRT в Delphi](#2-инициализация-jsrt-в-delphi)
- [3. Настройка проверок ChakraLab](#3-настройка-проверок-chakralab)
- [4. Порядок запуска ChakraLab](#4-порядок-запуска-chakralab)
- [5. Настройка правила скидки в DiscountDemo](#5-настройка-правила-скидки-в-discountdemo)
- [6. Автоматические проверки и фиксация результатов](#6-автоматические-проверки-и-фиксация-результатов)
- [Вывод](#вывод)
- [Источники](#источники)

## 1. Подготовка к запуску

Для работы я использовала Windows 7 SP1 x64, Delphi XE5 Update 2 и ChakraCore 1.11.24. Условия для Win32 и Win64 оставила одинаковыми. Для каждой платформы менялись только исполняемый файл и соответствующая ему DLL.

1. Скачать из репозитория и распаковать [ChakraLab](https://github.com/skvqhz/ChakraCore-Delphi/tree/main/source/ChakraCore_Delphi_Lab) и [приложение для расчёта заказа](https://github.com/skvqhz/ChakraCore-Delphi/tree/main/source/ChakraCore_Order_Discount) вместе с папками `runtime`, `tests` и остальными файлами проекта.
2. В Delphi XE5 открыть `ChakraLab.dproj`, выбрать **32-bit Windows**, выполнить **Project → Build**. Повторить сборку для **64-bit Windows**.
3. Таким же способом собрать `DiscountDemo.dproj`. Для запуска прикладных проверок из консоли дополнительно собрать `DiscountTests.dproj`.
4. Убедиться, что для каждой платформы программа находится в `bin/<платформа>`, а соответствующая ей `ChakraCore.dll` лежит в `runtime/<платформа>`.

Подробный порядок сборки приведён в инструкциях [ChakraLab](https://github.com/skvqhz/ChakraCore-Delphi/blob/main/source/ChakraCore_Delphi_Lab/README_RU.md) и [DiscountDemo](https://github.com/skvqhz/ChakraCore-Delphi/blob/main/source/ChakraCore_Order_Discount/README_RU.md). Команды ниже выполняются в PowerShell из каталога соответствующего проекта.

## 2. Инициализация JSRT в Delphi

В ChakraLab я разделила обязанности движка и хоста. ChakraCore разбирает и выполняет JavaScript. Приложение Delphi загружает файлы, запускает проверки и записывает результаты.

| **Файл или каталог** | **Для чего используется** |
| --- | --- |
| ChakraLab.dpr и ChakraLab.dproj | Главная программа и настройки сборки Win32 и Win64 |
| src/ChakraApi.pas | Подключение DLL, работа с JSRT, вызовы Delphi и обработка Promise |
| src/LabRunner.pas | Запуск тестов, сравнение результатов и создание отчётов |
| src/LabSupport.pas | Работа с файлами, кодировкой и сведениями о системе |
| tests/manifest.tsv | Список тестов, ожидаемые результаты и ограничения времени |
| tests/cases | JavaScript-файлы с отдельными проверками |
| runtime/Win32 и runtime/Win64 | Библиотеки ChakraCore нужной разрядности |
| results | Результаты запусков в форматах TXT, HTML, JSON и CSV |

### Как создаётся среда исполнения

В [ChakraApi.pas](https://github.com/skvqhz/ChakraCore-Delphi/blob/main/source/ChakraCore_Delphi_Lab/src/ChakraApi.pas) конструктор `TChakraEngine.Create` загружает библиотеку и получает адреса функций JSRT. Далее он создаёт среду `runtime`, задаёт лимит памяти, создаёт контекст JavaScript и делает его текущим [1].

```pascal
Check(FApi.JsCreateRuntime($2, nil, FRuntime), 'JsCreateRuntime');
Check(FApi.JsSetRuntimeMemoryLimit(FRuntime, 128 * 1024 * 1024), 'JsSetRuntimeMemoryLimit');
Check(FApi.JsCreateContext(FRuntime, FContext), 'JsCreateContext');
Check(FApi.JsSetCurrentContext(FContext), 'JsSetCurrentContext');
```

В `runtime` движок управляет памятью. Контекст определяет глобальные переменные и функции, доступные сценарию. Например, хост регистрирует `hostAdd` через `JsCreateFunction` и `JsSetProperty`. В [H001.js](https://github.com/skvqhz/ChakraCore-Delphi/blob/main/source/ChakraCore_Delphi_Lab/tests/cases/H001.js) выражение `return hostAdd(20,22);` передаёт два числа в Delphi. Контрольный ответ равен `42`.

### Очередь Promise

Для продолжений Promise хост регистрирует функцию через `JsSetPromiseContinuationCallback`. Она помещает задачи в очередь. В режиме `async` хост выполняет их через `DrainPromises`, затем читает результат. Для сравнения в режиме `nopump` он пропускает этот шаг.

В сценарии [Q008](https://github.com/skvqhz/ChakraCore-Delphi/blob/main/source/ChakraCore_Delphi_Lab/tests/cases/Q008.js) проверяется, что после `await` к числу 5 прибавляется единица. В [Q010](https://github.com/skvqhz/ChakraCore-Delphi/blob/main/source/ChakraCore_Delphi_Lab/tests/cases/Q010.js) без обработки очереди сохраняется исходное значение `"sync"`.

![Проверки Promise, async/await и вызовов нативных функций Delphi](images/11_promise_async_await_and_delphi_callbacks.png)

*Рисунок 1. Проверки очереди Promise и функций Delphi в консоли ChakraLab*

### Параметры выполнения

| **Параметр** | **Установленное значение** |
| --- | --- |
| Лимит памяти JavaScript runtime | 128 МиБ |
| Число обрабатываемых заданий Promise | До 10 000 |
| Ожидание обычного теста | 10 000 мс |
| Ожидание нагрузочного теста | 20 000 мс |
| Ожидание в H009 | 2 500 мс до команды остановки |

Ограничение памяти установлено вызовом `JsSetRuntimeMemoryLimit`. Стек и служебные структуры программы Delphi занимают дополнительную память. Лимит времени для каждого сценария я проверила по столбцу `timeout_ms` в манифесте.

![HTML-отчёт Win32: сводка 165 PASS / 12 UNSUPPORTED и параметры запуска](images/08_win32_html_summary_and_runtime_parameters.png)

*Рисунок 2. Параметры загруженной библиотеки, лимиты памяти и числа заданий Promise в отчёте Win32*

## 3. Настройка проверок ChakraLab

Я использовала набор ChakraCore Delphi Lab 2.0, состоящий из 177 сценариев. В нём есть обычные вычисления, проверки пограничных случаев и намеренно ошибочные операции. Кроме возможностей языка, тесты проверяют вызовы функций Delphi и поведение приложения при зависании сценария.

Условия заданы в [tests/manifest.tsv](https://github.com/skvqhz/ChakraCore-Delphi/blob/main/source/ChakraCore_Delphi_Lab/tests/manifest.tsv). В каждой строке указаны идентификатор, группа, категория `tier`, режим `mode`, время ожидания, путь к JavaScript-файлу, ожидаемый результат и описание. В [каталоге тестов](https://github.com/skvqhz/ChakraCore-Delphi/blob/main/source/ChakraCore_Delphi_Lab/docs/TEST_CATALOG_RU.md) приведены тексты сценариев.

| Сценарий | Режим | Что проверяю | Условие успеха |
| --- | --- | --- | --- |
| [B001](https://github.com/skvqhz/ChakraCore-Delphi/blob/main/source/ChakraCore_Delphi_Lab/tests/cases/B001.js) | `value` | Приоритет операций | Получено `14` |
| [L003](https://github.com/skvqhz/ChakraCore-Delphi/blob/main/source/ChakraCore_Delphi_Lab/tests/cases/L003.js) | `throw:TypeError` | Повторное присваивание `const` | Получен `TypeError` |
| [Q008](https://github.com/skvqhz/ChakraCore-Delphi/blob/main/source/ChakraCore_Delphi_Lab/tests/cases/Q008.js) | `async` | Продолжение после `await` | После обработки очереди получено `6` |
| [E008](https://github.com/skvqhz/ChakraCore-Delphi/blob/main/source/ChakraCore_Delphi_Lab/tests/cases/E008.js) | `recovery` | Повторный запуск в том же контексте | После очистки исключения получено `42` |
| [H009](https://github.com/skvqhz/ChakraCore-Delphi/blob/main/source/ChakraCore_Delphi_Lab/tests/cases/H009.js) | `watchdog` | Остановка бесконечного цикла | Есть отметка о входе в сценарий, процесс остановлен по тайм-ауту |

Для каждого теста [LabRunner.pas](https://github.com/skvqhz/ChakraCore-Delphi/blob/main/source/ChakraCore_Delphi_Lab/src/LabRunner.pas) создаёт отдельный дочерний процесс. Это изолирует глобальные переменные разных сценариев. Внутри одной проверки можно сохранить контекст и выполнить следующий фрагмент кода, как в E008.

Для обычной проверки сравниваются фактическое и ожидаемое значения. Для намеренной ошибки сравнивается имя исключения. В группе `feature` движок может не распознать синтаксис или не предоставить нужный метод. Такие случаи отмечаются `UNSUPPORTED`. Я учитывала их отдельно от расхождений с ожидаемым результатом (`FAIL`).

## 4. Порядок запуска ChakraLab

### Полный набор

В каталоге `source/ChakraCore_Delphi_Lab` я последовательно запускала две сборки. Параметр `/no-pause` отключает ожидание Enter при завершении.

```powershell
.\bin\Win32\ChakraLab.exe /no-pause
.\bin\Win64\ChakraLab.exe /no-pause
```

### Выборочные проверки

Параметр `/case` позволяет запустить только один сценарий. Для проверки разных способов взаимодействия с движком я выбрала следующие примеры.

| **Тест и исходный файл** | **Что выполнить** | **Что должно быть видно в результате** |
| --- | --- | --- |
| [A001.js](https://github.com/skvqhz/ChakraCore-Delphi/blob/main/source/ChakraCore_Delphi_Lab/tests/cases/A001.js) | Отобрать чётные числа, возвести их в квадрат и сложить | Массив `[4,16,36]`, сумма `56`, исходный массив `[1,2,3,4,5,6]` сохранён |
| [LOAD03.js](https://github.com/skvqhz/ChakraCore-Delphi/blob/main/source/ChakraCore_Delphi_Lab/tests/cases/LOAD03.js) | Записать в JSON и прочитать обратно 10000 объектов | `[10000,9999,"item9999"]` — количество объектов и поля последнего элемента сохранены |
| [H001.js](https://github.com/skvqhz/ChakraCore-Delphi/blob/main/source/ChakraCore_Delphi_Lab/tests/cases/H001.js) | Вызвать нативную функцию `hostAdd` из JavaScript | Возвращено `42`, расчёт выполняет функция Delphi |
| [E008.js](https://github.com/skvqhz/ChakraCore-Delphi/blob/main/source/ChakraCore_Delphi_Lab/tests/cases/E008.js) | Вызвать исключение, очистить его состояние и выполнить следующий сценарий в том же контексте | Следующий сценарий возвращает `42`, проверка получает PASS |
| [X007.js](https://github.com/skvqhz/ChakraCore-Delphi/blob/main/source/ChakraCore_Delphi_Lab/tests/cases/X007.js) | Попробовать optional chaining `?.` | Статус `UNSUPPORTED` для этой версии библиотеки |

```powershell
.\bin\Win32\ChakraLab.exe /case A001 /no-pause
.\bin\Win32\ChakraLab.exe /case LOAD03 /no-pause
.\bin\Win32\ChakraLab.exe /case H001 /no-pause
.\bin\Win32\ChakraLab.exe /case E008 /no-pause
.\bin\Win32\ChakraLab.exe /case X007 /no-pause
```

Отдельно проверила, как хост останавливает зависший сценарий. В H009 функция `hostMarkStarted()` записывает отметку перед входом в бесконечный цикл. По истечении 2500 мс родительский процесс останавливает дочерний. Без отметки о входе в цикл программа не может подтвердить, что тест начался.

```powershell
.\bin\Win32\ChakraLab.exe /case H009 /no-pause
```

![Отдельный запуск H009: остановка бесконечного цикла](images/12_h009_infinite_loop_watchdog_run.png)

*Рисунок 3. Запуск H009 отдельно от остальных сценариев*

В конце запуска строка `Reports:` показывает путь к отдельной папке результатов. Для повторения выборочных проверок во второй сборке достаточно заменить в командах `Win32` на `Win64`. При сравнении платформ я брала сводки полных запусков по 177 сценариев.

## 5. Настройка правила скидки в DiscountDemo

После отдельных проверок языка мне было важно увидеть, как ChakraCore используется в прикладной задаче. Для этого я подготовила приложение DiscountDemo. В него передаются позиции заказа, а правило JavaScript проверяет данные, рассчитывает сумму и применяет скидку. Я выбрала такой пример, потому что результат легко проверить вручную, а изменение правила сразу видно в итоговой сумме.

Главный вопрос состоял в том, можно ли изменить расчёт без повторной сборки Delphi. Дополнительно я проверила границу скидки, ошибки данных, ошибку исходного JavaScript и продолжение работы после исключения. Для автоматического повторения этих условий использовала отдельный набор D01–D30.

### Как передаются данные

Хост написан на Object Pascal в среде Delphi. Приложение создаёт окно, читает файлы, загружает DLL и показывает результат. JavaScript находится в отдельном файле `scripts/pricing.js`. Сценарий проверяет заказ и вычисляет скидку. Через JSRT приложение передаёт этот сценарий на исполнение в ChakraCore.

| Часть проекта | Назначение |
| --- | --- |
| `DiscountDemo.dpr`, `DiscountDemo.dproj` | Запуск оконного приложения и выбор платформы |
| `src/OrderWindow.pas` | Окно, выбор примера, редактирование сценария и вывод |
| `src/OrderCore.pas` | Передача JSON, выполнение правила и получение результата |
| `src/ChakraApi.pas` | Подключение ChakraCore.dll и обработка JSRT |
| `src/OrderTests.pas` | Выполнение D01–D30 и создание отчётов |
| `scripts/pricing.js` | Активное правило расчёта |
| `scripts/pricing_10.js`, `scripts/pricing_20.js` | Шаблоны правил 10% и 20% |
| `data/*.json` | Примеры заказов для ручной проверки |
| `tests/manifest.tsv`, `tests/orders/` | Условия автоматических проверок и их данные |

При нажатии «Рассчитать» приложение заново читает активный JS-файл. JSON передаётся в JSRT как строковое значение. Внутри сценария вызывается `JSON.parse`. Полученный объект сериализуется через JSON.stringify и возвращается в Delphi как строка. Поэтому файл с данными не требуется вставлять в текст JavaScript как исполняемый код.

Для серии расчётов окно сохраняет один объект движка и один контекст. В автоматическом наборе D01–D30 также используется один экземпляр калькулятора на весь набор. Это позволило проверить продолжение работы после ошибки в том же окружении.

### Входной заказ и формула

Для основного примера я открыла [order_6000.json](https://github.com/skvqhz/ChakraCore-Delphi/blob/main/source/ChakraCore_Order_Discount/data/order_6000.json). Две единицы по 3000,00 дают сумму 6000,00. В файле цена записана в копейках.

```json
{
  "orderId": "ORDER-001",
  "customer": "Мария",
  "items": [
    {
      "name": "Учебный товар",
      "priceCents": 300000,
      "quantity": 2
    }
  ]
}
```

В [pricing.js](https://github.com/skvqhz/ChakraCore-Delphi/blob/main/source/ChakraCore_Order_Discount/scripts/pricing.js) порог равен 500 000 копеек. При сумме от 5000,00 включительно применяется скидка. Цена и количество должны быть положительными целыми числами. Итог округляется до целой копейки.

```javascript
var DISCOUNT_PERCENT = 10;
var THRESHOLD_CENTS = 500000;

// gross — сумма всех позиций в копейках.
var rate = gross >= THRESHOLD_CENTS ? DISCOUNT_PERCENT : 0;
var total = Math.round(gross * (100 - rate) / 100);
```

Для суммы 6000,00 скидка 10% равна 600,00, поэтому контрольный итог составляет 5400,00. При ставке 20% скидка равна 1200,00, а итог — 4800,00.

### Ручная проверка

1. Запустить `DiscountDemo.exe` для Win32 и выбрать **Заказ на 6000,00**. Нажать **Правило 10%**, затем **Рассчитать**. Записать итог и контрольные суммы EXE и JS.
2. В том же окне изменить `DISCOUNT_PERCENT` на `20`, нажать **Сохранить JS** и повторить расчёт. Сравнить суммы и SHA-256 файлов. При смене правила меняются результат и содержимое `pricing.js`, а EXE остаётся прежним.
3. Вернуть **Правило 10%**. Проверить заказы на 400,00 и 5000,00. Убедиться, что скидка начинает действовать при достижении границы.
4. Выбрать **Ошибка: количество 0**, проверить `TypeError`. В том же окне вернуть заказ на 6000,00 и повторить расчёт.
5. Нажать **Ошибочный JS**, затем **Рассчитать**. После `SyntaxError` восстановить **Правило 10%** и снова проверить правильный заказ.
6. Закрыть приложение и выполнить те же действия со сборкой Win64.

![Win32: заказ 6000,00, скидка 10%, итог 5400,00](images/17_discount_win32_order_6000_rate_10.png)

*Рисунок 4. Выбор заказа на 6000,00 и исходного правила со скидкой 10%*

![Win32: тот же заказ, скидка 20%, итог 4800,00](images/18_discount_win32_order_6000_rate_20.png)

*Рисунок 5. Повторный расчёт после сохранения правила со скидкой 20%*

## 6. Автоматические проверки и фиксация результатов

Для повторяемой проверки я использовала кнопку **Все 30 тестов**. В [манифесте DiscountDemo](https://github.com/skvqhz/ChakraCore-Delphi/blob/main/source/ChakraCore_Order_Discount/tests/manifest.tsv) каждому идентификатору D01–D30 соответствуют файл заказа, сценарий, ожидаемый статус, значение и режим. Весь набор работает с одним экземпляром калькулятора.

| Проверки | Условие |
| --- | --- |
| D01–D10 | Обычные заказы, граница скидки, округление, несколько позиций и текстовые данные |
| D11–D26 | Ошибки входных данных, JSON и JavaScript, превышение лимита суммы |
| D27–D28 | Восстановление после `TypeError` и `SyntaxError` в том же контексте |
| D29 | Перечитывание изменённого правила при неизменном EXE |
| D30 | Ограничение общей суммы нескольких позиций |

Для консольного запуска можно использовать `DiscountTests.exe` из каталога `source/ChakraCore_Order_Discount` после сборки консольного проекта.

```powershell
.\bin\Win32\DiscountTests.exe /no-pause
.\bin\Win64\DiscountTests.exe /no-pause
```

В `results` я различала запуски по дате, времени и платформе. В TXT сохраняются подробности, HTML удобен для просмотра, а JSON и CSV позволяют сравнить строки. DiscountDemo также сохраняет входные данные, правила и результаты. Для D29 программа использует рабочую копию правила внутри папки результатов.

При сравнении я сначала проверяла число выполненных сценариев, затем статусы и суммы. Значения времени рассматривала отдельно, поскольку короткая проверка включает служебные операции, а при повторных вызовах может влиять JIT-компиляция [2].

## Вывод

Я определила порядок настройки JSRT и проверки связи JavaScript с Delphi. В ChakraLab каждый сценарий выполняется в отдельном процессе. В DiscountDemo общий контекст позволяет проверить восстановление после ошибки. Манифесты задают одинаковые условия для Win32 и Win64, а сравнение контрольных сумм помогает проверить смену правила без пересборки программы.

## Источники

1. [ChakraCore. JavaScript Runtime (JSRT) Overview](https://github.com/chakra-core/ChakraCore/wiki/JavaScript-Runtime-%28JSRT%29-Overview)
2. [ChakraCore. Architecture Overview](https://github.com/chakra-core/ChakraCore/wiki/Architecture-Overview)

Дата обращения к источникам — 26 ноября 2026 года.
