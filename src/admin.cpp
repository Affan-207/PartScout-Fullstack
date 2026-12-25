#include "bin_utils.h"
#include "models.h"

#include <filesystem>
#include <iostream>
#include <limits>
#include <vector>

using namespace std;

static const string CONFIG_FILE = "data/config.bin";
static AppConfig appConfig;

bool enqueueJob(const Job& job, string& errorMessage);
vector<Job> getPendingJobs();

static bool writeConfig(const AppConfig& config) {
    filesystem::create_directories("data");
    ofstream out(CONFIG_FILE, ios::binary | ios::trunc);
    if (!out) {
        return false;
    }

    writeVal(out, config.SEARCH_LIMIT_X);
    writeVal(out, config.WINDOW_Y_MINUTES);
    writeVal(out, config.MAX_RETAILER_SOURCES);
    writeVal(out, config.MAX_RESULTS_PER_SEARCH);
    writeVal(out, config.MAX_SAVED_BUILDS);
    writeVal(out, config.PRICE_REFRESH_MINUTES);
    writeVal(out, config.RETAILER_FETCHES_PER_MIN);
    writeVal(out, config.MAX_PENDING_JOBS);
    writeVal(out, config.PRICE_HISTORY_DAYS);
    writeVal(out, config.APP_LOCKED);
    return out.good();
}

bool loadConfig() {
    ifstream in(CONFIG_FILE, ios::binary);
    if (!in) {
        if (filesystem::exists(CONFIG_FILE)) {
            return false;
        }
        appConfig = AppConfig{};
        return writeConfig(appConfig);
    }

    AppConfig loadedConfig;
    loadedConfig.SEARCH_LIMIT_X = readVal<int>(in);
    loadedConfig.WINDOW_Y_MINUTES = readVal<int>(in);
    loadedConfig.MAX_RETAILER_SOURCES = readVal<int>(in);
    loadedConfig.MAX_RESULTS_PER_SEARCH = readVal<int>(in);
    loadedConfig.MAX_SAVED_BUILDS = readVal<int>(in);
    loadedConfig.PRICE_REFRESH_MINUTES = readVal<int>(in);
    loadedConfig.RETAILER_FETCHES_PER_MIN = readVal<int>(in);
    loadedConfig.MAX_PENDING_JOBS = readVal<int>(in);
    loadedConfig.PRICE_HISTORY_DAYS = readVal<int>(in);
    loadedConfig.APP_LOCKED = readVal<bool>(in);
    if (!in) {
        return false;
    }

    appConfig = loadedConfig;
    return true;
}

bool saveConfig() {
    return writeConfig(appConfig);
}

bool updateConfig(const AppConfig& updatedConfig) {
    if (!writeConfig(updatedConfig)) {
        return false;
    }
    appConfig = updatedConfig;
    return true;
}

const AppConfig& getAppConfig() {
    return appConfig;
}

bool isAppLocked() {
    return appConfig.APP_LOCKED;
}

static void printConfig() {
    cout << "\nCurrent AppConfig\n";
    cout << "1. SEARCH_LIMIT_X: " << appConfig.SEARCH_LIMIT_X << "\n";
    cout << "2. WINDOW_Y_MINUTES: " << appConfig.WINDOW_Y_MINUTES << "\n";
    cout << "3. MAX_RETAILER_SOURCES: "
         << appConfig.MAX_RETAILER_SOURCES << "\n";
    cout << "4. MAX_RESULTS_PER_SEARCH: "
         << appConfig.MAX_RESULTS_PER_SEARCH << "\n";
    cout << "5. MAX_SAVED_BUILDS: " << appConfig.MAX_SAVED_BUILDS << "\n";
    cout << "6. PRICE_REFRESH_MINUTES: "
         << appConfig.PRICE_REFRESH_MINUTES << "\n";
    cout << "7. RETAILER_FETCHES_PER_MIN: "
         << appConfig.RETAILER_FETCHES_PER_MIN << "\n";
    cout << "8. MAX_PENDING_JOBS: " << appConfig.MAX_PENDING_JOBS << "\n";
    cout << "9. PRICE_HISTORY_DAYS: " << appConfig.PRICE_HISTORY_DAYS << "\n";
    cout << "10. APP_LOCKED: "
         << (appConfig.APP_LOCKED ? "true" : "false") << "\n";
}

static bool setPositiveLimit(AppConfig& config, int field, int value) {
    if (value <= 0) {
        return false;
    }

    switch (field) {
        case 1: config.SEARCH_LIMIT_X = value; return true;
        case 2: config.WINDOW_Y_MINUTES = value; return true;
        case 3: config.MAX_RETAILER_SOURCES = value; return true;
        case 4: config.MAX_RESULTS_PER_SEARCH = value; return true;
        case 5: config.MAX_SAVED_BUILDS = value; return true;
        case 6: config.PRICE_REFRESH_MINUTES = value; return true;
        case 7: config.RETAILER_FETCHES_PER_MIN = value; return true;
        case 8: config.MAX_PENDING_JOBS = value; return true;
        case 9: config.PRICE_HISTORY_DAYS = value; return true;
        default: return false;
    }
}

static void clearInputLine() {
    cin.clear();
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
}

void adminMenu() {
    int choice = -1;
    while (choice != 0) {
        printConfig();
        cout << "\n1. Update a limit\n";
        cout << "2. Toggle APP_LOCKED\n";
        cout << "3. Enqueue REFRESH_PRICES\n";
        cout << "4. Inspect pending jobs\n";
        cout << "0. Back\nChoose: ";
        if (!(cin >> choice)) {
            clearInputLine();
            cout << "Invalid option\n";
            continue;
        }
        clearInputLine();

        if (choice == 1) {
            int field = 0;
            int value = 0;
            cout << "Limit number (1-9): ";
            if (!(cin >> field)) {
                clearInputLine();
                cout << "Invalid limit number\n";
                continue;
            }
            cout << "New positive value: ";
            if (!(cin >> value)) {
                clearInputLine();
                cout << "Invalid value\n";
                continue;
            }
            clearInputLine();

            AppConfig updatedConfig = appConfig;
            if (!setPositiveLimit(updatedConfig, field, value)) {
                cout << "Choose a limit from 1 to 9 and enter a value greater than zero\n";
                continue;
            }
            if (!updateConfig(updatedConfig)) {
                cout << "Could not save config.bin\n";
            } else {
                cout << "Setting saved and applied\n";
            }
        } else if (choice == 2) {
            AppConfig updatedConfig = appConfig;
            updatedConfig.APP_LOCKED = !updatedConfig.APP_LOCKED;
            if (!updateConfig(updatedConfig)) {
                cout << "Could not save config.bin\n";
            } else {
                cout << "APP_LOCKED is now "
                     << (appConfig.APP_LOCKED ? "true" : "false") << "\n";
            }
        } else if (choice == 3) {
            string errorMessage;
            if (enqueueJob({"REFRESH_PRICES", "admin", ""}, errorMessage)) {
                cout << "REFRESH_PRICES queued\n";
            } else {
                cout << errorMessage << "\n";
            }
        } else if (choice == 4) {
            vector<Job> pendingJobs = getPendingJobs();
            if (pendingJobs.empty()) {
                cout << "No pending jobs\n";
            } else {
                for (size_t i = 0; i < pendingJobs.size(); ++i) {
                    cout << (i + 1) << ". " << pendingJobs[i].type
                         << " | " << pendingJobs[i].username << "\n";
                }
            }
        } else if (choice != 0) {
            cout << "Invalid option\n";
        }
    }
}
