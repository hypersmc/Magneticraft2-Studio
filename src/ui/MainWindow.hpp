#pragma once
#include "core/Project.hpp"
#include <QJsonObject>
#include <QImage>
#include <QMainWindow>
#include <QByteArray>
#include <QString>
#include <vector>
#include <map>

class QAction;
class QComboBox;
class QDoubleSpinBox;
class QLineEdit;
class QToolBar;
class QSpinBox;
class QTreeWidget;
class QCheckBox;
class QCloseEvent;
class QDockWidget;
class QLabel;
class QPushButton;
class QToolButton;
class QVBoxLayout;
class QHBoxLayout;
class QStackedWidget;

namespace studio {
class LayerCanvas;
class Viewport;
class UvEditor;
class UvFaceOverview;
class StartPage;
class AnimationWorkspace;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent=nullptr);
    void openPath(const QString& path);
    bool openOreWasherReference(); // Load bundled actual ore washer geometry for editor evaluation.
    void openExample(const QString& exampleId);
    void openHome();
    void resumeProject();
    bool isAtHome() const { return atHome_; }
    ProjectKind projectKind() const { return project_.kind; }
protected:
    void closeEvent(QCloseEvent* event) override;
private:
    void buildUI();
    void createMenus();
    void createInspector();
    void createTextureDock();
    void refreshTexturePanel();
    void importPngTexture();
    void importMinecraftAssetJar();
    void importMinecraftAssetFolder();
    void importTextureSource(const QString& source);
    void applyTextureToCube();
    void applyFaceTexture();
    void setAutoUv();
    void rotateUv();
    void flipUv(bool horizontal);
    void applyUvNumbers();
    void refreshAll();
    void refreshScene();
    void refreshInspector();
    void refreshPartTree();
    void refreshRolePalette();
    void updateTitle();
    void snapshot();
    void createNew();
    void createJavaBlock();
    void createMultiblock();
    void setupStartPage();
    void activateEditor(bool resuming=false);
    void updateNavigation();
    void rememberRecentProject(const QString& path);
    void loadRecentProjects();
    void save();
    void saveAs();
    bool saveTo(const QString& path);
    bool maybeSave();
    void openDialog();
    void exportDialog();
    void addPart();
    void duplicatePart();
    void removePart();
    void undo();
    void redo();
    void setSelected(int index);
    void applyInspector();
    void editCell(int x,int y,int z,const QString& role);
    void resizeDocument();
    void applyTransformDelta(double amount,char axis,char tool);
    void addDrawnBox(double x0,double z0,double x1,double z1);
    void switchWorkspace();
    void commitChanged();
    void importBlockModels();
    void inspectNativeMesh();
    void filterOutliner();
    void syncWorkspaceChrome();
    void resetWorkspaceLayout();
    void renameSelected();
    void addPrimitive(const QString& kind);

    QStackedWidget* centralStack_=nullptr;
    QWidget* editorSurface_=nullptr;
    StartPage* startPage_=nullptr;
    QByteArray editorLayoutState_;
    QAction* resumeAction_=nullptr;
    QAction* saveAction_=nullptr;
    QAction* saveAsAction_=nullptr;
    std::vector<QAction*> editorOnlyActions_;
    bool atHome_=false;
    bool hasDocument_=false;
    QStringList recentProjects_;
    Project project_;
    QJsonObject loadedJson_;
    QString filename_;
    bool dirty_=false;
    bool updating_=false;
    bool dragChanged_=false;
    bool uvDragChanged_=false;
    std::string uvImageKey_;
    QImage cachedUvImage_;
    // Geometry and runtime metadata are one editable Studio document. Use the
    // existing snapshot history for both, not a second animation undo stack.
    struct HistoryState { Project project; QJsonObject metadata; };
    std::vector<HistoryState> undo_,redo_;
    int selected_=-1;
    int layer_=0;
    Viewport* viewport_=nullptr;
    QWidget* toolRail_=nullptr;
    QHBoxLayout* railLayout_=nullptr;
    QLineEdit* outlinerSearch_=nullptr;
    QLabel* sceneTitle_=nullptr;
    QLabel* sceneInfo_=nullptr;
    QLabel* missingAssetsLabel_=nullptr;
    QLabel* projectHeading_=nullptr;
    QLabel* projectContext_=nullptr;
    QLabel* statusMetrics_=nullptr;
    QToolButton* workspaceBuild_=nullptr;
    QToolButton* workspaceModel_=nullptr;
    QToolButton* workspaceUV_=nullptr;
    QToolButton* workspaceAnimate_=nullptr;
    std::map<char,QToolButton*> railButtons_;
    bool uvWorkspace_=false;
    bool animateWorkspace_=false;
    AnimationWorkspace* animationPanel_=nullptr;
    LayerCanvas* layers_=nullptr;
    QWidget* materialStrip_=nullptr;
    std::map<std::string,QToolButton*> materialButtons_;
    QWidget* layerContainer_=nullptr;
    QWidget* inspectorPart_=nullptr;
    QWidget* inspectorTransform_=nullptr;
    QLabel* inspectorEmpty_=nullptr;
    QToolBar* modelToolbar_=nullptr;
    QTreeWidget* tree_=nullptr;
    QComboBox* role_=nullptr;
    QComboBox* material_=nullptr;
    QComboBox* mode_=nullptr;
    QCheckBox* ghost_=nullptr;
    QComboBox* tool_=nullptr;
    QComboBox* axis_=nullptr;
    QComboBox* snap_=nullptr;
    QComboBox* viewPreset_=nullptr;
    QDoubleSpinBox* workPlane_=nullptr;
    QDoubleSpinBox* drawHeight_=nullptr;
    QSpinBox* layerSpinner_=nullptr;
    QLineEdit* partName_=nullptr;
    QLineEdit* texture_=nullptr;
    QLineEdit* groupName_=nullptr;
    QDoubleSpinBox* from_[3]{};
    QDoubleSpinBox* to_[3]{};
    QDoubleSpinBox* angle_[3]{};
    QDoubleSpinBox* pivot_[3]{};
    QCheckBox* visible_=nullptr;
    QDockWidget* textureDock_=nullptr;
    UvEditor* uvCanvas_=nullptr;
    UvFaceOverview* uvFaceOverview_=nullptr;
    QWidget* uvWorkspacePanel_=nullptr;
    QComboBox* uvFace_=nullptr;
    QComboBox* uvTexture_=nullptr;
    QDoubleSpinBox* uvNumbers_[4]{};
    QLabel* textureInfo_=nullptr;
    QPushButton* applyTexture_=nullptr;
    QAction* undoAction_=nullptr;
    QAction* redoAction_=nullptr;
};

} // namespace studio
