#include "AnimationWorkspace.hpp"
#include "Viewport.hpp"
#include "StableLabel.hpp"
#include "ItemProgressEditor.hpp"
#include "io/RigAssetCache.hpp"
#include "io/RigTransforms.hpp"
#include "io/VisualContract.hpp"
#include "io/VisualTemplates.hpp"

#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QGroupBox>
#include <QMatrix4x4>
#include <QVector3D>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QSettings>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QTimer>
#include <QTabWidget>
#include <QScrollArea>
#include <QStackedWidget>
#include <QGridLayout>
#include <QFile>
#include <QSaveFile>
#include <QDir>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>

namespace studio {
namespace {
QDoubleSpinBox* spin(QWidget* parent,double low,double high,double step,int decimals=3){
    auto* s=new QDoubleSpinBox(parent);
    s->setRange(low,high);s->setSingleStep(step);s->setDecimals(decimals);
    s->setKeyboardTracking(false);s->setMinimumHeight(30);
    return s;
}
QJsonArray point3(QDoubleSpinBox* const v[3]){
    return {v[0]->value(),v[1]->value(),v[2]->value()};
}
QString selectedTrack(const QComboBox* box){return box->currentData().toString();}
}

AnimationWorkspace::AnimationWorkspace(Viewport* viewport,QWidget* parent)
    :QWidget(parent),viewport_(viewport){
    setObjectName("AnimationWorkspacePanel");
    setMinimumWidth(360);
    setMaximumWidth(500);
    auto* main=new QVBoxLayout(this);
    main->setContentsMargins(12,10,12,9);
    main->setSpacing(8);

    auto* heading=new QFormLayout;
    auto* title=new QLabel("Animation properties",this);
    title->setObjectName("ContextTitle");
    heading->addRow(title);
    machine_=new QComboBox(this);
    machine_->setObjectName("AnimationMachine");
    machine_->addItems(VisualTemplates::machines());
    heading->addRow("Machine",machine_);
    component_=new QComboBox(this);
    component_->setObjectName("AnimationComponent");
    component_->setMinimumWidth(110);
    heading->addRow("Component",component_);
    auto* exportPack=new QPushButton("Export animation pack...",this);
    exportPack->setObjectName("AnimationExportPack");
    connect(exportPack,&QPushButton::clicked,this,&AnimationWorkspace::exportAnimationPack);
    heading->addRow(exportPack);
    main->addLayout(heading);
    auto* binding=new QVBoxLayout;
    auto* bindActions=new QHBoxLayout;
    selectedPartStatus_=new StableLabel("Select a model cuboid in the Outliner to assign it to a joint.",this);
    selectedPartStatus_->setObjectName("AnimationSelectedModelPart");
    binding->addWidget(selectedPartStatus_);
    bindPartButton_=new QPushButton("Bind selected cuboid to joint",this);
    bindPartButton_->setObjectName("AnimationBindPart");
    bindActions->addWidget(bindPartButton_);
    unbindPartButton_=new QPushButton("Unbind",this);
    unbindPartButton_->setObjectName("AnimationUnbindPart");
    bindActions->addWidget(unbindPartButton_);
    binding->addLayout(bindActions);
    bindPartButton_->setEnabled(false);
    unbindPartButton_->setEnabled(false);
    main->addLayout(binding);

    auto* columns=new QVBoxLayout;
    columns->setSpacing(12);

    auto* preview=new QGroupBox("Mechanical preview (editor only)",this);
    auto* pl=new QVBoxLayout(preview);
    auto* angles=new QHBoxLayout;
    previewSource_=new QComboBox(preview);
    previewSource_->setObjectName("AnimationPhysicalSource");
    angles->addWidget(previewSource_,2);
    previewAngle_=spin(preview,-10000000,10000000,15,2);
    previewAngle_->setObjectName("AnimationPhysicalAngle");
    previewAngle_->setSuffix(" deg");
    angles->addWidget(previewAngle_,1);
    play_=new QPushButton("Play",preview);
    play_->setObjectName("AnimationPlay");

    pl->addLayout(angles);
    auto* playback=new QHBoxLayout;
    playback->addWidget(new QLabel("Preview speed",preview));
    previewSpeed_=spin(preview,-3600,3600,15,1);
    previewSpeed_->setObjectName("AnimationPreviewSpeed");
    previewSpeed_->setValue(90);
    previewSpeed_->setSuffix(" deg/s");
    previewSpeed_->setToolTip("Preview speed only; actual Gear V2 RPM is supplied by Minecraft.");
    playback->addWidget(previewSpeed_);
    playback->addStretch();
    pl->addLayout(playback);
    auto* states=new QHBoxLayout;
    running_=new QCheckBox("Running",preview);running_->setChecked(true);running_->setObjectName("AnimationRunning");
    overloaded_=new QCheckBox("Overloaded",preview);overloaded_->setObjectName("AnimationOverloaded");
    worn_=new QCheckBox("Worn",preview);worn_->setObjectName("AnimationWorn");
    states->addWidget(running_);states->addWidget(overloaded_);states->addWidget(worn_);
    states->addWidget(new QLabel("Wear",preview));
    wearStage_=new QSpinBox(preview);wearStage_->setRange(0,5);
    wearStage_->setObjectName("AnimationWearStage");
    states->addWidget(wearStage_);
    states->addStretch();
    pl->addStretch(1);

    auto* motion=new QGroupBox("Rotation / local joint",this);
    auto* ml=new QVBoxLayout(motion);
    auto* movement=new QFormLayout;
    track_=new QComboBox(motion);track_->setObjectName("AnimationRotationTrack");
    track_->setMinimumWidth(105);movement->addRow("Track",track_);
    driver_=new QComboBox(motion);driver_->setObjectName("AnimationRotationInput");
    driver_->setToolTip("Scene input alias bound to an actual Java mechanical source");
    movement->addRow("Input",driver_);
    axis_=new QComboBox(motion);axis_->setObjectName("AnimationRotationAxis");
    axis_->addItems({"x","-x","y","-y","z","-z"});
    movement->addRow("Axis",axis_);
    ml->addLayout(movement);
    auto* amounts=new QFormLayout;
    scale_=spin(motion,-128,128,.25,3);
    scale_->setObjectName("AnimationRotationScale");
    scale_->setValue(1);amounts->addRow("Ratio",scale_);
    phase_=spin(motion,-3600,3600,15,2);
    phase_->setObjectName("AnimationRotationPhase");
    phase_->setSuffix(" deg");
    amounts->addRow("Phase",phase_);
    when_=new QComboBox(motion);
    when_->setObjectName("AnimationRotationCondition");
    when_->addItems({"always","running","stopped","overloaded","worn"});
    amounts->addRow("Condition",when_);
    ml->addLayout(amounts);
    auto* applyRotation=new QPushButton("Add / update rotation",motion);
    applyRotation->setObjectName("AnimationApplyRotation");
    applyRotation->setMinimumHeight(29);
    ml->addWidget(applyRotation);
    columns->addWidget(motion);

    auto* pivotBox=new QGroupBox("Pivot (controller block units)",this);
    auto* pivotLayout=new QVBoxLayout(pivotBox);
    auto* pivots=new QHBoxLayout;
    for(int i=0;i<3;i++){
        pivots->addWidget(new QLabel(QString("XYZ").mid(i,1),pivotBox));
        pivot_[i]=spin(pivotBox,-256,256,1.0/16.0,4);
        pivot_[i]->setObjectName(QString("AnimationPivot%1").arg(QString("XYZ").mid(i,1)));
        pivots->addWidget(pivot_[i]);
    }
    pivotLayout->addLayout(pivots);
    pivotFromPart_=new QPushButton("Use selected cuboid's pivot",pivotBox);
    pivotFromPart_->setObjectName("AnimationUsePartPivot");
    pivotFromPart_->setEnabled(false);
    pivotLayout->addWidget(pivotFromPart_);
    auto* savePivot=new QPushButton("Apply pivot",pivotBox);
    savePivot->setObjectName("AnimationApplyPivot");
    auto* frame=new QPushButton("Frame rig",pivotBox);
    frame->setObjectName("AnimationFrameRig");
    auto* pivotButtons=new QHBoxLayout;
    pivotButtons->setSpacing(6);
    pivotButtons->addWidget(savePivot);

    pivotLayout->addLayout(pivotButtons);
    pivotFromPart_->setMinimumHeight(29);
    savePivot->setMinimumHeight(29);
    frame->setMinimumHeight(29);
    columns->addWidget(pivotBox);
    columns->addStretch(1);
    auto* tabs=new QTabWidget(this);tabs->setObjectName("AnimationEditingTabs");tabs->setUsesScrollButtons(true);
    auto* mechanical=new QWidget(tabs);
    columns->setSizeConstraint(QLayout::SetMinimumSize);mechanical->setLayout(columns);
    auto* mechanicalScroll=new QScrollArea(tabs);mechanicalScroll->setWidgetResizable(true);
    mechanicalScroll->setFrameShape(QFrame::NoFrame);mechanicalScroll->setWidget(mechanical);
    mechanicalScroll->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOn);
    tabs->addTab(mechanicalScroll,"Mechanical joints / state");
    itemEditor_=new ItemProgressEditor(tabs);
    auto* scroll=new QScrollArea(tabs);scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);scroll->setWidget(itemEditor_);
    scroll->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOn);
    tabs->addTab(scroll,"Items / processing keys");
    // Both bottom pages occupy the same space so switching editing modes
    // does not change the viewport camera or inspector dimensions.
    timeline_=new QWidget(this);
    timeline_->setObjectName("AnimationTimeline");
    timeline_->setMinimumHeight(265);
    timeline_->setMaximumHeight(430);
    auto* timelineLayout=new QVBoxLayout(timeline_);
    timelineLayout->setContentsMargins(8,4,8,4);timelineLayout->setSpacing(4);
    auto* timeline=new QStackedWidget(timeline_);
    timelineLayout->addWidget(timeline,1);
    states->insertWidget(0,play_);
    states->addWidget(frame);
    timelineLayout->addLayout(states);
    timeline->addWidget(preview);
    auto* progressPage=new QWidget(timeline);
    auto* progressLayout=new QVBoxLayout(progressPage);
    progressLayout->setContentsMargins(8,3,8,3);progressLayout->setSpacing(3);
    progressLayout->addWidget(itemEditor_->transportWidget());
    progressLayout->addWidget(itemEditor_->keysWidget(),1);
    timeline->addWidget(progressPage);
    connect(tabs,&QTabWidget::currentChanged,timeline,&QStackedWidget::setCurrentIndex);
    main->addWidget(tabs,1);
    connect(itemEditor_,&ItemProgressEditor::documentEdited,this,
        [this](const QJsonObject& m,const QJsonObject& s){saveChanges(m,s,"Item/progress animation");});
    connect(itemEditor_,&ItemProgressEditor::componentCreated,this,&AnimationWorkspace::selectComponent);
    connect(itemEditor_,&ItemProgressEditor::previewChanged,this,[this](bool assetsChanged){
        if(assetsChanged){refreshAssets();emit animationChanged(metadata());}
        else inspectPose();
    });

    auto* assetsRow=new QGridLayout;
    auto* selectMod=new QPushButton("Choose mod JAR...",this);
    selectMod->setObjectName("AnimationChooseJar");
    assetsRow->addWidget(selectMod,0,0);
    auto* selectFolder=new QPushButton("Assets folder...",this);
    assetsRow->addWidget(selectFolder,0,1);
    auto* selectVanilla=new QPushButton("Minecraft textures...",this);
    assetsRow->addWidget(selectVanilla,1,0);
    auto* reload=new QPushButton("Reload assets",this);
    reload->setObjectName("AnimationReloadAssets");
    assetsRow->addWidget(reload,1,1);
    assetStatus_=new StableLabel("Choose an installed Magneticraft2 JAR once to resolve machine geometry.",this);
    assetStatus_->setObjectName("AnimationAssetStatus");

    main->addLayout(assetsRow);
    main->addWidget(assetStatus_);
    status_=new StableLabel("Select a machine and component to configure a rotation.",this);
    status_->setObjectName("AnimationValidationStatus");

    main->addWidget(status_);

    for(auto* combo:findChildren<QComboBox*>()){
        combo->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
        combo->setMinimumContentsLength(8);
        combo->setMinimumHeight(30);
    }
    play_->setMinimumWidth(play_->fontMetrics().horizontalAdvance("Pause")+24);
    timer_=new QTimer(this);timer_->setInterval(33);
    connect(timer_,&QTimer::timeout,this,&AnimationWorkspace::tick);
    connect(play_,&QPushButton::clicked,this,[this](){
        if(timer_->isActive())stopPlayback();
        else{clock_.restart();timer_->start();play_->setText("Pause");}
    });
    connect(machine_,&QComboBox::currentTextChanged,this,[this](const QString& id){
        if(!settingUi_)changeMachine(id);
    });
    connect(component_,&QComboBox::currentTextChanged,this,[this](const QString&){
        if(!settingUi_)refreshTrackControls();
    });
    connect(track_,&QComboBox::currentIndexChanged,this,[this](int){
        if(!settingUi_)refreshTrackControls();
    });
    connect(previewSource_,&QComboBox::currentTextChanged,this,[this](const QString& source){
        if(settingUi_)return;
        QSignalBlocker blocker(previewAngle_);
        previewAngle_->setValue(previewAngles_.value(source));
        inspectPose();
    });
    connect(previewAngle_,QOverload<double>::of(&QDoubleSpinBox::valueChanged),
            this,[this](double degrees){
        if(settingUi_)return;
        previewAngles_[previewSource_->currentText()]=degrees;
        inspectPose();
    });
    connect(bindPartButton_,&QPushButton::clicked,this,[this](){
        if(scene_.value("components").toObject().value(component_->currentText()).toObject().contains("item")){
            emit message("Item components draw real Java inventory, not authored substitute cuboids.");return;
        }
        if(!selectedPartId_.isEmpty()&&!component_->currentText().isEmpty())
            emit bindPartRequested(selectedPartId_,component_->currentText());
    });
    connect(unbindPartButton_,&QPushButton::clicked,this,[this](){
        if(!selectedPartId_.isEmpty())emit bindPartRequested(selectedPartId_,{});
    });
    connect(applyRotation,&QPushButton::clicked,this,&AnimationWorkspace::changeRotation);
    connect(pivotFromPart_,&QPushButton::clicked,this,[this](){
        if(selectedPartId_.isEmpty())return;
        const double coords[]{selectedPartPivot_.x,selectedPartPivot_.y,selectedPartPivot_.z};
        for(int i=0;i<3;i++)pivot_[i]->setValue(coords[i]);
        changePivot(); // Explicit user choice, never overwrite Java pivots silently.
    });
    connect(savePivot,&QPushButton::clicked,this,&AnimationWorkspace::changePivot);
    connect(frame,&QPushButton::clicked,viewport_,&Viewport::frameRig);
    for(auto* state:{running_,overloaded_,worn_})
        connect(state,&QCheckBox::toggled,this,[this](bool){inspectPose();});
    connect(wearStage_,QOverload<int>::of(&QSpinBox::valueChanged),
            this,[this](int){inspectPose();});
    connect(selectMod,&QPushButton::clicked,this,&AnimationWorkspace::chooseModJar);
    connect(selectFolder,&QPushButton::clicked,this,&AnimationWorkspace::chooseAssetFolder);
    connect(selectVanilla,&QPushButton::clicked,this,&AnimationWorkspace::chooseVanillaJar);
    connect(reload,&QPushButton::clicked,this,[this](){refreshAssets(true);});
    setEnabled(false);timeline_->setEnabled(false);
}

QString AnimationWorkspace::detectMachine(const QString& title) const{
    const QString n=title.toLower();
    if(n.contains("forge hammer"))return "bronze_forge_hammer";
    if(n.contains("ore washer"))return "mechanical_ore_washer";
    if(n.contains("sifter"))return "mechanical_sifter";
    if(n.contains("stamp mill"))return "bronze_stamp_mill";
    if(n.contains("lathe"))return "bronze_mechanical_lathe";
    if(n.contains("classifier"))return "rotary_ore_classifier";
    if(n.contains("grinder"))return "primitive_grinder";
    return "primitive_grinder";
}
void AnimationWorkspace::setProject(const Project& p,const QJsonObject& saved){
    stopPlayback();
    kind_=p.kind;
    authoredProject_=p;
    authoredMeshes_.clear();
    selectedPartId_.clear();
    selectedPartStatus_->setText("Select a model cuboid in the Outliner to assign it to a joint.");
    bindPartButton_->setEnabled(false);
    unbindPartButton_->setEnabled(false);
    pivotFromPart_->setEnabled(false);
    viewport_->clearRig();
    assets_.reset();
    previewAngles_.clear();
    savedRuntime_=saved;
    hasSavedRuntime_=saved.contains("manifest") || saved.contains("scene");
    QString machine=saved.value("machine").toString();
    if(machine.isEmpty() && !hasSavedRuntime_ && !saved.contains("machine"))
        machine=detectMachine(QString::fromStdString(p.name));
    if(machine.isEmpty())machine="(unidentified saved machine)";
    runtimeLocked_=!VisualTemplates::machines().contains(machine);
    runtimeLockReason_.clear();
    if(runtimeLocked_){
        const auto* cap=defaultRuntimeProfile().machine(machine.toStdString());
        runtimeLockReason_=cap?QString::fromStdString(cap->unsupportedReason):
            "Machine is not supported by this Studio runtime profile: "+machine;
    }
    {
        QSignalBlocker blocker(machine_);
        machine_->clear();
        machine_->addItems(VisualTemplates::machines());
        if(runtimeLocked_)machine_->addItem(machine);
        machine_->setCurrentText(machine);
    }
    if(hasSavedRuntime_){
        manifest_=saved.value("manifest").toObject();
        scene_=saved.value("scene").toObject();
    }else{
        manifest_={};scene_={};
        QString error;
        if(!runtimeLocked_ && !VisualTemplates::bundled(machine,manifest_,scene_,error))
            status_->setText(error);
    }
    QSettings settings;
    acceptedMachine_=machine;
    const QString projectSource=saved.value("assetSource").toString();
    const QString globalJar=settings.value("animation/mod-jar").toString();
    const QString globalFolder=settings.value("animation/asset-root").toString();
    sourcePath_=QFileInfo::exists(projectSource)?projectSource:
        QFileInfo::exists(globalJar)?globalJar:
        QFileInfo::exists(globalFolder)?globalFolder:QString();
    vanillaPath_=settings.value("animation/minecraft-jar").toString();
    setEnabled(kind_==ProjectKind::Multiblock && !runtimeLocked_);
    timeline_->setEnabled(isEnabled());
    viewport_->setRigVisible(active_ && kind_==ProjectKind::Multiblock && !runtimeLocked_);
    itemEditor_->resetPreview(machine);
    refreshComponents();refreshInputs();
    itemEditor_->setPreviewMetadata(saved.value("preview").toObject());
    if(kind_!=ProjectKind::Multiblock)
        status_->setText("Only Magneticraft2 multiblock projects can use the Forge visual animation runtime.");
    if(runtimeLocked_)status_->setText(runtimeLockReason_+". Saved animation preserved; editing and export disabled.");
    if(active_ && !runtimeLocked_)refreshAssets();
}
void AnimationWorkspace::activate(bool visible){
    active_=visible && kind_==ProjectKind::Multiblock && !runtimeLocked_;
    viewport_->setRigVisible(active_);
    if(!active_){
        stopPlayback();
        return;
    }
    rebuildAuthoredGeometry();
    if(!assets_)refreshAssets();
    else publishRigModels();
    inspectPose();
}
QStringList AnimationWorkspace::boundComponentIds() const{
    QStringList ids;
    for(const auto& entry:authoredMeshes_)ids.append(QString::fromStdString(entry.first));
    return ids;
}
void AnimationWorkspace::setAuthoredProject(const Project& project){
    authoredProject_=project;
    if(active_)rebuildAuthoredGeometry();
}
void AnimationWorkspace::setSelectedModelPart(const QString& partId,const QString& partName,
                                             const QString& currentRig,Vec3 partPivot){
    selectedPartId_=partId;
    selectedPartPivot_=partPivot;
    pivotFromPart_->setEnabled(!partId.isEmpty());
    selectedPartStatus_->setText(partId.isEmpty()
        ?QString("Select a model cuboid in the Outliner to assign it to a joint.")
        :partName+(currentRig.isEmpty()?QString("  ·  not bound")
                                         :QString("  ·  bound to ")+currentRig));
    bindPartButton_->setEnabled(!partId.isEmpty() && !scene_.value("components").toObject().value(component_->currentText()).toObject().contains("item"));
    unbindPartButton_->setEnabled(!partId.isEmpty()&&!currentRig.isEmpty());
}
QStringList AnimationWorkspace::componentIds() const{
    return scene_.value("components").toObject().keys();
}
QString AnimationWorkspace::selectedComponentId() const{
    return component_?component_->currentText():QString();
}
void AnimationWorkspace::selectComponent(const QString& id){
    const int i=component_->findText(id);
    if(i>=0)component_->setCurrentIndex(i);
}
QJsonObject AnimationWorkspace::metadata() const{
    if(runtimeLocked_)return savedRuntime_;
    QJsonObject out=savedRuntime_;
    out["machine"]=machine_->currentText();out["manifest"]=manifest_;out["scene"]=scene_;
    if(!sourcePath_.isEmpty())out["assetSource"]=sourcePath_;
    auto preview=out.value("preview").toObject();
    preview["items"]=itemEditor_->previewMetadata().value("items");
    out["preview"]=preview;
    return out;
}
void AnimationWorkspace::refreshComponents(){
    const QString prior=component_->currentText();
    {
        QSignalBlocker blocker(component_);
        component_->clear();
        for(const QString& id:componentIds())component_->addItem(id);
        if(component_->findText(prior)>=0)component_->setCurrentText(prior);
    }
    refreshTrackControls();
    emit componentsChanged();
}
void AnimationWorkspace::refreshInputs(){
    const QString physical=previewSource_->currentText();
    const QString driver=driver_->currentText();
    {
        QSignalBlocker blockA(previewSource_),blockD(driver_);
        previewSource_->clear();
        previewSource_->addItems(VisualContract::availableAngles(machine_->currentText()));
        if(previewSource_->findText(physical)>=0)previewSource_->setCurrentText(physical);
        driver_->clear();
        const auto inputs=scene_.value("inputs").toObject();
        for(auto it=inputs.begin();it!=inputs.end();++it)
            if(it.value().toObject().value("source")=="mechanical.visual_angle_degrees")
                driver_->addItem(it.key(),it.key());
        if(driver_->findText(driver)>=0)driver_->setCurrentText(driver);
    }
    {
        QSignalBlocker blocker(previewAngle_);
        previewAngle_->setValue(previewAngles_.value(previewSource_->currentText()));
    }
    const auto states=VisualContract::availableStates(machine_->currentText());
    for(auto* box:{overloaded_,worn_}){
        const bool supported=states.contains(box==overloaded_?"overloaded":"worn");
        QSignalBlocker blocker(box);box->setEnabled(supported);if(!supported)box->setChecked(false);
        box->setToolTip(supported?"Java exposes this state":"This Java machine does not expose this state");
    }
    wearStage_->setEnabled(!VisualContract::availableIntegers(machine_->currentText()).isEmpty());
    const bool mechanical=previewSource_->count()>0;
    previewSource_->setEnabled(mechanical);previewAngle_->setEnabled(mechanical);previewSpeed_->setEnabled(mechanical);
    driver_->setEnabled(mechanical);track_->setEnabled(mechanical);
    if(auto* button=findChild<QPushButton*>("AnimationApplyRotation"))button->setEnabled(mechanical);
    play_->setEnabled(mechanical||itemEditor_->hasProgress());
    refreshTrackControls();
}
void AnimationWorkspace::refreshTrackControls(){
    if(settingUi_)return;
    settingUi_=true;
    const QString target=component_->currentText();
    const QString previous=selectedTrack(track_);
    const auto tracks=scene_.value("animations").toObject();
    {
        QSignalBlocker blocker(track_);
        track_->clear();
        track_->addItem("New rotation",QString());
        for(auto it=tracks.begin();it!=tracks.end();++it){
            const auto array=it.value().toObject().value("tracks").toArray();
            for(int i=0;i<array.size();i++){
                const auto track=array[i].toObject();
                if(track.value("target")!=target || track.value("property")!="rotation")continue;
                const QString reference=it.key()+"#"+QString::number(i);
                track_->addItem(it.key()+" / "+track.value("when").toString("always"),reference);
            }
        }
        const int desired=track_->findData(previous);
        track_->setCurrentIndex(desired>=0?desired:track_->count()>1?1:0);
    }
    QJsonObject current;
    const QString selected=selectedTrack(track_);
    if(!selected.isEmpty()){
        const int split=selected.lastIndexOf('#');
        const QString animation=selected.left(split);
        const int index=selected.mid(split+1).toInt();
        const auto arr=tracks.value(animation).toObject().value("tracks").toArray();
        if(index>=0 && index<arr.size())current=arr[index].toObject();
    }
    const auto component=scene_.value("components").toObject().value(target).toObject();
    const auto pivot=component.value("pivot").toArray();
    for(int i=0;i<3;i++){
        QSignalBlocker blocker(pivot_[i]);
        pivot_[i]->setValue(pivot.size()==3?pivot[i].toDouble():0);
    }
    {
        QSignalBlocker a(axis_),b(scale_),c(phase_),d(when_),e(driver_);
        axis_->setCurrentText(current.value("axis").toString("x"));
        scale_->setValue(current.value("scale").toDouble(1));
        phase_->setValue(current.value("phase_degrees").toDouble());
        when_->setCurrentText(current.value("when").toString("always"));
        if(driver_->findText(current.value("input").toString())>=0)
            driver_->setCurrentText(current.value("input").toString());
    }
    settingUi_=false;
    itemEditor_->setDocument(machine_->currentText(),manifest_,scene_,target);
    bindPartButton_->setEnabled(!selectedPartId_.isEmpty()&&!component.contains("item"));
}
void AnimationWorkspace::inspectPose(){
    if(!active_ || runtimeLocked_ || kind_!=ProjectKind::Multiblock)return;
    QString error;
    RigPose pose;
    for(const auto& channel:VisualContract::availableAngles(machine_->currentText()))
        if(!previewAngles_.contains(channel))previewAngles_[channel]=0;
    if(!RigTransforms::evaluate(machine_->currentText(),manifest_,scene_,previewAngles_,
          running_->isChecked(),overloaded_->isChecked(),worn_->isChecked(),
          wearStage_->value(),pose,error,itemEditor_->scalars(),itemEditor_->items())){
        status_->setText("INVALID ANIMATION: "+error);
        viewport_->setRigPose(RigPose{});
        return;
    }
    status_->setText(QString("%1 animated components  /  %2  /  runtime v1")
        .arg(pose.components.size()).arg(itemEditor_->hasProgress()
            ? "server-bound progress and ItemStack presentation; editor preview only"
            : "independent physical shaft motion; editor preview only"));
    for(auto& [id,component]:pose.components)
        if(component.itemSource.isEmpty()&&authoredMeshes_.count(id))
            component.modelId="__studio_part/"+id;
    viewport_->setRigPose(pose);
}
void AnimationWorkspace::rebuildAuthoredGeometry(){
    authoredMeshes_.clear();
    if(kind_!=ProjectKind::Multiblock || runtimeLocked_)return;
    QMap<QString,double> restAngles;
    for(const auto& name:VisualContract::availableAngles(machine_->currentText()))
        restAngles[name]=0.0;
    QMap<QString,double> restScalars;
    for(const auto& id:VisualContract::availableScalars(machine_->currentText()))restScalars[id]=0.;
    RigPose rest;
    QString error;
    if(!RigTransforms::evaluate(machine_->currentText(),manifest_,scene_,restAngles,
          true,false,false,0,rest,error,restScalars,itemEditor_->items())){
        emit message("Cannot map authored parts onto invalid runtime rig: "+error);
        return;
    }
    std::map<std::string,std::vector<Part>> groups;
    for(const auto& part:authoredProject_.parts){
        if(part.rigComponentId.empty())continue;
        if(rest.components.find(part.rigComponentId)==rest.components.end())continue;
        if(!rest.components.at(part.rigComponentId).itemSource.isEmpty())continue;
        if(part.visible && validBounds(part.bounds))
            groups[part.rigComponentId].push_back(part);
    }
    BuildOptions options;
    options.showFormed=true;
    options.showConstruction=false;
    options.showGrid=false;
    options.selectedPart=-1;
    for(auto& [name,parts]:groups){
        Project subset=makeProject("Authored animation component",authoredProject_.dimensions);
        subset.parts=std::move(parts);
        subset.cells.clear();
        Geometry geometry=buildGeometry(subset,options);
        if(geometry.triangles.empty())continue;
        bool invertible=false;
        const auto inverse=rest.components.at(name).world.inverted(&invertible);
        if(!invertible){
            emit message("Cannot invert the rest transform for "+QString::fromStdString(name));
            continue;
        }
        // Java runtime joints use only rigid rotations/translations, so
        // inverse.mapVector gives the correct normal transform (no scaling).
        for(auto& vertex:geometry.triangles){
            const auto position=inverse.map(QVector3D(vertex.x,vertex.y,vertex.z));
            vertex.x=position.x();vertex.y=position.y();vertex.z=position.z();
            auto normal=inverse.mapVector(QVector3D(vertex.nx,vertex.ny,vertex.nz));
            if(normal.lengthSquared()>1e-6f)normal.normalize();
            vertex.nx=normal.x();vertex.ny=normal.y();vertex.nz=normal.z();
        }
        authoredMeshes_[name]=std::move(geometry);
    }
    publishRigModels();
    inspectPose();
}
void AnimationWorkspace::publishRigModels(){
    if(!active_)return;
    std::map<std::string,Geometry> models;
    std::map<std::string,std::string> textures;
    std::map<std::string,double> belts;
    if(assets_){
        models=assets_->models;
        textures=assets_->textureProject.textures;
        belts=assets_->beltRepeats;
    }
    for(const auto& [name,geometry]:authoredMeshes_)
        models["__studio_part/"+name]=geometry;
    viewport_->setRigModels(models,textures,belts);
}
void AnimationWorkspace::refreshAssets(bool force){
    if(!active_ || runtimeLocked_)return;
    if(sourcePath_.isEmpty() || !QFileInfo::exists(sourcePath_)){
        assets_.reset();
        publishRigModels(); // Authored Studio components still animate without a mod JAR.
        assetStatus_->setText("No mod JAR selected. Studio-authored bound cuboids can still animate.");
        inspectPose();
        return;
    }
    if(force)RigAssetCache::shared().invalidate(sourcePath_);
    QString error;
    auto loaded=RigAssetCache::shared().get(sourcePath_,machine_->currentText(),
                                          scene_,vanillaPath_,error,manifest_,itemEditor_->items());
    if(!loaded){
        assetStatus_->setText("Asset source unavailable: "+error);
        emit message(error);
        return;
    }
    const bool changed=loaded!=assets_;
    assets_=std::move(loaded);
    if(changed)publishRigModels();
    inspectPose();
    if(changed)viewport_->frameRig();
    assetStatus_->setText(QString("%1 models  /  %2 missing models  /  %3 missing PNGs  /  %4")
        .arg(assets_->loadedModels.size()).arg(assets_->missingModels.size())
        .arg(assets_->missingTextures.size()).arg(QFileInfo(sourcePath_).fileName()));
    if(!assets_->itemWarnings.isEmpty())assetStatus_->setText(assetStatus_->text()+" / "+assets_->itemWarnings.first());
    assetStatus_->setToolTip((assets_->missingModels+assets_->missingTextures+
                             assets_->warnings+assets_->itemWarnings).mid(0,50).join("\n"));
}
bool AnimationWorkspace::loadAssetSource(const QString& path,QString& error,bool remember){
    error.clear();
    if(runtimeLocked_){error=runtimeLockReason_;return false;}
    if(!QFileInfo::exists(path)){
        error="The selected mod asset source does not exist: "+path;return false;
    }
    const QString previous=sourcePath_;
    sourcePath_=path;
    if(active_){
        refreshAssets();
        if(!assets_){
            error="Could not read any machine assets from "+path;
            sourcePath_=previous;
            refreshAssets();
            return false;
        }
    }
    if(remember){
        QSettings prefs;
        prefs.setValue(QFileInfo(path).isDir()?"animation/asset-root":"animation/mod-jar",path);
        emit animationChanged(metadata());
    }
    return true;
}
void AnimationWorkspace::chooseModJar(){
    const QString chosen=QFileDialog::getOpenFileName(this,"Select installed Magneticraft2 JAR",
        sourcePath_,"Minecraft Forge mod (*.jar *.zip)");
    if(chosen.isEmpty())return;
    QString error;
    // Import both documents together only if the user explicitly accepts it.
    QJsonObject jarManifest,jarScene;
    if(RigAssetLoader::loadMachineDefinition(chosen,machine_->currentText(),
          jarManifest,jarScene,error)){
        if((jarManifest!=manifest_||jarScene!=scene_) &&
           QMessageBox::question(this,"Use this mod version's animation JSON?",
             "The installed mod contains a different machine visual definition.\n\n"
             "Replace the current animation document with the matching pair from this JAR?\n"
             "Choose No to load only its models and textures, preserving your edits.",
             QMessageBox::Yes|QMessageBox::No,QMessageBox::No)==QMessageBox::Yes){
            manifest_=jarManifest;scene_=jarScene;
            hasSavedRuntime_=true;
            refreshComponents();refreshInputs();
        }
    }else{
        emit message("JAR definition not imported: "+error+
                     " (models can still be loaded separately)");
    }
    if(!loadAssetSource(chosen,error))QMessageBox::warning(this,"Asset import failed",error);
}
void AnimationWorkspace::chooseAssetFolder(){
    const QString folder=QFileDialog::getExistingDirectory(this,"Select unpacked Minecraft assets folder",
        QSettings().value("animation/asset-root").toString());
    if(folder.isEmpty())return;
    QString error;
    if(!loadAssetSource(folder,error))QMessageBox::warning(this,"Asset import failed",error);
}
void AnimationWorkspace::chooseVanillaJar(){
    const QString chosen=QFileDialog::getOpenFileName(this,"Select local Minecraft client JAR or resource pack",
        vanillaPath_,"Minecraft client / resource pack (*.jar *.zip)");
    if(chosen.isEmpty())return;
    if(!QFileInfo::exists(chosen))return;
    vanillaPath_=chosen;
    QSettings().setValue("animation/minecraft-jar",chosen);
    refreshAssets(true);
}
void AnimationWorkspace::changeMachine(const QString& machine){
    if(settingUi_ || runtimeLocked_)return;
    if(hasSavedRuntime_){
        const auto answer=QMessageBox::warning(this,"Replace this project's animation?",
            "Changing machines replaces this project's current animation bindings and tracks. "
            "You can cancel without losing any edits.",
            QMessageBox::Discard|QMessageBox::Cancel,QMessageBox::Cancel);
        if(answer!=QMessageBox::Discard){
            QSignalBlocker blocker(machine_);
            machine_->setCurrentText(acceptedMachine_);
            return;
        }
    }
    QJsonObject nextManifest,nextScene;QString error;
    if(!VisualTemplates::bundled(machine,nextManifest,nextScene,error)){
        emit message(error);return;
    }
    manifest_=nextManifest;scene_=nextScene;acceptedMachine_=machine;
    savedRuntime_.remove("preview");
    hasSavedRuntime_=true;
    assets_.reset();previewAngles_.clear();
    itemEditor_->resetPreview(machine);
    refreshComponents();refreshInputs();
    rebuildAuthoredGeometry();
    refreshAssets();
    emit animationChanged(metadata());
}
bool AnimationWorkspace::saveChanges(QJsonObject m,QJsonObject s,const QString& action){
    QString error;
    if(!VisualContract::validatePair(machine_->currentText(),m,s,error)){
        QMessageBox::warning(this,"Invalid mechanical animation",error+
             "\n\nThe edit was not applied. The existing animation remains unchanged.");
        return false;
    }
    manifest_=std::move(m);scene_=std::move(s);
    hasSavedRuntime_=true;
    refreshComponents();refreshInputs();
    rebuildAuthoredGeometry();refreshAssets();
    emit animationChanged(metadata());
    emit message(action+" saved in Studio project");
    return true;
}
bool AnimationWorkspace::ensureInput(QJsonObject& manifest,QJsonObject& scene,QString& id){
    if(!id.isEmpty())return scene.value("inputs").toObject().value(id).toObject().value("source")=="mechanical.visual_angle_degrees";
    const QString physical=previewSource_->currentText();
    if(physical.isEmpty())return false;
    QJsonObject channels=manifest.value("angle_channels").toObject();
    QString alias;
    for(auto it=channels.begin();it!=channels.end();++it)
        if(it.value()==physical){alias=it.key();break;}
    if(alias.isEmpty()){
        alias="studio_"+physical;
        channels[alias]=physical;
        manifest["angle_channels"]=channels;
    }
    QJsonObject inputs=scene.value("inputs").toObject();
    for(auto it=inputs.begin();it!=inputs.end();++it)
        if(it.value().toObject().value("module")==alias){id=it.key();return true;}
    QString base="studio_drive",key=base;
    for(int i=2;inputs.contains(key);i++)key=base+"_"+QString::number(i);
    inputs[key]=QJsonObject{{"source","mechanical.visual_angle_degrees"},
                            {"module",alias}};
    scene["inputs"]=inputs;
    id=key;
    return true;
}
void AnimationWorkspace::changePivot(){
    const QString target=component_->currentText();
    if(target.isEmpty())return;
    QJsonObject s=scene_,components=s.value("components").toObject(),
                part=components.value(target).toObject();
    part["pivot"]=point3(pivot_);
    components[target]=part;s["components"]=components;
    saveChanges(manifest_,s,"Pivot "+target);
}
void AnimationWorkspace::changeRotation(){
    const QString target=component_->currentText();
    if(target.isEmpty())return;
    QJsonObject m=manifest_,s=scene_,animations=s.value("animations").toObject();
    QString input=driver_->currentText();
    if(!ensureInput(m,s,input)){
        QMessageBox::warning(this,"No mechanical input","Choose a valid Java shaft source first.");
        return;
    }
    const QString chosen=selectedTrack(track_);
    QString name;int index=-1;
    if(!chosen.isEmpty()){
        const int split=chosen.lastIndexOf('#');
        if(split>=0){name=chosen.left(split);index=chosen.mid(split+1).toInt();}
    }
    // Runtime v1 permits one driven rotation for a target/condition.
    // The New rotation choice must update the matching track rather than
    // producing a duplicate that blocks saving with a modal error.
    if(name.isEmpty()){
        for(auto it=animations.begin();it!=animations.end()&&name.isEmpty();++it){
            const auto tracks=it.value().toObject().value("tracks").toArray();
            for(int i=0;i<tracks.size();++i){
                const auto existing=tracks[i].toObject();
                if(existing.value("target").toString()==target &&
                   existing.value("property")=="rotation" &&
                   existing.value("when").toString("always")==when_->currentText()){
                    name=it.key();index=i;break;
                }
            }
        }
    }
    if(name.isEmpty()){
        name="studio_rotation";
        if(!animations.contains(name)){
            animations[name]=QJsonObject{{"type","driven"},{"tracks",QJsonArray{}}};
        }else if(animations.value(name).toObject().value("type")!="driven"){
            int i=2;
            while(animations.contains("studio_rotation_"+QString::number(i)))i++;
            name="studio_rotation_"+QString::number(i);
            animations[name]=QJsonObject{{"type","driven"},{"tracks",QJsonArray{}}};
        }
    }
    QJsonObject animation=animations.value(name).toObject();
    QJsonArray tracks=animation.value("tracks").toArray();
    QJsonObject track;
    if(index>=0&&index<tracks.size())track=tracks[index].toObject();
    track["target"]=target;
    track["property"]="rotation";
    track["axis"]=axis_->currentText();
    track["input"]=input;
    track["scale"]=scale_->value();
    track["phase_degrees"]=phase_->value();
    track["when"]=when_->currentText();
    if(index>=0&&index<tracks.size())tracks[index]=track;
    else tracks.append(track);
    animation["type"]="driven";animation["tracks"]=tracks;
    animations[name]=animation;s["animations"]=animations;
    if(saveChanges(m,s,"Rotation "+target)){
        const QString reference=name+"#"+QString::number(index>=0?index:tracks.size()-1);
        const int ix=track_->findData(reference);
        if(ix>=0)track_->setCurrentIndex(ix);
    }
}
void AnimationWorkspace::tick(){
    const QString source=previewSource_->currentText();
    if(!active_){stopPlayback();return;}
    const double elapsed=clock_.isValid()?std::clamp(clock_.restart()/1000.0,0.0,0.15):0.0;
    itemEditor_->advance(elapsed,running_->isChecked(),overloaded_->isChecked());
    // Processing state is not a mechanical clutch: e.g. an idle lathe can
    // still have a spinning input shaft. Only the explicit progress preview
    // clock freezes on a stall; keep existing mechanical playback independent.
    if(source.isEmpty()){inspectPose();return;}
    const double angle=previewAngles_.value(source)+previewSpeed_->value()*elapsed;
    // Wrap only at a large value, not at 360: driven belts need the signed,
    // cumulative shaft angle and would visually jump if reset each turn.
    previewAngles_[source]=angle>9999999?-9999999:angle<-9999999?9999999:angle;
    QSignalBlocker blocker(previewAngle_);
    previewAngle_->setValue(previewAngles_.value(source));
    inspectPose();
}
void AnimationWorkspace::exportAnimationPack(){
    if(runtimeLocked_){
        QMessageBox::warning(this,"Unsupported animation target",runtimeLockReason_);return;
    }
    // Authored cuboid rig meshes currently preview only: never export them as
    // though their model JSON existed in Minecraft.
    if(!authoredMeshes_.empty()){
        QMessageBox::warning(this,"Unexported authored geometry",
            "This rig includes authored cuboids whose baked model export is not implemented. "
            "Export is blocked rather than silently referencing different Java geometry.");return;
    }
    const QString directory=QFileDialog::getExistingDirectory(this,"Export runtime animation resource-pack folder");
    if(directory.isEmpty())return;
    QString error;QStringList warnings;
    if(!VisualContract::exportPair(directory,machine_->currentText(),manifest_,scene_,error,&warnings)){
        QMessageBox::warning(this,"Animation export failed",error);return;
    }
    // A resource-pack folder is directly loadable by Forge 1.20.1. Game assets
    // and machine inventory remain provided by Minecraft and the installed mod.
    status_->setText("Resource-pack folder exported. Reload in Forge and verify the real machine; preview choices were not exported.");
    if(!warnings.isEmpty())status_->setToolTip(warnings.join("\n"));
    emit message("Animation pack exported: "+directory);
}
void AnimationWorkspace::stopPlayback(){
    if(timer_)timer_->stop();
    if(play_)play_->setText("Play");
}
} // namespace studio
