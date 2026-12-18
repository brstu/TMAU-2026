#include "CliOptions.h"

#include <cstdlib>
#include <sstream>

namespace {

bool toDouble(const std::string& text, double& out) {
    char* end = nullptr;
    out = std::strtod(text.c_str(), &end);
    return end != text.c_str() && *end == '\0';
}

bool toInt(const std::string& text, int& out) {
    char* end = nullptr;
    const long v = std::strtol(text.c_str(), &end, 10);
    if (end == text.c_str() || *end != '\0') return false;
    out = static_cast<int>(v);
    return true;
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
      << "  --csv FILE        save the table to CSV\n"
      << "  --quiet           do not print the table to the console\n"
      << "  --no-plot         do not open the plot window (shown by default after the run)\n"
      << "  --help            this text\n";
    return s.str();
}

bool parseArguments(const std::vector<std::string>& args, CliOptions& opts, std::string& error) {
    bool kpSet = false, kiSet = false, kdSet = false, uminSet = false, umaxSet = false;
    double kp = 0, ki = 0, kd = 0, umin = 0, umax = 0;

    for (std::size_t i = 0; i < args.size(); ++i) {
        const std::string& key = args[i];

        if (key == "--help") { opts.help = true; continue; }
        if (key == "--quiet") { opts.quiet = true; continue; }
        if (key == "--plot") { opts.plot = true; continue; }
        if (key == "--no-plot") { opts.plot = false; continue; }

        if (i + 1 >= args.size()) { error = "Missing value for " + key; return false; }
        const std::string& val = args[++i];
        int iv = 0;
        double dv = 0.0;

        if (key == "--plant") {
            if (!toInt(val, iv) || iv < 1 || iv > 3) { error = "--plant must be 1, 2 or 3"; return false; }
            opts.plant = static_cast<PlantType>(iv);
        } else if (key == "--mode") {
            if (val == "A" || val == "a") opts.sim.mode = SimMode::FixedSteps;
            else if (val == "B" || val == "b") opts.sim.mode = SimMode::UntilSettled;
            else { error = "--mode must be A or B"; return false; }
        } else if (key == "--setpoint") {
            if (!toDouble(val, dv)) { error = "--setpoint must be a number"; return false; }
            opts.sim.setpoint = dv;
        } else if (key == "--steps") {
            if (!toInt(val, iv) || iv < 1) { error = "--steps must be an integer >= 1"; return false; }
            opts.sim.steps = iv;
        } else if (key == "--eps") {
            if (!toDouble(val, dv) || dv < 0.0) { error = "--eps must be a number >= 0"; return false; }
            opts.sim.epsilon = dv;
        } else if (key == "--hold") {
            if (!toInt(val, iv) || iv < 1) { error = "--hold must be an integer >= 1"; return false; }
            opts.sim.holdSteps = iv;
        } else if (key == "--max-steps") {
            if (!toInt(val, iv) || iv < 1) { error = "--max-steps must be an integer >= 1"; return false; }
            opts.sim.maxSteps = iv;
        } else if (key == "--kp") {
            if (!toDouble(val, kp)) { error = "--kp must be a number"; return false; }
            kpSet = true;
        } else if (key == "--ki") {
            if (!toDouble(val, ki)) { error = "--ki must be a number"; return false; }
            kiSet = true;
        } else if (key == "--kd") {
            if (!toDouble(val, kd)) { error = "--kd must be a number"; return false; }
            kdSet = true;
        } else if (key == "--umin") {
            if (!toDouble(val, umin)) { error = "--umin must be a number"; return false; }
            uminSet = true;
        } else if (key == "--umax") {
            if (!toDouble(val, umax)) { error = "--umax must be a number"; return false; }
            umaxSet = true;
        } else if (key == "--csv") {
            opts.csvPath = val;
        } else {
            error = "Unknown option " + key;
            return false;
        }
    }

    // Значения по умолчанию берём у выбранного объекта, затем накладываем заданные вручную
    opts.pid = defaultPid(opts.plant);
    if (kpSet) opts.pid.kp = kp;
    if (kiSet) opts.pid.ki = ki;
    if (kdSet) opts.pid.kd = kd;
    if (uminSet) opts.pid.uMin = umin;
    if (umaxSet) opts.pid.uMax = umax;
    opts.pidGiven = kpSet || kiSet || kdSet;

    if (opts.pid.uMin > opts.pid.uMax) { error = "--umin must not exceed --umax"; return false; }
    return true;
}
