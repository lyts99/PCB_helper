#include "mainwindow.h"
#include "gerber_view.h"
#include "bom_table_model.h"

#include <gerber_parser.h>
#include <bom_parser.h>
#include <dfm_engine.h>
#include <perforce_client.h>
#include <tcl_engine.h>

// TCL_OK 需要 tcl.h
#if HAVE_TCL
#include <tcl.h>
#else
#define TCL_OK 0
#define TCL_ERROR 1
#endif

#include <QFileDialog>
#include <QMessageBox>
#include <QInputDialog>
#include <QDialog>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QFormLayout>
#include <QHeaderView>
#include <QFileInfo>
#include <QDateTime>
#include <QMenuBar>
#include <QMenu>
#include <QAction>
#include <QToolBar>
#include <QStatusBar>
#include <QDockWidget>
#include <QSplitter>
#include <QTabWidget>
#include <QTextEdit>
#include <QLabel>
#include <QPushButton>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QCheckBox>
#include <QComboBox>
#include <QApplication>
#include <QCoreApplication>
#include <QStyleFactory>
#include <QLineEdit>

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
    , bom_parser_(std::make_unique<pcb::BomParser>())
    , dfm_engine_(std::make_unique<pcb::DfmEngine>())
    , p4_client_(std::make_unique<p4::PerforceClient>())
    , tcl_engine_(std::make_unique<tcl::TclEngine>())
{
    setupUi();
    createActions();
    createMenus();
    createToolBars();
    createStatusBar();
    createDockWidgets();

    tcl_engine_->initialize();
    logMessage("PCB-Assistant 已启动");
}

MainWindow::~MainWindow() {
    tcl_engine_->shutdown();
}

void MainWindow::setupUi() {
    setWindowTitle("PCB-Assistant v1.0.0");
    setMinimumSize(1200, 800);
    resize(1400, 900);

    // 主Tab控件
    tab_widget_ = new QTabWidget(this);

    // ========== BOM管理Tab ==========
    QWidget* bom_tab = new QWidget;
    QVBoxLayout* bom_layout = new QVBoxLayout(bom_tab);

    bom_table_ = new QTableWidget;
    bom_table_->setColumnCount(8);
    bom_table_->setHorizontalHeaderLabels({
        "选择", "位号", "描述", "数量", "封装", "厂商编号", "供应商编号", "备注"
    });
    bom_table_->horizontalHeader()->setStretchLastSection(true);
    bom_table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    bom_table_->setAlternatingRowColors(true);
    bom_layout->addWidget(bom_table_);

    tab_widget_->addTab(bom_tab, "BOM管理");

    // ========== Gerber预览Tab ==========
    gerber_view_widget_ = new QWidget;
    QVBoxLayout* gerber_layout = new QVBoxLayout(gerber_view_widget_);

    QHBoxLayout* gerber_btn_layout = new QHBoxLayout;
    QPushButton* zoom_in_btn = new QPushButton("放大");
    connect(zoom_in_btn, &QPushButton::clicked, this, &MainWindow::onZoomIn);
    QPushButton* zoom_out_btn = new QPushButton("缩小");
    connect(zoom_out_btn, &QPushButton::clicked, this, &MainWindow::onZoomOut);
    QPushButton* fit_btn = new QPushButton("适应窗口");
    connect(fit_btn, &QPushButton::clicked, this, &MainWindow::onFitToWindow);
    QPushButton* grid_toggle_btn = new QPushButton("切换网格");
    connect(grid_toggle_btn, &QPushButton::clicked, this, &MainWindow::onToggleGrid);
    gerber_btn_layout->addWidget(zoom_in_btn);
    gerber_btn_layout->addWidget(zoom_out_btn);
    gerber_btn_layout->addWidget(fit_btn);
    gerber_btn_layout->addWidget(grid_toggle_btn);
    gerber_btn_layout->addStretch();

    gerber_layout->addLayout(gerber_btn_layout);

    gerber_view_ = new GerberView;
    connect(gerber_view_, &GerberView::zoomChanged, this, &MainWindow::onZoomChanged);
    connect(gerber_view_, &GerberView::positionChanged, this, &MainWindow::onGerberPositionChanged);
    gerber_layout->addWidget(gerber_view_);

    QHBoxLayout* coord_layout = new QHBoxLayout;
    coord_layout->addWidget(new QLabel("坐标:"));
    gerber_coord_label_ = new QLabel("(0, 0)");
    coord_layout->addWidget(gerber_coord_label_);
    gerber_coord_label_->setMinimumWidth(150);
    coord_layout->addWidget(new QLabel("缩放:"));
    gerber_zoom_label_ = new QLabel("100%");
    coord_layout->addWidget(gerber_zoom_label_);
    gerber_zoom_label_->setMinimumWidth(80);
    coord_layout->addStretch();
    gerber_layout->addLayout(coord_layout);

    tab_widget_->addTab(gerber_view_widget_, "Gerber预览");

    // ========== DFM检查Tab ==========
    QWidget* dfm_tab = new QWidget;
    QVBoxLayout* dfm_layout = new QVBoxLayout(dfm_tab);

    // 规则配置面板
    QGroupBox* dfm_rule_group = new QGroupBox("DFM检查规则配置");
    QGridLayout* dfm_rule_layout = new QGridLayout(dfm_rule_group);

    // 第一行：基本规则
    dfm_rule_layout->addWidget(new QLabel("最小线宽 (mm):"), 0, 0);
    QDoubleSpinBox* line_width_spin = new QDoubleSpinBox;
    line_width_spin->setRange(0.01, 1.0);
    line_width_spin->setSingleStep(0.01);
    line_width_spin->setValue(0.15);
    line_width_spin->setObjectName("lineWidthSpin");
    dfm_rule_layout->addWidget(line_width_spin, 0, 1);

    dfm_rule_layout->addWidget(new QLabel("最小间距 (mm):"), 0, 2);
    QDoubleSpinBox* clearance_spin = new QDoubleSpinBox;
    clearance_spin->setRange(0.01, 1.0);
    clearance_spin->setSingleStep(0.01);
    clearance_spin->setValue(0.15);
    clearance_spin->setObjectName("clearanceSpin");
    dfm_rule_layout->addWidget(clearance_spin, 0, 3);

    dfm_rule_layout->addWidget(new QLabel("最小环形圈 (mm):"), 0, 4);
    QDoubleSpinBox* annular_spin = new QDoubleSpinBox;
    annular_spin->setRange(0.05, 0.5);
    annular_spin->setSingleStep(0.01);
    annular_spin->setValue(0.15);
    annular_spin->setObjectName("annularSpin");
    dfm_rule_layout->addWidget(annular_spin, 0, 5);

    // 第二行：更多规则
    dfm_rule_layout->addWidget(new QLabel("过孔直径 (mm):"), 1, 0);
    QDoubleSpinBox* via_dia_spin = new QDoubleSpinBox;
    via_dia_spin->setRange(0.2, 1.0);
    via_dia_spin->setSingleStep(0.05);
    via_dia_spin->setValue(0.3);
    via_dia_spin->setObjectName("viaDiaSpin");
    dfm_rule_layout->addWidget(via_dia_spin, 1, 1);

    dfm_rule_layout->addWidget(new QLabel("钻孔直径 (mm):"), 1, 2);
    QDoubleSpinBox* drill_dia_spin = new QDoubleSpinBox;
    drill_dia_spin->setRange(0.1, 0.8);
    drill_dia_spin->setSingleStep(0.01);
    drill_dia_spin->setValue(0.2);
    drill_dia_spin->setObjectName("drillDiaSpin");
    dfm_rule_layout->addWidget(drill_dia_spin, 1, 3);

    dfm_rule_layout->addWidget(new QLabel("阻焊桥 (mm):"), 1, 4);
    QDoubleSpinBox* mask_bridge_spin = new QDoubleSpinBox;
    mask_bridge_spin->setRange(0.05, 0.5);
    mask_bridge_spin->setSingleStep(0.01);
    mask_bridge_spin->setValue(0.1);
    mask_bridge_spin->setObjectName("maskBridgeSpin");
    dfm_rule_layout->addWidget(mask_bridge_spin, 1, 5);

    // 第三行：高级规则
    dfm_rule_layout->addWidget(new QLabel("过孔间距 (mm):"), 2, 0);
    QDoubleSpinBox* via_spacing_spin = new QDoubleSpinBox;
    via_spacing_spin->setRange(0.1, 1.0);
    via_spacing_spin->setSingleStep(0.01);
    via_spacing_spin->setValue(0.2);
    via_spacing_spin->setObjectName("viaSpacingSpin");
    dfm_rule_layout->addWidget(via_spacing_spin, 2, 1);

    dfm_rule_layout->addWidget(new QLabel("器件间距 (mm):"), 2, 2);
    QDoubleSpinBox* component_spacing_spin = new QDoubleSpinBox;
    component_spacing_spin->setRange(0.2, 2.0);
    component_spacing_spin->setSingleStep(0.1);
    component_spacing_spin->setValue(0.5);
    component_spacing_spin->setObjectName("componentSpacingSpin");
    dfm_rule_layout->addWidget(component_spacing_spin, 2, 3);

    dfm_rule_layout->addWidget(new QLabel("测试点间距 (mm):"), 2, 4);
    QDoubleSpinBox* testpoint_spacing_spin = new QDoubleSpinBox;
    testpoint_spacing_spin->setRange(0.5, 5.0);
    testpoint_spacing_spin->setSingleStep(0.1);
    testpoint_spacing_spin->setValue(1.0);
    testpoint_spacing_spin->setObjectName("testpointSpacingSpin");
    dfm_rule_layout->addWidget(testpoint_spacing_spin, 2, 5);

    // 第四行：按钮
    QPushButton* run_check_btn = new QPushButton("运行DFM检查");
    run_check_btn->setStyleSheet("QPushButton { background-color: #4CAF50; color: white; font-weight: bold; padding: 8px; }");
    connect(run_check_btn, &QPushButton::clicked, this, &MainWindow::onRunDfmCheck);
    dfm_rule_layout->addWidget(run_check_btn, 3, 0, 1, 2);

    QPushButton* dfm_load_btn = new QPushButton("加载Gerber");
    connect(dfm_load_btn, &QPushButton::clicked, this, &MainWindow::onDfmLoadGerber);
    dfm_rule_layout->addWidget(dfm_load_btn, 3, 2, 1, 2);

    QPushButton* dfm_export_btn = new QPushButton("导出报告");
    connect(dfm_export_btn, &QPushButton::clicked, this, &MainWindow::onDfmExportReport);
    dfm_rule_layout->addWidget(dfm_export_btn, 3, 4, 1, 2);

    dfm_layout->addWidget(dfm_rule_group);

    // 规则启用复选框
    QGroupBox* dfm_enable_group = new QGroupBox("启用的检查项");
    QGridLayout* dfm_enable_layout = new QGridLayout(dfm_enable_group);

    QStringList rule_names = {
        "MW01-最小线宽", "MC01-最小间距", "MA01-环形圈", "MS01-阻焊桥",
        "SK01-丝印线宽", "VD01-过孔直径", "DD01-钻孔直径", "CC01-铜皮到板边",
        "AC01-锐角", "PS01-焊盘尺寸", "VS01-过孔间距", "TA01-走线角度",
        "TP02-测试点间距", "CC02-器件间距", "PC01-引脚数量", "TL01-长度匹配",
        "TD01-泪滴缺失"
    };

    QVector<QCheckBox*> rule_checkboxes;
    for (int i = 0; i < rule_names.size() && i < 17; ++i) {
        QCheckBox* cb = new QCheckBox(rule_names[i]);
        cb->setChecked(true);
        cb->setObjectName(QString("rule_%1").arg(i));
        rule_checkboxes.append(cb);
        dfm_enable_layout->addWidget(cb, i / 4, i % 4);
    }
    dfm_layout->addWidget(dfm_enable_group);

    // 结果显示
    QSplitter* dfm_splitter = new QSplitter(Qt::Vertical);
    dfm_result_widget_ = new QTextEdit;
    dfm_result_widget_->setReadOnly(true);
    dfm_result_widget_->setFont(QFont("Consolas", 10));
    dfm_result_widget_->setStyleSheet("background-color: #1e1e1e; color: #d4d4d4;");

    QWidget* dfm_stats_widget = new QWidget;
    QHBoxLayout* dfm_stats_layout = new QHBoxLayout(dfm_stats_widget);
    dfm_stats_layout->addWidget(new QLabel("统计:"));
    dfm_total_label_ = new QLabel("总违规: 0");
    dfm_total_label_->setStyleSheet("font-weight: bold;");
    dfm_stats_layout->addWidget(dfm_total_label_);
    dfm_critical_label_ = new QLabel("严重: 0");
    dfm_critical_label_->setStyleSheet("color: red; font-weight: bold;");
    dfm_stats_layout->addWidget(dfm_critical_label_);
    dfm_major_label_ = new QLabel("主要: 0");
    dfm_major_label_->setStyleSheet("color: orange;");
    dfm_stats_layout->addWidget(dfm_major_label_);
    dfm_minor_label_ = new QLabel("次要: 0");
    dfm_minor_label_->setStyleSheet("color: green;");
    dfm_stats_layout->addWidget(dfm_minor_label_);
    dfm_pass_rate_label_ = new QLabel("通过率: 100%");
    dfm_pass_rate_label_->setStyleSheet("color: blue; font-weight: bold;");
    dfm_stats_layout->addWidget(dfm_pass_rate_label_);
    dfm_stats_layout->addStretch();

    dfm_splitter->addWidget(dfm_stats_widget);
    dfm_splitter->addWidget(dfm_result_widget_);
    dfm_splitter->setSizes({50, 300});
    dfm_layout->addWidget(dfm_splitter);

    tab_widget_->addTab(dfm_tab, "DFM检查");

    // ========== Tcl脚本Tab ==========
    QWidget* script_tab = new QWidget;
    QVBoxLayout* script_layout = new QVBoxLayout(script_tab);

    QHBoxLayout* script_btn_layout = new QHBoxLayout;
    QPushButton* run_script_btn = new QPushButton("运行脚本");
    connect(run_script_btn, &QPushButton::clicked, this, &MainWindow::onScriptRun);
    QPushButton* stop_script_btn = new QPushButton("停止");
    connect(stop_script_btn, &QPushButton::clicked, this, &MainWindow::onScriptStop);
    script_btn_layout->addWidget(run_script_btn);
    script_btn_layout->addWidget(stop_script_btn);
    script_btn_layout->addStretch();
    script_layout->addLayout(script_btn_layout);

    QSplitter* script_splitter = new QSplitter(Qt::Vertical);
    script_editor_ = new QTextEdit;
    script_editor_->setFont(QFont("Consolas", 10));
    script_editor_->setPlaceholderText(
        "# 在此编写Tcl脚本\n"
        "# 示例:\n"
        "# foreach item $bom_items {\n"
        "#     puts $item\n"
        "# }\n"
    );

    script_output_ = new QTextEdit;
    script_output_->setReadOnly(true);
    script_output_->setFont(QFont("Consolas", 10));

    script_splitter->addWidget(script_editor_);
    script_splitter->addWidget(script_output_);
    script_splitter->setSizes({300, 150});
    script_layout->addWidget(script_splitter);

    tab_widget_->addTab(script_tab, "Tcl脚本");

    // ========== 版本控制Tab ==========
    QWidget* p4_tab = new QWidget;
    QVBoxLayout* p4_layout = new QVBoxLayout(p4_tab);

    QGroupBox* p4_conn_group = new QGroupBox("Perforce连接");
    QFormLayout* p4_form = new QFormLayout(p4_conn_group);

    // 服务器地址
    QHBoxLayout* server_layout = new QHBoxLayout;
    p4_port_edit_ = new QLineEdit("1666");
    p4_port_edit_->setPlaceholderText("服务器端口 (如: 1666)");
    server_layout->addWidget(p4_port_edit_);
    server_layout->addWidget(new QLabel("(默认: 1666)"));
    p4_form->addRow("端口:", p4_port_edit_);

    // 用户名
    p4_user_edit_ = new QLineEdit;
    p4_user_edit_->setPlaceholderText("Perforce用户名");
    p4_form->addRow("用户名:", p4_user_edit_);

    // 工作空间名称
    p4_workspace_edit_ = new QLineEdit;
    p4_workspace_edit_->setPlaceholderText("Perforce工作空间名称 (Client)");
    p4_form->addRow("工作空间:", p4_workspace_edit_);

    // 连接状态
    p4_status_label_ = new QLabel("未连接");
    p4_status_label_->setStyleSheet("color: gray; font-weight: bold;");
    p4_form->addRow("状态:", p4_status_label_);

    // 连接按钮
    QHBoxLayout* p4_btn_layout = new QHBoxLayout;
    QPushButton* p4_connect_btn = new QPushButton("连接");
    connect(p4_connect_btn, &QPushButton::clicked, [=]() {
        onP4DoConnect(p4_port_edit_->text(), p4_user_edit_->text(), p4_workspace_edit_->text());
    });
    QPushButton* p4_disconnect_btn = new QPushButton("断开");
    connect(p4_disconnect_btn, &QPushButton::clicked, [=]() {
        p4_client_->disconnect();
        p4_connected_ = false;
        if (p4_status_label_) {
            p4_status_label_->setText("未连接");
            p4_status_label_->setStyleSheet("color: gray; font-weight: bold;");
        }
        logMessage("已断开Perforce连接");
    });
    p4_btn_layout->addWidget(p4_connect_btn);
    p4_btn_layout->addWidget(p4_disconnect_btn);
    p4_btn_layout->addStretch();
    p4_form->addRow("", p4_btn_layout);

    p4_layout->addWidget(p4_conn_group);

    // 操作按钮
    QGroupBox* p4_ops_group = new QGroupBox("版本控制操作");
    QHBoxLayout* p4_ops_layout = new QHBoxLayout(p4_ops_group);
    QPushButton* p4_sync_btn = new QPushButton("同步");
    connect(p4_sync_btn, &QPushButton::clicked, this, &MainWindow::onP4Sync);
    QPushButton* p4_submit_btn = new QPushButton("提交");
    connect(p4_submit_btn, &QPushButton::clicked, this, &MainWindow::onP4Submit);
    QPushButton* p4_diff_btn = new QPushButton("差异");
    connect(p4_diff_btn, &QPushButton::clicked, this, &MainWindow::onP4Diff);
    QPushButton* p4_status_btn = new QPushButton("状态");
    connect(p4_status_btn, &QPushButton::clicked, this, &MainWindow::onP4Status);
    QPushButton* p4_revert_btn = new QPushButton("还原");
    connect(p4_revert_btn, &QPushButton::clicked, this, &MainWindow::onP4Revert);
    p4_ops_layout->addWidget(p4_sync_btn);
    p4_ops_layout->addWidget(p4_submit_btn);
    p4_ops_layout->addWidget(p4_diff_btn);
    p4_ops_layout->addWidget(p4_status_btn);
    p4_ops_layout->addWidget(p4_revert_btn);
    p4_ops_layout->addStretch();
    p4_layout->addWidget(p4_ops_group);

    // 变更列表显示
    QGroupBox* p4_changes_group = new QGroupBox("待提交变更");
    QVBoxLayout* p4_changes_layout = new QVBoxLayout(p4_changes_group);
    p4_changes_list_ = new QListWidget;
    p4_changes_layout->addWidget(p4_changes_list_);
    p4_layout->addWidget(p4_changes_group);

    tab_widget_->addTab(p4_tab, "版本控制");

    setCentralWidget(tab_widget_);
}

void MainWindow::createActions() {
    // BOM操作
    QAction* bom_import_act = new QAction(QIcon::fromTheme("document-open"), "导入BOM", this);
    connect(bom_import_act, &QAction::triggered, this, &MainWindow::onBomImport);
    bom_import_act->setShortcut(QKeySequence::Open);

    QAction* bom_export_act = new QAction(QIcon::fromTheme("document-save"), "导出BOM", this);
    connect(bom_export_act, &QAction::triggered, this, &MainWindow::onBomExport);
    bom_export_act->setShortcut(QKeySequence::Save);

    // Gerber操作
    QAction* gerber_open_act = new QAction(QIcon::fromTheme("image-x-generic"), "打开Gerber", this);
    connect(gerber_open_act, &QAction::triggered, this, &MainWindow::onGerberOpen);

    QAction* drill_open_act = new QAction("打开钻孔文件", this);
    connect(drill_open_act, &QAction::triggered, this, &MainWindow::onDrillFileOpen);

    // 视图操作
    QAction* zoom_in_act = new QAction("放大", this);
    zoom_in_act->setShortcut(QKeySequence::ZoomIn);
    connect(zoom_in_act, &QAction::triggered, this, &MainWindow::onZoomIn);

    QAction* zoom_out_act = new QAction("缩小", this);
    zoom_out_act->setShortcut(QKeySequence::ZoomOut);
    connect(zoom_out_act, &QAction::triggered, this, &MainWindow::onZoomOut);

    QAction* fit_act = new QAction("适应窗口", this);
    connect(fit_act, &QAction::triggered, this, &MainWindow::onFitToWindow);

    // DFM
    QAction* dfm_check_act = new QAction("DFM检查", this);
    connect(dfm_check_act, &QAction::triggered, this, &MainWindow::onRunDfmCheck);

    QAction* dfm_export_act = new QAction("导出报告", this);
    connect(dfm_export_act, &QAction::triggered, this, &MainWindow::onDfmExportReport);

    // Perforce
    QAction* p4_connect_act = new QAction("连接", this);
    connect(p4_connect_act, &QAction::triggered, this, &MainWindow::onP4Connect);

    QAction* p4_sync_act = new QAction("同步", this);
    connect(p4_sync_act, &QAction::triggered, this, &MainWindow::onP4Sync);

    QAction* p4_submit_act = new QAction("提交", this);
    connect(p4_submit_act, &QAction::triggered, this, &MainWindow::onP4Submit);

    // 帮助
    QAction* about_act = new QAction("关于", this);
    connect(about_act, &QAction::triggered, this, &MainWindow::onAbout);

    // 存储供菜单和工具栏使用
    actions_["bom_import"] = bom_import_act;
    actions_["bom_export"] = bom_export_act;
    actions_["gerber_open"] = gerber_open_act;
    actions_["drill_open"] = drill_open_act;
    actions_["zoom_in"] = zoom_in_act;
    actions_["zoom_out"] = zoom_out_act;
    actions_["fit"] = fit_act;
    actions_["dfm_check"] = dfm_check_act;
    actions_["dfm_export"] = dfm_export_act;
    actions_["p4_connect"] = p4_connect_act;
    actions_["p4_sync"] = p4_sync_act;
    actions_["p4_submit"] = p4_submit_act;
    actions_["about"] = about_act;
}

void MainWindow::createMenus() {
    QMenuBar* menubar = new QMenuBar(this);
    setMenuBar(menubar);

    QMenu* file_menu = menubar->addMenu("文件");
    file_menu->addAction(actions_["bom_import"]);
    file_menu->addAction(actions_["bom_export"]);
    file_menu->addSeparator();
    file_menu->addAction(actions_["gerber_open"]);
    file_menu->addAction(actions_["drill_open"]);
    file_menu->addSeparator();
    file_menu->addAction("退出", this, &QWidget::close)->setShortcut(QKeySequence::Quit);
    file_menu->addSeparator();

    QMenu* view_menu = menubar->addMenu("视图");
    view_menu->addAction(actions_["zoom_in"]);
    view_menu->addAction(actions_["zoom_out"]);
    view_menu->addAction(actions_["fit"]);

    QMenu* tool_menu = menubar->addMenu("工具");
    tool_menu->addAction(actions_["dfm_check"]);
    tool_menu->addAction(actions_["dfm_export"]);

    QMenu* p4_menu = menubar->addMenu("版本控制");
    p4_menu->addAction(actions_["p4_connect"]);
    p4_menu->addAction(actions_["p4_sync"]);
    p4_menu->addAction(actions_["p4_submit"]);

    QMenu* help_menu = menubar->addMenu("帮助");
    help_menu->addAction(actions_["about"]);
}

void MainWindow::createToolBars() {
    QToolBar* main_toolbar = addToolBar("主工具栏");
    main_toolbar->setIconSize(QSize(20, 20));
    main_toolbar->addAction(actions_["bom_import"]);
    main_toolbar->addAction(actions_["bom_export"]);
    main_toolbar->addSeparator();
    main_toolbar->addAction(actions_["gerber_open"]);
    main_toolbar->addSeparator();
    main_toolbar->addAction(actions_["dfm_check"]);
    main_toolbar->addSeparator();
    main_toolbar->addAction(actions_["zoom_in"]);
    main_toolbar->addAction(actions_["zoom_out"]);

    // Gerber专用工具栏
    QToolBar* gerber_toolbar = addToolBar("Gerber预览");
    gerber_toolbar->addAction(actions_["gerber_open"]);
    gerber_toolbar->addSeparator();
    gerber_toolbar->addAction(actions_["zoom_in"]);
    gerber_toolbar->addAction(actions_["zoom_out"]);
    gerber_toolbar->addAction(actions_["fit"]);
}

void MainWindow::createStatusBar() {
    status_label_ = new QLabel("就绪");
    file_info_label_ = new QLabel("");
    statusBar()->addWidget(status_label_, 1);
    statusBar()->addPermanentWidget(file_info_label_, 2);
}

void MainWindow::createDockWidgets() {
    // 日志停靠窗口
    QDockWidget* log_dock = new QDockWidget("日志", this);
    log_dock->setAllowedAreas(Qt::BottomDockWidgetArea);
    log_widget_ = new QTextEdit;
    log_widget_->setReadOnly(true);
    log_widget_->setMaximumHeight(150);
    log_widget_->setFont(QFont("Consolas", 9));
    log_dock->setWidget(log_widget_);
    addDockWidget(Qt::BottomDockWidgetArea, log_dock);
}

void MainWindow::onBomImport() {
    QString filepath = QFileDialog::getOpenFileName(
        this, "导入BOM", "",
        "BOM文件 (*.csv *.xlsx *.xls);;所有文件 (*.*)");

    if (filepath.isEmpty()) return;

    if (bom_parser_->loadFile(filepath.toStdString())) {
        bom_loaded_ = true;
        updateBomTable();
        logMessage("BOM导入成功: " + filepath);
        status_label_->setText(QString("已加载 %1 条BOM记录")
            .arg(bom_parser_->getRowCount()));
    } else {
        QMessageBox::warning(this, "错误", "BOM文件解析失败");
        logMessage("BOM导入失败");
    }
}

void MainWindow::onBomExport() {
    QString filepath = QFileDialog::getSaveFileName(
        this, "导出BOM", "", "CSV文件 (*.csv)");

    if (filepath.isEmpty()) return;

    if (bom_parser_->exportCsv(filepath.toStdString())) {
        logMessage("BOM导出成功: " + filepath);
    } else {
        QMessageBox::warning(this, "错误", "BOM导出失败");
    }
}

void MainWindow::onGerberOpen() {
    QString filepath = QFileDialog::getOpenFileName(
        this, "打开Gerber", "",
        "Gerber文件 (*.gbr *.gtl *.gbl *.gts *.gbs *.gto *.gbo);;所有文件 (*.*)");

    if (filepath.isEmpty()) return;

    pcb::GerberParser parser(filepath.toStdString());
    if (parser.parse()) {
        gerber_loaded_ = true;

        // 加载到GerberView进行预览
        if (gerber_view_) {
            gerber_view_->loadGerber(parser.getResult());
        }

        logMessage(QString("Gerber加载成功: %1\n  图元数: %2  板框: %3x%4mm")
            .arg(filepath)
            .arg(parser.getLines().size())
            .arg(parser.getBoardWidth(), 0, 'f', 2)
            .arg(parser.getBoardHeight(), 0, 'f', 2));
        status_label_->setText(QString("Gerber已加载"));

        // 切换到Gerber预览Tab
        tab_widget_->setCurrentWidget(gerber_view_widget_);
    } else {
        QMessageBox::warning(this, "错误", "Gerber文件解析失败: " + QString::fromStdString(parser.getError()));
    }
}

void MainWindow::onDrillFileOpen() {
    QString filepath = QFileDialog::getOpenFileName(
        this, "打开钻孔文件", "",
        "钻孔文件 (*.drl *.DRL *.nc);;所有文件 (*.*)");

    if (filepath.isEmpty()) return;
    logMessage("钻孔文件已加载: " + filepath);
}

void MainWindow::onScriptRun() {
    QString script = script_editor_->toPlainText();
    if (script.isEmpty()) {
        QMessageBox::information(this, "提示", "请先输入脚本内容");
        return;
    }

    int result = tcl_engine_->eval(script.toStdString());
    QString output = QString::fromStdString(tcl_engine_->getResult());

    if (result == TCL_OK) {
        script_output_->append("> " + script.split('\n').first());
        script_output_->append(output);
        logMessage("脚本执行成功");
    } else {
        script_output_->append("> ERROR: " + QString::fromStdString(tcl_engine_->getError()));
        logMessage("脚本执行失败");
    }
}

void MainWindow::onScriptStop() {
    logMessage("脚本执行已停止");
}

void MainWindow::onP4DoConnect(const QString& port, const QString& user, const QString& workspace) {
    if (workspace.isEmpty()) {
        QMessageBox::warning(this, "错误", "工作空间名称不能为空");
        return;
    }

    // 设置连接参数
    p4_client_->setPort(port.toStdString());
    p4_client_->setUser(user.toStdString());
    p4_client_->setWorkspace(workspace.toStdString());

    if (p4_client_->connect()) {
        p4_connected_ = true;
        if (p4_status_label_) {
            p4_status_label_->setText(QString("已连接: %1").arg(workspace));
            p4_status_label_->setStyleSheet("color: green; font-weight: bold;");
        }
        logMessage(QString("Perforce连接成功: 工作空间=%1").arg(workspace));
        status_label_->setText("Perforce已连接");

        // 更新待提交变更列表
        onP4Status();
    } else {
        if (p4_status_label_) {
            p4_status_label_->setText("连接失败");
            p4_status_label_->setStyleSheet("color: red; font-weight: bold;");
        }
        QMessageBox::warning(this, "连接失败",
            QString::fromStdString(p4_client_->getLastError()));
        logMessage("Perforce连接失败: " + QString::fromStdString(p4_client_->getLastError()));
    }
}

void MainWindow::onP4Connect() {
    onP4DoConnect(p4_port_edit_->text(), p4_user_edit_->text(), p4_workspace_edit_->text());
}

void MainWindow::onP4Sync() {
    if (!p4_connected_) {
        QMessageBox::information(this, "提示", "请先连接Perforce");
        return;
    }
    logMessage("Perforce同步中...");
}

void MainWindow::onP4Submit() {
    if (!p4_connected_) {
        QMessageBox::information(this, "提示", "请先连接Perforce");
        return;
    }

    bool ok;
    QString desc = QInputDialog::getText(this, "提交变更",
        "变更描述:", QLineEdit::Normal, "代码更新", &ok);
    if (!ok) return;

    if (p4_client_->submitChanges(desc.toStdString())) {
        logMessage("提交成功");
    } else {
        QMessageBox::warning(this, "提交失败", "提交变更失败");
    }
}

void MainWindow::onP4Diff() {
    if (!p4_connected_) {
        QMessageBox::information(this, "提示", "请先连接Perforce");
        return;
    }
    logMessage("正在生成差异报告...");
}

void MainWindow::onP4Status() {
    if (!p4_connected_) {
        QMessageBox::information(this, "提示", "请先连接Perforce");
        return;
    }

    if (p4_changes_list_) {
        p4_changes_list_->clear();
    }

    auto files = p4_client_->getOpenedFiles();
    if (files.empty()) {
        if (p4_changes_list_) {
            p4_changes_list_->addItem("没有待提交的变更");
        }
        logMessage("没有待提交的变更");
    } else {
        for (const auto& file : files) {
            if (p4_changes_list_) {
                p4_changes_list_->addItem(QString::fromStdString(file));
            }
        }
        logMessage(QString("找到 %1 个待提交的变更").arg(files.size()));
    }
}

void MainWindow::onP4Revert() {
    if (!p4_connected_) {
        QMessageBox::information(this, "提示", "请先连接Perforce");
        return;
    }

    QMessageBox::StandardButton reply = QMessageBox::question(this, "确认",
        "确定要还原所有未提交的变更吗？",
        QMessageBox::Yes | QMessageBox::No);

    if (reply == QMessageBox::Yes) {
        auto files = p4_client_->getOpenedFiles();
        for (const auto& file : files) {
            p4_client_->revertFile(file);
        }
        onP4Status();
        logMessage("已还原所有未提交的变更");
    }
}

void MainWindow::onRunDfmCheck() {
    if (!gerber_loaded_) {
        QMessageBox::information(this, "提示", "请先加载Gerber文件");
        return;
    }
    logMessage("正在运行DFM检查...");
    auto violations = dfm_engine_->runAllChecks();

    // 更新统计信息
    auto stats = dfm_engine_->getStatistics();
    if (dfm_total_label_) dfm_total_label_->setText(QString("总违规: %1").arg(stats.total_violations));
    if (dfm_critical_label_) dfm_critical_label_->setText(QString("严重: %1").arg(stats.critical));
    if (dfm_major_label_) dfm_major_label_->setText(QString("主要: %1").arg(stats.major));
    if (dfm_minor_label_) dfm_minor_label_->setText(QString("次要: %1").arg(stats.minor));
    if (dfm_pass_rate_label_) dfm_pass_rate_label_->setText(QString("通过率: %1%").arg(stats.pass_rate, 0, 'f', 1));

    QString report = QString::fromStdString(dfm_engine_->generateReport());
    dfm_result_widget_->setPlainText(report);
    logMessage(QString("DFM检查完成: %1 个违规项").arg(violations.size()));
}

void MainWindow::onDfmLoadGerber() {
    QString filepath = QFileDialog::getOpenFileName(
        this, "加载Gerber文件进行DFM检查", "",
        "Gerber文件 (*.gbr *.gtl *.gbl *.gts *.gbs *.gto *.gbo);;所有文件 (*.*)");

    if (filepath.isEmpty()) return;

    pcb::GerberParser parser(filepath.toStdString());
    if (parser.parse()) {
        gerber_loaded_ = true;
        logMessage(QString("已加载Gerber用于DFM检查: %1").arg(filepath));

        // 加载到GerberView预览
        if (gerber_view_) {
            gerber_view_->loadGerber(parser.getResult());
        }
    } else {
        QMessageBox::warning(this, "错误", "Gerber文件解析失败");
    }
}

void MainWindow::onDfmExportReport() {
    QString filepath = QFileDialog::getSaveFileName(
        this, "导出DFM报告", "", "文本文件 (*.txt);;所有文件 (*.*)");
    if (filepath.isEmpty()) return;

    if (dfm_engine_->exportReport(filepath.toStdString())) {
        logMessage("DFM报告已导出: " + filepath);
    }
}

void MainWindow::onZoomIn() {
    if (gerber_view_) {
        gerber_view_->zoomIn();
        logMessage("放大视图");
    }
}
void MainWindow::onZoomOut() {
    if (gerber_view_) {
        gerber_view_->zoomOut();
        logMessage("缩小视图");
    }
}
void MainWindow::onFitToWindow() {
    if (gerber_view_) {
        gerber_view_->fitInView();
        logMessage("适应窗口");
    }
}
void MainWindow::onToggleGrid() {
    if (gerber_view_) {
        static bool grid_visible = true;
        grid_visible = !grid_visible;
        gerber_view_->setGridVisible(grid_visible);
        logMessage(grid_visible ? "网格已显示" : "网格已隐藏");
    }
}
void MainWindow::onZoomChanged(qreal factor) {
    if (gerber_zoom_label_) {
        gerber_zoom_label_->setText(QString("%1%").arg(factor * 100, 0, 'f', 0));
    }
}
void MainWindow::onGerberPositionChanged(double x, double y) {
    if (gerber_coord_label_) {
        gerber_coord_label_->setText(QString("(%1, %2)").arg(x, 0, 'f', 2).arg(y, 0, 'f', 2));
    }
}

void MainWindow::onAbout() {
    QMessageBox::about(this, "关于 PCB-Assistant",
        "<h3>PCB-Assistant v1.0.0</h3>"
        "<p>PCB工程设计与制造辅助工具</p>"
        "<p>功能：BOM管理 | Gerber预览 | DFM检查 | 版本控制 | 脚本自动化</p>"
        "<p>技术栈：C++17 | CMake | Qt5 | Tcl | Perforce</p>"
        "<p>&copy; 2025-2026</p>");
}

void MainWindow::updateBomTable() {
    if (!bom_loaded_) return;

    const auto& rows = bom_parser_->getRows();
    bom_table_->setRowCount(static_cast<int>(rows.size()));

    for (int i = 0; i < static_cast<int>(rows.size()); ++i) {
        const auto& row = rows[i];
        bom_table_->setItem(i, 1, new QTableWidgetItem(QString::fromStdString(row.designator)));
        bom_table_->setItem(i, 2, new QTableWidgetItem(QString::fromStdString(row.comment)));
        bom_table_->setItem(i, 3, new QTableWidgetItem(QString::fromStdString(row.quantity)));
        bom_table_->setItem(i, 4, new QTableWidgetItem(QString::fromStdString(row.footprint)));
        bom_table_->setItem(i, 5, new QTableWidgetItem(QString::fromStdString(row.mpn)));
        bom_table_->setItem(i, 6, new QTableWidgetItem(QString::fromStdString(row.spn)));
        bom_table_->setItem(i, 7, new QTableWidgetItem(QString::fromStdString(row.manufacturer)));
    }
}

void MainWindow::updateGerberView() {
    // Gerber视图更新逻辑
}

void MainWindow::updateDfmResults() {
    // DFM结果更新逻辑
}

void MainWindow::logMessage(const QString& msg) {
    QString timestamp = QDateTime::currentDateTime().toString("hh:mm:ss");
    log_widget_->append(QString("[%1] %2").arg(timestamp, msg));
}

void MainWindow::setBusy(bool busy) {
    setEnabled(!busy);
}

void MainWindow::closeEvent(QCloseEvent* event) {
    logMessage("PCB-Assistant 已关闭");
    event->accept();
}
