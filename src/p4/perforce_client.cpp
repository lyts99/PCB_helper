#include "perforce_client.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <regex>
#include <sstream>

#if defined(_WIN32) || defined(_WIN64)
    #include <windows.h>
    #define POPEN _popen
    #define PCLOSE _pclose
#else
    #include <unistd.h>
    #define POPEN popen
    #define PCLOSE pclose
#endif

namespace p4 {

PerforceClient::PerforceClient() = default;

PerforceClient::PerforceClient(const std::string& workspace)
    : workspace_(workspace) {}

PerforceClient::~PerforceClient() {
    disconnect();
}

bool PerforceClient::setWorkspace(const std::string& workspace) {
    workspace_ = workspace;
    client_ = workspace;
    return true;
}

bool PerforceClient::connect() {
    if (connected_) return true;

    std::string cmd = buildCommand("info", {});
    last_output_ = execCommand(cmd);

    if (last_output_.find("User name:") != std::string::npos ||
        last_output_.find("Client name:") != std::string::npos) {
        connected_ = true;
        return true;
    }

    last_error_ = "Failed to connect to Perforce server";
    return false;
}

bool PerforceClient::disconnect() {
    connected_ = false;
    return true;
}

std::string PerforceClient::buildCommand(const std::string& subcmd,
                                         const std::vector<std::string>& args) const {
    std::ostringstream ss;
    ss << "p4 " << subcmd;

    if (!port_.empty()) ss << " -p " << port_;
    if (!user_.empty()) ss << " -u " << user_;
    if (!client_.empty()) ss << " -c " << client_;

    for (const auto& arg : args) {
        ss << " " << arg;
    }

    return ss.str();
}

std::string PerforceClient::execCommand(const std::string& cmd) {
    std::string result;

#if defined(_WIN32)
    std::unique_ptr<FILE, decltype(&_pclose)> pipe(_popen(cmd.c_str(), "r"), _pclose);
#else
    std::unique_ptr<FILE, decltype(&pclose)> pipe(popen(cmd.c_str(), "r"), pclose);
#endif

    if (!pipe) {
        last_error_ = "Failed to execute command: " + cmd;
        return "";
    }

    char buffer[4096];
    while (fgets(buffer, sizeof(buffer), pipe.get()) != nullptr) {
        result += buffer;
    }

    last_output_ = result;
    return result;
}

std::optional<WorkspaceInfo> PerforceClient::getWorkspaceInfo() {
    std::string output = execCommand(buildCommand("client", {"-o"}));
    if (output.empty()) return std::nullopt;

    WorkspaceInfo info;
    info.name = client_;

    std::regex root_regex(R"(Root:\s+(.+))");
    std::smatch match;
    if (std::regex_search(output, match, root_regex)) {
        info.root = match[1].str();
    }

    return info;
}

bool PerforceClient::addFile(const std::string& local_path) {
    if (!connected_ && !connect()) return false;
    std::string cmd = buildCommand("add", {local_path});
    std::string result = execCommand(cmd);
    return result.find("opened for add") != std::string::npos ||
           result.find("can't add existing file") != std::string::npos;
}

bool PerforceClient::editFile(const std::string& local_path) {
    if (!connected_ && !connect()) return false;
    std::string cmd = buildCommand("edit", {local_path});
    std::string result = execCommand(cmd);
    return result.find("opened for edit") != std::string::npos;
}

bool PerforceClient::deleteFile(const std::string& local_path) {
    if (!connected_ && !connect()) return false;
    std::string cmd = buildCommand("delete", {local_path});
    std::string result = execCommand(cmd);
    return result.find("opened for delete") != std::string::npos;
}

bool PerforceClient::revertFile(const std::string& local_path) {
    std::string cmd = buildCommand("revert", {"-a", local_path});
    std::string result = execCommand(cmd);
    return result.find("reverted") != std::string::npos ||
           result.find("was not changed") != std::string::npos;
}

bool PerforceClient::syncFile(const std::string& depot_path, int revision) {
    if (!connected_ && !connect()) return false;
    std::vector<std::string> args;
    if (revision > 0) {
        args.push_back("-q");
        args.push_back(depot_path + "#" + std::to_string(revision));
    } else {
        args.push_back("-q");
        args.push_back(depot_path);
    }
    std::string cmd = buildCommand("sync", args);
    std::string result = execCommand(cmd);
    return result.find("up-to-date") != std::string::npos ||
           result.find("synced") != std::string::npos ||
           result.empty();
}

std::vector<FileState> PerforceClient::getFileStates(
    const std::vector<std::string>& paths) {
    std::vector<FileState> states;

    std::string cmd = buildCommand("opened", paths);
    std::string output = execCommand(cmd);

    std::istringstream ss(output);
    std::string line;
    while (std::getline(ss, line)) {
        if (line.empty()) continue;

        FileState state;
        // 格式: //depot/path#revision - action type
        std::regex re(R"((//[^#]+)#(\d+) - (\w+)(?: by ([^@]+)@([^@]+))?)");
        std::smatch match;
        if (std::regex_match(line, match, re)) {
            state.depot_path = match[1].str();
            state.head_revision = std::stoi(match[2].str());

            std::string action = match[3].str();
            if (action == "add") state.status = FileStatus::Added;
            else if (action == "delete") state.status = FileStatus::Deleted;
            else if (action == "edit") state.status = FileStatus::Modified;
            else if (action == "branch") state.status = FileStatus::Branched;

            if (match.size() > 4 && match[4].matched) {
                state.lock_owner = match[5].str();
                state.locked = true;
            }
        }
        states.push_back(state);
    }

    return states;
}

bool PerforceClient::submitChanges(const std::string& description,
                                   const std::vector<std::string>& files) {
    if (!connected_ && !connect()) return false;

    // 先创建changelist
    std::string cmd = buildCommand("change", {"-o"});
    std::string change_template = execCommand(cmd);

    // 替换description行
    std::regex desc_regex(R"(Description:\s*\n\s*<enter description here>)");
    std::string change_spec = std::regex_replace(change_template, desc_regex,
        "Description:\n\t" + description + "\n");

    // 提交changelist
    cmd = buildCommand("submit", {"-i"});
    std::string result = execCommand(cmd);

    return result.find("Change") != std::string::npos &&
           result.find("submitted") != std::string::npos;
}

std::vector<FileRevision> PerforceClient::getFileLog(const std::string& depot_path,
                                                     int max_revisions) {
    std::vector<FileRevision> revisions;

    std::ostringstream args;
    args << "-m " << max_revisions << " " << depot_path;

    std::string cmd = buildCommand("filelog", {args.str()});
    std::string output = execCommand(cmd);

    std::istringstream ss(output);
    std::string line;
    while (std::getline(ss, line)) {
        if (line.empty()) continue;

        // 解析: //depot/path#revision change xxxx (type) on yyyy by user@client
        std::regex re(R"((//[^#]+)#(\d+) change (\d+) \((\w+)\) on ([\d/]+) by ([^@]+)@([^\s]+)(?:\s*'([^']*)')?)");
        std::smatch match;
        if (std::regex_search(line, match, re)) {
            FileRevision rev;
            rev.depot_path = match[1].str();
            rev.revision = std::stoi(match[2].str());
            rev.changelist = match[3].str();
            rev.date = match[5].str();
            rev.user = match[6].str();
            if (match.size() > 8 && match[8].matched) {
                rev.description = match[8].str();
            }
            revisions.push_back(rev);
        }
    }

    return revisions;
}

std::string PerforceClient::getFileContent(const std::string& depot_path,
                                          int revision) {
    std::vector<std::string> args;
    if (revision > 0) {
        args.push_back("-q");
        args.push_back(depot_path + "#" + std::to_string(revision) + ",#"
                     + std::to_string(revision));
    } else {
        args.push_back("-q");
        args.push_back(depot_path);
    }

    std::string cmd = buildCommand("print", args);
    return execCommand(cmd);
}

std::string PerforceClient::diff(const std::string& file_path) {
    std::string cmd = buildCommand("diff", {"-du", file_path});
    return execCommand(cmd);
}

std::string PerforceClient::diff2(const std::string& file1,
                                  const std::string& file2) {
    std::string cmd = buildCommand("diff2", {file1, file2});
    return execCommand(cmd);
}

bool PerforceClient::havePendingChanges() const {
    std::string cmd = buildCommand("opened", {});
    // buildCommand is const-safe, execCommand modifies state but is needed here
    std::string result = const_cast<PerforceClient*>(this)->execCommand(cmd);
    return !result.empty() && result.find("File(s) not opened") == std::string::npos;
}

bool PerforceClient::lockFile(const std::string& depot_path) {
    std::string cmd = buildCommand("lock", {depot_path});
    std::string result = execCommand(cmd);
    return result.find("locked") != std::string::npos;
}

bool PerforceClient::unlockFile(const std::string& depot_path) {
    std::string cmd = buildCommand("unlock", {depot_path});
    std::string result = execCommand(cmd);
    return result.find("unlocked") != std::string::npos ||
           result.find("not locked") != std::string::npos;
}

std::vector<std::string> PerforceClient::getOpenedFiles() {
    std::vector<std::string> files;
    std::string cmd = buildCommand("opened", {});
    std::string output = execCommand(cmd);

    std::istringstream ss(output);
    std::string line;
    while (std::getline(ss, line)) {
        if (line.empty() || line.find("File(s) not opened") != std::string::npos)
            continue;

        // 提取文件路径
        std::regex re(R"((//[^#]+)#\d+)");
        std::smatch match;
        if (std::regex_search(line, match, re)) {
            files.push_back(match[1].str());
        }
    }
    return files;
}

void PerforceClient::setPort(const std::string& port) {
    port_ = port;
}

void PerforceClient::setUser(const std::string& user) {
    user_ = user;
}

void PerforceClient::setClient(const std::string& client) {
    client_ = client;
    workspace_ = client;
}

}  // namespace p4
