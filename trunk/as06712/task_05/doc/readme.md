<p align="center">Министерство образования Республики Беларусь</p>
<p align="center">Учреждение образования</p>
<p align="center">“Брестский Государственный технический университет”</p>
<p align="center">Кафедра ИИТ</p>
<br><br><br><br><br><br><br>
<p align="center">Лабораторная работа №5</p>
<p align="center">По дисциплине “Теория и моделирование автоматического управления”</p>
<p align="center">Тема: “Актуализация и тестирование сетевых и промышленных драйверов (OPC, Modbus, Simatic, Wago)”</p>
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

Актуализация устаревшего кода сетевых и промышленных драйверов SCADA-проекта на Delphi и разработка/обновление тестового покрытия для серверной и протокольной части.

## Этапы выполнения

### 1. Анализ и разметка протокольных модулей
- Проанализированы модули сетевых и промышленных драйверов:
  - `ModbusSNMPUniversalDriver`
  - `OPCUACppDriver`
  - `OPCUADriver`
  - `SimaticDriver`
  - `WagoTCPDriver`
  - `TZoneDrv`
  - `UnitessDrv`
  - `EasyServer` (серверная часть, OPC-формы, конфигурация сервера, отправка/репортеры).
- Сопоставлены текущие версии юнитов с резервными копиями в `__history`.

### 2. Актуализация старого ПО
- Обновлены устаревшие конструкции Delphi в драйверах и серверных юнитах.
- Устранены несоответствия интерфейсов сущностей серверов/тегов (`TMSServerEntity`, `TMSServers`, `TMSTag`, `TMSTags`).
- Исправлены предупреждения компилятора и потенциальные ошибки времени выполнения.

### 3. Разработка и обновление тестов
- **`ModbusSNMPUniversalDriver`**:
  - `TestuTMSServerEntity.pas`, `TestuTMSServers.pas`, `TestuTMSTag.pas`, `TestuTMSTags.pas`.
- **`OPCUACppDriver`**:
  - `TestOPCUACppClient.pas`, `TestuTMSServerEntity_OPC.pas`, `TestuTMSServers_OPC.pas`, `TestuTMSTag_OPC.pas`, `TestuTMSTags_OPC.pas`.
- **`OPCUADriver`**:
  - `TestOPCUAClient.pas`, `TestuTMSServerEntity_Simplex.pas`, `TestuTMSServers_Simplex.pas`, `TestuTMSTag_Simplex.pas`, `TestuTMSTags_Simplex.pas`.
- **`SimaticDriver`**:
  - `Testnodavedynamic.pas`, `TestuTSSServerEntity.pas`, `TestuTSSServers.pas`, `TestuTSSTag.pas`, `TestuTSSTags.pas`.
- **`WagoTCPDriver`**:
  - `TestModbusTCP.pas`.
- **`TZoneDrv` и `UnitessDrv`**:
  - Тесты сущностей серверов, тегов и списков тегов (`TestuTMSServerEntity`, `TestuTMSServers`, `TestuTMSTag`, `TestuTMSTags`, `TestUnitess`).
- **`EasyServer` (серверные и диалоговые модули)**:
  - `TestEasyServerUnit.pas`, `TestOPCForm.pas`, `TestSender.pas`, `TestServerConfiguration.pas`, `TestSrvPropsDlg.pas`, `TestSrvListDialog.pas`, `TestSvcListDialog.pas`, `TestReporterConfigurationForm.pas`, `TestQueryStub.pas`, `TestCommint.pas`.

### 4. Подгонка
- Донастроены тесты после обновления структур серверов/тегов.
- Проверено взаимодействие клиентской и серверной частей (OPC, Modbus, TMS/TSS-сущности).
