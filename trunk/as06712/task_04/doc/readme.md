<p align="center">Министерство образования Республики Беларусь</p>
<p align="center">Учреждение образования</p>
<p align="center">“Брестский Государственный технический университет”</p>
<p align="center">Кафедра ИИТ</p>
<br><br><br><br><br><br><br>
<p align="center">Лабораторная работа №4</p>
<p align="center">По дисциплине “Теория и моделирование автоматического управления”</p>
<p align="center">Тема: “Анализ, разметка и тестирование базовых модулей SCADA-проекта на Delphi”</p>
<br><br><br><br><br>
<p align="right">Выполнил:</p>
<p align="right">Студент 3 курса</p>
<p align="right">Группы АС-67</p>
<p align="right">Лискович И. Г.</p>
<p align="right">Проверил:</p>
<p align="right">Дворанинович Д. А.</p>
<br><br><br><br><br>
<p align="center">Брест 2026</p>

---

## Цель работы

Инвентаризация существующего SCADA-проекта на Delphi, автоматизация разметки структуры и актуализация тестов для базовых драйверов и редакторов.

## Этапы выполнения

### 1. Разметка и анализ структуры проекта
- Проанализировано дерево проекта (`project_tree.txt`).
- Выполнена автоматизация построения дерева с помощью `Tree_builder.py`.
- Выделены ключевые группы модулей: `CommonDrv`, `DBXmlEditor`, `MPKEditor`, `EasyServer`, `ModbusSNMPUniversalDriver`, `OPCUACppDriver`, `OPCUADriver`, `PrinterDriver`, `SimaticDriver`, `TZoneDrv`, `UnitessDrv`, `WagoTCPDriver`.
- Проанализированы папки `__history` и старые версии юнитов (`*.pas.~1~`, `*.pas.~2~`) для выявления расхождений с актуальным кодом.

### 2. Актуализация базовых и редакторских модулей
- Проведена ревизия устаревших конструкций Delphi в базовых драйверах и редакторах.
- Устранены предупреждения компилятора и потенциальные ошибки, связанные с устаревшими вызовами и структурами данных.
- Приведены в соответствие интерфейсы форм и списков действий.

### 3. Тестирование (DUnit / `TestFramework`)
В рамках этапа покрыты тестами базовые и редакторские модули:
- **`CommonDrv`**:
  - `TestdrvBuglog.pas` — проверка `SetTitle`: короткий заголовок, ровно 25 символов, обрезка длинного заголовка до 25 символов (`BugDrvTitle`).
  - `TestDRVLog.pas`, `TestErrorLogForm.pas`, `TestLog.pas`, `TestModbusRTU.pas`.
- **`DBXmlEditor`**:
  - `TestDBEditorDialogs.pas`, `TestPortPar.pas`, `TestuCaseDevice.pas`, `TestuCaseDrv.pas`, `TestuIntern.pas`, `TestuMainExhaustive.pas`, `TestuMainLogic.pas`.
- **`MPKEditor`**:
  - `TestMainForm.pas` — проверка `TCntForm`: сброс состояния нового контейнера, переключение действий (`HideCntActions`, `HideCmpActions` через `TCntFormHelper`), обновление `CmpList` при редактировании `CntList`.
  - `TestAboutMpkDialog.pas`, `TestComponentAttribute.pas`.
- **`EasyServer` (диалоги логирования)**:
  - `TestAddLoggingFilesDialog.pas` — проверка инициализации директории `SCONFIGLOGGING`, маски `*.xml`, `MultiSelect`, `ModalResult = mrOk`.

### 4. Подгонка
- Исправлены тестовые сценарии после актуализации кода (в частности, доступ к закрытым методам форм через class helper).
- Проверена корректность обработки граничных случаев и путей к файлам.
- 
