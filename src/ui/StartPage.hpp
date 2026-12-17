#pragma once

#include <QWidget>
#include <QStringList>

class QListWidget;
class QLabel;
class QFrame;
class QToolButton;

namespace studio {
struct Project;

// A real entry point, deliberately independent from the editing viewport.
// Example selection never changes a project until MainWindow has checked
// whether the current document contains unsaved edits.
class StartPage final : public QWidget {
    Q_OBJECT
public:
    explicit StartPage(QWidget* parent = nullptr);
    void showOverview();
    void setActivePreview(const Project& project);
    void setRecentProjects(const QStringList& paths);
    void setActiveProject(const QString& name,const QString& detail,bool available);

signals:
    void resumeProjectRequested();
    void createJavaBlockRequested();
    void createMultiblockRequested();
    void openProjectRequested();
    void exampleRequested(const QString& id);
    void recentProjectRequested(const QString& path);

private:
    void setSection(int section);
    int section_=0;
    bool activeAvailable_=false;
    QWidget* recentSection_=nullptr;
    QWidget* examplesSection_=nullptr;
    QLabel* heading_=nullptr;
    QLabel* activePreview_=nullptr;
    QToolButton* overviewButton_=nullptr;
    QListWidget* recentList_ = nullptr;
    QFrame* activeProjectCard_=nullptr;
    QLabel* activeProjectName_=nullptr;
    QLabel* activeProjectDetail_=nullptr;
};

} // namespace studio
