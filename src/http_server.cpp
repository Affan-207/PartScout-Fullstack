#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

#include "ds.h"

#include <algorithm>
#include <charconv>
#include <cctype>
#include <chrono>
#include <climits>
#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

using namespace std;

#ifdef _WIN32
using SocketHandle = SOCKET;
constexpr SocketHandle INVALID_SOCKET_HANDLE = INVALID_SOCKET;
constexpr int SOCKET_ERROR_CODE = SOCKET_ERROR;
constexpr int SOCKET_SEND_SHUTDOWN = SD_SEND;

static bool initializeSocketSubsystem() {
    WSADATA winsockData{};
    return WSAStartup(MAKEWORD(2, 2), &winsockData) == 0;
}

static void cleanupSocketSubsystem() {
    WSACleanup();
}

static int closeSocket(SocketHandle socketHandle) {
    return closesocket(socketHandle);
}
#else
using SocketHandle = int;
constexpr SocketHandle INVALID_SOCKET_HANDLE = -1;
constexpr int SOCKET_ERROR_CODE = -1;
constexpr int SOCKET_SEND_SHUTDOWN = SHUT_WR;

static bool initializeSocketSubsystem() {
    return true;
}

static void cleanupSocketSubsystem() {}

static int closeSocket(SocketHandle socketHandle) {
    return close(socketHandle);
}
#endif

bool loadConfig();
bool loadUsers();
bool loadCatalogue();
bool loadSavedBuilds();
bool initializeWorker();
bool isAppLocked();
const AppConfig& getAppConfig();
bool updateConfig(const AppConfig& updatedConfig);
bool signUp(const string& username, const string& password,
            string& errorMessage);
bool login(const string& username, const string& password,
           string& sessionId);
const string& getCurrentUser();
bool setCurrentUserForSession(const string& username);
bool usernameExists(const string& username);
void logout();
bool allowRequest(const string& username, string& errorMessage);
vector<Job> getPendingJobs();
bool enqueueJob(const Job& job, string& errorMessage);
const vector<Product>& getAllProducts();
const vector<Offer>& getAllOffers();
bool getProductById(const string& productId, Product& product);
vector<Product> searchProductsByName(const string& query);
vector<Product> browseProductsByCategory(const string& category);
vector<Offer> filterOffersByPrice(int minimum, int maximum);
vector<Offer> compareOffers(const string& productId);
vector<Offer> cheapestOffers(const string& productId, size_t count);
vector<PriceEvent> getPriceHistory(const string& productId);
bool appendOffer(const Offer& offer);
vector<string> checkCompatibility(const Build& build);
bool generateBuild(int budget, const string& useCase,
                   const vector<string>& ownedPartIds, Build& resultBuild);
vector<Product> findNearestAlternatives(const string& productId,
                                        size_t maximumResults);
bool saveBuild(const Build& build, string& errorMessage);
bool editBuild(const string& buildId, const Build& updatedBuild,
               string& errorMessage);
bool undoLastBuildEdit(const string& buildId, string& errorMessage);
bool canUndoBuild(const string& buildId);
bool deleteBuild(const string& buildId, string& errorMessage);
bool shareBuild(const string& buildId, const string& recipient,
                string& errorMessage);
bool copySharedBuild(const string& buildId, string& newBuildId,
                     string& errorMessage);
vector<Build> getOwnedBuilds();
bool getBuildById(const string& buildId, Build& build);
vector<Share> getSharedBuildsForCurrentUser();

namespace {

const vector<string> CATEGORY_NAMES = {
    "CPUs", "Motherboards", "Memory (RAM)", "Graphics cards",
    "Storage", "Power supplies", "Cases", "CPU coolers"
};

struct HttpRequest {
    string method;
    string path;
    vector<pair<string, string>> query;
    vector<pair<string, string>> form;
    vector<pair<string, string>> headers;
    string body;
};

struct HttpResponse {
    int status;
    string contentType;
    string body;
};

struct Session {
    string token;
    string username;
};

struct ApiUserContextReset {
    ~ApiUserContextReset() {
        logout();
    }
};

struct ProductSummary {
    Product product;
    int categoryIndex;
    int bestPrice;
    int lastKnownPrice;
    string bestRetailer;
    bool inStock;
    string lastUpdated;
};

vector<Session> sessions;
string configuredAdminUsername = "admin";
bool adminAccountAvailable = false;

string lower(const string& value) {
    string result = value;
    for (char& character : result) {
        character = static_cast<char>(
            tolower(static_cast<unsigned char>(character)));
    }
    return result;
}

string trim(const string& value) {
    const size_t first = value.find_first_not_of(" \t\r\n");
    if (first == string::npos) {
        return "";
    }
    const size_t last = value.find_last_not_of(" \t\r\n");
    return value.substr(first, last - first + 1);
}

string jsonString(const string& value) {
    ostringstream output;
    output << '"';
    for (unsigned char character : value) {
        switch (character) {
            case '"': output << "\\\""; break;
            case '\\': output << "\\\\"; break;
            case '\b': output << "\\b"; break;
            case '\f': output << "\\f"; break;
            case '\n': output << "\\n"; break;
            case '\r': output << "\\r"; break;
            case '\t': output << "\\t"; break;
            default:
                if (character < 0x20) {
                    const char hex[] = "0123456789abcdef";
                    output << "\\u00" << hex[character >> 4]
                           << hex[character & 0x0f];
                } else {
                    output << static_cast<char>(character);
                }
        }
    }
    output << '"';
    return output.str();
}

string jsonSuccess(const string& data) {
    return "{\"ok\":true,\"data\":" + data + "}";
}

HttpResponse apiSuccess(const string& data, int status = 200) {
    return {status, "application/json; charset=utf-8", jsonSuccess(data)};
}

HttpResponse apiError(int status, const string& message) {
    return {status, "application/json; charset=utf-8",
            "{\"ok\":false,\"error\":" + jsonString(message) + "}"};
}

bool decodeComponent(const string& input, string& output, bool plusAsSpace) {
    output.clear();
    for (size_t index = 0; index < input.size(); ++index) {
        const char character = input[index];
        if (character == '+' && plusAsSpace) {
            output.push_back(' ');
            continue;
        }
        if (character != '%') {
            output.push_back(character);
            continue;
        }
        if (index + 2 >= input.size()) {
            return false;
        }
        const auto hexValue = [](char digit) -> int {
            if (digit >= '0' && digit <= '9') return digit - '0';
            if (digit >= 'a' && digit <= 'f') return digit - 'a' + 10;
            if (digit >= 'A' && digit <= 'F') return digit - 'A' + 10;
            return -1;
        };
        const int high = hexValue(input[index + 1]);
        const int lowValue = hexValue(input[index + 2]);
        if (high < 0 || lowValue < 0) {
            return false;
        }
        output.push_back(static_cast<char>((high << 4) | lowValue));
        index += 2;
    }
    return output.find('\0') == string::npos;
}

bool parseParameters(const string& encoded,
                    vector<pair<string, string>>& parameters) {
    parameters.clear();
    size_t start = 0;
    while (start <= encoded.size()) {
        const size_t end = encoded.find('&', start);
        const string entry = encoded.substr(
            start, end == string::npos ? string::npos : end - start);
        if (!entry.empty()) {
            const size_t equals = entry.find('=');
            string key;
            string value;
            if (!decodeComponent(entry.substr(0, equals), key, true) ||
                !decodeComponent(equals == string::npos
                                     ? ""
                                     : entry.substr(equals + 1),
                                 value, true)) {
                return false;
            }
            parameters.emplace_back(move(key), move(value));
        }
        if (end == string::npos) {
            break;
        }
        start = end + 1;
    }
    return true;
}

string parameter(const vector<pair<string, string>>& parameters,
                 const string& name,
                 const string& fallback = "") {
    for (const auto& entry : parameters) {
        if (entry.first == name) {
            return entry.second;
        }
    }
    return fallback;
}

bool parseInteger(const string& text, int& value) {
    if (text.empty()) {
        return false;
    }
    const char* first = text.data();
    const char* last = first + text.size();
    const auto parsed = from_chars(first, last, value);
    return parsed.ec == errc() && parsed.ptr == last;
}

bool parseOptionalInteger(const vector<pair<string, string>>& parameters,
                          const string& name,
                          int& value,
                          int minimum,
                          int maximum) {
    const string text = parameter(parameters, name);
    if (text.empty()) {
        return true;
    }
    int parsed = 0;
    if (!parseInteger(text, parsed) || parsed < minimum || parsed > maximum) {
        return false;
    }
    value = parsed;
    return true;
}

bool hasParameter(const vector<pair<string, string>>& parameters,
                  const string& name) {
    for (const auto& entry : parameters) {
        if (entry.first == name) {
            return true;
        }
    }
    return false;
}

string headerValue(const HttpRequest& request, const string& name) {
    const string expected = lower(name);
    for (const auto& header : request.headers) {
        if (lower(header.first) == expected) {
            return header.second;
        }
    }
    return "";
}

bool receiveRequest(SocketHandle client, HttpRequest& request) {
    const size_t maximumHeaderSize = 32768;
    const size_t maximumBodySize = 1024 * 1024;
    string raw;
    size_t headerEnd = string::npos;
    char buffer[4096];

    while (headerEnd == string::npos) {
        const int received = recv(client, buffer, sizeof(buffer), 0);
        if (received <= 0) {
            return false;
        }
        raw.append(buffer, static_cast<size_t>(received));
        headerEnd = raw.find("\r\n\r\n");
        if (headerEnd == string::npos && raw.size() > maximumHeaderSize) {
            return false;
        }
    }

    istringstream headers(raw.substr(0, headerEnd));
    string requestLine;
    if (!getline(headers, requestLine)) {
        return false;
    }
    if (!requestLine.empty() && requestLine.back() == '\r') {
        requestLine.pop_back();
    }
    istringstream firstLine(requestLine);
    string target;
    string version;
    if (!(firstLine >> request.method >> target >> version) ||
        target.empty() || target.front() != '/') {
        return false;
    }

    const size_t queryStart = target.find('?');
    const string encodedPath = target.substr(0, queryStart);
    if (!decodeComponent(encodedPath, request.path, false)) {
        return false;
    }
    if (queryStart != string::npos &&
        !parseParameters(target.substr(queryStart + 1), request.query)) {
        return false;
    }

    size_t contentLength = 0;
    string line;
    while (getline(headers, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        const size_t colon = line.find(':');
        if (colon == string::npos) {
            continue;
        }
        string name = trim(line.substr(0, colon));
        string value = trim(line.substr(colon + 1));
        if (lower(name) == "content-length") {
            int parsedLength = 0;
            if (!parseInteger(value, parsedLength) || parsedLength < 0 ||
                static_cast<size_t>(parsedLength) > maximumBodySize) {
                return false;
            }
            contentLength = static_cast<size_t>(parsedLength);
        }
        request.headers.emplace_back(move(name), move(value));
    }

    const size_t bodyStart = headerEnd + 4;
    if (raw.size() > bodyStart) {
        request.body = raw.substr(bodyStart);
    }
    while (request.body.size() < contentLength) {
        const int received = recv(client, buffer, sizeof(buffer), 0);
        if (received <= 0) {
            return false;
        }
        request.body.append(buffer, static_cast<size_t>(received));
        if (request.body.size() > maximumBodySize) {
            return false;
        }
    }
    request.body.resize(contentLength);

    if (request.method == "POST" &&
        lower(headerValue(request, "Content-Type"))
                .find("application/x-www-form-urlencoded") == 0 &&
        !parseParameters(request.body, request.form)) {
        return false;
    }
    return true;
}

const vector<string>& categoryNames() {
    return CATEGORY_NAMES;
}

int categoryIndex(const string& category) {
    const string normalized = lower(trim(category));
    if (normalized == "cpu" || normalized == "cpus") return 0;
    if (normalized == "motherboard" || normalized == "motherboards") return 1;
    if (normalized == "ram" || normalized == "memory" ||
        normalized == "memory (ram)") return 2;
    if (normalized == "gpu" || normalized == "graphics card" ||
        normalized == "graphics cards") return 3;
    if (normalized == "storage" || normalized == "drive") return 4;
    if (normalized == "psu" || normalized == "power supply" ||
        normalized == "power supplies") return 5;
    if (normalized == "case" || normalized == "cases") return 6;
    if (normalized == "cpu cooler" || normalized == "cpu coolers") return 7;
    return -1;
}

bool parseCategoryFilter(const vector<pair<string, string>>& parameters,
                         int& index,
                         bool& hasFilter) {
    const string value = parameter(parameters, "category");
    hasFilter = !value.empty();
    if (!hasFilter) {
        index = -1;
        return true;
    }
    return parseInteger(value, index) && index >= 0 &&
           index < static_cast<int>(categoryNames().size());
}

ProductSummary summarizeProduct(const Product& product) {
    ProductSummary summary{product, categoryIndex(product.category), 0, 0, "",
                           false, ""};
    int bestAnyPrice = INT_MAX;
    int bestAvailablePrice = INT_MAX;
    for (const Offer& offer : getAllOffers()) {
        if (offer.productID != product.id) continue;
        if (!offer.lastChecked.empty() &&
            (summary.lastUpdated.empty() ||
             offer.lastChecked > summary.lastUpdated)) {
            summary.lastUpdated = offer.lastChecked;
        }
        if (offer.pricePKR <= 0) continue;
        if (offer.pricePKR < bestAnyPrice) {
            bestAnyPrice = offer.pricePKR;
            summary.lastKnownPrice = offer.pricePKR;
        }
        if (offer.inStock) {
            summary.inStock = true;
            if (offer.pricePKR < bestAvailablePrice) {
                bestAvailablePrice = offer.pricePKR;
                summary.bestPrice = offer.pricePKR;
                summary.bestRetailer = offer.retailer;
            }
        }
    }
    if (summary.inStock && summary.bestPrice == 0) {
        summary.bestRetailer.clear();
    }
    return summary;
}

string summaryJson(const ProductSummary& summary) {
    ostringstream output;
    output << "{\"slug\":" << jsonString(summary.product.id)
           << ",\"category\":" << summary.categoryIndex
           << ",\"categoryName\":"
           << jsonString(summary.categoryIndex >= 0
                             ? categoryNames()[static_cast<size_t>(
                                   summary.categoryIndex)]
                             : summary.product.category)
           << ",\"brand\":" << jsonString(summary.product.brand)
           << ",\"name\":" << jsonString(summary.product.name)
           << ",\"bestPrice\":" << summary.bestPrice
           << ",\"lastKnownPrice\":" << summary.lastKnownPrice
           << ",\"bestRetailer\":" << jsonString(summary.bestRetailer)
           << ",\"inStock\":" << (summary.inStock ? "true" : "false")
           << ",\"perfScore\":" << max(0, min(100, summary.product.tier * 20))
           << ",\"lastUpdated\":" << jsonString(summary.lastUpdated)
           << "}";
    return output.str();
}

bool searchPermission(string& error, int& status) {
    if (isAppLocked()) {
        error = "App is currently locked by admin";
        status = 423;
        return false;
    }
    const string& username = getCurrentUser();
    if (!username.empty() && !allowRequest(username, error)) {
        status = 429;
        return false;
    }
    return true;
}

HttpResponse categoriesResponse() {
    ostringstream output;
    output << "[{\"depth\":0,\"filter\":\"\",\"label\":\"All components\","
              "\"count\":"
           << getAllProducts().size() << "}";
    for (size_t index = 0; index < categoryNames().size(); ++index) {
        size_t count = 0;
        for (const Product& product : getAllProducts()) {
            if (categoryIndex(product.category) == static_cast<int>(index)) {
                ++count;
            }
        }
        output << ",{\"depth\":1,\"filter\":\"category="
               << index << "\",\"label\":"
               << jsonString(categoryNames()[index]) << ",\"count\":"
               << count << "}";
    }
    output << "]";
    return apiSuccess(output.str());
}

HttpResponse searchResponse(const HttpRequest& request) {
    string error;
    int status = 400;
    if (!searchPermission(error, status)) {
        return apiError(status, error);
    }
    if (hasParameter(request.query, "specIdx") ||
        hasParameter(request.query, "specVal")) {
        return apiError(501,
                        "Specification filters are not available in the current backend.");
    }

    int wantedCategory = -1;
    bool hasCategory = false;
    if (!parseCategoryFilter(request.query, wantedCategory, hasCategory)) {
        return apiError(400, "Invalid category filter.");
    }

    int minimum = 0;
    int maximum = INT_MAX;
    if (!parseOptionalInteger(request.query, "min", minimum, 0, INT_MAX) ||
        !parseOptionalInteger(request.query, "max", maximum, 0, INT_MAX) ||
        minimum > maximum) {
        return apiError(400, "Enter a valid minimum and maximum price.");
    }

    const string query = lower(trim(parameter(request.query, "q")));
    const string sort = parameter(request.query, "sort", "price");
    if (sort != "price" && sort != "value" && sort != "perf" &&
        sort != "name") {
        return apiError(400, "Unsupported sort order.");
    }
    const bool stockOnly = parameter(request.query, "inStock") == "1";

    vector<ProductSummary> matches;
    for (const Product& product : getAllProducts()) {
        const ProductSummary summary = summarizeProduct(product);
        if (summary.categoryIndex < 0 ||
            (hasCategory && summary.categoryIndex != wantedCategory) ||
            (stockOnly && !summary.inStock)) {
            continue;
        }
        if (!query.empty() &&
            lower(product.name).find(query) == string::npos) {
            continue;
        }
        const int price = summary.inStock ? summary.bestPrice
                                          : summary.lastKnownPrice;
        if (price > 0 && (price < minimum || price > maximum)) {
            continue;
        }
        if (price == 0 && (minimum > 0 || maximum < INT_MAX)) {
            continue;
        }
        matches.push_back(summary);
    }

    stable_sort(matches.begin(), matches.end(),
                [&sort](const ProductSummary& first,
                        const ProductSummary& second) {
        const int firstPrice = first.inStock ? first.bestPrice
                                             : first.lastKnownPrice;
        const int secondPrice = second.inStock ? second.bestPrice
                                               : second.lastKnownPrice;
        if (sort == "name") {
            return lower(first.product.name) < lower(second.product.name);
        }
        if (sort == "perf") {
            return first.product.tier > second.product.tier;
        }
        if (sort == "value") {
            const double firstValue =
                firstPrice > 0 ? static_cast<double>(first.product.tier) /
                                    firstPrice
                               : 0.0;
            const double secondValue =
                secondPrice > 0 ? static_cast<double>(second.product.tier) /
                                     secondPrice
                                : 0.0;
            return firstValue > secondValue;
        }
        if (firstPrice == 0) return false;
        if (secondPrice == 0) return true;
        return firstPrice < secondPrice;
    });

    const size_t total = matches.size();
    const size_t resultLimit = static_cast<size_t>(
        max(1, getAppConfig().MAX_RESULTS_PER_SEARCH));
    if (matches.size() > resultLimit) {
        matches.resize(resultLimit);
    }

    ostringstream output;
    output << "{\"results\":[";
    for (size_t index = 0; index < matches.size(); ++index) {
        if (index != 0) output << ',';
        output << summaryJson(matches[index]);
    }
    output << "],\"total\":" << total << ",\"truncated\":"
           << (total > matches.size() ? "true" : "false") << "}";
    return apiSuccess(output.str());
}

bool parseDate(const string& value, time_t& result) {
    if (value.size() < 10) {
        return false;
    }
    tm parsedDate{};
    istringstream input(value.substr(0, 10));
    input >> get_time(&parsedDate, "%Y-%m-%d");
    if (input.fail()) {
        return false;
    }
    result = mktime(&parsedDate);
    return result != static_cast<time_t>(-1);
}

string offerJson(const Offer& offer) {
    time_t lastChecked = 0;
    parseDate(offer.lastChecked, lastChecked);
    ostringstream output;
    output << "{\"retailer\":" << jsonString(offer.retailer)
           << ",\"priceRs\":" << offer.pricePKR
           << ",\"inStock\":" << (offer.inStock ? "true" : "false")
           << ",\"url\":" << jsonString(offer.url)
           << ",\"lastChecked\":" << static_cast<long long>(lastChecked)
           << ",\"lastCheckedDate\":" << jsonString(offer.lastChecked)
           << ",\"discountPct\":0,\"linkStatus\":0}";
    return output.str();
}

HttpResponse productResponse(const HttpRequest& request) {
    string error;
    int status = 400;
    if (!searchPermission(error, status)) {
        return apiError(status, error);
    }
    const string id = parameter(request.query, "p");
    Product product;
    if (id.empty() || !getProductById(id, product)) {
        return apiError(404, "Part not found.");
    }
    const ProductSummary summary = summarizeProduct(product);
    if (summary.categoryIndex < 0) {
        return apiError(422, "This part category is not supported by the frontend.");
    }

    vector<Offer> offers = compareOffers(id);
    ostringstream output;
    output << summaryJson(summary);
    string productObject = output.str();
    productObject.pop_back();
    productObject += ",\"offers\":[";
    for (size_t index = 0; index < offers.size(); ++index) {
        if (index != 0) productObject += ',';
        productObject += offerJson(offers[index]);
    }
    productObject += "],\"specs\":[";
    const vector<pair<string, string>> specifications = {
        {"Socket", product.socket},
        {"Memory generation", product.ramGen},
        {"Form factor", product.formFactor},
        {"Wattage", to_string(product.wattage) + " W"},
        {"Length", to_string(product.lengthMM) + " mm"},
        {"Tier", to_string(product.tier)},
        {"Base price", "PKR " + to_string(product.basePrice)}
    };
    for (size_t index = 0; index < specifications.size(); ++index) {
        if (index != 0) productObject += ',';
        productObject += "{\"label\":" + jsonString(specifications[index].first) +
                         ",\"value\":" +
                         jsonString(specifications[index].second) + "}";
    }
    productObject += "]}";
    return apiSuccess(productObject);
}

HttpResponse historyResponse(const HttpRequest& request) {
    string error;
    int status = 400;
    if (!searchPermission(error, status)) {
        return apiError(status, error);
    }
    const string id = parameter(request.query, "p");
    Product product;
    if (id.empty() || !getProductById(id, product)) {
        return apiError(404, "Part not found.");
    }
    const vector<PriceEvent> history = getPriceHistory(id);
    ostringstream points;
    time_t since = 0;
    for (size_t index = 0; index < history.size(); ++index) {
        time_t timestamp = 0;
        parseDate(history[index].date, timestamp);
        if (index == 0) since = timestamp;
        if (index != 0) points << ',';
        points << '[' << static_cast<long long>(timestamp) << ','
               << history[index].pricePKR << ",true]";
    }
    ostringstream output;
    output << "{\"series\":[{\"retailer\":\"Recorded prices\",\"points\":["
           << points.str() << "]}],\"since\":"
           << static_cast<long long>(since) << "}";
    return apiSuccess(output.str());
}

HttpResponse dealsResponse(const HttpRequest& request) {
    string error;
    int status = 400;
    if (!searchPermission(error, status)) {
        return apiError(status, error);
    }
    int wantedCategory = -1;
    bool hasCategory = false;
    if (!parseCategoryFilter(request.query, wantedCategory, hasCategory)) {
        return apiError(400, "Invalid category filter.");
    }
    int count = 5;
    if (!parseOptionalInteger(request.query, "k", count, 1, 20)) {
        return apiError(400, "Invalid deal count.");
    }

    CheapestOfferHeap cheapestOffers;
    for (const Offer& offer : getAllOffers()) {
        if (!offer.inStock || offer.pricePKR <= 0) continue;
        Product product;
        if (!getProductById(offer.productID, product)) {
            return apiError(500, "An offer references a missing product.");
        }
        const int category = categoryIndex(product.category);
        if (category < 0 || (hasCategory && category != wantedCategory)) {
            continue;
        }
        cheapestOffers.push(offer);
    }

    vector<ProductSummary> candidates;
    vector<string> includedProductIds;
    while (!cheapestOffers.empty() &&
           candidates.size() < static_cast<size_t>(count)) {
        const Offer offer = cheapestOffers.top();
        cheapestOffers.pop();
        if (find(includedProductIds.begin(), includedProductIds.end(),
                 offer.productID) != includedProductIds.end()) {
            continue;
        }

        Product product;
        if (!getProductById(offer.productID, product)) {
            return apiError(500, "An offer references a missing product.");
        }
        includedProductIds.push_back(offer.productID);
        candidates.push_back(summarizeProduct(product));
    }
    ostringstream output;
    output << '[';
    for (size_t index = 0; index < candidates.size(); ++index) {
        if (index != 0) output << ',';
        time_t lastChecked = 0;
        parseDate(candidates[index].lastUpdated, lastChecked);
        output << "{\"slug\":" << jsonString(candidates[index].product.id)
               << ",\"name\":" << jsonString(candidates[index].product.name)
               << ",\"bestPrice\":" << candidates[index].bestPrice
               << ",\"bestRetailer\":"
               << jsonString(candidates[index].bestRetailer)
               << ",\"lastChecked\":"
               << static_cast<long long>(lastChecked)
               << ",\"lastCheckedDate\":"
               << jsonString(candidates[index].lastUpdated)
               << ",\"lastUpdated\":"
               << jsonString(candidates[index].lastUpdated) << '}';
    }
    output << ']';
    return apiSuccess(output.str());
}

struct CompatibilitySummary {
    string rulesJson;
    int estimatedW;
    int recommendedPsuW;
};

CompatibilitySummary summarizeCompatibility(const Build& build) {
    const vector<string> errors = checkCompatibility(build);
    Product cpu;
    Product motherboard;
    Product ram;
    Product gpu;
    Product psu;
    Product pcCase;
    const bool hasCpu = !build.cpuID.empty() &&
                        getProductById(build.cpuID, cpu);
    const bool hasMotherboard = !build.moboID.empty() &&
                                getProductById(build.moboID, motherboard);
    const bool hasRam = !build.ramID.empty() && getProductById(build.ramID, ram);
    const bool hasGpu = !build.gpuID.empty() && getProductById(build.gpuID, gpu);
    const bool hasPsu = !build.psuID.empty() && getProductById(build.psuID, psu);
    const bool hasCase = !build.caseID.empty() &&
                         getProductById(build.caseID, pcCase);

    struct Rule {
        string name;
        string mismatch;
        bool ready;
    };
    const vector<Rule> rules = {
        {"CPU and motherboard socket",
         "CPU socket does not match motherboard socket",
         hasCpu && hasMotherboard},
        {"RAM generation",
         "RAM generation does not match motherboard RAM generation",
         hasRam && hasMotherboard},
        {"Motherboard and case fit",
         "ATX motherboard does not fit in an mATX case",
         hasMotherboard && hasCase},
        {"Graphics card clearance",
         "GPU is longer than the case's maximum GPU clearance",
         hasGpu && hasCase},
        {"Power supply capacity",
         "PSU wattage is insufficient for the CPU and GPU",
         hasPsu && hasCpu && hasGpu}
    };

    ostringstream rulesJson;
    rulesJson << '[';
    for (size_t index = 0; index < rules.size(); ++index) {
        if (index != 0) rulesJson << ',';
        const Rule& rule = rules[index];
        const auto mismatch = find(errors.begin(), errors.end(), rule.mismatch);
        const string result = mismatch != errors.end()
                                  ? "FAIL"
                                  : rule.ready ? "PASS" : "WARN";
        const string message = mismatch != errors.end()
                                   ? rule.mismatch
                                   : rule.ready
                                         ? "No issue detected."
                                         : "Select the required parts to run this check.";
        rulesJson << "{\"name\":" << jsonString(rule.name)
                  << ",\"result\":" << jsonString(result)
                  << ",\"message\":" << jsonString(message) << '}';
    }
    rulesJson << ']';
    const int estimatedW = (hasCpu ? cpu.wattage : 0) +
                           (hasGpu ? gpu.wattage : 0);
    return {rulesJson.str(), estimatedW,
            estimatedW > 0 ? estimatedW + 100 : 0};
}

string compatibilityJson(const Build& build) {
    const CompatibilitySummary summary = summarizeCompatibility(build);
    ostringstream output;
    output << "{\"rules\":" << summary.rulesJson
           << ",\"estimatedW\":" << summary.estimatedW
           << ",\"recommendedPsuW\":" << summary.recommendedPsuW << '}';
    return output.str();
}

bool buildFromSlots(const string& encoded, Build& build,
                    vector<string>& slots) {
    slots.clear();
    size_t start = 0;
    while (start <= encoded.size()) {
        const size_t end = encoded.find(',', start);
        slots.push_back(trim(encoded.substr(
            start, end == string::npos ? string::npos : end - start)));
        if (end == string::npos) break;
        start = end + 1;
    }
    if (slots.size() != 9) {
        return false;
    }
    auto assign = [&slots](size_t index) -> string {
        return slots[index] == "-" ? "" : slots[index];
    };
    build.cpuID = assign(0);
    build.moboID = assign(1);
    build.ramID = assign(2);
    build.gpuID = assign(3);
    build.psuID = assign(4);
    build.caseID = assign(5);
    return true;
}

vector<string> splitIds(const string& encoded) {
    vector<string> ids;
    size_t start = 0;
    while (start <= encoded.size()) {
        const size_t end = encoded.find(',', start);
        const string id = trim(encoded.substr(
            start, end == string::npos ? string::npos : end - start));
        if (!id.empty() && id != "-") {
            ids.push_back(id);
        }
        if (end == string::npos) break;
        start = end + 1;
    }
    return ids;
}

string partJson(const string& id) {
    if (id.empty()) {
        return "null";
    }
    Product product;
    if (!getProductById(id, product)) {
        return "null";
    }
    return summaryJson(summarizeProduct(product));
}

int selectedOffersTotal(const vector<string>& ids) {
    int total = 0;
    for (const string& id : ids) {
        if (id.empty() || id == "-") {
            continue;
        }
        Product product;
        if (!getProductById(id, product)) {
            continue;
        }
        const ProductSummary summary = summarizeProduct(product);
        if (summary.inStock && summary.bestPrice > 0) {
            total += summary.bestPrice;
        }
    }
    return total;
}

int buildTotal(const Build& build, const vector<string>& owned) {
    const vector<string> ids = {build.cpuID, build.moboID, build.ramID,
                                build.gpuID, build.psuID, build.caseID};
    int total = 0;
    for (const string& id : ids) {
        if (id.empty() ||
            find(owned.begin(), owned.end(), id) != owned.end()) {
            continue;
        }
        Product product;
        if (getProductById(id, product)) {
            total += product.basePrice;
        }
    }
    return total;
}

HttpResponse generateResponse(const HttpRequest& request) {
    if (isAppLocked()) {
        return apiError(423, "App is currently locked by admin");
    }
    int budget = 0;
    int useCaseIndex = 0;
    int priorityIndex = 0;
    if (!parseInteger(parameter(request.form, "budget"), budget) ||
        budget < 0 ||
        !parseInteger(parameter(request.form, "useCase", "0"), useCaseIndex) ||
        useCaseIndex < 0 || useCaseIndex > 3 ||
        !parseInteger(parameter(request.form, "priority", "0"),
                      priorityIndex) ||
        priorityIndex < 0 || priorityIndex > 2) {
        return apiError(400, "Enter a valid budget, use case, and priority.");
    }
    if (priorityIndex != 0) {
        return apiError(
            501, "The current planner does not support value or quiet-build priorities.");
    }

    string backendUseCase = "gaming";
    if (useCaseIndex == 1 || useCaseIndex == 3) {
        backendUseCase = "workstation";
    } else if (useCaseIndex == 2) {
        backendUseCase = "budget";
    }
    const vector<string> owned = splitIds(parameter(request.form, "owned"));
    Build build;
    if (!generateBuild(budget, backendUseCase, owned, build)) {
        return apiError(422, "No compatible build fits the entered budget.");
    }

    const vector<string> ids = {build.cpuID, build.moboID, build.ramID,
                                build.gpuID, build.psuID, build.caseID,
                                "-", "-", "-"};
    const vector<string> componentIds = {
        build.cpuID, build.moboID, build.ramID, build.gpuID,
        build.psuID, build.caseID, "", "", ""
    };
    ostringstream parts;
    ostringstream ownedFlags;
    string commaSeparated;
    for (size_t index = 0; index < ids.size(); ++index) {
        if (index != 0) {
            parts << ',';
            ownedFlags << ',';
            commaSeparated += ',';
        }
        parts << partJson(componentIds[index]);
        const bool isOwned = !componentIds[index].empty() &&
                            find(owned.begin(), owned.end(),
                                 componentIds[index]) != owned.end();
        ownedFlags << (isOwned ? "true" : "false");
        commaSeparated += ids[index];
    }
    const int toPay = buildTotal(build, owned);
    const int totalPrice = buildTotal(build, {});
    ostringstream output;
    output << "{\"builds\":[{\"parts\":[" << parts.str()
           << "],\"owned\":[" << ownedFlags.str()
           << "],\"partSlugs\":" << jsonString(commaSeparated)
           << ",\"toPayRs\":" << toPay
           << ",\"leftoverRs\":" << max(0, budget - toPay)
           << ",\"totalRs\":" << totalPrice
           << ",\"compat\":" << compatibilityJson(build) << "}],"
           << "\"nodesVisited\":1,\"capped\":false}";
    return apiSuccess(output.str());
}

vector<Session>::iterator findSession(const string& token) {
    return find_if(sessions.begin(), sessions.end(),
                   [&token](const Session& session) {
                       return session.token == token;
                   });
}

string bearerToken(const HttpRequest& request) {
    const string authorization = headerValue(request, "Authorization");
    const string prefix = "Bearer ";
    if (authorization.size() <= prefix.size() ||
        authorization.compare(0, prefix.size(), prefix) != 0) {
        return "";
    }
    return authorization.substr(prefix.size());
}

bool requireBuildUser(const HttpRequest& request, HttpResponse& error) {
    const auto session = findSession(bearerToken(request));
    if (session == sessions.end() ||
        getCurrentUser() != session->username) {
        error = apiError(401, "Log in to access saved builds.");
        return false;
    }
    if (adminAccountAvailable &&
        session->username == configuredAdminUsername) {
        error = apiError(403, "Admin accounts cannot access user build pages.");
        return false;
    }
    return true;
}

vector<string> buildSlotIds(const Build& build) {
    return {build.cpuID, build.moboID, build.ramID, build.gpuID,
            build.psuID, build.caseID, "", "", ""};
}

bool validateBuildParts(const Build& build, string& error) {
    const vector<string> ids = {build.cpuID, build.moboID, build.ramID,
                                build.gpuID, build.psuID, build.caseID};
    const vector<string> categories = {
        "CPU", "Motherboard", "RAM", "GPU", "PSU", "Case"
    };
    for (size_t index = 0; index < ids.size(); ++index) {
        if (ids[index].empty()) continue;
        Product product;
        if (!getProductById(ids[index], product)) {
            error = "Part not found: " + ids[index];
            return false;
        }
        if (product.category != categories[index]) {
            error = "Part " + ids[index] + " is not valid for that build slot.";
            return false;
        }
    }
    error.clear();
    return true;
}

void setBuildSlot(Build& build, size_t slot, const string& productId) {
    switch (slot) {
        case 0: build.cpuID = productId; break;
        case 1: build.moboID = productId; break;
        case 2: build.ramID = productId; break;
        case 3: build.gpuID = productId; break;
        case 4: build.psuID = productId; break;
        case 5: build.caseID = productId; break;
        default: break;
    }
}

bool hasBuildCompatibilityFailure(const Build& build) {
    const vector<string> errors = checkCompatibility(build);
    for (const string& error : errors) {
        const bool missingEmptyCpu =
            build.cpuID.empty() && error.rfind("CPU product not found: ", 0) == 0;
        const bool missingEmptyMotherboard =
            build.moboID.empty() &&
            error.rfind("Motherboard product not found: ", 0) == 0;
        const bool missingEmptyRam =
            build.ramID.empty() && error.rfind("RAM product not found: ", 0) == 0;
        const bool missingEmptyGpu =
            build.gpuID.empty() && error.rfind("GPU product not found: ", 0) == 0;
        const bool missingEmptyPsu =
            build.psuID.empty() && error.rfind("PSU product not found: ", 0) == 0;
        const bool missingEmptyCase =
            build.caseID.empty() && error.rfind("Case product not found: ", 0) == 0;
        if (!missingEmptyCpu && !missingEmptyMotherboard &&
            !missingEmptyRam && !missingEmptyGpu &&
            !missingEmptyPsu && !missingEmptyCase) {
            return true;
        }
    }
    return false;
}

int buildErrorStatus(const string& error) {
    if (error == "App is currently locked by admin") return 423;
    if (error.find("not found") != string::npos) return 404;
    if (error.find("only") != string::npos) return 403;
    if (error.find("maximum number of saved builds") != string::npos) {
        return 409;
    }
    if (error.find("already") != string::npos) return 409;
    if (error.find("Could not") != string::npos) return 500;
    return 400;
}

string makeBuildId() {
    static unsigned long long sequence = 0;
    const auto now = chrono::duration_cast<chrono::microseconds>(
        chrono::system_clock::now().time_since_epoch()).count();
    return "BUILD_" + to_string(now) + "_" + to_string(++sequence);
}

HttpResponse buildListResponse() {
    const vector<Build> builds = getOwnedBuilds();
    ostringstream output;
    output << '[';
    for (size_t index = 0; index < builds.size(); ++index) {
        if (index != 0) output << ',';
        const Build& build = builds[index];
        output << "{\"id\":" << jsonString(build.buildID)
               << ",\"name\":" << jsonString(build.buildName)
               << ",\"ok\":"
               << (checkCompatibility(build).empty() ? "true" : "false")
               << ",\"totalRs\":" << selectedOffersTotal(buildSlotIds(build))
               << ",\"updatedAt\":0}";
    }
    output << ']';
    return apiSuccess(output.str());
}

HttpResponse buildDetailResponse(const HttpRequest& request) {
    const string id = parameter(request.query, "id");
    if (id.empty()) return apiError(400, "Build ID is required.");

    Build build;
    if (!getBuildById(id, build)) {
        return apiError(404, "Build not found or not shared with this account.");
    }
    const bool isOwner = build.ownerUsername == getCurrentUser();
    const vector<string> slots = buildSlotIds(build);
    ostringstream output;
    output << "{\"id\":" << jsonString(build.buildID)
           << ",\"name\":" << jsonString(build.buildName)
           << ",\"owner\":" << jsonString(build.ownerUsername)
           << ",\"isOwner\":" << (isOwner ? "true" : "false")
           << ",\"canUndo\":"
           << (isOwner && canUndoBuild(build.buildID) ? "true" : "false")
           << ",\"parts\":[";
    for (size_t index = 0; index < slots.size(); ++index) {
        if (index != 0) output << ',';
        output << partJson(slots[index]);
    }
    output << "],\"totalRs\":" << selectedOffersTotal(slots)
           << ",\"budgetRs\":0,\"compat\":"
           << compatibilityJson(build) << '}';
    return apiSuccess(output.str());
}

HttpResponse sharedBuildsResponse() {
    const vector<Share> shares = getSharedBuildsForCurrentUser();
    ostringstream output;
    output << '[';
    for (size_t index = 0; index < shares.size(); ++index) {
        Build build;
        if (!getBuildById(shares[index].buildID, build)) {
            return apiError(500, "A shared-build record references a missing build.");
        }
        if (index != 0) output << ',';
        output << "{\"id\":" << jsonString(build.buildID)
               << ",\"name\":" << jsonString(build.buildName)
               << ",\"from\":" << jsonString(shares[index].sender)
               << ",\"totalRs\":" << selectedOffersTotal(buildSlotIds(build))
               << '}';
    }
    output << ']';
    return apiSuccess(output.str());
}

HttpResponse createBuildResponse(const HttpRequest& request) {
    if (isAppLocked()) return apiError(423, "App is currently locked by admin");

    Build build;
    vector<string> slots;
    if (!buildFromSlots(parameter(request.form, "parts"), build, slots)) {
        return apiError(400, "A build must contain exactly nine part slots.");
    }
    for (size_t slot = 6; slot < slots.size(); ++slot) {
        if (!slots[slot].empty() && slots[slot] != "-") {
            return apiError(422, "This backend cannot save cooler or storage slots.");
        }
    }
    build.buildName = trim(parameter(request.form, "name"));
    if (build.buildName.empty() || build.buildName.size() > 63) {
        return apiError(400, "Build name must contain 1 to 63 characters.");
    }
    string validationError;
    if (!validateBuildParts(build, validationError)) {
        return apiError(422, validationError);
    }

    build.buildID = makeBuildId();
    string error;
    if (!saveBuild(build, error)) {
        return apiError(buildErrorStatus(error), error);
    }
    return apiSuccess("{\"id\":" + jsonString(build.buildID) + "}", 201);
}

HttpResponse editBuildResponse(const HttpRequest& request, bool renameOnly) {
    if (isAppLocked()) return apiError(423, "App is currently locked by admin");
    const string id = trim(parameter(request.form, "id"));
    if (id.empty()) return apiError(400, "Build ID is required.");

    Build build;
    if (!getBuildById(id, build)) {
        return apiError(404, "Build not found or not shared with this account.");
    }
    if (build.ownerUsername != getCurrentUser()) {
        return apiError(403, "You can only edit your own build.");
    }

    if (renameOnly) {
        const string name = trim(parameter(request.form, "name"));
        if (name.empty() || name.size() > 63) {
            return apiError(400, "Build name must contain 1 to 63 characters.");
        }
        build.buildName = name;
    } else {
        if (!hasParameter(request.form, "p")) {
            return apiError(400, "Part ID is required.");
        }
        int slot = -1;
        if (!parseInteger(parameter(request.form, "slot"), slot) ||
            slot < 0 || slot > 5) {
            return apiError(422, "Only the six supported build slots can be edited.");
        }
        string productId = trim(parameter(request.form, "p"));
        if (productId == "-") productId.clear();
        setBuildSlot(build, static_cast<size_t>(slot), productId);
        string validationError;
        if (!validateBuildParts(build, validationError)) {
            return apiError(422, validationError);
        }
    }

    string error;
    if (!editBuild(id, build, error)) {
        return apiError(buildErrorStatus(error), error);
    }
    return apiSuccess("{\"id\":" + jsonString(id) + "}");
}

HttpResponse alternativesResponse(const HttpRequest& request) {
    const string id = parameter(request.query, "id");
    int slot = -1;
    int cheaper = 0;
    if (id.empty() ||
        !parseInteger(parameter(request.query, "slot"), slot) ||
        slot < 0 || slot > 8 ||
        !parseInteger(parameter(request.query, "cheaper", "0"), cheaper) ||
        (cheaper != 0 && cheaper != 1)) {
        return apiError(400, "Enter a valid build ID, slot, and cheaper flag.");
    }
    if (slot > 5) {
        return apiError(422, "This backend cannot suggest cooler or storage alternatives.");
    }

    Build build;
    if (!getBuildById(id, build)) {
        return apiError(404, "Build not found or not shared with this account.");
    }
    const vector<string> slots = buildSlotIds(build);
    const string currentId = slots[static_cast<size_t>(slot)];
    if (currentId.empty()) return apiError(400, "Choose a part before requesting alternatives.");

    Product currentProduct;
    if (!getProductById(currentId, currentProduct)) {
        return apiError(500, "The build references a missing product.");
    }
    const ProductSummary currentSummary = summarizeProduct(currentProduct);
    const vector<Product> candidates =
        findNearestAlternatives(currentId, getAllProducts().size());
    ostringstream output;
    output << '[';
    size_t emitted = 0;
    for (const Product& candidate : candidates) {
        const ProductSummary summary = summarizeProduct(candidate);
        if (!summary.inStock || summary.bestPrice <= 0 ||
            (cheaper != 0 &&
             (currentSummary.bestPrice <= 0 ||
              summary.bestPrice >= currentSummary.bestPrice))) {
            continue;
        }
        Build replacement = build;
        setBuildSlot(replacement, static_cast<size_t>(slot), candidate.id);
        if (hasBuildCompatibilityFailure(replacement)) continue;

        if (emitted == 3) break;
        if (emitted != 0) output << ',';
        output << "{\"slug\":" << jsonString(candidate.id)
               << ",\"name\":" << jsonString(candidate.name)
               << ",\"bestPrice\":" << summary.bestPrice
               << ",\"level\":1}";
        ++emitted;
    }
    output << ']';
    return apiSuccess(output.str());
}

HttpResponse savedBuildRoute(const HttpRequest& request) {
    HttpResponse authorizationError{};
    if (!requireBuildUser(request, authorizationError)) {
        return authorizationError;
    }

    if (request.path == "/api/builds" && request.method == "GET") {
        return buildListResponse();
    }
    if (request.path == "/api/build" && request.method == "GET") {
        return buildDetailResponse(request);
    }
    if (request.path == "/api/shared" && request.method == "GET") {
        return sharedBuildsResponse();
    }
    if (request.path == "/api/alternatives" && request.method == "GET") {
        return alternativesResponse(request);
    }
    if (request.path == "/api/build/create" && request.method == "POST") {
        return createBuildResponse(request);
    }
    if (request.path == "/api/build/set" && request.method == "POST") {
        return editBuildResponse(request, false);
    }
    if (request.path == "/api/build/rename" && request.method == "POST") {
        return editBuildResponse(request, true);
    }
    if (request.path == "/api/build/undo" && request.method == "POST") {
        const string id = trim(parameter(request.form, "id"));
        if (id.empty()) return apiError(400, "Build ID is required.");
        Build build;
        if (!getBuildById(id, build)) {
            return apiError(404, "Build not found or not shared with this account.");
        }
        if (build.ownerUsername != getCurrentUser()) {
            return apiError(403, "You can only edit your own build.");
        }
        string error;
        if (!undoLastBuildEdit(id, error)) {
            return apiError(buildErrorStatus(error), error);
        }
        return apiSuccess("{\"id\":" + jsonString(id) + "}");
    }
    if (request.path == "/api/build/delete" && request.method == "POST") {
        const string id = trim(parameter(request.form, "id"));
        if (id.empty()) return apiError(400, "Build ID is required.");
        string error;
        if (!deleteBuild(id, error)) {
            return apiError(buildErrorStatus(error), error);
        }
        return apiSuccess("{\"id\":" + jsonString(id) + "}");
    }
    if (request.path == "/api/build/share" && request.method == "POST") {
        const string id = trim(parameter(request.form, "id"));
        const string recipient = trim(parameter(request.form, "to"));
        if (id.empty() || recipient.empty()) {
            return apiError(400, "Build ID and recipient username are required.");
        }
        if (adminAccountAvailable &&
            recipient == configuredAdminUsername) {
            return apiError(400, "Builds cannot be shared with admin accounts.");
        }
        string error;
        if (!shareBuild(id, recipient, error)) {
            return apiError(buildErrorStatus(error), error);
        }
        return apiSuccess("{\"sharedWith\":" + jsonString(recipient) + "}");
    }
    if (request.path == "/api/build/copy" && request.method == "POST") {
        const string id = trim(parameter(request.form, "id"));
        if (id.empty()) return apiError(400, "Build ID is required.");
        string newBuildId;
        string error;
        if (!copySharedBuild(id, newBuildId, error)) {
            return apiError(buildErrorStatus(error), error);
        }
        return apiSuccess("{\"id\":" + jsonString(newBuildId) + "}", 201);
    }

    return apiError(404, "Unknown saved-build endpoint.");
}

bool requireAdmin(const HttpRequest& request, HttpResponse& error) {
    if (!adminAccountAvailable) {
        error = apiError(
            503, "Admin access is disabled; configure "
                 "PARTSCOUT_ADMIN_USERNAME for an existing account.");
        return false;
    }
    const string token = bearerToken(request);
    const auto session = findSession(token);
    if (session == sessions.end() ||
        session->username != configuredAdminUsername) {
        error = apiError(403, "Valid admin credentials are required.");
        return false;
    }
    return true;
}

string sessionJson(const string& token, const string& username) {
    const int role = adminAccountAvailable &&
                             username == configuredAdminUsername
                         ? 1
                         : 0;
    return "{\"token\":" + jsonString(token) +
           ",\"username\":" + jsonString(username) +
           ",\"role\":" + to_string(role) + "}";
}

HttpResponse loginResponse(const vector<pair<string, string>>& form,
                           bool adminOnly) {
    const string username = parameter(form, "username");
    const string password = parameter(form, "password");
    if (username.empty() || password.empty()) {
        return apiError(400, "Username and password are required.");
    }
    if (adminOnly &&
        (!adminAccountAvailable || username != configuredAdminUsername)) {
        return apiError(401, "Invalid admin credentials.");
    }
    string token;
    if (!login(username, password, token)) {
        return apiError(401, adminOnly ? "Invalid admin credentials."
                                       : "Invalid username or password.");
    }
    if (adminOnly &&
        (!adminAccountAvailable || username != configuredAdminUsername)) {
        logout();
        return apiError(401, "Invalid admin credentials.");
    }
    const auto existing = findSession(token);
    if (existing == sessions.end()) {
        sessions.push_back({token, username});
    }
    return apiSuccess(sessionJson(token, username));
}

HttpResponse signUpResponse(const HttpRequest& request) {
    if (isAppLocked()) {
        return apiError(423, "App is currently locked by admin");
    }
    const string username = trim(parameter(request.form, "username"));
    const string password = parameter(request.form, "password");
    if (!configuredAdminUsername.empty() &&
        username == configuredAdminUsername && !usernameExists(username)) {
        return apiError(
            403, "Create the configured admin account before starting the web server.");
    }
    string message;
    if (!signUp(username, password, message)) {
        return apiError(400, message);
    }
    string token;
    if (!login(username, password, token)) {
        return apiError(500, "Account was created but could not be logged in.");
    }
    const auto existing = findSession(token);
    if (existing == sessions.end()) {
        sessions.push_back({token, username});
    }
    string data = sessionJson(token, username);
    if (!message.empty()) {
        data.pop_back();
        data += ",\"warning\":" + jsonString(message) + "}";
    }
    return apiSuccess(data);
}

string configJson(const AppConfig& config) {
    struct Setting {
        const char* name;
        int value;
        int minimum;
        int maximum;
    };
    const vector<Setting> settings = {
        {"SEARCH_LIMIT_X", config.SEARCH_LIMIT_X, 1, 10000},
        {"WINDOW_Y_MINUTES", config.WINDOW_Y_MINUTES, 1, 1440},
        {"MAX_RETAILER_SOURCES", config.MAX_RETAILER_SOURCES, 1, 100},
        {"MAX_RESULTS_PER_SEARCH", config.MAX_RESULTS_PER_SEARCH, 1, 10000},
        {"MAX_SAVED_BUILDS", config.MAX_SAVED_BUILDS, 1, 10000},
        {"PRICE_REFRESH_MINUTES", config.PRICE_REFRESH_MINUTES, 1, 100000},
        {"RETAILER_FETCHES_PER_MIN", config.RETAILER_FETCHES_PER_MIN, 1, 100000},
        {"MAX_PENDING_JOBS", config.MAX_PENDING_JOBS, 1, 100000},
        {"PRICE_HISTORY_DAYS", config.PRICE_HISTORY_DAYS, 1, 36500},
        {"APP_LOCKED", config.APP_LOCKED ? 1 : 0, 0, 1}
    };
    ostringstream output;
    output << '[';
    for (size_t index = 0; index < settings.size(); ++index) {
        if (index != 0) output << ',';
        output << "{\"name\":" << jsonString(settings[index].name)
               << ",\"min\":" << settings[index].minimum
               << ",\"max\":" << settings[index].maximum
               << ",\"value\":" << settings[index].value << '}';
    }
    output << ']';
    return output.str();
}

bool updateConfigFromForm(const vector<pair<string, string>>& form,
                          AppConfig& config,
                          string& error) {
    struct NumericSetting {
        const char* name;
        int* value;
        int minimum;
        int maximum;
    };
    const vector<NumericSetting> numericSettings = {
        {"SEARCH_LIMIT_X", &config.SEARCH_LIMIT_X, 1, 10000},
        {"WINDOW_Y_MINUTES", &config.WINDOW_Y_MINUTES, 1, 1440},
        {"MAX_RETAILER_SOURCES", &config.MAX_RETAILER_SOURCES, 1, 100},
        {"MAX_RESULTS_PER_SEARCH", &config.MAX_RESULTS_PER_SEARCH, 1, 10000},
        {"MAX_SAVED_BUILDS", &config.MAX_SAVED_BUILDS, 1, 10000},
        {"PRICE_REFRESH_MINUTES", &config.PRICE_REFRESH_MINUTES, 1, 100000},
        {"RETAILER_FETCHES_PER_MIN", &config.RETAILER_FETCHES_PER_MIN, 1, 100000},
        {"MAX_PENDING_JOBS", &config.MAX_PENDING_JOBS, 1, 100000},
        {"PRICE_HISTORY_DAYS", &config.PRICE_HISTORY_DAYS, 1, 36500}
    };
    for (const NumericSetting& setting : numericSettings) {
        if (!parseOptionalInteger(form, setting.name, *setting.value,
                                  setting.minimum, setting.maximum)) {
            error = string("Invalid value for ") + setting.name + ".";
            return false;
        }
    }
    if (hasParameter(form, "APP_LOCKED")) {
        int locked = 0;
        if (!parseInteger(parameter(form, "APP_LOCKED"), locked) ||
            (locked != 0 && locked != 1)) {
            error = "APP_LOCKED must be 0 or 1.";
            return false;
        }
        config.APP_LOCKED = locked != 0;
    }
    if (static_cast<size_t>(config.MAX_PENDING_JOBS) < getPendingJobs().size()) {
        error = "MAX_PENDING_JOBS cannot be smaller than the current queue.";
        return false;
    }
    error.clear();
    return true;
}

HttpResponse adminConfigUpdate(const HttpRequest& request) {
    AppConfig updated = getAppConfig();
    string error;
    if (!updateConfigFromForm(request.form, updated, error)) {
        return apiError(400, error);
    }
    if (!updateConfig(updated)) {
        return apiError(500, "Could not save data/config.bin.");
    }
    if (!initializeWorker()) {
        return apiError(500, "Settings were saved but the worker queue could not be resized.");
    }
    return apiSuccess(configJson(getAppConfig()));
}

HttpResponse offerCreate(const HttpRequest& request) {
    const string productId = parameter(request.form, "p");
    Product product;
    if (productId.empty() || !getProductById(productId, product)) {
        return apiError(404, "Part not found.");
    }
    int retailerIndex = 0;
    int price = 0;
    int inStock = 1;
    const string priceText = parameter(request.form, "price");
    if (priceText.empty()) {
        return apiError(
            501, "Automatic retailer price fetching is not implemented; enter a manual price.");
    }
    if (!parseInteger(parameter(request.form, "retailer", "0"),
                      retailerIndex) ||
        retailerIndex < 0 || retailerIndex >= 5 ||
        !parseInteger(priceText, price) || price < 500 || price > 5000000 ||
        !parseInteger(parameter(request.form, "inStock", "1"), inStock) ||
        (inStock != 0 && inStock != 1)) {
        return apiError(400, "Invalid retailer, price, or stock value.");
    }
    const string url = trim(parameter(request.form, "url"));
    if (url.compare(0, 7, "http://") != 0 &&
        url.compare(0, 8, "https://") != 0) {
        return apiError(400, "Offer URL must use http:// or https://.");
    }
    const string retailer = "Retailer " + to_string(retailerIndex);
    for (const Offer& current : getAllOffers()) {
        if (current.productID == productId &&
            current.retailer == retailer) {
            return apiError(409,
                            "This backend can add a new retailer offer but cannot edit an existing one.");
        }
    }
    Offer offer;
    offer.productID = productId;
    offer.retailer = retailer;
    offer.url = url;
    offer.pricePKR = price;
    offer.inStock = inStock == 1;
    if (!appendOffer(offer)) {
        return apiError(500, "Could not save the offer.");
    }
    return apiSuccess("{\"product\":" + jsonString(product.name) +
                      ",\"retailer\":" + jsonString(retailer) + "}", 201);
}

HttpResponse apiRoute(const HttpRequest& request) {
    if (request.path == "/api/categories" && request.method == "GET") {
        if (isAppLocked()) {
            return apiError(423, "App is currently locked by admin");
        }
        return categoriesResponse();
    }
    if (request.path == "/api/search" && request.method == "GET") {
        return searchResponse(request);
    }
    if (request.path == "/api/product" && request.method == "GET") {
        return productResponse(request);
    }
    if (request.path == "/api/history" && request.method == "GET") {
        return historyResponse(request);
    }
    if (request.path == "/api/deals" && request.method == "GET") {
        return dealsResponse(request);
    }
    if (request.path == "/api/compat" && request.method == "POST") {
        Build build;
        vector<string> slots;
        if (!buildFromSlots(parameter(request.form, "parts"), build, slots)) {
            return apiError(400, "Compatibility checks need exactly nine slots.");
        }
        vector<string> partIds = slots;
        for (string& id : partIds) {
            if (id == "-") id.clear();
        }
        const CompatibilitySummary compatibility =
            summarizeCompatibility(build);
        ostringstream output;
        output << "{\"parts\":[";
        for (size_t index = 0; index < partIds.size(); ++index) {
            if (index != 0) output << ',';
            output << partJson(partIds[index]);
        }
        output << "],\"totalRs\":" << selectedOffersTotal(slots)
               << ",\"rules\":" << compatibility.rulesJson
               << ",\"estimatedW\":" << compatibility.estimatedW
               << ",\"recommendedPsuW\":"
               << compatibility.recommendedPsuW << '}';
        return apiSuccess(output.str());
    }
    if (request.path == "/api/generate" && request.method == "POST") {
        return generateResponse(request);
    }
    if (request.path == "/api/auth/login" && request.method == "POST") {
        return loginResponse(request.form, false);
    }
    if (request.path == "/api/auth/signup" && request.method == "POST") {
        return signUpResponse(request);
    }
    if (request.path == "/api/auth/logout" && request.method == "POST") {
        const string token = bearerToken(request);
        const auto session = findSession(token);
        if (session != sessions.end()) {
            sessions.erase(session);
        }
        logout();
        return apiSuccess("{}");
    }
    if (request.path == "/api/admin/login" && request.method == "POST") {
        return loginResponse(request.form, true);
    }
    if (request.path.rfind("/api/admin/", 0) == 0) {
        HttpResponse authorizationError{};
        if (!requireAdmin(request, authorizationError)) {
            return authorizationError;
        }
        if (request.path == "/api/admin/config" &&
            request.method == "GET") {
            return apiSuccess(configJson(getAppConfig()));
        }
        if (request.path == "/api/admin/config" &&
            request.method == "POST") {
            return adminConfigUpdate(request);
        }
        if (request.path == "/api/admin/lock" &&
            request.method == "POST") {
            const string lockedText = parameter(request.form, "locked");
            int locked = 0;
            if (!parseInteger(lockedText, locked) ||
                (locked != 0 && locked != 1)) {
                return apiError(400, "locked must be 0 or 1.");
            }
            AppConfig updated = getAppConfig();
            updated.APP_LOCKED = locked != 0;
            if (!updateConfig(updated)) {
                return apiError(500, "Could not save data/config.bin.");
            }
            return apiSuccess(configJson(getAppConfig()));
        }
        if (request.path == "/api/admin/queue" &&
            request.method == "GET") {
            const vector<Job> jobs = getPendingJobs();
            ostringstream output;
            output << "{\"size\":" << jobs.size()
                   << ",\"limit\":" << getAppConfig().MAX_PENDING_JOBS
                   << ",\"capacity\":" << getAppConfig().MAX_PENDING_JOBS
                   << ",\"pending\":[";
            for (size_t index = 0; index < jobs.size(); ++index) {
                if (index != 0) output << ',';
                output << jsonString(jobs[index].type);
            }
            output << "]}";
            return apiSuccess(output.str());
        }
        if (request.path == "/api/admin/offer" &&
            request.method == "POST") {
            return offerCreate(request);
        }
        if (request.path == "/api/admin/refresh" ||
            request.path == "/api/admin/broken" ||
            request.path == "/api/admin/product") {
            return apiError(501, "This operation is not implemented by the current C++ backend.");
        }
        return apiError(404, "Unknown admin endpoint.");
    }
    if (request.path == "/api/builds" || request.path == "/api/build" ||
        request.path.rfind("/api/build/", 0) == 0 ||
        request.path == "/api/shared" ||
        request.path == "/api/alternatives") {
        return savedBuildRoute(request);
    }
    return apiError(404, "Unknown API endpoint.");
}

string contentTypeFor(const filesystem::path& path) {
    const string extension = lower(path.extension().string());
    if (extension == ".html") return "text/html; charset=utf-8";
    if (extension == ".css") return "text/css; charset=utf-8";
    if (extension == ".js") return "application/javascript; charset=utf-8";
    if (extension == ".svg") return "image/svg+xml";
    if (extension == ".json") return "application/json; charset=utf-8";
    if (extension == ".png") return "image/png";
    if (extension == ".jpg" || extension == ".jpeg") return "image/jpeg";
    return "application/octet-stream";
}

HttpResponse staticResponse(const HttpRequest& request) {
    if (request.method != "GET" && request.method != "HEAD") {
        return {405, "text/plain; charset=utf-8",
                "Method not allowed."};
    }
    string relativePath = request.path;
    if (relativePath == "/" || relativePath == "/index.html") {
        relativePath = "/browse.html";
    }
    if (relativePath.find('\\') != string::npos ||
        relativePath.find(':') != string::npos) {
        return {403, "text/plain; charset=utf-8", "Forbidden."};
    }

    filesystem::path relative;
    string segment;
    istringstream parts(relativePath);
    while (getline(parts, segment, '/')) {
        if (segment.empty()) continue;
        if (segment == "." || segment == "..") {
            return {403, "text/plain; charset=utf-8", "Forbidden."};
        }
        relative /= segment;
    }
    const filesystem::path file = filesystem::path("frontend") / relative;
    if (!filesystem::exists(file) || !filesystem::is_regular_file(file)) {
        return {404, "text/plain; charset=utf-8", "Not found."};
    }
    ifstream input(file, ios::binary);
    if (!input) {
        return {500, "text/plain; charset=utf-8",
                "Could not read frontend file."};
    }
    ostringstream contents;
    contents << input.rdbuf();
    if (!input.good() && !input.eof()) {
        return {500, "text/plain; charset=utf-8",
                "Could not read frontend file."};
    }
    return {200, contentTypeFor(file), contents.str()};
}

HttpResponse handleRequest(const HttpRequest& request) {
    if (request.path == "/health") {
        if (request.method == "GET") {
            return {200, "text/plain; charset=utf-8", "ok"};
        }
        return {405, "text/plain; charset=utf-8",
                "Method not allowed."};
    }
    if (request.path.rfind("/api/", 0) == 0) {
        logout();
        ApiUserContextReset contextReset;
        if (request.method != "GET" && request.method != "POST") {
            return apiError(405, "Method not allowed.");
        }
        const auto session = findSession(bearerToken(request));
        if (session != sessions.end()) {
            setCurrentUserForSession(session->username);
        }
        return apiRoute(request);
    }
    return staticResponse(request);
}

const char* reasonPhrase(int status) {
    switch (status) {
        case 200: return "OK";
        case 201: return "Created";
        case 400: return "Bad Request";
        case 401: return "Unauthorized";
        case 403: return "Forbidden";
        case 404: return "Not Found";
        case 405: return "Method Not Allowed";
        case 409: return "Conflict";
        case 422: return "Unprocessable Content";
        case 423: return "Locked";
        case 429: return "Too Many Requests";
        case 500: return "Internal Server Error";
        case 501: return "Not Implemented";
        case 503: return "Service Unavailable";
        default: return "Internal Server Error";
    }
}

bool sendAll(SocketHandle client, const string& data) {
    size_t sent = 0;
    while (sent < data.size()) {
        const size_t remaining = data.size() - sent;
        const int chunkSize = static_cast<int>(
            min(remaining, static_cast<size_t>(INT_MAX)));
        const int result = send(client, data.data() + sent, chunkSize, 0);
        if (result <= 0) {
            return false;
        }
        sent += static_cast<size_t>(result);
    }
    return true;
}

void sendResponse(SocketHandle client, const HttpResponse& response,
                  bool headOnly) {
    ostringstream headers;
    headers << "HTTP/1.1 " << response.status << ' '
            << reasonPhrase(response.status) << "\r\n"
            << "Content-Type: " << response.contentType << "\r\n"
            << "Content-Length: " << response.body.size() << "\r\n"
            << "Connection: close\r\n"
            << "X-Content-Type-Options: nosniff\r\n"
            << "Cache-Control: no-store\r\n\r\n";
    const string headerText = headers.str();
    if (!sendAll(client, headerText) ||
        (!headOnly && !sendAll(client, response.body))) {
        cerr << "Warning: failed to send an HTTP response.\n";
    }
}

}  // namespace

int main(int argc, char* argv[]) {
    unsigned short port = 8080;
    const char* portEnvironment = getenv("PORT");
    if (portEnvironment != nullptr && portEnvironment[0] != '\0') {
        int requestedPort = 0;
        if (!parseInteger(portEnvironment, requestedPort) ||
            requestedPort < 1 || requestedPort > 65535) {
            cerr << "PORT must be an integer from 1 to 65535.\n";
            return 2;
        }
        port = static_cast<unsigned short>(requestedPort);
    }
    if (argc > 1) {
        int requestedPort = 0;
        if (!parseInteger(argv[1], requestedPort) ||
            requestedPort < 1 || requestedPort > 65535) {
            cerr << "Usage: PartScoutServer.exe [port 1-65535]\n";
            return 2;
        }
        port = static_cast<unsigned short>(requestedPort);
    }

    if (!loadConfig()) {
        cerr << "Could not load or initialize data/config.bin\n";
        return 1;
    }
    if (!initializeWorker()) {
        cerr << "Could not initialize the worker queue from MAX_PENDING_JOBS\n";
        return 1;
    }
    if (!loadUsers()) {
        cerr << "Could not load data/users.bin\n";
        return 1;
    }
    if (!loadCatalogue()) {
        cerr << "Could not load catalogue data files.\n";
        return 1;
    }
    if (!loadSavedBuilds()) {
        cerr << "Could not load saved-build data files.\n";
        return 1;
    }
    if (!filesystem::exists("frontend") ||
        !filesystem::is_directory("frontend")) {
        cerr << "Run the server from the project root; frontend/ was not found.\n";
        return 1;
    }

    const char* adminEnvironment = getenv("PARTSCOUT_ADMIN_USERNAME");
    if (adminEnvironment != nullptr) {
        const string requestedAdminUsername = trim(adminEnvironment);
        if (!requestedAdminUsername.empty()) {
            configuredAdminUsername = requestedAdminUsername;
        }
    }
    // data/users.bin is not shipped, so create a missing admin account here.
    const char* adminPassword = getenv("PARTSCOUT_ADMIN_PASSWORD");
    if (adminPassword != nullptr && adminPassword[0] != '\0' &&
        !configuredAdminUsername.empty() &&
        !usernameExists(configuredAdminUsername)) {
        string message;
        if (!signUp(configuredAdminUsername, adminPassword, message)) {
            cerr << "Could not create the admin account: " << message << '\n';
            return 1;
        }
    }
    adminAccountAvailable = !configuredAdminUsername.empty() &&
                            usernameExists(configuredAdminUsername);
    if (!configuredAdminUsername.empty() && !adminAccountAvailable) {
        cerr << "Warning: PARTSCOUT_ADMIN_USERNAME is not an existing account; "
                "admin endpoints are disabled.\n";
    }

    if (!initializeSocketSubsystem()) {
        cerr << "Could not initialize the socket subsystem.\n";
        return 1;
    }
    SocketHandle server = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (server == INVALID_SOCKET_HANDLE) {
        cerr << "Could not create the HTTP server socket.\n";
        cleanupSocketSubsystem();
        return 1;
    }

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(port);
    address.sin_addr.s_addr = htonl(INADDR_ANY);
    if (bind(server, reinterpret_cast<sockaddr*>(&address),
             sizeof(address)) == SOCKET_ERROR_CODE) {
        cerr << "Could not bind to 0.0.0.0:" << port
             << " (the port may already be in use).\n";
        closeSocket(server);
        cleanupSocketSubsystem();
        return 1;
    }
    if (listen(server, SOMAXCONN) == SOCKET_ERROR_CODE) {
        cerr << "Could not listen for browser connections.\n";
        closeSocket(server);
        cleanupSocketSubsystem();
        return 1;
    }

    cout << "PartScout is serving the frontend on port " << port
         << ".\nPress Ctrl+C to stop.\n";
    for (;;) {
        SocketHandle client = accept(server, nullptr, nullptr);
        if (client == INVALID_SOCKET_HANDLE) {
            cerr << "Could not accept an HTTP connection.\n";
            continue;
        }
        HttpRequest request;
        if (!receiveRequest(client, request)) {
            sendResponse(client,
                         {400, "text/plain; charset=utf-8",
                          "Invalid or oversized HTTP request."},
                         false);
        } else {
            const HttpResponse response = handleRequest(request);
            sendResponse(client, response, request.method == "HEAD");
        }
        shutdown(client, SOCKET_SEND_SHUTDOWN);
        closeSocket(client);
    }

    closeSocket(server);
    cleanupSocketSubsystem();
    return 0;
}
