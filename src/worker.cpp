#include "ds.h"

#include <ctime>
#include <iostream>
#include <mutex>

using namespace std;

static CircularQueue jobQueue;
static mutex jobQueueMutex;
static mutex workerMutex;
static HashTable<vector<time_t>> userRequestTimes(101);
static mutex requestTimesMutex;

const AppConfig& getAppConfig();
bool processBuildJob(const Job& job, string& resultMessage);

static bool synchronizeQueueCapacity() {
    const int configuredCapacity = getAppConfig().MAX_PENDING_JOBS;
    if (configuredCapacity <= 0) {
        return false;
    }
    return jobQueue.resize(static_cast<size_t>(configuredCapacity));
}

bool initializeWorker() {
    lock_guard<mutex> lock(jobQueueMutex);
    return synchronizeQueueCapacity();
}

bool allowRequest(const string& username, string& errorMessage) {
    if (username.empty()) {
        errorMessage.clear();
        return true;
    }

    lock_guard<mutex> lock(requestTimesMutex);
    const AppConfig& config = getAppConfig();
    if (config.SEARCH_LIMIT_X <= 0 || config.WINDOW_Y_MINUTES <= 0) {
        errorMessage = "Rate limit configuration is invalid";
        return false;
    }

    time_t now = time(nullptr);
    if (now == static_cast<time_t>(-1)) {
        errorMessage = "Could not read system clock";
        return false;
    }

    vector<time_t> timestamps;
    userRequestTimes.get(username, timestamps);

    time_t windowSeconds =
        static_cast<time_t>(config.WINDOW_Y_MINUTES) * 60;
    time_t windowStart = now - windowSeconds;
    vector<time_t> activeTimestamps;
    activeTimestamps.reserve(timestamps.size() + 1);
    for (time_t timestamp : timestamps) {
        if (timestamp >= windowStart) {
            activeTimestamps.push_back(timestamp);
        }
    }

    if (activeTimestamps.size() >=
        static_cast<size_t>(config.SEARCH_LIMIT_X)) {
        userRequestTimes.put(username, activeTimestamps);
        errorMessage = "Rate limit reached";
        return false;
    }

    activeTimestamps.push_back(now);
    userRequestTimes.put(username, activeTimestamps);
    errorMessage.clear();
    return true;
}

bool enqueueJob(const Job& job, string& errorMessage) {
    lock_guard<mutex> lock(jobQueueMutex);
    if (!synchronizeQueueCapacity()) {
        errorMessage = "Configured queue capacity is smaller than pending jobs";
        return false;
    }
    if (!jobQueue.enqueue(job)) {
        errorMessage = "Job queue is full";
        return false;
    }
    errorMessage.clear();
    return true;
}

vector<Job> getPendingJobs() {
    lock_guard<mutex> lock(jobQueueMutex);
    synchronizeQueueCapacity();
    return jobQueue.pendingJobs();
}

static bool processNextJob(string& output) {
    Job job;
    {
        lock_guard<mutex> lock(jobQueueMutex);
        if (!jobQueue.dequeue(job)) {
            return false;
        }
    }

    string message;
    bool success = false;
    if (job.type == "SAVE_BUILD" ||
        job.type == "EDIT_BUILD" ||
        job.type == "UNDO_BUILD" ||
        job.type == "SHARE_BUILD" ||
        job.type == "COPY_BUILD") {
        success = processBuildJob(job, message);
    } else if (job.type == "REFRESH_PRICES") {
        message = "Price refresh processing is not implemented yet";
    } else if (job.type == "SEARCH") {
        message = "Search requests are not processed by the write worker";
    } else {
        message = "Unsupported job type: " + job.type;
    }

    output = job.type + ": ";
    if (success) {
        output += message.empty() ? "completed" : message;
    } else {
        output += "failed: " + message;
    }
    return success;
}

vector<string> runPendingJobs() {
    lock_guard<mutex> workerLock(workerMutex);
    vector<string> results;

    for (;;) {
        {
            lock_guard<mutex> queueLock(jobQueueMutex);
            if (jobQueue.empty()) {
                break;
            }
        }

        string output;
        processNextJob(output);
        results.push_back(output);
    }
    return results;
}

bool submitAndProcessJob(const Job& job, string& resultMessage) {
    lock_guard<mutex> workerLock(workerMutex);
    if (!enqueueJob(job, resultMessage)) {
        return false;
    }

    size_t jobsToProcess;
    {
        lock_guard<mutex> queueLock(jobQueueMutex);
        jobsToProcess = jobQueue.size();
    }

    bool submittedJobSucceeded = false;
    for (size_t i = 0; i < jobsToProcess; ++i) {
        string output;
        bool success = processNextJob(output);
        if (i + 1 == jobsToProcess) {
            submittedJobSucceeded = success;
            if (!success) {
                size_t separator = output.find(": ");
                resultMessage = separator == string::npos
                                    ? output
                                    : output.substr(separator + 2);
            } else if (job.type == "COPY_BUILD") {
                size_t separator = output.find(": ");
                resultMessage = separator == string::npos
                                    ? string()
                                    : output.substr(separator + 2);
            } else {
                resultMessage.clear();
            }
        } else if (!success) {
            cerr << output << "\n";
        }
    }
    return submittedJobSucceeded;
}
