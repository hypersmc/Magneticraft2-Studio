#include "ui/VisualRuntimeDialog.hpp"
#include "ui/Viewport.hpp"
#include "ui/Theme.hpp"
#include "io/RigAssetLoader.hpp"
#include <QApplication>
#include <QDoubleSpinBox>
#include <QComboBox>
#include <QMessageBox>
#include <QTimer>
#include <QTextCursor>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QPalette>
#include <QStyleFactory>
#include <QFont>
#include <QColor>
#include <vector>
#include <utility>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPlainTextEdit>
#include <QTemporaryDir>
#include <QtTest/QTest>
#include <iostream>

using namespace studio;
static QByteArray load(const QString& path){
    QFile f(path);
    if(!f.open(QIODevice::ReadOnly))qFatal("Cannot open fixture %s",qPrintable(path));
    return f.readAll();
}
static bool saveTexture(const QString& folder,const QString& id,const QColor& color){
    QDir dir(folder);
    if(!dir.mkpath("assets/minecraft/textures/block"))return false;
    QImage image(16,16,QImage::Format_RGBA8888);
    image.fill(color);
    for(int y=0;y<16;y++)for(int x=0;x<16;x++){
        if((x/4+y/4)%2)image.setPixelColor(x,y,color.darker(125));
    }
    return image.save(dir.filePath("assets/minecraft/textures/block/"+id+".png"),"PNG");
}
int main(int argc,char** argv){
    QApplication app(argc,argv);
    app.setStyle(QStyleFactory::create("Fusion"));
    QPalette pal=app.palette();
    pal.setColor(QPalette::Window,QColor("#101920"));
    pal.setColor(QPalette::WindowText,QColor("#dbe5ec"));
    pal.setColor(QPalette::Base,QColor("#17252e"));
    pal.setColor(QPalette::Text,QColor("#e5edf2"));
    pal.setColor(QPalette::Button,QColor("#22323e"));
    pal.setColor(QPalette::ButtonText,QColor("#e5edf2"));
    pal.setColor(QPalette::Highlight,QColor("#aa673c"));
    app.setPalette(pal);
    app.setStyleSheet(editorStyle);
    const QString base=QString(STUDIO_TEST_SOURCE_DIR)+"/tests/fixtures/";
    const QString machine="primitive_grinder";
    const auto manifest=QJsonDocument::fromJson(load(base+"animation-v1/machine_visuals/"+machine+".json")).object();
    const auto scene=QJsonDocument::fromJson(load(base+"animation-v1/animations/"+machine+".json")).object();
    const QJsonObject metadata{{"machine",machine},{"manifest",manifest},{"scene",scene}};
    VisualRuntimeDialog dialog(metadata);
    dialog.show();
    if(!QTest::qWaitForWindowExposed(&dialog,10000)){
        std::cerr<<"Runtime editor did not expose its window\n";return 3;
    }
    auto* viewport=dialog.findChild<Viewport*>("VisualRigViewport");
    auto* angle=dialog.findChild<QDoubleSpinBox*>("VisualPhysicalAngle");
    auto* numeric=dialog.findChild<QPlainTextEdit*>("VisualPoseSample");
    // A Studio install ships its Java scene templates. Switching machines must
    // load a *paired* manifest and scene, never reuse the Grinder default.
    auto* machinePicker=dialog.findChild<QComboBox*>("VisualMachine");
    if(!machinePicker)return 12;
    const QStringList machines={"bronze_mechanical_lathe","mechanical_sifter",
         "primitive_grinder","mechanical_ore_washer","bronze_stamp_mill",
         "rotary_ore_classifier"};
    for(const auto& id:machines){
        machinePicker->setCurrentText(id);
        QTest::qWait(15);
        const auto current=dialog.metadata();
        const auto manifestFixture=QJsonDocument::fromJson(
            load(base+"animation-v1/machine_visuals/"+id+".json")).object();
        const auto sceneFixture=QJsonDocument::fromJson(
            load(base+"animation-v1/animations/"+id+".json")).object();
        if(current.value("manifest").toObject()!=manifestFixture ||
           current.value("scene").toObject()!=sceneFixture ||
           numeric->toPlainText().startsWith("Cannot inspect")){
            std::cerr<<"Bundled machine pairing failed: "<<id.toStdString()<<"\n";return 13;
        }
    }
    machinePicker->setCurrentText(machine);
    // Changes to user-authored JSON must not be lost because someone picked
    // another machine. The default decision is Cancel and the edited text
    // and machine choice must both stay intact.
    auto* manifestEditor=dialog.findChild<QPlainTextEdit*>("VisualManifestJSON");
    if(!manifestEditor)return 14;
    manifestEditor->moveCursor(QTextCursor::End);
    manifestEditor->insertPlainText("\n ");
    const QString customized=manifestEditor->toPlainText();
    QTimer::singleShot(0,[&](){
        auto* modal=qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
        if(modal)modal->reject();
    });
    machinePicker->setCurrentText("mechanical_sifter");
    if(machinePicker->currentText()!=machine ||
       manifestEditor->toPlainText()!=customized){
        std::cerr<<"Custom JSON was lost when a machine change was cancelled\n";return 15;
    }
    manifestEditor->setPlainText(QString::fromUtf8(
        QJsonDocument(manifest).toJson(QJsonDocument::Indented)));
    if(!viewport||!angle||!numeric||!viewport->rendererReady()){
        std::cerr<<"OpenGL rig viewport or physical input controls unavailable\n";return 4;
    }
    QTemporaryDir folder;
    if(!folder.isValid())return 5;
    QDir root(folder.path());
    if(!root.mkpath("assets/magneticraft2/models/multiblock"))return 6;
    for(const QString& name:QStringList{"primitive_grinder_axle","primitive_grinder_rotor"}){
        if(!QFile::copy(base+"rig-assets/assets/magneticraft2/models/multiblock/"+name+".json",
                       root.filePath("assets/magneticraft2/models/multiblock/"+name+".json")))return 7;
    }
    for(const auto& item:std::vector<std::pair<QString,QColor>>{
        {"oak_log",QColor("#845d34")},{"oak_log_top",QColor("#b28f65")},
        {"cobblestone",QColor("#7b7d7e")},{"stone",QColor("#858782")},
        {"grindstone_side",QColor("#8d9293")}}){
        if(!saveTexture(folder.path(),item.first,item.second))return 8;
    }
    QString error;
    if(!dialog.loadAssetsFromDirectory(folder.path(),error)){
        std::cerr<<error.toStdString()<<"\n";return 9;
    }
    QTest::qWait(220);
    const auto first=viewport->grabFramebuffer();
    angle->setValue(135.0);
    QTest::qWait(220);
    const auto second=viewport->grabFramebuffer();
    if(first.isNull()||second.isNull()||first==second||!numeric->toPlainText().contains("135")){
        std::cerr<<"The rig did not change visually when its physical angle changed\n";return 10;
    }
    if(argc>1&&!dialog.grab().save(QString::fromLocal8Bit(argv[1])))return 11;
    std::cout<<"Real mod Grinder geometry rendered and rotated in the native OpenGL dialog\n";
    if(argc>2){
        const QString root=QString::fromLocal8Bit(argv[2])+"/src/main/resources";
        const QString id="magneticraft2:multiblock/steam_engine_integrated/crank";
        QJsonObject nativeScene{{"components",QJsonObject{{"crank",QJsonObject{{"model",id}}}}}};
        RigAssets native;
        if(!RigAssetLoader::load(root,nativeScene,native)||native.nativeMeshes.size()!=1||
           !native.missingModels.isEmpty()||!native.missingTextures.isEmpty()||
           native.models.at(id.toStdString()).triangles.size()!=3088*3){
            std::cerr<<"Real Steam Engine native model or material import failed\n";return 16;
        }
        Viewport nativeViewport;
        nativeViewport.resize(1050,760);
        auto empty=makeProject("Native mesh smoke",{1,1,1});empty.cells.clear();empty.parts.clear();
        BuildOptions options;options.showGrid=false;options.showConstruction=false;options.showFormed=false;
        nativeViewport.setScene(empty,options);
        RigPose nativePose;nativePose.components["crank"].modelId=id.toStdString();
        nativeViewport.setRigPose(nativePose);nativeViewport.setRigVisible(true);
        nativeViewport.show();
        if(!QTest::qWaitForWindowExposed(&nativeViewport,10000)||!nativeViewport.rendererReady())return 17;
        QTest::qWait(150);
        const auto blank=nativeViewport.grabFramebuffer();
        nativeViewport.setRigModels(native.models,native.textureProject.textures);
        nativeViewport.frameRig();QTest::qWait(250);
        const auto rendered=nativeViewport.grabFramebuffer();
        if(rendered.isNull()||blank==rendered)return 18;
        if(argc>3&&!nativeViewport.grab().save(QString::fromLocal8Bit(argv[3])))return 19;
        std::cout<<"Real integrated Steam Engine crank, indexed native geometry and all actual PNGs rendered\n";
    }
}
