#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTableWidget>
#include <QTextEdit>
#include <QPushButton>
#include <QSplitter>
#include <QTabWidget>
#include <QLabel>
#include <QStatusBar>
#include <QMenuBar>
#include <QToolBar>
#include <QDockWidget>
#include <QMap>
#include <QAction>
#include <QListWidget>
#include <QString>

#include <memory>

#include "gerber_view.h"

namespace pcb {
    class BomParser;
    class DfmEngine;
    class GerberParser;
}
namespace p4 {
    class PerforceClient;
}
namespace tcl {
    class TclEngine;
}

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow();

protected:
    void closeEvent(QCloseEvent* event) override;

private slots:
    // 文件操作
    void onBomImport();
    void onBomExport();
    void onGerberOpen();
    void onDrillFileOpen();
    void onScriptRun();
    void onScriptStop();

    // Perforce操作
    void onP4Connect();
    void onP4Sync();
    void onP4Submit();
    void onP4Diff();
    void onP4Status();
    void onP4Revert();
    void onP4DoConnect(const QString& port, const QString& user, const QString& workspace);

    // DFM检查
    void onRunDfmCheck();
    void onDfmExportReport();
    void onDfmLoadGerber();

    // Gerber预览相关
    void onToggleGrid();
    void onZoomChanged(qreal factor);
    void onGerberPositionChanged(double x, double y);

    // 视图操作
    void onZoomIn();
    void onZoomOut();
    void onFitToWindow();

    // 帮助
    void onAbout();

private:
    void setupUi();
    void createActions();
    void createMenus();
    void createToolBars();
    void createStatusBar();
    void createDockWidgets();

    void updateBomTable();
    void updateGerberView();
    void updateDfmResults();

    void logMessage(const QString& msg);
    void setBusy(bool busy);

    // UI组件
    QTabWidget* tab_widget_ = nullptr;
    QTableWidget* bom_table_ = nullptr;
    QWidget* gerber_view_widget_ = nullptr;
    GerberView* gerber_view_ = nullptr;
    QTextEdit* script_editor_ = nullptr;
    QTextEdit* script_output_ = nullptr;
    QTextEdit* log_widget_ = nullptr;
    QTextEdit* dfm_result_widget_ = nullptr;
    QLabel* status_label_ = nullptr;
    QLabel* file_info_label_ = nullptr;
    QLabel* gerber_coord_label_ = nullptr;
    QLabel* gerber_zoom_label_ = nullptr;
    QListWidget* p4_changes_list_ = nullptr;
    QLabel* p4_status_label_ = nullptr;
    QLineEdit* p4_port_edit_ = nullptr;
    QLineEdit* p4_user_edit_ = nullptr;
    QLineEdit* p4_workspace_edit_ = nullptr;
    QLabel* dfm_total_label_ = nullptr;
    QLabel* dfm_critical_label_ = nullptr;
    QLabel* dfm_major_label_ = nullptr;
    QLabel* dfm_minor_label_ = nullptr;
    QLabel* dfm_pass_rate_label_ = nullptr;

    // 核心组件
    std::unique_ptr<pcb::BomParser> bom_parser_;
    std::unique_ptr<pcb::DfmEngine> dfm_engine_;
    std::unique_ptr<p4::PerforceClient> p4_client_;
    std::unique_ptr<tcl::TclEngine> tcl_engine_;

    // 动作映射
    QMap<QString, QAction*> actions_;

    // 状态
    bool gerber_loaded_ = false;
    bool bom_loaded_ = false;
    bool p4_connected_ = false;
};

#endif  // MAINWINDOW_H
