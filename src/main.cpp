#include "models.h"

#include <iostream>
#include <limits>
#include <string>
#include <vector>

using namespace std;

bool loadConfig();
bool isAppLocked();
void adminMenu();
bool initializeWorker();
vector<string> runPendingJobs();
bool allowRequest(const string& username, string& errorMessage);

bool loadUsers();
bool signUp(const string& username, const string& password,
            string& errorMessage);
bool login(const string& username, const string& password,
           string& sessionId);
bool login(const string& username, const string& password);
const string& getCurrentUser();
void logout();

bool loadCatalogue();
const vector<Product>& getAllProducts();
bool getProductById(const string& productId, Product& product);
vector<Product> searchProductsByName(const string& query);
vector<Product> browseProductsByCategory(const string& category);
vector<Offer> filterOffersByPrice(int minimum, int maximum);
vector<Offer> compareOffers(const string& productId);
vector<Offer> cheapestOffers(const string& productId, size_t count);
vector<PriceEvent> getPriceHistory(const string& productId);

vector<string> checkCompatibility(const Build& build);
bool generateBuild(int budget,
                   const string& useCase,
                   const vector<string>& ownedPartIds,
                   Build& resultBuild);
vector<Product> findNearestAlternatives(const string& productId,
                                        size_t maximumResults);

bool loadSavedBuilds();
vector<Build> getOwnedBuilds();
bool getBuildById(const string& buildId, Build& build);
bool saveBuild(const Build& build, string& errorMessage);
bool editBuild(const string& buildId,
               const Build& updatedBuild,
               string& errorMessage);
bool undoLastBuildEdit(string& errorMessage);
bool shareBuild(const string& buildId,
                const string& recipient,
                string& errorMessage);
vector<Share> getSharedBuildsForCurrentUser();
bool copySharedBuild(const string& buildId,
                     string& newBuildId,
                     string& errorMessage);

static void clearInputLine() {
    cin.clear();
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
}

static bool allowCurrentUserRequest() {
    string errorMessage;
    if (!allowRequest(getCurrentUser(), errorMessage)) {
        cout << (errorMessage.empty() ? "Rate limit reached" : errorMessage)
             << "\n";
        return false;
    }
    return true;
}

static void printProduct(const Product& product) {
    cout << "  " << product.id << " | " << product.category
         << " | " << product.brand << " | " << product.name
         << " | PKR " << product.basePrice
         << " | Tier " << product.tier
         << " | Socket " << product.socket
         << " | RAM " << product.ramGen
         << " | Form " << product.formFactor
         << " | Wattage " << product.wattage
         << " | Length " << product.lengthMM << "mm\n";
}

static void printBuild(const Build& build) {
    cout << "  Build ID: " << build.buildID << "\n";
    cout << "  Name: " << build.buildName << "\n";
    cout << "  CPU: " << build.cpuID << "\n";
    cout << "  Motherboard: " << build.moboID << "\n";
    cout << "  RAM: " << build.ramID << "\n";
    cout << "  GPU: " << build.gpuID << "\n";
    cout << "  PSU: " << build.psuID << "\n";
    cout << "  Case: " << build.caseID << "\n";
}

static void authMenu() {
    cout << "\n1. Sign Up\n2. Log In\n3. Log Out\n0. Back\n";
    cout << "Choose: ";

    int choice = -1;
    cin >> choice;
    clearInputLine();

    if (choice == 1) {
        if (isAppLocked()) {
            cout << "App is currently locked by admin\n";
            return;
        }
        string username;
        string password;
        cout << "Username: ";
        getline(cin, username);
        cout << "Password: ";
        getline(cin, password);

        string message;
        if (signUp(username, password, message)) {
            cout << "Sign-up successful.";
            if (!message.empty()) {
                cout << " " << message;
            }
            cout << "\n";
        } else {
            cout << message << "\n";
        }
    } else if (choice == 2) {
        string username;
        string password;
        string sessionId;
        cout << "Username: ";
        getline(cin, username);
        cout << "Password: ";
        getline(cin, password);

        if (login(username, password, sessionId)) {
            cout << "Logged in as " << getCurrentUser() << "\n";
        } else {
            cout << "Invalid username or password\n";
        }
    } else if (choice == 3) {
        logout();
        cout << "Logged out\n";
    }
}

static void catalogueMenu() {
    cout << "\n1. Browse by category\n2. Search by name\n";
    cout << "3. Filter offers by price range\n";
    cout << "4. Compare offers for a product\n";
    cout << "5. Cheapest offers for a product\n";
    cout << "6. View price history\n";
    cout << "0. Back\nChoose: ";

    int choice = -1;
    cin >> choice;
    clearInputLine();

    if (choice == 1) {
        string category;
        cout << "Category (CPU, Motherboard, RAM, GPU, PSU, Case): ";
        getline(cin, category);
        vector<Product> products = browseProductsByCategory(category);
        if (products.empty()) {
            cout << "No products found\n";
        } else {
            for (const Product& product : products) {
                printProduct(product);
            }
        }
    } else if (choice == 2) {
        string query;
        cout << "Name or model: ";
        getline(cin, query);
        vector<Product> products = searchProductsByName(query);
        if (products.empty()) {
            cout << "No products found\n";
        } else {
            for (const Product& product : products) {
                printProduct(product);
            }
        }
    } else if (choice == 3) {
        int minimum = 0;
        int maximum = 0;
        cout << "Minimum PKR: ";
        cin >> minimum;
        cout << "Maximum PKR: ";
        cin >> maximum;
        clearInputLine();
        vector<Offer> offers = filterOffersByPrice(minimum, maximum);
        if (offers.empty()) {
            cout << "No offers found\n";
        } else {
            for (const Offer& offer : offers) {
                cout << "  " << offer.productID << " | "
                     << offer.retailer << " | PKR " << offer.pricePKR
                     << " | Stock " << (offer.inStock ? "Yes" : "No")
                     << "\n";
            }
        }
    } else if (choice == 4 || choice == 5) {
        string productId;
        cout << "Product ID: ";
        getline(cin, productId);
        if (choice == 4) {
            vector<Offer> offers = compareOffers(productId);
            if (offers.empty()) {
                cout << "No offers found\n";
            } else {
                for (const Offer& offer : offers) {
                    cout << "  " << offer.retailer << " | PKR "
                         << offer.pricePKR << "\n";
                }
            }
        } else {
            vector<Offer> offers = cheapestOffers(productId, 5);
            if (offers.empty()) {
                cout << "No in-stock offers found\n";
            } else {
                for (const Offer& offer : offers) {
                    cout << "  " << offer.retailer << " | PKR "
                         << offer.pricePKR << "\n";
                }
            }
        }
    } else if (choice == 6) {
        string productId;
        cout << "Product ID: ";
        getline(cin, productId);
        vector<PriceEvent> history = getPriceHistory(productId);
        if (history.empty()) {
            cout << "No price history found\n";
        } else {
            for (const PriceEvent& event : history) {
                cout << "  " << event.date << " | PKR "
                     << event.pricePKR << "\n";
            }
        }
    }
}

static void generateBuildMenu() {
    int budget = 0;
    string useCase;
    cout << "Budget PKR: ";
    cin >> budget;
    clearInputLine();
    cout << "Use case (gaming/workstation/budget): ";
    getline(cin, useCase);

    vector<string> ownedPartIds;
    cout << "Enter owned part IDs separated by spaces (or press Enter): ";
    string line;
    getline(cin, line);
    size_t position = 0;
    while (position < line.size()) {
        while (position < line.size() && line[position] == ' ') {
            ++position;
        }
        size_t end = position;
        while (end < line.size() && line[end] != ' ') {
            ++end;
        }
        if (end > position) {
            ownedPartIds.push_back(line.substr(position, end - position));
        }
        position = end;
    }

    Build build;
    if (generateBuild(budget, useCase, ownedPartIds, build)) {
        cout << "Generated build:\n";
        printBuild(build);
    } else {
        cout << "No compatible build found within this budget\n";
    }
}

static void compatibilityMenu() {
    Build build;
    cout << "CPU ID: ";
    getline(cin, build.cpuID);
    cout << "Motherboard ID: ";
    getline(cin, build.moboID);
    cout << "RAM ID: ";
    getline(cin, build.ramID);
    cout << "GPU ID: ";
    getline(cin, build.gpuID);
    cout << "PSU ID: ";
    getline(cin, build.psuID);
    cout << "Case ID: ";
    getline(cin, build.caseID);

    vector<string> errors = checkCompatibility(build);
    if (errors.empty()) {
        cout << "Build is compatible\n";
    } else {
        for (const string& error : errors) {
            cout << "- " << error << "\n";
        }
    }
}

static void alternativesMenu() {
    string productId;
    cout << "Product ID: ";
    getline(cin, productId);
    vector<Product> alternatives = findNearestAlternatives(productId, 3);
    if (alternatives.empty()) {
        cout << "No alternatives found\n";
    } else {
        for (const Product& product : alternatives) {
            printProduct(product);
        }
    }
}

static void savedBuildsMenu() {
    cout << "\n1. View my builds\n2. Save a build\n3. Edit a build\n";
    cout << "4. Undo last edit\n5. Share a build\n";
    cout << "6. View and copy shared builds\n0. Back\nChoose: ";

    int choice = -1;
    cin >> choice;
    clearInputLine();

    if (getCurrentUser().empty() && choice != 0) {
        cout << "Please log in first\n";
        return;
    }
    if (isAppLocked() && choice != 0 && choice != 1) {
        cout << "App is currently locked by admin\n";
        return;
    }

    if (choice == 1) {
        vector<Build> builds = getOwnedBuilds();
        if (builds.empty()) {
            cout << "No saved builds\n";
        } else {
            for (const Build& build : builds) {
                printBuild(build);
                cout << "\n";
            }
        }
    } else if (choice == 2) {
        Build build;
        cout << "Build ID: ";
        getline(cin, build.buildID);
        cout << "Build name: ";
        getline(cin, build.buildName);
        cout << "CPU ID: ";
        getline(cin, build.cpuID);
        cout << "Motherboard ID: ";
        getline(cin, build.moboID);
        cout << "RAM ID: ";
        getline(cin, build.ramID);
        cout << "GPU ID: ";
        getline(cin, build.gpuID);
        cout << "PSU ID: ";
        getline(cin, build.psuID);
        cout << "Case ID: ";
        getline(cin, build.caseID);

        string message;
        if (saveBuild(build, message)) {
            cout << "Build saved\n";
        } else {
            cout << message << "\n";
        }
    } else if (choice == 3) {
        string buildId;
        cout << "Build ID to edit: ";
        getline(cin, buildId);
        Build build;
        if (!getBuildById(buildId, build)) {
            cout << "Build not found\n";
            return;
        }
        cout << "New build name: ";
        getline(cin, build.buildName);
        cout << "New CPU ID: ";
        getline(cin, build.cpuID);
        cout << "New motherboard ID: ";
        getline(cin, build.moboID);
        cout << "New RAM ID: ";
        getline(cin, build.ramID);
        cout << "New GPU ID: ";
        getline(cin, build.gpuID);
        cout << "New PSU ID: ";
        getline(cin, build.psuID);
        cout << "New case ID: ";
        getline(cin, build.caseID);

        string message;
        if (editBuild(buildId, build, message)) {
            cout << "Build edited\n";
        } else {
            cout << message << "\n";
        }
    } else if (choice == 4) {
        string message;
        if (undoLastBuildEdit(message)) {
            cout << "Last edit undone\n";
        } else {
            cout << message << "\n";
        }
    } else if (choice == 5) {
        string buildId;
        string recipient;
        cout << "Build ID: ";
        getline(cin, buildId);
        cout << "Recipient username: ";
        getline(cin, recipient);
        string message;
        if (shareBuild(buildId, recipient, message)) {
            cout << "Build shared\n";
        } else {
            cout << message << "\n";
        }
    } else if (choice == 6) {
        vector<Share> shares = getSharedBuildsForCurrentUser();
        if (shares.empty()) {
            cout << "No shared builds\n";
            return;
        }
        for (const Share& share : shares) {
            cout << "  " << share.buildID << " shared by "
                 << share.sender << "\n";
        }

        string buildId;
        cout << "Enter build ID to copy (or press Enter to cancel): ";
        getline(cin, buildId);
        if (buildId.empty()) {
            return;
        }

        string newBuildId;
        string message;
        if (copySharedBuild(buildId, newBuildId, message)) {
            cout << "Copied as " << newBuildId << "\n";
        } else {
            cout << message << "\n";
        }
    }
}

int main() {
    if (!loadConfig()) {
        cerr << "Could not load or initialize data/config.bin\n";
        return 1;
    }
    if (!initializeWorker()) {
        cerr << "Could not initialize the worker queue from MAX_PENDING_JOBS\n";
        return 1;
    }
    loadUsers();
    loadCatalogue();
    loadSavedBuilds();

    int choice = -1;
    while (choice != 0) {
        cout << "\n=== Welcome to PartScout (Pakistan) - Phase 2 ===\n";
        cout << "1. Sign Up / Log In\n";
        cout << "2. Browse (Tree) & Search Parts (BST) [rate-limited]\n";
        cout << "3. Filter by Price (AVL) / Compare Offers (Merge Sort & Min-Heap) / Price History (Linked List)\n";
        cout << "4. Generate a PC Build for My Budget (DFS) [rate-limited]\n";
        cout << "5. Check Compatibility of a Custom Build\n";
        cout << "6. Find Nearest Alternatives for a Part (BFS)\n";
        cout << "7. My Saved Builds (Edit / Undo Stack / Share)\n";
        cout << "8. Admin Control Panel (config.bin)\n";
        cout << "9. Run Pending Worker Queue Now\n";
        cout << "0. Exit\nChoose: ";

        cin >> choice;
        clearInputLine();

        if (choice == 1) {
            authMenu();
        } else if (choice == 2) {
            if (isAppLocked()) {
                cout << "App is currently locked by admin\n";
            } else if (allowCurrentUserRequest()) {
                catalogueMenu();
            }
        } else if (choice == 3) {
            if (isAppLocked()) {
                cout << "App is currently locked by admin\n";
            } else {
                catalogueMenu();
            }
        } else if (choice == 4) {
            if (isAppLocked()) {
                cout << "App is currently locked by admin\n";
            } else if (allowCurrentUserRequest()) {
                generateBuildMenu();
            }
        } else if (choice == 5) {
            compatibilityMenu();
        } else if (choice == 6) {
            if (isAppLocked()) {
                cout << "App is currently locked by admin\n";
            } else {
                alternativesMenu();
            }
        } else if (choice == 7) {
            savedBuildsMenu();
        } else if (choice == 8) {
            adminMenu();
        } else if (choice == 9) {
            vector<string> results = runPendingJobs();
            if (results.empty()) {
                cout << "No pending jobs\n";
            } else {
                for (const string& result : results) {
                    cout << result << "\n";
                }
            }
        } else if (choice != 0) {
            cout << "Invalid option\n";
        }
    }

    cout << "Goodbye\n";
    return 0;
}
