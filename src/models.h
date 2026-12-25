#pragma once

#include <string>

using namespace std;

struct User {
    string username;
    string passwordHash;
};

struct Product {
    string id;
    string category;
    string brand;
    string name;
    string socket;
    string ramGen;
    string formFactor;
    int wattage;
    int lengthMM;
    int tier;
    int basePrice;
};

struct Offer {
    string productID;
    string retailer;
    string url;
    int pricePKR;
    bool inStock;
    string lastChecked;
};

struct PriceEvent {
    string productID;
    int pricePKR;
    string date;
};

struct Build {
    string buildID;
    string ownerUsername;
    string buildName;
    string cpuID, moboID, ramID, gpuID, psuID, caseID;
};

struct Share {
    string buildID;
    string sender;
    string recipient;
};

struct AppConfig {
    int SEARCH_LIMIT_X = 20;
    int WINDOW_Y_MINUTES = 10;
    int MAX_RETAILER_SOURCES = 5;
    int MAX_RESULTS_PER_SEARCH = 40;
    int MAX_SAVED_BUILDS = 20;
    int PRICE_REFRESH_MINUTES = 30;
    int RETAILER_FETCHES_PER_MIN = 10;
    int MAX_PENDING_JOBS = 300;
    int PRICE_HISTORY_DAYS = 180;
    bool APP_LOCKED = false;
};

struct Job {
    string type;
    string username;
    string payload;
};
