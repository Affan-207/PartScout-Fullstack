#include "bin_utils.h"
#include "ds.h"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <sstream>

using namespace std;

static const string USERS_FILE = "data/users.bin";
static const string LEAKED_PASSWORDS_FILE = "data/leaked_passwords.txt";
static const string PASSWORD_SALT = "PartScoutSalt";

static vector<User> allUsers;
static HashTable<string> userTable(101);
static BloomFilter weakPasswordFilter(1024);
static bool weakPasswordFilterSeeded = false;
static string currentUser;

string hashPassword(const string& password) {
    const string saltedPassword = password + PASSWORD_SALT;
    uint64_t hashValue = 14695981039346656037ULL;

    for (char ch : saltedPassword) {
        hashValue ^= static_cast<unsigned char>(ch);
        hashValue *= 1099511628211ULL;
    }

    ostringstream output;
    output << hex << setfill('0') << setw(16) << hashValue;
    return output.str();
}

static string toLower(const string& value) {
    string lowerValue = value;
    for (char& ch : lowerValue) {
        ch = static_cast<char>(tolower(static_cast<unsigned char>(ch)));
    }
    return lowerValue;
}

static void seedWeakPasswords() {
    if (weakPasswordFilterSeeded) {
        return;
    }

    ifstream passwordsFile(LEAKED_PASSWORDS_FILE);
    size_t loadedCount = 0;
    string password;
    while (getline(passwordsFile, password)) {
        password.erase(remove(password.begin(), password.end(), '\r'),
                       password.end());
        password = toLower(password);

        size_t first = password.find_first_not_of(" \t\n");
        if (first == string::npos) {
            continue;
        }
        size_t last = password.find_last_not_of(" \t\n");
        password = password.substr(first, last - first + 1);

        weakPasswordFilter.add(password);
        ++loadedCount;
    }

    if (!passwordsFile.is_open() || loadedCount == 0) {
        cerr << "Warning: " << LEAKED_PASSWORDS_FILE
             << " is missing or empty; using built-in weak-password fallback.\n";
        const string fallbackPasswords[] = {
            "123456",
            "12345678",
            "password",
            "qwerty",
            "admin",
            "letmein",
            "welcome"
        };
        for (const string& weakPassword : fallbackPasswords) {
            weakPasswordFilter.add(weakPassword);
        }
    }
    weakPasswordFilterSeeded = true;
}

bool isWeakPassword(const string& password) {
    seedWeakPasswords();
    return weakPasswordFilter.contains(toLower(password));
}

bool saveUsers() {
    filesystem::create_directories("data");
    ofstream out(USERS_FILE, ios::binary | ios::trunc);
    if (!out) {
        return false;
    }

    writeVal(out, allUsers.size());
    for (const User& user : allUsers) {
        writeString(out, user.username);
        writeString(out, user.passwordHash);
    }

    return out.good();
}

bool loadUsers() {
    seedWeakPasswords();
    allUsers.clear();
    userTable.clear();

    ifstream in(USERS_FILE, ios::binary);
    if (!in) {
        return true;
    }

    size_t count = 0;
    in.read(reinterpret_cast<char*>(&count), sizeof(count));
    if (!in) {
        allUsers.clear();
        userTable.clear();
        return false;
    }

    for (size_t i = 0; i < count; ++i) {
        User user;
        user.username = readString(in);
        user.passwordHash = readString(in);

        if (!in) {
            allUsers.clear();
            userTable.clear();
            return false;
        }

        allUsers.push_back(user);
        userTable.put(user.username, user.passwordHash);
    }

    return in.good();
}

bool signUp(const string& username, const string& password,
            string& errorMessage) {
    if (username.empty() || password.empty()) {
        errorMessage = "Username and password cannot be empty";
        return false;
    }

    if (userTable.contains(username)) {
        errorMessage = "Username already exists";
        return false;
    }

    User user;
    user.username = username;
    user.passwordHash = hashPassword(password);

    allUsers.push_back(user);
    userTable.put(username, user.passwordHash);

    if (!saveUsers()) {
        allUsers.pop_back();
        userTable.remove(username);
        errorMessage = "Could not save account";
        return false;
    }

    if (isWeakPassword(password)) {
        errorMessage = "Warning: Weak password";
    } else {
        errorMessage.clear();
    }
    return true;
}

bool login(const string& username, const string& password,
           string& sessionId) {
    string storedHash;
    if (!userTable.get(username, storedHash) ||
        storedHash != hashPassword(password)) {
        sessionId.clear();
        return false;
    }

    currentUser = username;
    sessionId = hashPassword(username + "|" + storedHash);
    return true;
}

bool login(const string& username, const string& password) {
    string sessionId;
    return login(username, password, sessionId);
}

const string& getCurrentUser() {
    return currentUser;
}

bool setCurrentUserForSession(const string& username) {
    if (!userTable.contains(username)) {
        return false;
    }
    currentUser = username;
    return true;
}

bool usernameExists(const string& username) {
    return userTable.contains(username);
}

void logout() {
    currentUser.clear();
}
