#include "CliOptions.h"

#include <cerrno>
#include <cmath>
#include <cstdlib>
#include <limits>
#include <map>
#include <functional>
#include <string_view>
#include <optional>
#include <regex>
#include <sstream>

namespace {

bool toDouble(const std::string& text, double& out) {
    char* end = nullptr;
    errno = 0;
    const double value = std::strtod(text.c_str(), &end);
    if (end == text.c_str() || *end != '\0' || errno == ERANGE || !std::isfinite(value)) {
        return false;
    }
    out = value;
    return true;
}

bool toInt(const std::string& text, int& out) {
    char* end = nullptr;
    errno = 0;
    const long value = std::strtol(text.c_str(), &end, 10);
    if (end == text.c_str() || *end != '\0' || errno == ERANGE ||
        value < std::numeric_limits<int>::min() || value > std::numeric_limits<int>::max()) {
        return false;
    }
    out = static_cast<int>(value);
    return true;
}

bool readPlant(const std::string& value, CliOptions& options) {
    int index = 0;
    if (!toInt(value, index) || index < 1 || index > 3) {
        return false;
    }
    options.plant = static_cast<PlantType>(index);
    return true;
}

bool readMode(std::string_view value, SimConfig& config) {
    if (value == "A" || value == "a") {
        config.mode = SimMode::FixedSteps;
        return true;
    }
    if (value == "B" || value == "b") {
        config.mode = SimMode::UntilSettled;
        return true;
    }
    return false;
}

bool setFlag(std::string_view key, CliOptions& options) {
    static const std::map<std::string, bool CliOptions::*, std::less<>> flags{
        {"--help", &CliOptions::help},
        {"--quiet", &CliOptions::quiet},
        {"--plot", &CliOptions::plot},
        {"--no-plot", &CliOptions::plot}
    };
    const auto flag = flags.find(key);
    if (flag == flags.end()) {
        return false;
    }
    options.*(flag->second) = key != "--no-plot";
    return true;
}

// Keep the option name in diagnostics only if it cannot contain control characters.
std::string diagnosticKey(const std::string& key) {
    static const std::regex safeName(R"(--[a-zA-Z0-9-]+)");
    return std::regex_match(key, safeName) ? key : "argument";
}

using PidField = double PidParams::*;
const std::map<std::string, PidField, std::less<>> pidFields{
    {"--kp", &PidParams::kp}, {"--ki", &PidParams::ki},
    {"--kd", &PidParams::kd}, {"--umin", &PidParams::uMin},
    {"--umax", &PidParams::uMax}
};

using Overrides = std::map<std::string, double, std::less<>>;

bool readSimulationValue(const std::string& key, const std::string& value,
                         SimConfig& config, std::string& error) {
    static const std::map<std::string, int SimConfig::*, std::less<>> integerFields{
        {"--steps", &SimConfig::steps},
        {"--hold", &SimConfig::holdSteps},
        {"--max-steps", &SimConfig::maxSteps}
    };
    if (const auto field = integerFields.find(key); field != integerFields.end()) {
        int number = 0;
        if (!toInt(value, number) || number < 1) {
            error = diagnosticKey(key) + " must be an integer >= 1";
            return false;
        }
        config.*(field->second) = number;
        return true;
    }
    if (key == "--setpoint") {
        if (toDouble(value, config.setpoint)) {
            return true;
        }
        error = "--setpoint must be a number";
        return false;
    }
    if (key == "--eps") {
        if (double epsilon = 0.0; toDouble(value, epsilon) && epsilon >= 0.0) {
            config.epsilon = epsilon;
            return true;
        }
        error = "--eps must be a number >= 0";
        return false;
    }
    error = "Unknown option " + diagnosticKey(key);
    return false;
}

bool readOption(const std::string& key, const std::string& value,
                CliOptions& options, Overrides& overrides, std::string& error) {
    if (key == "--plant") {
        if (readPlant(value, options)) {
            return true;
        }
        error = "--plant must be 1, 2 or 3";
        return false;
    }
    if (key == "--mode") {
        if (readMode(value, options.sim)) {
            return true;
        }
        error = "--mode must be A or B";
        return false;
    }
    if (key == "--csv") {
        options.csvPath = value;
        return true;
    }
    if (pidFields.count(key) != 0) {
        double number = 0.0;
        if (!toDouble(value, number)) {
            error = diagnosticKey(key) + " must be a number";
            return false;
        }
        overrides[key] = number;
        return true;
    }
    return readSimulationValue(key, value, options.sim, error);
}

void applyPidOverrides(CliOptions& options, const Overrides& overrides) {
    options.pid = defaultPid(options.plant);
    for (const auto& [key, value] : overrides) {
        options.pid.*(pidFields.at(key)) = value;
    }
    options.pidGiven = overrides.count("--kp") || overrides.count("--ki") ||
                       overrides.count("--kd");
}

} // namespace

std::string usageText() {
    std::ostringstream s;
    s << "Usage: PidControl [options]   (no options -> interactive mode)\n"
      << "  --plant 1|2|3     1 = Linear 1.9, 2 = Nonlinear 2.3, 3 = Differential eq. 3.7\n"
      << "  --mode A|B        A = fixed number of steps, B = until |e| <= eps\n"
      << "  --setpoint W      target value (temperature)\n"
      << "  --steps N         mode A: number of steps\n"
      << "  --eps E           mode B: allowed error\n"
      << "  --hold H          mode B: consecutive steps with |e| <= eps (default 5; 1 = first entry)\n"
      << "  --max-steps M     mode B: safety limit (default 10000)\n"
      << "  --kp --ki --kd    PID coefficients (default: tuned for the plant)\n"
      << "  --umin --umax     actuator limits (default 0 and 100)\n"
      << "  --csv FILE        save CSV to a relative path inside the working directory\n"
      << "  --quiet           do not print the table to the console\n"
      << "  --no-plot         do not open the plot window (shown by default after the run)\n"
      << "  --help            this text\n";
    return s.str();
}

bool parseArguments(const std::vector<std::string>& args, CliOptions& opts, std::string& error) {
    Overrides overrides;
    std::optional<std::string> pending;
    error.clear();

    for (const auto& token : args) {
        if (pending.has_value()) {
            if (!readOption(*pending, token, opts, overrides, error)) {
                return false;
            }
            pending.reset();
        } else if (!setFlag(token, opts)) {
            pending = token;
        }
    }
    if (pending.has_value()) {
        error = "Missing value for " + diagnosticKey(*pending);
        return false;
    }

    applyPidOverrides(opts, overrides);
    if (opts.pid.uMin > opts.pid.uMax) {
        error = "--umin must not exceed --umax";
        return false;
    }
    return true;
}
