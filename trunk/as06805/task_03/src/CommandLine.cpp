#include "CommandLine.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <iomanip>
#include <istream>
#include <ostream>
#include <sstream>

namespace tmau::control {

namespace {

std::string trim(const std::string& value) {
    const auto begin = value.find_first_not_of(" \t\r\n");
    if (begin == std::string::npos) {
        return {};
    }
    const auto end = value.find_last_not_of(" \t\r\n");
    return value.substr(begin, end - begin + 1);
}

std::string lower(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(),
                   [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    return value;
}

double parseDoubleValue(const std::string& text, const std::string& option) {
    std::string normalized = text;
    std::replace(normalized.begin(), normalized.end(), ',', '.');
    try {
        std::size_t consumed = 0;
        const double value = std::stod(normalized, &consumed);
        if (consumed != normalized.size() || !std::isfinite(value)) {
            throw CliError("option " + option + " expects a finite number, got '" + text + "'");
        }
        return value;
    } catch (const CliError&) {
        throw;
    } catch (const std::exception&) {
        throw CliError("option " + option + " expects a number, got '" + text + "'");
    }
}

int parseIntValue(const std::string& text, const std::string& option) {
    try {
        std::size_t consumed = 0;
        const long long value = std::stoll(text, &consumed);
        if (consumed != text.size() || value < -1000000000LL || value > 1000000000LL) {
            throw CliError("option " + option + " expects an integer, got '" + text + "'");
        }
        return static_cast<int>(value);
    } catch (const CliError&) {
        throw;
    } catch (const std::exception&) {
        throw CliError("option " + option + " expects an integer, got '" + text + "'");
    }
}

std::string requireValue(int argc, char** argv, int& index, const std::string& option) {
    if (index + 1 >= argc) {
        throw CliError("option " + option + " requires a value");
    }
    ++index;
    return argv[index];
}

PlantKind parsePlantValue(const std::string& text) {
    const std::string value = lower(trim(text));
    if (value == "linear" || value == "linear13" || value == "1") {
        return PlantKind::LinearSecondOrder;
    }
    if (value == "friction" || value == "nonlinear25" || value == "2") {
        return PlantKind::Friction;
    }
    if (value == "ode" || value == "ode37" || value == "3") {
        return PlantKind::FirstOrderOde;
    }
    throw CliError("unknown plant '" + text +
                   "'; expected linear, friction or ode");
}

SimulationMode parseModeValue(const std::string& text) {
    const std::string value = lower(trim(text));
    if (value == "a" || value == "fixed" || value == "steps") {
        return SimulationMode::FixedSteps;
    }
    if (value == "b" || value == "settle" || value == "epsilon") {
        return SimulationMode::UntilSettled;
    }
    throw CliError("unknown mode '" + text + "'; expected A or B");
}

ControllerLaw parseLawValue(const std::string& text) {
    const std::string value = lower(trim(text));
    if (value == "p") {
        return ControllerLaw::P;
    }
    if (value == "pi") {
        return ControllerLaw::PI;
    }
    if (value == "pid") {
        return ControllerLaw::PID;
    }
    throw CliError("unknown controller '" + text + "'; expected P, PI or PID");
}

void applyPlantDefaults(CliOptions& options,
                        PlantKind plant,
                        bool kpSet,
                        bool kiSet,
                        bool kdSet,
                        bool sampleTimeSet,
                        bool setpointSet) {
    const PlantDefaults& defaults = defaultsFor(plant);
    options.simulation.plant = plant;
    if (!kpSet) {
        options.simulation.controller.gains.kp = defaults.gains.kp;
    }
    if (!kiSet) {
        options.simulation.controller.gains.ki = defaults.gains.ki;
    }
    if (!kdSet) {
        options.simulation.controller.gains.kd = defaults.gains.kd;
    }
    if (!sampleTimeSet) {
        options.simulation.controller.sampleTime = defaults.sampleTime;
    }
    if (!setpointSet) {
        options.simulation.setpoint = defaults.setpoint;
    }
}

void validateOptions(const CliOptions& options) {
    const SimulationConfig& config = options.simulation;
    if (!std::isfinite(config.setpoint)) {
        throw CliError("setpoint must be finite");
    }
    if (!std::isfinite(config.controller.sampleTime) ||
        config.controller.sampleTime <= 0.0) {
        throw CliError("sample time dt must be positive");
    }
    if (!std::isfinite(config.controller.gains.kp) ||
        !std::isfinite(config.controller.gains.ki) ||
        !std::isfinite(config.controller.gains.kd)) {
        throw CliError("PID gains must be finite");
    }
    if (!(config.controller.limits.min < config.controller.limits.max)) {
        throw CliError("u-min must be less than u-max");
    }
    if (config.mode == SimulationMode::FixedSteps) {
        if (config.steps < 1) {
            throw CliError("steps must be at least 1");
        }
    } else {
        if (!std::isfinite(config.epsilon) || config.epsilon <= 0.0) {
            throw CliError("epsilon must be positive");
        }
        if (config.settleHold < 1) {
            throw CliError("hold must be at least 1");
        }
        if (config.maxSteps < 1) {
            throw CliError("max-steps must be at least 1");
        }
    }
}

}  // namespace

CliOptions parseCommandLine(int argc, char** argv) {
    CliOptions options;
    const PlantDefaults& defaults = defaultsFor(PlantKind::LinearSecondOrder);
    options.simulation.plant = PlantKind::LinearSecondOrder;
    options.simulation.controller.gains = defaults.gains;
    options.simulation.controller.sampleTime = defaults.sampleTime;
    options.simulation.setpoint = defaults.setpoint;

    bool kpSet = false;
    bool kiSet = false;
    bool kdSet = false;
    bool dtSet = false;
    bool setpointSet = false;
    bool lawSet = false;
    ControllerLaw law = ControllerLaw::PID;

    for (int i = 1; i < argc; ++i) {
        const std::string argument = argv[i];
        if (argument == "--help" || argument == "-h") {
            options.showHelp = true;
        } else if (argument == "--list") {
            options.listPlants = true;
        } else if (argument == "--demo") {
            options.demo = true;
            if (i + 1 < argc && std::string(argv[i + 1]).rfind("--", 0) != 0) {
                options.demoDirectory = argv[++i];
            }
        } else if (argument == "--interactive" || argument == "-i") {
            options.interactive = true;
        } else if (argument == "--no-table") {
            options.printTable = false;
        } else if (argument == "--quiet") {
            options.quiet = true;
            options.printTable = false;
        } else if (argument == "--plant") {
            const PlantKind plant =
                parsePlantValue(requireValue(argc, argv, i, argument));
            applyPlantDefaults(options, plant, kpSet, kiSet, kdSet, dtSet, setpointSet);
        } else if (argument == "--mode") {
            options.simulation.mode =
                parseModeValue(requireValue(argc, argv, i, argument));
        } else if (argument == "--setpoint") {
            options.simulation.setpoint =
                parseDoubleValue(requireValue(argc, argv, i, argument), argument);
            setpointSet = true;
        } else if (argument == "--steps") {
            options.simulation.steps =
                parseIntValue(requireValue(argc, argv, i, argument), argument);
        } else if (argument == "--eps" || argument == "--epsilon") {
            options.simulation.epsilon =
                parseDoubleValue(requireValue(argc, argv, i, argument), argument);
        } else if (argument == "--hold") {
            options.simulation.settleHold =
                parseIntValue(requireValue(argc, argv, i, argument), argument);
        } else if (argument == "--max-steps") {
            options.simulation.maxSteps =
                parseIntValue(requireValue(argc, argv, i, argument), argument);
        } else if (argument == "--kp") {
            options.simulation.controller.gains.kp =
                parseDoubleValue(requireValue(argc, argv, i, argument), argument);
            kpSet = true;
        } else if (argument == "--ki") {
            options.simulation.controller.gains.ki =
                parseDoubleValue(requireValue(argc, argv, i, argument), argument);
            kiSet = true;
        } else if (argument == "--kd") {
            options.simulation.controller.gains.kd =
                parseDoubleValue(requireValue(argc, argv, i, argument), argument);
            kdSet = true;
        } else if (argument == "--dt") {
            options.simulation.controller.sampleTime =
                parseDoubleValue(requireValue(argc, argv, i, argument), argument);
            dtSet = true;
        } else if (argument == "--u-min") {
            options.simulation.controller.limits.min =
                parseDoubleValue(requireValue(argc, argv, i, argument), argument);
        } else if (argument == "--u-max") {
            options.simulation.controller.limits.max =
                parseDoubleValue(requireValue(argc, argv, i, argument), argument);
        } else if (argument == "--controller") {
            law = parseLawValue(requireValue(argc, argv, i, argument));
            lawSet = true;
        } else if (argument == "--csv") {
            options.csvPath = requireValue(argc, argv, i, argument);
        } else if (argument.rfind("-", 0) == 0) {
            throw CliError("unknown option '" + argument + "'");
        } else {
            throw CliError("unexpected argument '" + argument + "'");
        }
    }

    if (lawSet) {
        if (law == ControllerLaw::P) {
            options.simulation.controller.gains.ki = 0.0;
            options.simulation.controller.gains.kd = 0.0;
        } else if (law == ControllerLaw::PI) {
            options.simulation.controller.gains.kd = 0.0;
        }
    }

    validateOptions(options);
    return options;
}

void printHelp(std::ostream& out) {
    out << "Лабораторная работа №3: ПИД-управление объектами ЛР №1\n\n"
        << "Использование:\n"
        << "  as06805_task_03                 ручной ввод параметров\n"
        << "  as06805_task_03 [опции]         запуск с заданными параметрами\n\n"
        << "Основные опции:\n"
        << "  --plant <linear|friction|ode>  объект управления (по умолчанию linear)\n"
        << "  --mode <A|B>                   режим: A — n шагов, B — до |e| <= eps\n"
        << "  --setpoint <w>                 задание (по умолчанию зависит от объекта)\n"
        << "  --steps <n>                    число шагов режима A (по умолчанию 150)\n"
        << "  --eps <epsilon>                порог режима B (по умолчанию 0.01)\n"
        << "  --hold <k>                     подтверждение установления, шагов (5)\n"
        << "  --max-steps <n>                предохранительный лимит режима B (3000)\n"
        << "  --kp <Kp> --ki <Ki> --kd <Kd>  коэффициенты регулятора\n"
        << "  --controller <P|PI|PID>        обнулить лишние каналы регулятора\n"
        << "  --dt <T0>                      шаг квантования (0.1 для ode, иначе 1.0)\n"
        << "  --u-min <u> --u-max <u>        ограничения исполнительного устройства\n"
        << "  --csv <file>                   сохранить журнал одного прогона в CSV\n"
        << "  --demo [dir]                   все сценарии для отчёта (по умолчанию results)\n"
        << "  --interactive                  ручной мастер (то же, что запуск без опций)\n"
        << "  --list                         список объектов и параметров\n"
        << "  --no-table                     не печатать таблицу шагов\n"
        << "  --quiet                        только ошибки\n"
        << "  --help                         эта справка\n\n"
        << "Примеры:\n"
        << "  as06805_task_03\n"
        << "  as06805_task_03 --plant linear --mode A --setpoint 2 --steps 120\n"
        << "  as06805_task_03 --plant ode --mode B --eps 0.01 --csv ode_run.csv\n"
        << "  as06805_task_03 --plant friction --controller PI --kp 2 --ki 0.6\n"
        << "  as06805_task_03 --demo results\n";
}

void printPlantList(std::ostream& out) {
    out << "Доступные объекты управления (вариант 3):\n";
    out << "  linear   — Model 1.3, y[k+1] = 0.5*y[k] + 0.1*y[k-1] + u[k]\n";
    out << "  friction — Model 2.5, y[k+1] = 0.8*y[k] + 0.5*sign(u)*(1-exp(-|u|))\n";
    out << "  ode      — Model 3.7, dy/dt = -exp(0.1)*y + u, dt = 0.1\n\n";
    out << "Рекомендуемые настройки:\n";
    out << "  объект     Kp     Ki     Kd     w     T0\n";
    out << "  ---------  -----  -----  -----  ----  ----\n";
    for (PlantKind kind : {PlantKind::LinearSecondOrder,
                           PlantKind::Friction,
                           PlantKind::FirstOrderOde}) {
        const PlantDefaults& defaults = defaultsFor(kind);
        out << "  " << std::left << std::setw(9) << toString(kind) << std::right
            << std::fixed << std::setprecision(3)
            << std::setw(7) << defaults.gains.kp
            << std::setw(7) << defaults.gains.ki
            << std::setw(7) << defaults.gains.kd
            << std::setw(6) << defaults.setpoint
            << std::setw(6) << defaults.sampleTime << "\n";
    }
}

SimulationConfig promptSimulation(std::istream& in, std::ostream& out) {
    auto readLine = [&in, &out](const std::string& prompt) -> std::string {
        out << prompt << std::flush;
        std::string line;
        if (!std::getline(in, line)) {
            throw CliError("ввод завершён");
        }
        return trim(line);
    };

    auto askPlant = [&]() -> PlantKind {
        while (true) {
            const std::string value = readLine("Объект [1=linear, 2=friction, 3=ode] (1): ");
            if (value.empty()) {
                return PlantKind::LinearSecondOrder;
            }
            try {
                return parsePlantValue(value);
            } catch (const CliError& error) {
                out << "  " << error.what() << "\n";
            }
        }
    };

    auto askMode = [&]() -> SimulationMode {
        while (true) {
            const std::string value = readLine("Режим [A/B] (A): ");
            if (value.empty()) {
                return SimulationMode::FixedSteps;
            }
            try {
                return parseModeValue(value);
            } catch (const CliError& error) {
                out << "  " << error.what() << "\n";
            }
        }
    };

    auto askLaw = [&]() -> ControllerLaw {
        while (true) {
            const std::string value = readLine("Регулятор [P/PI/PID] (PID): ");
            if (value.empty()) {
                return ControllerLaw::PID;
            }
            try {
                return parseLawValue(value);
            } catch (const CliError& error) {
                out << "  " << error.what() << "\n";
            }
        }
    };

    auto askDouble = [&](const std::string& prompt, double defaultValue) -> double {
        while (true) {
            const std::string value = readLine(prompt + " (" +
                                               std::to_string(defaultValue) + "): ");
            if (value.empty()) {
                return defaultValue;
            }
            try {
                return parseDoubleValue(value, "значение");
            } catch (const CliError& error) {
                out << "  " << error.what() << "\n";
            }
        }
    };

    auto askInt = [&](const std::string& prompt, int defaultValue, int minimum) -> int {
        while (true) {
            const std::string value = readLine(prompt + " (" +
                                               std::to_string(defaultValue) + "): ");
            if (value.empty()) {
                return defaultValue;
            }
            try {
                const int parsed = parseIntValue(value, "значение");
                if (parsed < minimum) {
                    out << "  значение должно быть не меньше " << minimum << "\n";
                    continue;
                }
                return parsed;
            } catch (const CliError& error) {
                out << "  " << error.what() << "\n";
            }
        }
    };

    out << "Ручной ввод параметров (Enter — оставить значение в скобках)\n\n";

    const PlantKind plant = askPlant();
    const PlantDefaults& defaults = defaultsFor(plant);

    SimulationConfig config;
    config.plant = plant;
    config.mode = askMode();
    config.setpoint = askDouble("Задание w", defaults.setpoint);
    if (config.mode == SimulationMode::FixedSteps) {
        config.steps = askInt("Число шагов n", 150, 1);
    } else {
        config.epsilon = askDouble("Порог epsilon", 0.01);
        config.settleHold = askInt("Подтверждение установления, шагов", 5, 1);
        config.maxSteps = askInt("Максимум шагов", 3000, 1);
    }
    const ControllerLaw law = askLaw();
    config.controller.gains.kp = askDouble("Kp", defaults.gains.kp);
    config.controller.gains.ki = askDouble("Ki", defaults.gains.ki);
    config.controller.gains.kd = askDouble("Kd", defaults.gains.kd);
    if (law == ControllerLaw::P) {
        config.controller.gains.ki = 0.0;
        config.controller.gains.kd = 0.0;
    } else if (law == ControllerLaw::PI) {
        config.controller.gains.kd = 0.0;
    }
    config.controller.sampleTime = askDouble("Шаг квантования T0", defaults.sampleTime);
    config.controller.limits.min = askDouble("u_min", 0.0);
    config.controller.limits.max = askDouble("u_max", 10.0);
    return config;
}

}  // namespace tmau::control
