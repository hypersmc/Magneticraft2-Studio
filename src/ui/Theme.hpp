#pragma once

namespace studio {
// Three surface levels: application chrome, controls and inset work areas.
// Do not paint every QWidget: layout containers should inherit their surface.
inline constexpr const char* editorStyle = R"QSS(
QWidget { color: #d7dbe0; }
QMainWindow, QDialog, QMenu, QDockWidget, QScrollArea, QWidget#StartPage,
QWidget#StartSurface, QFrame#CentralShell { background: #222529; }
QMenuBar, QToolBar, QFrame#SceneHeader, QWidget#ToolRail, QWidget#LayerToolbar, QStatusBar {
    background: #292d31; border: 0;
}
QMenuBar { padding: 2px 6px; border-bottom: 1px solid #393d42; }
QMenuBar::item { padding: 5px 9px; }
QMenuBar::item:selected, QMenu::item:selected { background: #3b4147; color: #ffffff; }
QMenu { border: 1px solid #454b51; padding: 4px; }
QMenu::item { padding: 5px 28px 5px 14px; }
QToolBar#StudioHeader { border-bottom: 1px solid #3b3f44; padding: 5px 8px; spacing: 5px; }
QToolBar#ModelContextBar { border-bottom: 1px solid #3b3f44; padding: 4px 8px; spacing: 6px; }
QLabel#Brand { color: #e6ad7d; font-size: 11pt; font-weight: 700; padding-right: 8px; }
QLabel#ProjectHeading { color: #eff0f2; font-size: 10pt; font-weight: 600; }
QLabel#ProjectContext, QLabel#ContextInfo { color: #a4abb3; font-size: 9pt; }
QLabel#MicroLabel { color: #a4abb3; font-size: 9pt; }
QLabel#ContextTitle { color: #e0e3e7; font-size: 10pt; font-weight: 600; }
QFrame#SceneHeader, QWidget#LayerToolbar { border-bottom: 1px solid #3b3f44; }
QWidget#ToolRail { border-right: 1px solid #3b3f44; }
QToolButton[workspaceTab="true"], QToolButton[editorTool="true"] {
    background: transparent; border: 1px solid transparent; border-radius: 3px; padding: 6px 10px;
    color: #bdc3ca;
}
QToolButton[workspaceTab="true"]:hover, QToolButton[editorTool="true"]:hover { background: #343a40; color: white; }
QToolButton[workspaceTab="true"]:checked { background: #36302b; border-bottom: 2px solid #dfaa7c; color: #f0bf96; }
QToolButton[editorTool="true"]:checked { background: #39322c; border-color: #9c7658; color: #f0bf96; }
QDockWidget { color: #d7dbe0; font-weight: 600; border: 0; }
QDockWidget::title { background: #292d31; border-bottom: 1px solid #3b3f44; padding: 7px 8px; }
QDockWidget::close-button, QDockWidget::float-button { border: none; }
QTabBar::tab { background: #292d31; color: #a4abb3; border: 1px solid #3b3f44; padding: 6px 10px; }
QTabBar::tab:selected { background: #222529; color: #f0bf96; border-top: 2px solid #dfaa7c; }
QSplitter::handle, QMainWindow::separator { background: #3c4146; }
QSplitter::handle:horizontal, QMainWindow::separator:horizontal { width: 4px; }
QSplitter::handle:vertical, QMainWindow::separator:vertical { height: 4px; }
QSplitter::handle:hover, QMainWindow::separator:hover { background: #af8566; }
QTreeWidget, QListWidget { background: #1d2023; border: 1px solid #363a3e; outline: none; }
QTreeWidget::item, QListWidget::item { padding: 5px 4px; }
QTreeWidget::item:selected, QListWidget::item:selected { background: #4a3b30; color: white; }
QTreeWidget::item:hover:!selected, QListWidget::item:hover:!selected { background: #30353a; }
QLineEdit, QDoubleSpinBox, QSpinBox, QComboBox {
    background: #30353a; color: #e6e8eb; border: 1px solid #454b51; border-radius: 3px;
    padding: 5px 6px; selection-background-color: #8c6347;
}
QLineEdit:hover, QDoubleSpinBox:hover, QSpinBox:hover, QComboBox:hover { border-color: #70777e; }
QLineEdit:focus, QDoubleSpinBox:focus, QSpinBox:focus, QComboBox:focus { border-color: #dfaa7c; }
QComboBox QAbstractItemView { background: #292d31; selection-background-color: #6f503a; border: 1px solid #454b51; }
QPushButton, QToolButton { background: #30353a; color: #e2e5e9; border: 1px solid #454b51; border-radius: 3px; padding: 6px 9px; }
QPushButton:hover, QToolButton:hover { background: #3b4147; border-color: #70777e; }
QPushButton:pressed, QToolButton:pressed { background: #484f56; }
QWidget:disabled { color: #747b82; }
QPushButton#PrimaryAction, QPushButton[primaryStartAction="true"] { color: #231b15; background: #dfaa7c; border-color: #dfaa7c; font-weight: 700; }
QPushButton#PrimaryAction:hover, QPushButton[primaryStartAction="true"]:hover { background: #f0bf96; }
QGroupBox { border: 0; border-top: 1px solid #3b3f44; margin-top: 12px; padding: 8px 0 2px; font-weight: 600; }
QGroupBox::title { subcontrol-origin: margin; left: 0; padding: 0 6px 0 0; color: #d7dbe0; }
QScrollArea { border: 0; }
QStatusBar { color: #a4abb3; border-top: 1px solid #3b3f44; font-size: 9pt; }
QStatusBar::item { border: none; }
QLabel#InspectorHelp, QLabel#StartCardDescription, QLabel#StartExampleDescription { color: #a4abb3; font-size: 9pt; }
QCheckBox { spacing: 6px; }
QScrollBar:vertical { background: #222529; width: 10px; }
QScrollBar::handle:vertical { background: #484f56; min-height: 24px; border-radius: 3px; }
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0px; }
QLabel#StartHeroTitle { color: #eff0f2; font-size: 24pt; font-weight: 700; }
QLabel#StartHeroSubtitle { color: #a4abb3; font-size: 10pt; }
QLabel#StartSectionTitle { color: #d7dbe0; font-size: 11pt; font-weight: 600; }
QFrame#StartCard { background: #292d31; border: 1px solid #454b51; border-left: 3px solid #dfaa7c; border-radius: 3px; }
QLabel#StartCardTitle { color: #eff0f2; font-size: 13pt; font-weight: 600; }
QPushButton[startAction="true"] { text-align: left; padding: 10px 12px; }
QListWidget#RecentProjectsList { padding: 3px; }
)QSS";
}
