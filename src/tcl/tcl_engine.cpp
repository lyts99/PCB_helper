#include "tcl_engine.h"
#include <cstring>
#include <iostream>

#if HAVE_TCL
#include <tcl.h>
#else
// Tcl 未安装时的占位定义
#ifndef TCL_OK
#define TCL_OK 0
#endif
#ifndef TCL_ERROR
#define TCL_ERROR 1
#endif
#ifndef TCL_LEAVE_ERR_MSG
#define TCL_LEAVE_ERR_MSG 0
#endif
#endif

namespace tcl {

TclEngine* TclEngine::instance_ = nullptr;

TclEngine::TclEngine() = default;

TclEngine::~TclEngine() {
    shutdown();
}

bool TclEngine::initialize() {
#if HAVE_TCL
    interp_ = Tcl_CreateInterp();
    if (!interp_) {
        error_ = "Failed to create Tcl interpreter";
        return false;
    }

    if (Tcl_Init(interp_) != TCL_OK) {
        error_ = Tcl_GetStringResult(interp_);
        return false;
    }

    instance_ = this;
    return true;
#else
    error_ = "Tcl support not compiled in";
    return false;
#endif
}

void TclEngine::shutdown() {
#if HAVE_TCL
    if (interp_) {
        Tcl_DeleteInterp(interp_);
        interp_ = nullptr;
    }
    instance_ = nullptr;
#endif
}

int TclEngine::eval(const std::string& script) {
#if HAVE_TCL
    if (!interp_) {
        error_ = "Tcl interpreter not initialized";
        return TCL_ERROR;
    }

    clearError();
    return_code_ = Tcl_Eval(interp_, script.c_str());
    handleTclResult(return_code_);

    return return_code_;
#else
    error_ = "Tcl support not compiled in";
    return TCL_ERROR;
#endif
}

int TclEngine::evalFile(const std::string& filepath) {
#if HAVE_TCL
    if (!interp_) {
        error_ = "Tcl interpreter not initialized";
        return TCL_ERROR;
    }

    clearError();
    return_code_ = Tcl_EvalFile(interp_, filepath.c_str());
    handleTclResult(return_code_);

    return return_code_;
#else
    error_ = "Tcl support not compiled in";
    return TCL_ERROR;
#endif
}

std::string TclEngine::getResult() const {
#if HAVE_TCL
    if (!interp_) return "";
    return Tcl_GetStringResult(interp_);
#else
    return "";
#endif
}

void TclEngine::handleTclResult(int code) {
#if HAVE_TCL
    if (code != TCL_OK) {
        error_ = Tcl_GetStringResult(interp_);
        error_info_ = Tcl_GetVar(interp_, "errorInfo", TCL_LEAVE_ERR_MSG);
    } else {
        result_ = Tcl_GetStringResult(interp_);
    }
#endif
}

bool TclEngine::setVar(const std::string& name, const std::string& value) {
#if HAVE_TCL
    if (!interp_) return false;
    Tcl_Obj* val = Tcl_NewStringObj(value.c_str(), -1);
    return Tcl_ObjSetVar2(interp_,
        Tcl_NewStringObj(name.c_str(), -1), nullptr, val, TCL_LEAVE_ERR_MSG) != nullptr;
#else
    return false;
#endif
}

std::string TclEngine::getVar(const std::string& name) {
#if HAVE_TCL
    if (!interp_) return "";
    Tcl_Obj* val = Tcl_ObjGetVar2(interp_,
        Tcl_NewStringObj(name.c_str(), -1), nullptr, TCL_LEAVE_ERR_MSG);
    return val ? Tcl_GetString(val) : "";
#else
    return "";
#endif
}

bool TclEngine::unsetVar(const std::string& name) {
#if HAVE_TCL
    if (!interp_) return false;
    return Tcl_UnsetVar(interp_, name.c_str(), TCL_LEAVE_ERR_MSG) == TCL_OK;
#else
    return false;
#endif
}

#if HAVE_TCL
static int CommandWrapper(ClientData clientData, Tcl_Interp* interp,
                           int objc, Tcl_Obj* const objv[]) {
    auto* engine = TclEngine::instance_;
    if (!engine) return TCL_ERROR;

    // 获取命令名和参数
    std::vector<std::string> argv;
    for (int i = 0; i < objc; ++i) {
        argv.push_back(Tcl_GetString(objv[i]));
    }

    // 转换为C风格的argc/argv
    std::vector<const char*> c_argv;
    c_argv.reserve(argv.size());
    for (auto& s : argv) {
        c_argv.push_back(s.c_str());
    }

    // 这里需要查找并调用对应的命令处理函数
    // 简化实现：返回错误
    Tcl_SetResult(interp, const_cast<char*>("Command not found"), TCL_STATIC);
    return TCL_ERROR;
}
#endif

bool TclEngine::createCommand(const std::string& name, TclCommandFunc func) {
#if HAVE_TCL
    if (!interp_) return false;

    // 使用lambda包装
    struct CommandData {
        TclCommandFunc func;
    };

    auto* data = new CommandData{std::move(func)};

    return Tcl_CreateCommand(interp_, name.c_str(),
        [](ClientData clientData, Tcl_Interp* interp,
           int objc, Tcl_Obj* const objv[]) -> int {
            auto* data = static_cast<CommandData*>(clientData);
            std::vector<const char*> argv;
            for (int i = 0; i < objc; ++i) {
                argv.push_back(Tcl_GetString(objv[i]));
            }
            return data->func(objc, argv.data());
        },
        data,
        [](ClientData clientData) { delete static_cast<CommandData*>(clientData); }
    ) != nullptr;
#else
    return false;
#endif
}

bool TclEngine::deleteCommand(const std::string& name) {
#if HAVE_TCL
    if (!interp_) return false;
    Tcl_DeleteCommand(interp_, name.c_str());
    return true;
#else
    return false;
#endif
}

bool TclEngine::evalInNamespace(const std::string& ns, const std::string& script) {
#if HAVE_TCL
    if (!interp_) return false;
    std::string cmd = "namespace eval " + ns + " {" + script + "}";
    return eval(cmd) == TCL_OK;
#else
    return false;
#endif
}

bool TclEngine::loadLibrary(const std::string& library_path) {
#if HAVE_TCL
    if (!interp_) return false;
    return Tcl_LoadFile(interp_, library_path.c_str(), nullptr, 0, nullptr) == TCL_OK;
#else
    return false;
#endif
}

bool TclEngine::addSearchPath(const std::string& path) {
#if HAVE_TCL
    if (!interp_) return false;

    std::string cmd = "lappend auto_path {" + path + "}";
    return eval(cmd) == TCL_OK;
#else
    return false;
#endif
}

bool TclEngine::requirePackage(const std::string& package_name,
                                const std::string& version) {
#if HAVE_TCL
    if (!interp_) return false;

    std::string cmd = "package require " + package_name;
    if (!version.empty()) cmd += " " + version;

    return eval(cmd) == TCL_OK;
#else
    return false;
#endif
}

void TclEngine::clearError() {
    error_.clear();
    error_info_.clear();
    return_code_ = TCL_OK;
}

}  // namespace tcl
