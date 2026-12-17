#pragma once

namespace studio {
// Three surface levels: application chrome, controls and inset work areas.
// Do not paint every QWidget: layout containers should inherit their surface.
inline constexpr const char* editorStyle = R"QSS(
QWidget { color: #dce4ec; }
QMainWindow, QDialog, QMenu, QDockWidget, QScrollArea, QWidget#StartPage,
QWidget#StartSurface, QFrame#CentralShell { background: #202b35; }
QMenuBar, QToolBar, QFrame#SceneHeader, QWidget#ToolRail, QWidget#LayerToolbar, QStatusBar {
    background: #1b252e; border: 0;
}
QMenuBar { padding: 2px 6px; border-bottom: 1px solid #34424e; }
QMenuBar::item { padding: 5px 9px; }
QMenuBar::item:selected, QMenu::item:selected { background: #394957; color: #ffffff; }
QMenu { border: 1px solid #435362; padding: 4px; }
QMenu::item { padding: 5px 28px 5px 14px; }
QToolBar#StudioHeader { background:#151f27; border-bottom: 1px solid #34424e; padding: 5px 10px; spacing: 6px; }
QToolBar#ModelContextBar { background:#25323e; border-bottom: 1px solid #3e4d59; padding: 4px 10px; spacing: 7px; }
QLabel#Brand { color: #e4ebf1; font-size: 11pt; font-weight: 700; padding-right: 8px; }
QLabel#ProjectHeading { color: #eff0f2; font-size: 10pt; font-weight: 600; }
QLabel#ProjectContext, QLabel#ContextInfo { color: #a8b7c4; font-size: 9pt; }
QLabel#MicroLabel { color: #a8b7c4; font-size: 9pt; }
QLabel#ContextTitle { color: #e0e3e7; font-size: 10pt; font-weight: 600; }
QFrame#SceneHeader, QWidget#LayerToolbar { border-bottom: 1px solid #34424e; }
QWidget#ToolRail { background: transparent; border: 0; }
QWidget#MaterialStrip { border-top: 1px solid #435362; }
QToolButton[materialSwatch="true"] { padding:3px; font-size:9pt; border:1px solid transparent; background:#25323e; }
QToolButton[materialSwatch="true"]:checked { border:1px solid #d69a60; background:#44372d; }
QToolButton[workspaceTab="true"], QToolButton[editorTool="true"] {
    background: transparent; border: 1px solid transparent; border-radius: 3px; padding: 6px 10px;
    color: #bdc3ca;
}
QToolButton[workspaceTab="true"]:hover, QToolButton[editorTool="true"]:hover { background: #343a40; color: white; }
QToolButton[workspaceTab="true"]:checked { background: #44372d; border-bottom: 2px solid #d69a60; color: #f1bc8c; }
QToolButton[editorTool="true"] { padding: 4px; }
QToolButton[editorTool="true"]:checked { background: #44372d; border-color: #9c7658; color: #f1bc8c; }
QDockWidget { color: #dce4ec; font-weight: 600; border: 0; }
QDockWidget::title { background: #283743; border-bottom: 1px solid #435362; padding: 8px 10px; }
QDockWidget::close-button, QDockWidget::float-button { border: none; }
QTabBar::tab { background: #1b252e; color: #a8b7c4; border: 1px solid #34424e; padding: 6px 10px; }
QTabBar::tab:selected { background: #202b35; color: #f1bc8c; border-top: 2px solid #d69a60; }
QSplitter::handle, QMainWindow::separator { background: #34444f; }
QSplitter::handle:horizontal, QMainWindow::separator:horizontal { width: 4px; }
QSplitter::handle:vertical, QMainWindow::separator:vertical { height: 4px; }
QSplitter::handle:hover, QMainWindow::separator:hover { background: #af8566; }
QTreeWidget, QListWidget { background: #19232c; border: 1px solid #33424f; outline: none; }
QTreeWidget { border:0; }
QTreeWidget::item { padding: 4px 3px; }
QListWidget::item { padding: 5px 8px; border-bottom: 1px solid #33424f; }
QTreeWidget::item:selected, QListWidget::item:selected { background: #4e392d; color: white; }
QTreeWidget::item:hover:!selected, QListWidget::item:hover:!selected { background: #303e4b; }
QLineEdit, QDoubleSpinBox, QSpinBox, QComboBox {
    background: #303e4b; color: #e4ebf1; border: 1px solid #435362; border-radius: 3px;
    padding: 5px 6px; selection-background-color: #8c6347;
}
QLineEdit:hover, QDoubleSpinBox:hover, QSpinBox:hover, QComboBox:hover { border-color: #708292; }
QLineEdit:focus, QDoubleSpinBox:focus, QSpinBox:focus, QComboBox:focus { border-color: #d69a60; }
QComboBox QAbstractItemView { background: #1b252e; selection-background-color: #6f503a; border: 1px solid #435362; }
QPushButton, QToolButton { background: #303e4b; color: #e2e5e9; border: 1px solid #435362; border-radius: 3px; padding: 6px 9px; }
QPushButton:hover, QToolButton:hover { background: #394957; border-color: #708292; }
QPushButton:pressed, QToolButton:pressed { background: #4c5d6c; }
QWidget:disabled { color: #747b82; }
QPushButton#PrimaryAction, QPushButton[primaryStartAction="true"] { color: #231b15; background: #d69a60; border-color: #d69a60; font-weight: 700; }
QPushButton#PrimaryAction:hover, QPushButton[primaryStartAction="true"]:hover { background: #f1bc8c; }
QGroupBox { border: 1px solid #34424e; border-radius: 3px; margin-top: 14px; padding: 10px 6px 6px; font-weight: 600; }
QGroupBox::title { subcontrol-origin: margin; left: 7px; padding: 0 5px; color: #dce4ec; }
QScrollArea { border: 0; }
QStatusBar { color: #a8b7c4; border-top: 1px solid #34424e; font-size: 9pt; }
QStatusBar::item { border: none; }
QLabel#InspectorHelp, QLabel#StartCardDescription, QLabel#StartExampleDescription { color: #a8b7c4; font-size: 9pt; }
QCheckBox { spacing: 6px; }
QScrollBar:vertical { background: #202b35; width: 10px; }
QScrollBar::handle:vertical { background: #4c5d6c; min-height: 24px; border-radius: 3px; }
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0px; }
QWidget#StartPage, QWidget#StartSurface { background:#171f28; }
QWidget#HomeSidebar { background:#202c36; border-right:1px solid #3b4b58; }
QLabel#HomeBrand { color:#edf1f6; font-size:14pt; font-weight:700; }
QLabel#HomeBrandSub { color:#aabcca; font-size:12pt; font-weight:600; }
QLabel#HomeVersion { color:#8fa4b3; font-size:9pt; }
QToolButton[homeNav="true"] { background:transparent; color:#d5e0e9; border:1px solid transparent; border-radius:3px; padding:10px 12px; text-align:left; font-size:11pt; }
QToolButton[homeNav="true"]:hover { background:#2f3d48; }
QToolButton[homeNav="true"]:checked { background:#493a2e; border-left:3px solid #d69a60; color:#f2c99e; }
QLabel#StartHeroTitle { color: #eff0f2; font-size: 22pt; font-weight: 700; }
QLabel#StartHeroSubtitle { color: #a8b7c4; font-size: 10pt; }
QLabel#StartSectionTitle { color: #dce4ec; font-size: 11pt; font-weight: 600; }
QFrame#StartCard { background:#202c36; border:1px solid #d69a60; border-left:3px solid #d69a60; border-radius:4px; }
QLabel#StartCardTitle { color: #eff0f2; font-size: 13pt; font-weight: 600; }
QPushButton[exampleCard="true"] { background:#202c36; text-align:left; padding:10px 12px; font-size:11pt; border:1px solid #405260; border-radius:4px; }
QPushButton[exampleCard="true"]:hover { background:#2b3b48; border-color:#d69a60; }
QListWidget#RecentProjectsList { padding: 3px; }
)QSS";
}
