#include <iostream>
#include <fstream>
#include <memory>
#include <vector>
#include <string>
#include <limits>
#include <iomanip>
#include <sstream>
#include <cstdlib>
#include <filesystem>
#ifndef _WIN32
#include <sys/wait.h>
#endif
#include "models.hpp"

namespace fs = std::filesystem;

#ifdef _WIN32
constexpr int COMMAND_NOT_FOUND = 9009;
#else
constexpr int COMMAND_NOT_FOUND = 127;
#endif

int run_command(const std::string& command) {
    int status = std::system(command.c_str());
#ifdef _WIN32
    return status;
#else
    return WIFEXITED(status) ? WEXITSTATUS(status) : -1;
#endif
}

fs::path find_plot_dir(const char* argv0) {
    std::error_code error;
    fs::path exe_dir = fs::absolute(argv0, error).parent_path();
    for (const fs::path& start : {exe_dir, fs::current_path(error)}) {
        fs::path dir = start;
        while (dir != dir.root_path()) {
            if (fs::exists(dir / "doc" / "plot.py", error)) {
                return dir / "doc";
            }
            dir = dir.parent_path();
        }
    }
    return {};
}

void build_plots(const char* argv0, int choice) {
    std::cout << "Построение графиков..." << std::endl;

    std::string script = std::string(" plot.py ") + std::to_string(choice);
    std::error_code error;
    fs::path work_dir = fs::current_path(error);
    fs::path plot_dir = find_plot_dir(argv0);
    bool built = false;

    if (!plot_dir.empty()) {
        fs::current_path(plot_dir, error);
        for (const std::string& python : {"python3", "python", "py"}) {
            if (int code = run_command(python + script); code != COMMAND_NOT_FOUND) {
                built = (code == 0);
                break;
            }
        }
    }
    fs::current_path(work_dir, error);

    if (!built) {
        std::cout << "Не найден doc/plot.py или Python с библиотекой matplotlib, графики не построены."
                  << std::endl;
    }
}

constexpr int TAU_WIDTH = 4;
constexpr int VALUE_WIDTH = 9;
constexpr int ROW_WIDTH = TAU_WIDTH + 3 * (2 * VALUE_WIDTH + 4);

std::string format_value(double value) {
    std::ostringstream out;
    out << std::fixed << std::setprecision(4) << value;
    return out.str();
}

void print_row(const std::vector<std::string>& cells) {
    std::cout << std::setw(TAU_WIDTH) << cells[0];
    for (std::size_t i = 1; i < cells.size(); i += 2) {
        std::cout << " | " << std::setw(VALUE_WIDTH) << cells[i]
                  << " " << std::setw(VALUE_WIDTH) << cells[i + 1];
    }
    std::cout << std::endl;
}

template <typename T>
T read_number(const std::string& prompt) {
    while (true) {
        std::cout << prompt;
        if (T value{}; std::cin >> value) {
            return value;
        }
        if (std::cin.eof()) {
            std::cout << std::endl << "Ввод прерван." << std::endl;
            std::exit(EXIT_FAILURE);
        }
        std::cout << "Некорректный ввод, введите число." << std::endl;
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }
}

int read_int(const std::string& prompt, int min_value, int max_value) {
    while (true) {
        if (int value = read_number<int>(prompt); value >= min_value && value <= max_value) {
            return value;
        }
    }
}

void run_and_export(Model& model, const std::string& model_name, int steps, const std::string& filename) {
    std::ofstream csv(filename);
    csv << "tau,u_step,y_step,u_impulse,y_impulse,u_harmonic,y_harmonic\n";

    auto res_step = model.simulate(steps, InputType::Step);
    auto res_imp  = model.simulate(steps, InputType::Impulse);
    auto res_harm = model.simulate(steps, InputType::Harmonic);

    std::cout << "Результаты симуляции: " << model_name << std::endl;
    std::cout << "==========================================" << std::endl;
    print_row({"tau", "u(Step)", "y(Step)", "u(Imp)", "y(Imp)", "u(Harm)", "y(Harm)"});
    std::cout << std::string(ROW_WIDTH, '-') << std::endl;

    for (int i = 0; i < steps; ++i) {
        if (i < 10 || i == steps - 1) {
            print_row({std::to_string(i),
                       format_value(res_step[i].u), format_value(res_step[i].y),
                       format_value(res_imp[i].u), format_value(res_imp[i].y),
                       format_value(res_harm[i].u), format_value(res_harm[i].y)});
        } else if (i == 10) {
            print_row({"...", "...", "...", "...", "...", "...", "..."});
        }

        csv << i << ","
            << res_step[i].u << "," << res_step[i].y << ","
            << res_imp[i].u  << "," << res_imp[i].y  << ","
            << res_harm[i].u << "," << res_harm[i].y << "\n";
    }

    std::cout << "Данные сохранены в файл: " << filename << std::endl;
}

int main(int, char* argv[]) {
    std::cout << "Выберите задание:\n"
              << "  1 - Задание 1. Линейная модель\n"
              << "  2 - Задание 2. Нелинейная модель с насыщением\n"
              << "  3 - Задание 3. Дифференциальное уравнение\n"
              << "  0 - Все задания подряд\n";

    int choice = read_int("Номер задания: ", 0, 3);
    int steps = read_int("Количество шагов симуляции N: ", 1, std::numeric_limits<int>::max());

    if (choice == 0 || choice == 1) {
        std::cout << "Параметры Model 1.8" << std::endl;
        double a1 = read_number<double>("a1: ");
        double a2 = read_number<double>("a2: ");
        double b1 = read_number<double>("b1: ");
        double b2 = read_number<double>("b2: ");
        Model1_8 m1(a1, a2, b1, b2);
        run_and_export(m1, "Model 1.8 (Autoregressive Linear)", steps, "model1_8_results.csv");
    }
    if (choice == 0 || choice == 2) {
        std::cout << "Параметры Model 2.2" << std::endl;
        double a = read_number<double>("a: ");
        double b = read_number<double>("b: ");
        double u_min = read_number<double>("u_min: ");
        double u_max = read_number<double>("u_max: ");
        Model2_2 m2(a, b, u_min, u_max);
        run_and_export(m2, "Model 2.2 (Actuator Saturation)", steps, "model2_2_results.csv");
    }
    if (choice == 0 || choice == 3) {
        std::cout << "Параметры Model 3.6" << std::endl;
        double a = read_number<double>("a: ");
        double b = read_number<double>("b: ");
        double dt = read_number<double>("dt: ");
        Model3_6 m3(a, b, dt);
        run_and_export(m3, "Model 3.6 (Cubic Growth)", steps, "model3_6_results.csv");
    }

    build_plots(argv[0], choice);

    return 0;
}
