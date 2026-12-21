<p align="center">Министерство образования Республики Беларусь<br>
Учреждение образования<br>
«Брестский государственный технический университет»<br>
Кафедра ИИТ</p>

<p align="center"><b>Практическая работа № 4</b><br>
по дисциплине «Теория и методы автоматического управления»</p>

<p align="center"><b>Настройка среды исполнения</b><br>
Подготовка Delphi XE5 и ChakraCore для Win32 и Win64</p>

<p align="right">Выполнила студентка 3 курса группы АС-67<br>
Петрова А. И.</p>

<p align="right">Проверил<br>
Дворанинович Д. А.</p>

<p align="center">Брест, 2026</p>

---

**[Репозиторий проекта ChakraCore-Delphi](https://github.com/skvqhz/ChakraCore-Delphi)** · [Исходные файлы](https://github.com/skvqhz/ChakraCore-Delphi/tree/main/source) · [Журналы и материалы запусков](https://github.com/skvqhz/ChakraCore-Delphi/tree/main/evidence)

**Цель работы.** Подготовить виртуальную машину для выполнения JavaScript из Delphi, подключить библиотеки ChakraCore и собрать приложения ChakraLab и DiscountDemo для Win32 и Win64.

**Содержание**

- [1. Среда исполнения](#1-среда-исполнения)
- [2. Размещение проектов и библиотек](#2-размещение-проектов-и-библиотек)
- [3. Сборка ChakraLab](#3-сборка-chakralab)
- [4. Сборка DiscountDemo](#4-сборка-discountdemo)
- [5. Проверка подключения ChakraCore](#5-проверка-подключения-chakracore)
- [Вывод](#вывод)
- [Источники](#источники)

## 1. Среда исполнения

ChakraCore исполняет JavaScript внутри другой программы. В этой работе роль такой программы, или хоста, выполняют два приложения Delphi. В консольном ChakraLab я проверяла возможности языка, а в оконном DiscountDemo рассчитывала стоимость заказа. Оба приложения обращаются к `ChakraCore.dll` через интерфейс JavaScript Runtime (JSRT) [1].

Работу я выполняла в виртуальной машине win7. Сначала открыла свойства системы и проверила установленную версию Windows, объём оперативной памяти и разрядность ОС. Эти сведения нужны, поскольку 32-разрядное приложение можно запустить в 64-разрядной Windows, а 64-разрядное требует подходящей операционной системы.

| **Параметр** | **Значение** |
| --- | --- |
| Виртуальная машина | Oracle VirtualBox, win7 |
| Операционная система | Windows 7 Профессиональная, Service Pack 1, x64, сборка 7601 |
| Оперативная память | 6,00 ГБ |
| Процессор в свойствах системы | AMD Ryzen 7 5800HS with Radeon Graphics, 3,20 ГГц |
| Логические процессоры по журналу | 3 |
| Среда разработки | Delphi XE5, версия 19.0.14356.6604, Update 2, Architect |
| Версия ChakraCore.dll | 1.11.24.0 |

![Свойства виртуальной машины: Windows 7 SP1 x64 и 6 ГБ ОЗУ](images/01_windows7_sp1_x64_system_properties.png)

*Рисунок 1. Windows 7 SP1 x64 и параметры виртуальной машины*

Образ виртуальной машины с установленными программами занимал около 60 ГБ на диске. Из 6 ГБ оперативной памяти виртуальной машины движку JavaScript в каждом экземпляре среды разрешено использовать до 128 МиБ.

### Версия Delphi

В окне сведений о Delphi я проверила номер сборки и установленное обновление. Для повторения работы использовала Delphi XE5 Architect с Update 2.

![Версия Delphi XE5: 19.0.14356.6604](images/02_delphi_xe5_version_19_0_14356_6604.png)

![Установленное обновление Delphi XE5 Update 2](images/03_delphi_xe5_installed_update_2.png)

*Рисунок 2. Версия Delphi XE5 19.0.14356.6604 и обновление Update 2*

## 2. Размещение проектов и библиотек

Я распаковала оба проекта из репозитория ChakraCore-Delphi в каталог с правом записи. У каждого проекта своя папка `runtime`, поэтому пути к библиотекам отсчитываются от каталога соответствующего файла `.dproj`. В папку `bin` компилятор помещает программы, а в `results` приложения записывают отчёты.

| Проект | Что открыть в Delphi XE5 | Назначение |
| --- | --- | --- |
| [ChakraLab](https://github.com/skvqhz/ChakraCore-Delphi/blob/main/source/ChakraCore_Delphi_Lab/README_RU.md) | [ChakraLab.dproj](https://github.com/skvqhz/ChakraCore-Delphi/blob/main/source/ChakraCore_Delphi_Lab/ChakraLab.dproj) | Консольная проверка возможностей JavaScript |
| [DiscountDemo](https://github.com/skvqhz/ChakraCore-Delphi/blob/main/source/ChakraCore_Order_Discount/README_RU.md) | [DiscountDemo.dproj](https://github.com/skvqhz/ChakraCore-Delphi/blob/main/source/ChakraCore_Order_Discount/DiscountDemo.dproj) | Оконное приложение для расчёта заказа |
| DiscountTests | [DiscountTests.dproj](https://github.com/skvqhz/ChakraCore-Delphi/blob/main/source/ChakraCore_Order_Discount/DiscountTests.dproj) | Дополнительный консольный запуск проверок расчёта |

Для обоих приложений я использовала готовые библиотеки из [пакета Microsoft.ChakraCore 1.11.24](https://www.nuget.org/packages/Microsoft.ChakraCore/1.11.24). В свойствах DLL версия указана как `1.11.24.0`. В состав каждого проекта входят [описание происхождения библиотек](https://github.com/skvqhz/ChakraCore-Delphi/blob/main/source/ChakraCore_Delphi_Lab/docs/SOURCES.md) и [лицензия MIT](https://github.com/skvqhz/ChakraCore-Delphi/blob/main/source/ChakraCore_Delphi_Lab/docs/ChakraCore_LICENSE.txt).

| Платформа в Delphi | Каталог с EXE | Путь к библиотеке | Архитектура DLL |
| --- | --- | --- | --- |
| 32-bit Windows | `bin/Win32/` | `runtime/Win32/ChakraCore.dll` | x86 |
| 64-bit Windows | `bin/Win64/` | `runtime/Win64/ChakraCore.dll` | x64 |

Разрядность DLL должна совпадать с разрядностью процесса [2]. На одной и той же Windows x64 я использовала библиотеку x86 для программы Win32 и библиотеку x64 для Win64. Оба проекта определяют путь к DLL по платформе запущенного приложения. Копировать её в системный каталог Windows не требуется.

## 3. Сборка ChakraLab

В Delphi XE5 я выбрала **File → Open Project** и открыла `ChakraLab.dproj`. В **Project Manager → Target Platforms** активировала **32-bit Windows**, затем выполнила **Project → Build**. После этого активировала **64-bit Windows** и повторила сборку того же проекта.

| **Результат компиляции** | **Целевая платформа** |
| --- | --- |
| ![Сборка Win32: 0 ошибок, 2 предупреждения и 2 подсказки](images/04_win32_build_result_zero_errors.png) | ![Выбранная платформа 32-bit Windows в Project Manager](images/05_win32_target_platform_in_project_manager.png) |

*Рисунок 3. Успешная сборка Win32 и выбор платформы 32-bit Windows*

| **Результат компиляции** | **Целевая платформа** |
| --- | --- |
| ![Сборка Win64: 0 ошибок, 2 предупреждения и 2 подсказки](images/06_win64_build_result_zero_errors.png) | ![Выбранная платформа 64-bit Windows в Project Manager](images/07_win64_target_platform_in_project_manager.png) |

*Рисунок 4. Успешная сборка Win64 и выбор платформы 64-bit Windows*

Обе сборки завершились успешно. В каждом случае Delphi показала 0 ошибок, 2 предупреждения и 2 подсказки. Предупреждения относились к устаревшей функции `GetLocaleFormatSettings` и её зависимости от платформы. Подсказки сообщали, что переменные `Status` и `ClassName` не используются. Эти сообщения не помешали получить и запустить исполняемые файлы.

Пути для готовых файлов заданы в параметре `DCC_ExeOutput` проекта. Для Win32 получен `bin/Win32/ChakraLab.exe`, для Win64 — `bin/Win64/ChakraLab.exe`. Сборка для второй платформы сохраняет первый исполняемый файл.

## 4. Сборка DiscountDemo

Для проверки настроек на оконном приложении я открыла `DiscountDemo.dproj` и последовательно собрала его для двух платформ. В обоих случаях окно Build показало `Done` и ноль ошибок. В журнале Delphi также появлялось предупреждение W1030 об опции `true`. Сборка завершилась, и приложение запустилось.

![Сборка DiscountDemo для Win32 завершилась без ошибок](images/15_discount_win32_build_success.png)

*Рисунок 5. Сборка DiscountDemo Win32 в Delphi XE5*

![Сборка DiscountDemo для Win64 завершилась без ошибок](images/27_discount_win64_build_success.png)

*Рисунок 6. Сборка DiscountDemo Win64 в Delphi XE5*

Для Win32 использовалась `runtime/Win32/ChakraCore.dll`, для Win64 — `runtime/Win64/ChakraCore.dll`. Разрядность запущенного приложения я дополнительно проверила по его заголовку и строке «Платформа» в результате.

При повторении работы после сборки можно запустить приложение клавишей **F9** или через `Run_Win32.bat` и `Run_Win64.bat` в каталоге проекта. Для отдельного консольного запуска 30 проверок нужно также собрать `DiscountTests.dproj` под выбранную платформу.

## 5. Проверка подключения ChakraCore

Успешная компиляция подтверждает, что Delphi создала EXE. Чтобы проверить загрузку библиотеки, я использовала предварительную проверку в [LabRunner.pas](https://github.com/skvqhz/ChakraCore-Delphi/blob/main/source/ChakraCore_Delphi_Lab/src/LabRunner.pas). Перед запуском тестов программа создаёт среду JSRT и выполняет `JSON.stringify(6*7)`. Если полученный текст отличается от `42` или DLL не загрузилась, программа выводит `BLOCKED`.

Для короткой проверки достаточно запустить один сценарий [B001](https://github.com/skvqhz/ChakraCore-Delphi/blob/main/source/ChakraCore_Delphi_Lab/tests/cases/B001.js) из папки `ChakraCore_Delphi_Lab`. В PowerShell для каждой сборки нужно указать путь к её EXE.

```powershell
.\bin\Win32\ChakraLab.exe /case B001 /no-pause
.\bin\Win64\ChakraLab.exe /case B001 /no-pause
```

В B001 вычисляется `2 + 3 * 4`. Ожидается результат `14` и статус `PASS`. В [исходном журнале Win32](https://github.com/skvqhz/ChakraCore-Delphi/blob/main/evidence/Win32_report.txt) сохранены параметры среды и запись B001 из полного запуска.

| Поле журнала Win32 | Значение | Как я его проверила |
| --- | --- | --- |
| `architecture` | `Win32` | Запущена нужная сборка |
| `pointer_bits` | `32` | Указатель занимает 4 байта |
| `wow64` | `1` | Программа работает в 64-разрядной Windows через WOW64 |
| `dll_version` | `1.11.24.0` | Версия загруженной DLL совпадает с проектной |
| `jsrt_memory_limit_mib` | `128` | К среде JSRT применён лимит памяти |

### Если программа не запускается

| Признак | Что проверить |
| --- | --- |
| После Build отсутствует EXE | Проверить активную платформу, сообщения об ошибках и путь `bin/Win32` или `bin/Win64` |
| Загрузка DLL завершается ошибкой Windows 193 | Сверить разрядность EXE и библиотеки в `runtime` |
| Программа не находит манифест или правило | Восстановить структуру каталогов проекта, включая `tests`, а для DiscountDemo также `scripts` и `data` |
| Отчёт не создаётся | Проверить право записи в папку проекта и запускать программу после полной распаковки архива |

## Вывод

Я подготовила среду Windows 7 SP1 x64 с Delphi XE5 Update 2 и подключила ChakraCore 1.11.24. Собрала ChakraLab и DiscountDemo для Win32 и Win64 без ошибок компиляции. Раздельные каталоги для исполняемых файлов и библиотек позволили запускать обе сборки на одной виртуальной машине. В журнале Win32 я подтвердила загрузку нужной DLL и выполнение JavaScript.

## Источники

1. [ChakraCore. JavaScript Runtime (JSRT) Overview](https://github.com/chakra-core/ChakraCore/wiki/JavaScript-Runtime-%28JSRT%29-Overview)
2. [Microsoft Learn. Running 32-bit Applications](https://learn.microsoft.com/en-us/windows/win32/winprog64/running-32-bit-applications)
3. [NuGet. Microsoft.ChakraCore 1.11.24](https://www.nuget.org/packages/Microsoft.ChakraCore/1.11.24)

Дата обращения к источникам — 26 ноября 2026 года.
