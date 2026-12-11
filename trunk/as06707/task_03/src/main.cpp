#include <iostream>
#include <memory>
#include <vector>
#include <string>
#include <cstdlib>
#include <filesystem>
#include "Model1_1.h"
#include "Model2_5.h"
#include "Model3_9.h"
#include "PIDController.h"
#include "SimulationEngine.h"
#include "CSVExporter.h"

using namespace std;
namespace fs = std::filesystem;

void run_demo_suite() {
    cout << "Запуск демо-сценариев для отчетов...\n";
    Model1_1 lin(0.5, 2.0);
    
    PIDController p_only(0.1, 0.0, 0.0, 1.0, -100, 100);
    SimulationEngine e_p(lin, p_only);
    CSVExporter::export_closed_loop("tune_p.csv", e_p.run_mode_a(25.0, 50));
    
    PIDController pi_only(0.1, 0.05, 0.0, 1.0, -100, 100);
    SimulationEngine e_pi(lin, pi_only);
    CSVExporter::export_closed_loop("tune_pi.csv", e_pi.run_mode_a(25.0, 50));
    
    PIDController pid(0.1, 0.05, 0.01, 1.0, -100, 100);
    SimulationEngine eng(lin, pid);
    CSVExporter::export_closed_loop("tune_pid.csv", eng.run_mode_a(25.0, 50));
    
    CSVExporter::export_closed_loop("open_loop.csv", SimulationEngine::run_open_loop(lin, 6.25, 50));
    
    PIDController pid_b(0.1, 0.05, 0.01, 1.0, -100, 100);
    SimulationEngine eng_b(lin, pid_b);
    CSVExporter::export_closed_loop("modeb_eps05.csv", eng_b.run_mode_b(25.0, 0.5));
    eng_b.reset_engine();
    CSVExporter::export_closed_loop("modeb_eps01.csv", eng_b.run_mode_b(25.0, 0.1));
    
    cout << "Все CSV файлы созданы.\nЗапуск Python...\n";
    system("python scripts/plot.py");
}

int main() {
    system("chcp 65001 > nul");
    
    fs::path current = fs::current_path();
    fs::path root = current;
    while (!fs::exists(root / "scripts" / "plot.py") && root.has_parent_path()) {
        root = root.parent_path();
    }
    if (fs::exists(root / "scripts" / "plot.py")) {
        fs::current_path(root);
    }

    cout << "=== ЛР3 (as06707) ===\n";
    cout << "1. Демо-прогон\n";
    cout << "2. Ручной режим\n";
    cout << "Выбор: ";
    
    int choice;
    cin >> choice;
    
    if (choice == 1) { 
        run_demo_suite(); 
        return 0; 
    }
    
    cout << "Модель (1 - лин, 2 - нелин, 3 - дифф): ";
    int m; 
    cin >> m;
    
    unique_ptr<IPlant> plant;
    if (m == 1) {
        plant = make_unique<Model1_1>(0.5, 2.0);
    } else if (m == 2) {
        plant = make_unique<Model2_5>(0.5, 2.0);
    } else {
        plant = make_unique<Model3_9>(2.0);
    }
    
    cout << "Введите Kp Ki Kd w: ";
    // Разделили объявление переменных 
    double kp;
    double ki;
    double kd;
    double w;
    cin >> kp >> ki >> kd >> w;
    
    PIDController pid(kp, ki, kd, 1.0, -100, 100);
    SimulationEngine eng(*plant, pid);
    auto data = eng.run_mode_a(w, 30);
    
    cout << "\nstep | w | e | u | y\n";
    cout << "------------------------\n";
    for (const auto& d : data) {
        cout << d.step << " | " << d.w << " | " << d.e << " | " << d.u << " | " << d.y << "\n";
    }
    
    CSVExporter::export_closed_loop("manual_result.csv", data);
    return 0;
}