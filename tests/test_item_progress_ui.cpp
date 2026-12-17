#include "ui/MainWindow.hpp"
#include "ui/AnimationWorkspace.hpp"
#include "ui/ItemProgressEditor.hpp"
#include "ui/VisualRuntimeDialog.hpp"
#include "ui/Viewport.hpp"
#include "ui/Theme.hpp"
#include "io/ProjectIO.hpp"
#include "io/VisualContract.hpp"
#include "io/VisualTemplates.hpp"
#include <QApplication>
#include <QAction>
#include <QAbstractButton>
#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QPlainTextEdit>
#include <QSignalSpy>
#include <QSlider>
#include <QSurfaceFormat>
#include <QTableWidget>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QTimer>
#include <QToolButton>
#include <QTest>
#include <cmath>
#include <iostream>
#include <stdexcept>
using namespace studio;
static void require(bool condition,const char* why){if(!condition)throw std::runtime_error(why);}
template<class T> static T* find(QObject& root,const char* id){auto* w=root.findChild<T*>(id);require(w!=nullptr,id);return w;}
int main(int argc,char** argv){
    QSurfaceFormat format;format.setVersion(3,3);format.setProfile(QSurfaceFormat::CoreProfile);QSurfaceFormat::setDefaultFormat(format);
    QApplication app(argc,argv);app.setStyleSheet(editorStyle);app.setStyle("Fusion");
    QCoreApplication::setOrganizationName("MGC2StudioTests");QCoreApplication::setApplicationName("ItemProgress");
    try{
        QTemporaryDir tmp;QString error;QJsonObject manifest,scene;
        require(VisualTemplates::bundled("bronze_forge_hammer",manifest,scene,error),qPrintable(error));
        const QString assets=QString(STUDIO_TEST_SOURCE_DIR)+"/tests/fixtures/item-preview";
        const QJsonObject runtime{{"machine","bronze_forge_hammer"},{"manifest",manifest},{"scene",scene},{"assetSource",assets}};
        auto project=makeProject("Forge Hammer item authoring",{3,3,3});project.parts.clear();
        require(ProjectIO::write(tmp.filePath("hammer.mcraftstudio.json"),project,{{"visualRuntime",runtime}},error),qPrintable(error));
        bool modal=false;QTimer watch;QObject::connect(&watch,&QTimer::timeout,[](){if(auto* w=qobject_cast<QMessageBox*>(QApplication::activeModalWidget())){qCritical()<<w->text();w->reject();}});watch.start(75);
        MainWindow window;window.resize(1700,1120);window.show();
        window.openPath(tmp.filePath("hammer.mcraftstudio.json"));QTest::qWait(150);
        find<QToolButton>(window,"WorkspaceAnimate")->click();QTest::qWait(200);
        auto* panel=find<AnimationWorkspace>(window,"AnimationWorkspacePanel");
        auto* edit=find<ItemProgressEditor>(window,"ItemProgressEditor");
        auto* tabs=find<QTabWidget>(window,"AnimationEditingTabs");
        QTest::qWait(100);
        const auto panelBefore=panel->geometry();
        const auto viewportBefore=window.findChild<Viewport*>()->geometry();
        tabs->setCurrentIndex(1);QTest::qWait(100);
        require(panel->geometry()==panelBefore && window.findChild<Viewport*>()->geometry()==viewportBefore,
            "Animation tab switch moved/resized the preview");
        tabs->setCurrentIndex(0);QTest::qWait(100);
        require(panel->geometry()==panelBefore,"Animation tab switch back changed layout");
        tabs->setCurrentIndex(1);QTest::qWait(100);
        auto* viewport=window.findChild<Viewport*>();require(viewport&&viewport->rendererReady(),"native viewport unavailable");
        require(panel->selectedComponentId()=="workpiece","wrong initial item selection");
        require(!find<QPushButton>(window,"AnimationApplyRotation")->isEnabled(),"Hammer invented mechanical input");
        require(!find<QCheckBox>(window,"AnimationOverloaded")->isEnabled(),"unsupported Hammer overload enabled");
        require(!find<QCheckBox>(window,"AnimationWorn")->isEnabled(),"unsupported Hammer wear enabled");
        auto* picker=find<QComboBox>(window,"AnimationItemChannel");require(picker->count()==2,"physical item channels missing");
        require(find<QComboBox>(window,"AnimationScalarChannel")->currentText()=="process","progress not bound to real process");
        auto* keys=find<QTableWidget>(window,"AnimationProgressKeys");
        find<QPushButton>(window,"AnimationProgressExample")->click();
        require(keys->rowCount()==3,"reference curve not staged");
        QSignalSpy changes(panel,&AnimationWorkspace::animationChanged);
        find<QPushButton>(window,"AnimationApplyProgress")->click();QTest::qWait(100);
        require(changes.count()==1,"key edit did not update existing document");
        const auto saved=panel->metadata();
        require(VisualContract::validatePair("bronze_forge_hammer",saved["manifest"].toObject(),saved["scene"].toObject(),error),qPrintable(error));
        // Invalid timestamps must leave the last good document unchanged.
        keys->item(1,0)->setText("0");find<QPushButton>(window,"AnimationApplyProgress")->click();
        require(panel->metadata()==saved,"invalid key modified document");
        require(find<QLabel>(window,"AnimationItemProgressStatus")->text().startsWith("Not applied"),"invalid key not reported");
        keys->item(1,0)->setText("0.5");
        viewport->frameRig();QTest::qWait(200);
        edit->setPreviewProgress(0);QTest::qWait(100);const auto start=viewport->grabFramebuffer();
        edit->setPreviewProgress(.5);QTest::qWait(100);const auto middle=viewport->grabFramebuffer();
        require(!start.isNull()&&start!=middle,"GPU item pose did not change at midpoint");
        // Explicit preview advances only while running, freezes on stall, resumes without reset.
        edit->advance(1.,false,false);require(std::abs(edit->scalars()["process"]-.5)<1e-7,"stopped progress advanced");
        edit->advance(1.,true,true);require(std::abs(edit->scalars()["process"]-.5)<1e-7,"overloaded preview progress advanced");
        edit->advance(1.,true,false);require(edit->scalars()["process"]>.5,"running progress did not advance");
        edit->setPreviewProgress(.5);
        // Change component transform with native inspector controls and preserve progress track.
        auto* itemScale=find<QDoubleSpinBox>(window,"AnimationItemScale");itemScale->setValue(.5);
        find<QPushButton>(window,"AnimationApplyItem")->click();QTest::qWait(100);
        require(panel->metadata()["scene"].toObject()["components"].toObject()["workpiece"].toObject()["item"].toObject()["scale"].toDouble()==.5,"item scale edit failed");
        require(find<QTableWidget>(window,"AnimationProgressKeys")->rowCount()==3,"item edit erased progress keys");
        // Item and progress edits participate in the existing document undo stack.
        QAction *undo=nullptr,*redo=nullptr;
        for(auto* action:window.findChildren<QAction*>()){
            if(action->shortcut()==QKeySequence::Undo)undo=action;
            if(action->shortcut()==QKeySequence::Redo)redo=action;
        }
        require(undo&&redo,"document undo actions missing");
        undo->trigger();QTest::qWait(100);
        require(panel->metadata()["scene"].toObject()["components"].toObject()["workpiece"].toObject()["item"].toObject()["scale"].toDouble()==.42,"undo did not restore item transform");
        require(find<QTableWidget>(window,"AnimationProgressKeys")->rowCount()==3,"undo erased earlier progress edits");
        redo->trigger();QTest::qWait(100);
        require(panel->metadata()["scene"].toObject()["components"].toObject()["workpiece"].toObject()["item"].toObject()["scale"].toDouble()==.5,"redo did not restore item transform");
        edit->setPreviewProgress(.5);

        // Two genuine item models use their own PNG silhouette and colors.
        auto* representative=find<QLineEdit>(window,"AnimationRepresentativeItem");
        const auto bloom=viewport->grabFramebuffer();
        representative->setText("magneticraft2:wrought_iron_ingot");
        find<QPushButton>(window,"AnimationUseRepresentative")->click();QTest::qWait(100);
        require(viewport->grabFramebuffer()!=bloom,"different real item model was not rendered");
        // Empty is a valid real slot value; no fallback fake cube should appear.
        representative->clear();
        find<QPushButton>(window,"AnimationUseRepresentative")->click();QTest::qWait(100);
        require(edit->items()["workpiece"].isEmpty(),"empty preview not retained");
        const auto empty=viewport->grabFramebuffer();require(empty!=middle,"empty stack still renders same workpiece");
        representative->setText("magneticraft2:iron_bloom");find<QPushButton>(window,"AnimationUseRepresentative")->click();
        QTest::qWait(120);viewport->frameRig();QTest::qWait(100);
        // Save/reopen the same metadata and check that item preview is separate from runtime files.
        const auto after=panel->metadata();
        require(ProjectIO::write(tmp.filePath("roundtrip.json"),project,{{"visualRuntime",after}},error),qPrintable(error));
        LoadResult reopened;require(ProjectIO::read(tmp.filePath("roundtrip.json"),reopened,error),qPrintable(error));
        require(reopened.original["visualRuntime"].toObject()==after,"runtime JSON not preserved on project save/reopen");
        require(!QJsonDocument(after["scene"].toObject()).toJson().contains("iron_bloom"),"representative item leaked into scene");
        require(find<QWidget>(window,"AnimationProgressTransport")->isVisible(),"normalized playhead is hidden");
        if(argc>1)require(window.grab().save(QString::fromLocal8Bit(argv[1])),"GUI screenshot failed");
        // Legacy raw editing still accepts the new pair, but directs its
        // unsupported live-item preview to the shared Animate workspace.
        {
            VisualRuntimeDialog raw(after);
            require(raw.metadata()["scene"]==after["scene"],"raw inspector lost progress data");
            require(find<QPlainTextEdit>(raw,"VisualPoseSample")->toPlainText().contains("Items / processing keys"),"legacy preview presented a false invalid-scene error");
        }
        // A stopped recipe is not an implicit mechanical clutch. Existing
        // lathe-style input-angle playback remains independently controllable.
        auto* machine=find<QComboBox>(window,"AnimationMachine");
        QTimer::singleShot(0,[](){
            if(auto* box=qobject_cast<QMessageBox*>(QApplication::activeModalWidget())){
                if(auto* discard=box->button(QMessageBox::Discard))discard->click();
            }
        });
        machine->setCurrentText("bronze_mechanical_lathe");QTest::qWait(100);
        require(machine->currentText()=="bronze_mechanical_lathe","mechanical regression machine not selected");
        auto* angle=find<QDoubleSpinBox>(window,"AnimationPhysicalAngle");
        find<QCheckBox>(window,"AnimationRunning")->setChecked(false);
        const double before=angle->value();find<QPushButton>(window,"AnimationPlay")->click();
        QTest::qWait(180);find<QPushButton>(window,"AnimationPlay")->click();
        require(angle->value()!=before,"stopped recipe incorrectly froze independent mechanical shaft preview");
        // Unsupported saved machine definitions remain intact instead of
        // being silently assigned to Primitive Grinder.
        const QJsonObject unsupported{{"machine","steam_engine_integrated"},
            {"manifest",QJsonObject{{"future_field",1}}},{"scene",QJsonObject{{"future_field",2}}},
            {"extension",QJsonObject{{"keep",true}}}};
        panel->setProject(project,unsupported);
        require(machine->currentText()=="steam_engine_integrated","unsupported machine was remapped");
        require(!panel->isEnabled() && panel->metadata()==unsupported,"unsupported animation was editable or lost");
        VisualRuntimeDialog rawUnsupported(unsupported);
        require(find<QComboBox>(rawUnsupported,"VisualMachine")->currentText()=="steam_engine_integrated",
            "raw inspector remapped unsupported machine");
        panel->setProject(project,after);
        require(panel->isEnabled() && machine->currentText()=="bronze_forge_hammer","supported project did not unlock");
        Q_UNUSED(modal);
        std::cout<<"Native Animate item binding, key editing, invalid-edit rejection, empty item GPU rendering, stalled progress and project roundtrip: PASS\n";
        // No close/quit dialog: imported unsaved edits intentionally remain dirty.
    }catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
}
