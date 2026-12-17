#include "ui/MainWindow.hpp"
#include "ui/Theme.hpp"
#include "ui/StartPage.hpp"
#include <QPushButton>
#include <QAction>
#include <QToolBar>
#include <QTabWidget>
#include "ui/Viewport.hpp"
#include "ui/UvFaceOverview.hpp"
#include "ui/UvEditor.hpp"
#include "ui/AnimationWorkspace.hpp"
#include "io/VisualContract.hpp"
#include "io/ProjectIO.hpp"
#include <QTemporaryDir>
#include <QDoubleSpinBox>
#include <QJsonObject>
#include <QJsonArray>
#include <QComboBox>
#include <QApplication>
#include <QToolButton>
#include <QLineEdit>
#include <QTreeWidget>
#include <QDockWidget>
#include <QSplitter>
#include <QListWidget>
#include <QTest>
#include <QTimer>
#include <QMessageBox>
#include <QDebug>
#include <cmath>

using namespace studio;
int main(int argc,char** argv){
    QApplication app(argc,argv);
    app.setStyleSheet(studio::editorStyle);
    bool unexpectedModal=false;
    QString unexpectedText;
    QTimer modalWatch;
    QObject::connect(&modalWatch,&QTimer::timeout,&app,[&](){
        if(auto* dialog=qobject_cast<QMessageBox*>(QApplication::activeModalWidget())){
            unexpectedModal=true;
            unexpectedText=dialog->windowTitle()+": "+dialog->text();
            qCritical().noquote()<<"Unexpected modal dialog in Studio UX test:"<<unexpectedText;
            dialog->reject();
        }
    });
    modalWatch.start(75);
    qInfo("UX CHECKPOINT: creating main window");
    MainWindow editor;
    editor.resize(1600,940);editor.show();
    QTest::qWait(240);
    auto* home=editor.findChild<StartPage*>("StartPage");
    if(!home || !editor.isAtHome() || !home->isVisible()){
        qCritical("Startup should show the native Start page");return 10;
    }
    auto* newJava=home->findChild<QPushButton*>("NewJavaBlockCard");
    auto* example=home->findChild<QPushButton*>("ExampleWorkshop");
    auto* washer=home->findChild<QPushButton*>("ExampleOreWasher");
    auto* sifter=home->findChild<QPushButton*>("ExampleSifter");
    auto* resume=home->findChild<QPushButton*>("ResumeProjectFromHome");
    if(!resume||resume->isVisible()){qCritical("No project should be resumable at startup");return 34;}
    if(!newJava||!example||!washer||!sifter){qCritical("Start page project and examples missing");return 11;}
    auto* recent=home->findChild<QListWidget*>("RecentProjectsList");
    auto* open=home->findChild<QPushButton*>("OpenProjectFromHome");
    if(!recent||!open||!recent->isVisible()||!open->isVisible()||
       recent->mapTo(&editor,QPoint(0,recent->height())).y()>editor.height()){
        qCritical("Project launcher must show Open and Recent without scrolling on a desktop");return 40;
    }
    auto* overviewNav=home->findChild<QToolButton*>("HomeOverview");
    auto* recentNav=home->findChild<QToolButton*>("HomeRecent");
    auto* examplesNav=home->findChild<QToolButton*>("HomeExamples");
    if(!overviewNav||!recentNav||!examplesNav||washer->icon().isNull()||example->icon().isNull()){
        qCritical("Project browser navigation or example previews missing");return 43;
    }
    examplesNav->click();QTest::qWait(50);
    if(recent->isVisible()||!example->isVisible())return 44;
    recentNav->click();QTest::qWait(50);
    if(!recent->isVisible()||example->isVisible())return 45;
    overviewNav->click();QTest::qWait(50);
    if(!recent->isVisible()||!example->isVisible())return 46;
    qInfo("UX CHECKPOINT: new Java block");
    newJava->click();QTest::qWait(250);
    if(editor.isAtHome()||editor.projectKind()!=ProjectKind::JavaBlock){
        qCritical("Java model card did not create the right project type");return 12;
    }
    editor.openHome();QTest::qWait(100);
    if(!editor.isAtHome()||!resume->isVisible()){qCritical("Home navigation failed");return 13;}
    resume->click();QTest::qWait(100);
    if(editor.isAtHome()||editor.projectKind()!=ProjectKind::JavaBlock){qCritical("Clean project did not resume");return 35;}
    editor.openHome();QTest::qWait(100);
    qInfo("UX CHECKPOINT: workshop example");
    example->click();QTest::qWait(600);
    if(editor.isAtHome()||editor.projectKind()!=ProjectKind::Multiblock){
        qCritical("Workshop example failed to open");return 14;
    }
    auto* build=editor.findChild<QToolButton*>("WorkspaceBuild");
    auto* model=editor.findChild<QToolButton*>("WorkspaceModel");
    auto* uv=editor.findChild<QToolButton*>("WorkspaceUV");
    auto* rail=editor.findChild<QWidget*>("ToolRail");
    auto* search=editor.findChild<QLineEdit*>("OutlinerSearch");
    auto* tree=editor.findChild<QTreeWidget*>("PartHierarchy");
    auto* viewport=editor.findChild<Viewport*>();
    if(!build||!model||!uv||!rail||!search||!tree||!viewport){qCritical("Editor redesign controls are missing");return 2;}
    if(!viewport->rendererReady()){qCritical("OpenGL renderer not initialized");return 3;}
    const auto headerPosition=model->mapToGlobal(QPoint(0,0));
    build->click();QTest::qWait(150);
    if(model->mapToGlobal(QPoint(0,0))!=headerPosition){qCritical("Global header moved in Build");return 36;}
    if(rail->isVisible() || !build->isChecked()){qCritical("Build workspace layout did not activate");return 4;}
    auto* snap=editor.findChild<QComboBox*>("SnapSelect");
    auto* camera=editor.findChild<QComboBox*>("CameraPreset");
    auto* layers=editor.findChild<QSplitter*>("MainViewportSplitter");
    auto* partDock=editor.findChild<QDockWidget*>("PartsDock");
    auto* propertyDock=editor.findChild<QDockWidget*>("PropertiesDock");
    if(!snap||!camera||!layers||!partDock||!propertyDock||
       snap->isVisible()||!camera->isVisible()||partDock->isVisible()||propertyDock->isVisible()||
       layers->orientation()!=Qt::Horizontal){
        qCritical("Build must expose the layer editor rather than disabled modeling controls");return 41;
    }
    auto* construction=editor.findChild<QWidget*>("ConstructionPanel");
    auto* palette=editor.findChild<QListWidget*>("ConstructionRolePalette");
    if(!construction||construction->width()>410||!palette||palette->count()<2){qCritical("Construction palette missing or oversized");return 44;}
    auto* brush=editor.findChild<QComboBox*>("ConstructionBrush");
    palette->setCurrentRow(0);
    if(!brush||brush->currentText()!="Air"){qCritical("Construction palette did not change brush");return 45;}
    model->click();QTest::qWait(150);
    auto* shade=editor.findChild<QComboBox*>("ViewportShading");
    if(!shade){qCritical("Viewport shading selector missing");return 46;}
    shade->setCurrentIndex(1);
    if(!viewport->solidPreview()){qCritical("Solid preview selection failed");return 47;}
    shade->setCurrentIndex(0);
    if(!snap->isVisible()||!partDock->isVisible()||layers->orientation()!=Qt::Vertical){
        qCritical("Model context was not restored after Build");return 42;
    }
    if(model->mapToGlobal(QPoint(0,0))!=headerPosition){qCritical("Global header moved in Model");return 37;}
    if(!rail->isVisible() || !model->isChecked() || model->icon().isNull()){qCritical("Model workspace tool rail missing");return 5;}
    search->setText("drum");QTest::qWait(30);
    bool drum=false;
    for(int i=0;i<tree->topLevelItemCount();i++){
       auto* group=tree->topLevelItem(i);
       for(int j=0;j<group->childCount();j++){
          auto* item=group->child(j);
          if(!item->isHidden() && item->text(0).contains("Drum",Qt::CaseInsensitive))drum=true;
          else if(!item->isHidden()){qCritical("Outliner search retained an unrelated part");return 6;}
       }
    }
    if(!drum){qCritical("Outliner search failed to find sample drum");return 7;}
    search->clear();
    // Select a model part before visiting the UV workspace. Its six faces
    // must be shown together, not only through a dropdown.
    for(int i=0;i<tree->topLevelItemCount();i++){
        auto* group=tree->topLevelItem(i);
        if(group->childCount()){
            tree->setCurrentItem(group->child(0));break;
        }
    }
    qInfo("UX CHECKPOINT: UV workspace");
    uv->click();QTest::qWait(250);
    if(model->mapToGlobal(QPoint(0,0))!=headerPosition){qCritical("Global header moved in UV");return 38;}
    auto* texture=editor.findChild<QDockWidget*>("TextureDock");
    auto* overview=editor.findChild<UvFaceOverview*>("UvFaceOverview");
    auto* atlas=editor.findChild<UvEditor*>("UvCanvas");
    auto* faceDropdown=editor.findChild<QComboBox*>("UvFaceSelect");
    auto* workspace=editor.findChild<QWidget*>("UVWorkspacePanel");
    if(!uv->isChecked() || !texture || !texture->isVisible() || !overview || !atlas
       || !faceDropdown || !workspace || !workspace->isVisible()){
        qCritical("Full six-face UV workspace not visible");return 8;
    }
    QTest::mouseClick(overview,Qt::LeftButton,Qt::NoModifier,overview->faceCenter(4).toPoint());
    if(faceDropdown->currentIndex()!=4 || overview->selectedFace()!=4){
        qCritical("Selecting the Up face in the overview did not activate its independent UV mapping");return 15;
    }
    if(viewport->width()<350 || viewport->width()<workspace->width()){qCritical("UV workspace squeezed the shared model viewport");return 43;}
    if(atlas->width()<260){qCritical("UV canvas is still constrained to a tiny dock");return 16;}
    if(argc>2 && !editor.grab().save(QString::fromLocal8Bit(argv[2]))){qCritical("Could not capture six-face UV workspace");return 17;}
    model->click();QTest::qWait(180);
    // Animate lives in the same editor and uses the same OpenGL viewport and
    // Studio project document. It must not create a second machine viewer.
    auto* animate=editor.findChild<QToolButton*>("WorkspaceAnimate");
    auto* animation=editor.findChild<AnimationWorkspace*>("AnimationWorkspacePanel");
    if(!animate||!animation){qCritical("Missing integrated Animate workspace");return 18;}
    qInfo("UX CHECKPOINT: opening Animate tab");
    animate->click();QTest::qWait(150);
    if(model->mapToGlobal(QPoint(0,0))!=headerPosition){qCritical("Global header moved in Animate");return 39;}
    if(!animate->isChecked()||!animation->isVisible()||!viewport->isVisible()){
        qCritical("Animate did not reuse the existing visible 3D viewport");return 19;
    }
    auto* machine=animation->findChild<QComboBox*>("AnimationMachine");
    auto* component=animation->findChild<QComboBox*>("AnimationComponent");
    auto* source=editor.findChild<QComboBox*>("AnimationPhysicalSource");
    auto* phase=animation->findChild<QDoubleSpinBox*>("AnimationRotationPhase");
    auto* addRotation=animation->findChild<QPushButton*>("AnimationApplyRotation");
    if(!machine||!component||!source||!phase||!addRotation)return 20;
    qInfo("UX CHECKPOINT: switching to Ore Washer");
    machine->setCurrentText("mechanical_ore_washer");
    QTest::qWait(120);
    if(source->findText("trommel")<0||source->findText("mechanical_input")>=0){
        qCritical("Ore Washer kept incorrect Grinder angle bindings");return 21;
    }
    component->setCurrentText("drum");
    // Regression: pressing Add with the "New rotation" selection must
    // update an existing target/condition track rather than create a
    // duplicate invalid 'always' driver and open a modal error.
    auto* rotationTracks=animation->findChild<QComboBox*>("AnimationRotationTrack");
    if(!rotationTracks)return 31;
    rotationTracks->setCurrentIndex(0);
    phase->setValue(45.0);
    qInfo("UX CHECKPOINT: editing rotation");
    addRotation->click();
    QTest::qWait(150);
    if(unexpectedModal){qCritical().noquote()<<unexpectedText;return 30;}
    QString error;
    const auto runtime=animation->metadata();
    if(!VisualContract::validatePair("mechanical_ore_washer",
         runtime.value("manifest").toObject(),runtime.value("scene").toObject(),error)){
        qCritical("Integrated rotation edit invalid: %s",qPrintable(error));return 22;
    }
    bool hasDrumRotation=false;
    const auto groups=runtime.value("scene").toObject().value("animations").toObject();
    for(auto it=groups.begin();it!=groups.end();++it)
        for(const auto& value:it.value().toObject().value("tracks").toArray()){
            const auto track=value.toObject();
            if(track.value("target")=="drum"&&track.value("property")=="rotation"&&
               std::abs(track.value("phase_degrees").toDouble()-45.0)<0.001)
                hasDrumRotation=true;
        }
    if(!hasDrumRotation){
        qCritical("Rotation edit was not applied to existing runtime scene");return 23;
    }
    // Bind an actual cuboid created in Studio (not a separate JAR model).
    // The preview must move the original geometry under its Java rig driver.
    QTreeWidgetItem* drumPart=nullptr;
    for(int i=0;i<tree->topLevelItemCount();i++){
        auto* group=tree->topLevelItem(i);
        for(int k=0;k<group->childCount();k++){
            auto* item=group->child(k);
            if(item->text(0)=="Drum" && item->data(0,Qt::UserRole).toInt()>=0)
                drumPart=item;
        }
    }
    if(!drumPart)return 25;
    tree->setCurrentItem(drumPart);QTest::qWait(100);
    auto* bind=animation->findChild<QPushButton*>("AnimationBindPart");
    auto* physicalAngle=editor.findChild<QDoubleSpinBox*>("AnimationPhysicalAngle");
    if(!bind||!physicalAngle||!bind->isEnabled())return 26;
    qInfo("UX CHECKPOINT: binding authored cuboid");
    bind->click();QTest::qWait(250);
    // An authored cuboid is normally centered in its own modeling space.
    // The imported Java joint uses a controller-origin pivot. Explicitly
    // request the authored cuboid pivot to keep it mechanically in place.
    auto* adoptPivot=animation->findChild<QPushButton*>("AnimationUsePartPivot");
    if(!adoptPivot || !adoptPivot->isEnabled())return 32;
    adoptPivot->click();QTest::qWait(150);
    const auto rigData=animation->metadata().value("scene").toObject();
    const auto piv=rigData.value("components").toObject().value("drum").toObject()
                           .value("pivot").toArray();
    if(piv.size()!=3 || std::abs(piv[0].toDouble()-2.5)>0.0001 ||
       std::abs(piv[1].toDouble()-1.6)>0.0001 ||
       std::abs(piv[2].toDouble()-2.5)>0.0001){
        qCritical("Authored drum pivot did not align with its selected geometry");
        return 33;
    }
    if(!animation->boundComponentIds().contains("drum")){
        qCritical("A modeled cuboid could not be assigned to the drum joint");return 27;
    }
    physicalAngle->setValue(0);QTest::qWait(150);
    qInfo("UX CHECKPOINT: comparing GPU rig frames");
    const QImage beforeFrame=viewport->grabFramebuffer();
    physicalAngle->setValue(90);QTest::qWait(180);
    const QImage afterFrame=viewport->grabFramebuffer();
    if(beforeFrame.isNull()||afterFrame.isNull()||beforeFrame==afterFrame){
        qCritical("Authored drum cuboid did not visually rotate");return 28;
    }
    if(argc>3 && !editor.grab().save(QString::fromLocal8Bit(argv[3]))){
        qCritical("Could not capture integrated Animate workspace");return 29;
    }
    // Home is a suspended editing surface, not a document replacement.
    const auto retained=animation->metadata();
    const auto dirtyTitle=editor.windowTitle();
    editor.openHome();QTest::qWait(150);
    if(!editor.isAtHome()||!resume->isVisible()||unexpectedModal){qCritical("Home prompted or lost the dirty project");return 40;}
    // Attempt a genuinely destructive operation and cancel it.
    auto cancelNext=[&](){
        QTimer::singleShot(0,&editor,[](){
            if(auto* box=qobject_cast<QMessageBox*>(QApplication::activeModalWidget()))
                box->button(QMessageBox::Cancel)->click();
        });
    };
    modalWatch.stop();
    cancelNext();newJava->click();QTest::qWait(80);
    if(!editor.isAtHome()||!resume->isVisible()||editor.projectKind()!=ProjectKind::Multiblock){
        qCritical("Cancelled replacement lost active document");return 41;
    }
    QTemporaryDir replacement;
    QString replacementError;
    const auto replacementPath=replacement.filePath("replacement.json");
    if(!replacement.isValid()||!ProjectIO::write(replacementPath,makeJavaBlockProject("Replacement"),{},replacementError))return 47;
    cancelNext();editor.openPath(replacementPath);QTest::qWait(80);
    if(!editor.isAtHome()||!resume->isVisible()||editor.projectKind()!=ProjectKind::Multiblock){qCritical("Cancelled open lost active document");return 48;}
    cancelNext();
    if(editor.close()){qCritical("Closing from Home ignored unsaved changes");return 42;}
    modalWatch.start(75);
    resume->click();QTest::qWait(200);
    if(editor.isAtHome()||!animate->isChecked()||!animation->isVisible()||
       animation->metadata()!=retained||editor.windowTitle()!=dirtyTitle){
        qCritical("Home resume lost animation metadata, workspace or dirty state");return 43;
    }
    QAction *undo=nullptr,*redo=nullptr;
    for(auto* a:editor.findChildren<QAction*>()){
        if(a->text()=="Undo")undo=a;
        if(a->text()=="Redo")redo=a;
    }
    if(!undo||!redo||!undo->isEnabled()){qCritical("Undo history was lost on Home");return 44;}
    undo->trigger();QTest::qWait(100);
    if(animation->metadata()==retained||!redo->isEnabled()){qCritical("Undo after resuming failed");return 45;}
    redo->trigger();QTest::qWait(100);
    if(animation->metadata()!=retained){qCritical("Redo after resuming failed");return 46;}
    qInfo("UX CHECKPOINT: leave Animate");
    model->click();QTest::qWait(130);
    if(animation->isVisible()||!model->isChecked()||!viewport->isVisible()){
        qCritical("Leaving Animate hid the main viewport or leaked workspace");return 24;
    }
    if(argc>1 && !editor.grab().save(QString::fromLocal8Bit(argv[1]))){qCritical("Could not write UI screenshot");return 9;}
    qInfo("Editor UX test passed: Build, Model, UV, Outliner search and OpenGL");
    return 0;
}
