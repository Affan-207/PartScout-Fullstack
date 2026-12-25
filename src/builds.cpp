#include "bin_utils.h"
#include "ds.h"

#include <algorithm>
#include <cstring>
#include <filesystem>

using namespace std;

static const string BUILDS_FILE = "data/builds.bin";
static const string SHARES_FILE = "data/shares.bin";

static vector<Build> allBuilds;
static vector<Share> allShares;
static BuildUndoStack undoStack;

const string& getCurrentUser();
bool usernameExists(const string& username);
bool isAppLocked();
const AppConfig& getAppConfig();
bool submitAndProcessJob(const Job& job, string& resultMessage);

bool saveBuilds() {
    filesystem::create_directories("data");
    ofstream out(BUILDS_FILE, ios::binary | ios::trunc);
    if (!out) {
        return false;
    }

    writeVal(out, allBuilds.size());
    for (const Build& build : allBuilds) {
        writeString(out, build.buildID);
        writeString(out, build.ownerUsername);
        writeString(out, build.buildName);
        writeString(out, build.cpuID);
        writeString(out, build.moboID);
        writeString(out, build.ramID);
        writeString(out, build.gpuID);
        writeString(out, build.psuID);
        writeString(out, build.caseID);
    }
    return out.good();
}

bool saveShares() {
    filesystem::create_directories("data");
    ofstream out(SHARES_FILE, ios::binary | ios::trunc);
    if (!out) {
        return false;
    }

    writeVal(out, allShares.size());
    for (const Share& share : allShares) {
        writeString(out, share.buildID);
        writeString(out, share.sender);
        writeString(out, share.recipient);
    }
    return out.good();
}

bool loadBuilds() {
    ifstream in(BUILDS_FILE, ios::binary);
    allBuilds.clear();
    if (!in) {
        undoStack = BuildUndoStack();
        return true;
    }

    size_t count = 0;
    in.read(reinterpret_cast<char*>(&count), sizeof(count));
    if (!in) {
        allBuilds.clear();
        return false;
    }

    for (size_t i = 0; i < count; ++i) {
        Build build;
        build.buildID = readString(in);
        build.ownerUsername = readString(in);
        build.buildName = readString(in);
        build.cpuID = readString(in);
        build.moboID = readString(in);
        build.ramID = readString(in);
        build.gpuID = readString(in);
        build.psuID = readString(in);
        build.caseID = readString(in);
        if (!in) {
            allBuilds.clear();
            return false;
        }
        allBuilds.push_back(build);
    }
    undoStack = BuildUndoStack();
    return in.good();
}

bool loadShares() {
    ifstream in(SHARES_FILE, ios::binary);
    allShares.clear();
    if (!in) {
        return true;
    }

    size_t count = 0;
    in.read(reinterpret_cast<char*>(&count), sizeof(count));
    if (!in) {
        allShares.clear();
        return false;
    }

    for (size_t i = 0; i < count; ++i) {
        Share share;
        share.buildID = readString(in);
        share.sender = readString(in);
        share.recipient = readString(in);
        if (!in) {
            allShares.clear();
            return false;
        }
        allShares.push_back(share);
    }
    return in.good();
}

bool loadSavedBuilds() {
    return loadBuilds() && loadShares();
}

static bool findBuildById(const string& buildId, Build& build) {
    for (const Build& candidate : allBuilds) {
        if (candidate.buildID == buildId) {
            build = candidate;
            return true;
        }
    }
    return false;
}

bool getBuildById(const string& buildId, Build& build) {
    const string& viewer = getCurrentUser();
    if (viewer.empty() || !findBuildById(buildId, build)) {
        return false;
    }
    if (build.ownerUsername == viewer) {
        return true;
    }
    for (const Share& share : allShares) {
        if (share.buildID == buildId && share.recipient == viewer) {
            return true;
        }
    }
    return false;
}

vector<Build> getOwnedBuilds() {
    vector<Build> ownedBuilds;
    const string& owner = getCurrentUser();
    if (owner.empty()) {
        return ownedBuilds;
    }

    for (const Build& build : allBuilds) {
        if (build.ownerUsername == owner) {
            ownedBuilds.push_back(build);
        }
    }
    return ownedBuilds;
}

bool canUndoBuild(const string& buildId) {
    const string& owner = getCurrentUser();
    return !owner.empty() && !undoStack.empty() &&
           undoStack.top().ownerUsername == owner &&
           undoStack.top().buildID == buildId;
}

bool deleteBuild(const string& buildId, string& errorMessage) {
    if (isAppLocked()) {
        errorMessage = "App is currently locked by admin";
        return false;
    }

    const string& owner = getCurrentUser();
    if (owner.empty()) {
        errorMessage = "You must be logged in";
        return false;
    }

    const vector<Build> originalBuilds = allBuilds;
    const vector<Share> originalShares = allShares;
    const auto build = find_if(allBuilds.begin(), allBuilds.end(),
                               [&buildId](const Build& candidate) {
                                   return candidate.buildID == buildId;
                               });
    if (build == allBuilds.end()) {
        errorMessage = "Build not found";
        return false;
    }
    if (build->ownerUsername != owner) {
        errorMessage = "You can only delete your own build";
        return false;
    }

    allBuilds.erase(build);
    allShares.erase(remove_if(allShares.begin(), allShares.end(),
                              [&buildId](const Share& share) {
                                  return share.buildID == buildId;
                              }),
                    allShares.end());

    if (!saveBuilds() || !saveShares()) {
        allBuilds = originalBuilds;
        allShares = originalShares;
        if (!saveBuilds() || !saveShares()) {
            errorMessage =
                "Could not save build deletion or restore the previous data.";
        } else {
            errorMessage = "Could not save build deletion.";
        }
        return false;
    }

    errorMessage.clear();
    return true;
}

static void appendPayloadField(string& payload, const string& field) {
    size_t length = field.size();
    payload.append(reinterpret_cast<const char*>(&length), sizeof(length));
    payload.append(field);
}

static bool decodePayload(const string& payload,
                          size_t fieldCount,
                          vector<string>& fields) {
    fields.clear();
    fields.reserve(fieldCount);
    size_t offset = 0;

    for (size_t i = 0; i < fieldCount; ++i) {
        if (offset > payload.size() ||
            payload.size() - offset < sizeof(size_t)) {
            return false;
        }

        size_t length = 0;
        memcpy(&length, payload.data() + offset, sizeof(length));
        offset += sizeof(length);
        if (length > payload.size() - offset) {
            return false;
        }

        fields.push_back(payload.substr(offset, length));
        offset += length;
    }
    return offset == payload.size();
}

static string encodeBuild(const Build& build) {
    string payload;
    appendPayloadField(payload, build.buildID);
    appendPayloadField(payload, build.buildName);
    appendPayloadField(payload, build.cpuID);
    appendPayloadField(payload, build.moboID);
    appendPayloadField(payload, build.ramID);
    appendPayloadField(payload, build.gpuID);
    appendPayloadField(payload, build.psuID);
    appendPayloadField(payload, build.caseID);
    return payload;
}

static Build decodeBuild(const vector<string>& fields,
                         const string& ownerUsername) {
    Build build;
    build.buildID = fields[0];
    build.ownerUsername = ownerUsername;
    build.buildName = fields[1];
    build.cpuID = fields[2];
    build.moboID = fields[3];
    build.ramID = fields[4];
    build.gpuID = fields[5];
    build.psuID = fields[6];
    build.caseID = fields[7];
    return build;
}

static bool savedBuildLimitReached(const string& owner) {
    const int limit = getAppConfig().MAX_SAVED_BUILDS;
    if (limit <= 0) {
        return true;
    }

    const size_t ownedBuildCount = static_cast<size_t>(count_if(
        allBuilds.begin(), allBuilds.end(),
        [&owner](const Build& build) {
            return build.ownerUsername == owner;
        }));
    return ownedBuildCount >= static_cast<size_t>(limit);
}

static bool executeSaveBuild(const string& owner,
                             const Build& build,
                             string& errorMessage) {
    if (isAppLocked()) {
        errorMessage = "App is currently locked by admin";
        return false;
    }
    if (owner.empty()) {
        errorMessage = "You must be logged in";
        return false;
    }
    if (build.buildID.empty()) {
        errorMessage = "Build ID cannot be empty";
        return false;
    }
    for (const Build& existing : allBuilds) {
        if (existing.buildID == build.buildID) {
            errorMessage = "Build ID already exists";
            return false;
        }
    }
    if (savedBuildLimitReached(owner)) {
        errorMessage = "You have reached the maximum number of saved builds.";
        return false;
    }

    Build savedBuild = build;
    savedBuild.ownerUsername = owner;
    allBuilds.push_back(savedBuild);
    if (!saveBuilds()) {
        allBuilds.pop_back();
        errorMessage = "Could not save build";
        return false;
    }
    errorMessage.clear();
    return true;
}

bool saveBuild(const Build& build, string& errorMessage) {
    const string& owner = getCurrentUser();
    if (owner.empty()) {
        errorMessage = "You must be logged in";
        return false;
    }

    Job job{"SAVE_BUILD", owner, encodeBuild(build)};
    return submitAndProcessJob(job, errorMessage);
}

static bool executeEditBuild(const string& owner,
                             const string& buildId,
                             const Build& updatedBuild,
                             string& errorMessage) {
    if (isAppLocked()) {
        errorMessage = "App is currently locked by admin";
        return false;
    }
    if (owner.empty()) {
        errorMessage = "You must be logged in";
        return false;
    }

    for (size_t i = 0; i < allBuilds.size(); ++i) {
        if (allBuilds[i].buildID != buildId) {
            continue;
        }
        if (allBuilds[i].ownerUsername != owner) {
            errorMessage = "You can only edit your own build";
            return false;
        }

        undoStack.push(allBuilds[i]);
        Build replacement = updatedBuild;
        replacement.buildID = buildId;
        replacement.ownerUsername = owner;
        allBuilds[i] = replacement;
        if (!saveBuilds()) {
            allBuilds[i] = undoStack.top();
            undoStack.pop();
            errorMessage = "Could not save build edit";
            return false;
        }
        errorMessage.clear();
        return true;
    }

    errorMessage = "Build not found";
    return false;
}

bool editBuild(const string& buildId,
               const Build& updatedBuild,
               string& errorMessage) {
    const string& owner = getCurrentUser();
    if (owner.empty()) {
        errorMessage = "You must be logged in";
        return false;
    }

    Build queuedBuild = updatedBuild;
    queuedBuild.buildID = buildId;
    Job job{"EDIT_BUILD", owner, encodeBuild(queuedBuild)};
    return submitAndProcessJob(job, errorMessage);
}

static bool executeUndoBuild(const string& owner, string& errorMessage) {
    if (isAppLocked()) {
        errorMessage = "App is currently locked by admin";
        return false;
    }
    if (owner.empty()) {
        errorMessage = "You must be logged in";
        return false;
    }
    if (undoStack.empty()) {
        errorMessage = "Nothing to undo";
        return false;
    }

    Build previous = undoStack.top();
    if (previous.ownerUsername != owner) {
        errorMessage = "No pending edit to undo for this user";
        return false;
    }
    undoStack.pop();

    for (size_t i = 0; i < allBuilds.size(); ++i) {
        if (allBuilds[i].buildID != previous.buildID ||
            allBuilds[i].ownerUsername != owner) {
            continue;
        }

        Build current = allBuilds[i];
        allBuilds[i] = previous;
        if (!saveBuilds()) {
            allBuilds[i] = current;
            undoStack.push(previous);
            errorMessage = "Could not save undo";
            return false;
        }
        errorMessage.clear();
        return true;
    }

    undoStack.push(previous);
    errorMessage = "Build not found";
    return false;
}

bool undoLastBuildEdit(string& errorMessage) {
    const string& owner = getCurrentUser();
    if (owner.empty()) {
        errorMessage = "You must be logged in";
        return false;
    }
    Job job{"UNDO_BUILD", owner, ""};
    return submitAndProcessJob(job, errorMessage);
}

bool undoLastBuildEdit(const string& buildId, string& errorMessage) {
    if (!canUndoBuild(buildId)) {
        errorMessage = "No pending edit to undo for this build";
        return false;
    }
    return undoLastBuildEdit(errorMessage);
}

static bool executeShareBuild(const string& sender,
                              const string& buildId,
                              const string& recipient,
                              string& errorMessage) {
    if (isAppLocked()) {
        errorMessage = "App is currently locked by admin";
        return false;
    }
    if (sender.empty()) {
        errorMessage = "You must be logged in";
        return false;
    }
    if (recipient.empty()) {
        errorMessage = "Recipient cannot be empty";
        return false;
    }
    if (!usernameExists(recipient)) {
        errorMessage = "Recipient does not exist";
        return false;
    }
    if (recipient == sender) {
        errorMessage = "Cannot share a build with yourself";
        return false;
    }

    Build build;
    if (!findBuildById(buildId, build)) {
        errorMessage = "Build not found";
        return false;
    }
    if (build.ownerUsername != sender) {
        errorMessage = "You can only share your own build";
        return false;
    }
    for (const Share& existing : allShares) {
        if (existing.buildID == buildId &&
            existing.sender == sender &&
            existing.recipient == recipient) {
            errorMessage = "Build is already shared with this recipient";
            return false;
        }
    }

    allShares.push_back({buildId, sender, recipient});
    if (!saveShares()) {
        allShares.pop_back();
        errorMessage = "Could not save share";
        return false;
    }
    errorMessage.clear();
    return true;
}

bool shareBuild(const string& buildId,
                const string& recipient,
                string& errorMessage) {
    const string& sender = getCurrentUser();
    if (sender.empty()) {
        errorMessage = "You must be logged in";
        return false;
    }

    string payload;
    appendPayloadField(payload, buildId);
    appendPayloadField(payload, recipient);
    Job job{"SHARE_BUILD", sender, payload};
    return submitAndProcessJob(job, errorMessage);
}

vector<Share> getSharedBuildsForCurrentUser() {
    vector<Share> received;
    const string& recipient = getCurrentUser();
    if (recipient.empty()) {
        return received;
    }

    for (const Share& share : allShares) {
        if (share.recipient == recipient) {
            received.push_back(share);
        }
    }
    return received;
}

static bool executeCopyBuild(const string& recipient,
                             const string& sourceBuildId,
                             const string& newBuildId,
                             string& errorMessage) {
    if (isAppLocked()) {
        errorMessage = "App is currently locked by admin";
        return false;
    }
    if (recipient.empty()) {
        errorMessage = "You must be logged in";
        return false;
    }

    bool wasShared = false;
    for (const Share& share : allShares) {
        if (share.buildID == sourceBuildId &&
            share.recipient == recipient) {
            wasShared = true;
            break;
        }
    }
    if (!wasShared) {
        errorMessage = "Shared build not found";
        return false;
    }

    Build source;
    if (!findBuildById(sourceBuildId, source)) {
        errorMessage = "Shared build not found";
        return false;
    }
    Build existing;
    if (findBuildById(newBuildId, existing)) {
        errorMessage = "Copy build ID already exists";
        return false;
    }
    if (savedBuildLimitReached(recipient)) {
        errorMessage = "You have reached the maximum number of saved builds.";
        return false;
    }

    Build copy = source;
    copy.buildID = newBuildId;
    copy.ownerUsername = recipient;
    allBuilds.push_back(copy);
    if (!saveBuilds()) {
        allBuilds.pop_back();
        errorMessage = "Could not copy shared build";
        return false;
    }
    errorMessage = newBuildId;
    return true;
}

bool copySharedBuild(const string& buildId,
                     string& newBuildId,
                     string& errorMessage) {
    const string& recipient = getCurrentUser();
    if (recipient.empty()) {
        errorMessage = "You must be logged in";
        return false;
    }

    string baseId = "COPY_" + buildId + "_" + recipient;
    newBuildId = baseId;
    Build existing;
    for (size_t suffix = 2; findBuildById(newBuildId, existing); ++suffix) {
        newBuildId = baseId + "_" + to_string(suffix);
    }

    string payload;
    appendPayloadField(payload, buildId);
    appendPayloadField(payload, newBuildId);
    Job job{"COPY_BUILD", recipient, payload};
    if (!submitAndProcessJob(job, errorMessage)) {
        newBuildId.clear();
        return false;
    }
    errorMessage.clear();
    return true;
}

bool processBuildJob(const Job& job, string& resultMessage) {
    vector<string> fields;
    if (job.type == "SAVE_BUILD") {
        if (!decodePayload(job.payload, 8, fields)) {
            resultMessage = "Invalid save-build job payload";
            return false;
        }
        return executeSaveBuild(job.username,
                                decodeBuild(fields, job.username),
                                resultMessage);
    }
    if (job.type == "EDIT_BUILD") {
        if (!decodePayload(job.payload, 8, fields)) {
            resultMessage = "Invalid edit-build job payload";
            return false;
        }
        Build updatedBuild = decodeBuild(fields, job.username);
        return executeEditBuild(job.username,
                                updatedBuild.buildID,
                                updatedBuild,
                                resultMessage);
    }
    if (job.type == "UNDO_BUILD") {
        if (!job.payload.empty()) {
            resultMessage = "Invalid undo-build job payload";
            return false;
        }
        return executeUndoBuild(job.username, resultMessage);
    }
    if (job.type == "SHARE_BUILD") {
        if (!decodePayload(job.payload, 2, fields)) {
            resultMessage = "Invalid share-build job payload";
            return false;
        }
        return executeShareBuild(job.username,
                                 fields[0],
                                 fields[1],
                                 resultMessage);
    }
    if (job.type == "COPY_BUILD") {
        if (!decodePayload(job.payload, 2, fields)) {
            resultMessage = "Invalid copy-build job payload";
            return false;
        }
        return executeCopyBuild(job.username,
                                fields[0],
                                fields[1],
                                resultMessage);
    }

    resultMessage = "Unsupported build job type: " + job.type;
    return false;
}
