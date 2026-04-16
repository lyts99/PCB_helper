#pragma once
#include <string>
#include <vector>
#include <functional>
#include <memory>

// Tcl解释器前置声明
struct Tcl_Interp;

namespace tcl {

// Tcl命令注册函数类型
using TclCommandFunc = std::function<int(int argc, const char* argv[])>;

// Tcl引擎封装
class TclEngine {
public:
    TclEngine();
    ~TclEngine();

    // 初始化/销毁
    bool initialize();
    void shutdown();

    // 脚本执行
    int eval(const std::string& script);
    int evalFile(const std::string& filepath);

    // 结果获取
    std::string getResult() const;
    int getReturnCode() const { return return_code_; }
    std::string getError() const { return error_; }

    // 变量操作
    bool setVar(const std::string& name, const std::string& value);
    std::string getVar(const std::string& name);
    bool unsetVar(const std::string& name);

    // 命令注册（C++函数绑定到Tcl命令）
    bool createCommand(const std::string& name, TclCommandFunc func);
    bool deleteCommand(const std::string& name);

    // 命名空间
    bool evalInNamespace(const std::string& ns, const std::string& script);

    // 输出重定向回调
    using OutputCallback = std::function<void(const std::string&)>;
    void setOutputCallback(OutputCallback cb) { output_callback_ = std::move(cb); }

    // 加载Tcl脚本库
    bool loadLibrary(const std::string& library_path);

    // 路径操作
    bool addSearchPath(const std::string& path);

    // 包管理
    bool requirePackage(const std::string& package_name, const std::string& version = "");

    // 获取原始解释器指针（供高级用户使用）
    void* getInterp() { return interp_; }

    // 错误处理
    bool hasError() const { return !error_.empty(); }
    std::string getErrorInfo() const { return error_info_; }
    void clearError();

private:
    Tcl_Interp* interp_ = nullptr;
    int return_code_ = 0;
    std::string result_;
    std::string error_;
    std::string error_info_;
    OutputCallback output_callback_;
    std::vector<std::string> search_paths_;

    static TclEngine* instance_;  // 用于C回调中获取this指针
    void handleTclResult(int code);
};

// 辅助函数：创建绑定到C++ lambda的Tcl命令
template<typename F>
class TclCommand {
public:
    TclCommand(const std::string& name, F&& func)
        : name_(name), func_(std::forward<F>(func)) {}

    int call(int argc, const char* argv[]) {
        return func_(argc, argv);
    }

    const std::string& name() const { return name_; }

private:
    std::string name_;
    F func_;
};

}  // namespace tcl
