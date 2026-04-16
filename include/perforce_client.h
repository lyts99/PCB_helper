#pragma once
#include <string>
#include <vector>
#include <optional>

namespace p4 {

// 文件版本信息
struct FileRevision {
    int revision = 0;
    std::string changelist;
    std::string user;
    std::string date;
    std::string description;
    std::string depot_path;
    int file_size = 0;
};

// Perforce工作空间信息
struct WorkspaceInfo {
    std::string name;
    std::string root;
    std::string host;
    std::string stream;
};

// 文件状态
enum class FileStatus { Unchanged, Added, Deleted, Modified, Branched, Integrated };

// 单个文件的版本状态
struct FileState {
    std::string depot_path;
    std::string local_path;
    FileStatus status = FileStatus::Unchanged;
    int head_revision = 0;
    int have_revision = 0;
    bool locked = false;
    std::string lock_owner;
};

// Perforce客户端封装
class PerforceClient {
public:
    PerforceClient();
    explicit PerforceClient(const std::string& workspace);
    ~PerforceClient();

    // 连接管理
    bool setWorkspace(const std::string& workspace);
    bool connect();
    bool disconnect();
    bool isConnected() const { return connected_; }
    std::string getLastError() const { return last_error_; }

    // 工作空间信息
    std::optional<WorkspaceInfo> getWorkspaceInfo();

    // 文件操作
    bool addFile(const std::string& local_path);
    bool editFile(const std::string& local_path);
    bool deleteFile(const std::string& local_path);
    bool revertFile(const std::string& local_path);
    bool syncFile(const std::string& depot_path, int revision = 0);

    // 批量操作
    std::vector<FileState> getFileStates(const std::vector<std::string>& paths);
    bool submitChanges(const std::string& description,
                      const std::vector<std::string>& files = {});

    // 版本历史
    std::vector<FileRevision> getFileLog(const std::string& depot_path,
                                         int max_revisions = 10);
    std::string getFileContent(const std::string& depot_path, int revision = 0);

    // 差异比对
    std::string diff(const std::string& file_path);
    std::string diff2(const std::string& file1, const std::string& file2);
    bool havePendingChanges() const;

    // 文件锁
    bool lockFile(const std::string& depot_path);
    bool unlockFile(const std::string& depot_path);

    // 分支/流操作
    std::vector<std::string> getOpenedFiles();

    // 配置
    void setPort(const std::string& port);
    void setUser(const std::string& user);
    void setClient(const std::string& client);

private:
    std::string execCommand(const std::string& args);
    bool parseResponse(const std::string& output);
    std::string buildCommand(const std::string& subcmd,
                             const std::vector<std::string>& args = {}) const;

    std::string workspace_;
    std::string port_;
    std::string user_;
    std::string client_;
    bool connected_ = false;
    std::string last_error_;
    std::string last_output_;
};

}  // namespace p4
