#include "ItemProgressEditor.hpp"
#include "StableLabel.hpp"
#include "io/VisualContract.hpp"
#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QJsonArray>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QSignalBlocker>
#include <QSlider>
#include <QTableWidget>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>

namespace studio {
namespace {
QDoubleSpinBox* number(QWidget* parent,double min,double max,double step,int decimals=5){
    auto* s=new QDoubleSpinBox(parent);s->setRange(min,max);s->setSingleStep(step);
    s->setDecimals(decimals);s->setKeyboardTracking(false);s->setMinimumHeight(30);return s;
}
QJsonArray vec(QDoubleSpinBox* const fields[3]){
    return {fields[0]->value(),fields[1]->value(),fields[2]->value()};
}
QWidget* vectorFields(QWidget* parent,QDoubleSpinBox* fields[3],double bound,const QString& name){
    auto* row=new QWidget(parent);auto* layout=new QHBoxLayout(row);layout->setContentsMargins(0,0,0,0);
    for(int i=0;i<3;++i){
        fields[i]=number(row,-bound,bound,bound==256?1./16.:5.,4);
        fields[i]->setPrefix(QString("XYZ").mid(i,1)+" ");
        fields[i]->setObjectName(name+QString("XYZ").mid(i,1));layout->addWidget(fields[i]);
    }
    return row;
}
QJsonObject key(double t,double y=0,double zrot=0){
    return {{"time",t},{"position",QJsonArray{0,y,0}},{"rotation",QJsonArray{0,0,zrot}}};
}
}
ItemProgressEditor::ItemProgressEditor(QWidget* parent):QWidget(parent){
    setObjectName("ItemProgressEditor");
    auto* layout=new QVBoxLayout(this);layout->setContentsMargins(0,0,0,0);layout->setSpacing(5);
    capabilities_=new StableLabel("",this);layout->addWidget(capabilities_);
    auto* columns=new QVBoxLayout;
    auto* itemBox=new QGroupBox("REAL ITEM BINDING",this);
    auto* form=new QFormLayout(itemBox);form->setContentsMargins(8,15,8,8);form->setSpacing(5);
    form->setRowWrapPolicy(QFormLayout::WrapAllRows);
    itemChannel_=new QComboBox(itemBox);itemChannel_->setObjectName("AnimationItemChannel");
    form->addRow("Java slot",itemChannel_);
    parent_=new QComboBox(itemBox);parent_->setObjectName("AnimationItemParent");form->addRow("Parent",parent_);
    form->addRow("Offset",vectorFields(itemBox,offset_,256,"AnimationItemOffset"));
    form->addRow("Item rotation",vectorFields(itemBox,rotation_,3600,"AnimationItemRotation"));
    auto* sizeContext=new QWidget(itemBox);auto* sizeRow=new QHBoxLayout(sizeContext);sizeRow->setContentsMargins(0,0,0,0);
    scale_=number(sizeContext,1./16.,4.,.01);scale_->setObjectName("AnimationItemScale");scale_->setValue(.42);
    context_=new QComboBox(sizeContext);context_->setObjectName("AnimationItemContext");context_->addItems({"none","fixed","ground"});
    sizeRow->addWidget(scale_);sizeRow->addWidget(context_);form->addRow("Scale / context",sizeContext);
    auto* buttons=new QWidget(itemBox);auto* buttonRow=new QHBoxLayout(buttons);buttonRow->setContentsMargins(0,0,0,0);
    applyItem_=new QPushButton("Apply binding",buttons);applyItem_->setObjectName("AnimationApplyItem");
    auto* add=new QPushButton("New item component",buttons);add->setObjectName("AnimationAddItem");
    buttonRow->addWidget(applyItem_);buttonRow->addWidget(add);form->addRow(buttons);
    columns->addWidget(itemBox);

    auto* trackBox=new QGroupBox("Processing keyframes",this);
    keysPanel_=trackBox;
    auto* tracksLayout=new QVBoxLayout(trackBox);tracksLayout->setContentsMargins(8,12,8,8);
    auto* trackRow=new QHBoxLayout;
    tracks_=new QComboBox(trackBox);tracks_->setObjectName("AnimationProgressTrack");
    scalar_=new QComboBox(trackBox);scalar_->setObjectName("AnimationScalarChannel");
    when_=new QComboBox(trackBox);when_->setObjectName("AnimationProgressCondition");
    trackRow->addWidget(tracks_,2);trackRow->addWidget(scalar_);trackRow->addWidget(when_);tracksLayout->addLayout(trackRow);
    keys_=new QTableWidget(0,7,trackBox);keys_->setObjectName("AnimationProgressKeys");
    keys_->setHorizontalHeaderLabels({"Progress","X","Y","Z","Rot X","Rot Y","Rot Z"});
    keys_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    keys_->verticalHeader()->setVisible(false);keys_->setSelectionBehavior(QAbstractItemView::SelectRows);
    keys_->setMinimumHeight(65);tracksLayout->addWidget(keys_,1);
    auto* keyButtons=new QHBoxLayout;
    auto* addKey=new QPushButton("+ Key",trackBox);addKey->setObjectName("AnimationAddKey");
    auto* remove=new QPushButton("Remove",trackBox);remove->setObjectName("AnimationRemoveKey");
    auto* demo=new QPushButton("Hammer curve",trackBox);demo->setObjectName("AnimationProgressExample");
    applyTrack_=new QPushButton("Apply keys",trackBox);applyTrack_->setObjectName("AnimationApplyProgress");
    for(auto* b:{addKey,remove,demo,applyTrack_})keyButtons->addWidget(b);
    tracksLayout->addLayout(keyButtons);
    layout->addLayout(columns);

    auto* preview=new QVBoxLayout;
    transport_=new QWidget(this);
    transport_->setObjectName("AnimationProgressTransport");
    auto* timeline=new QHBoxLayout(transport_);timeline->setContentsMargins(0,0,0,0);
    preview->addWidget(new QLabel("Preview only",this));
    representativeChannel_=new QComboBox(this);representativeChannel_->setObjectName("AnimationRepresentativeChannel");
    preview->addWidget(representativeChannel_);
    representative_=new QLineEdit(this);representative_->setPlaceholderText("item ID; empty = empty slot");
    representative_->setObjectName("AnimationRepresentativeItem");preview->addWidget(representative_);
    auto* useItem=new QPushButton("Preview item",this);useItem->setObjectName("AnimationUseRepresentative");preview->addWidget(useItem);
    slider_=new QSlider(Qt::Horizontal,this);slider_->setObjectName("AnimationProgressSlider");slider_->setRange(0,10000);timeline->addWidget(new QLabel("Progress",this));timeline->addWidget(slider_,2);
    progress_=number(this,0,1,.01,4);progress_->setMaximumWidth(110);progress_->setObjectName("AnimationNormalizedProgress");timeline->addWidget(progress_);
    rate_=number(this,0,1,.05,3);rate_->setMaximumWidth(100);rate_->setValue(.1);rate_->setSuffix(" /s");
    rate_->setToolTip("Explicit preview playback only. Never exported; the server supplies recipe progress.");timeline->addWidget(rate_);
    layout->addLayout(preview);
    status_=new StableLabel("Java supplies the real synchronized ItemStack. This is a representative preview, not inventory.",this);
    status_->setObjectName("AnimationItemProgressStatus");layout->addWidget(status_);
    layout->addStretch(1);
    connect(applyItem_,&QPushButton::clicked,this,&ItemProgressEditor::applyItem);
    connect(applyTrack_,&QPushButton::clicked,this,&ItemProgressEditor::applyTrack);
    connect(tracks_,&QComboBox::currentIndexChanged,this,[this](){if(!updating_)loadTrack();});
    connect(representativeChannel_,&QComboBox::currentTextChanged,this,[this](){if(!updating_)refreshRepresentative();});
    connect(useItem,&QPushButton::clicked,this,[this](){
        const QString id=representative_->text().trimmed();
        static const QRegularExpression pattern("^[a-z0-9_.-]+:[a-z0-9_./-]+$");
        if(!id.isEmpty()&&(!pattern.match(id).hasMatch()||id.contains(".."))){showError("Enter a valid namespace:item ID, or leave empty for an empty slot.");return;}
        const QString channel=representativeChannel_->currentText();if(channel.isEmpty())return;
        items_[channel]=id;status_->setText("Representative selection only; exports still bind to Java inventory.");emit previewChanged(true);
    });
    connect(slider_,&QSlider::valueChanged,this,[this](int value){if(!updating_)setPreviewProgress(value/10000.);});
    connect(progress_,QOverload<double>::of(&QDoubleSpinBox::valueChanged),this,[this](double value){if(!updating_)setPreviewProgress(value);});
    connect(add,&QPushButton::clicked,this,[this](){
        if(itemChannel_->count()==0){showError("This machine exposes no ItemStack channels.");return;}
        bool accepted=false;const QString id=QInputDialog::getText(this,"New runtime item","Component identifier",QLineEdit::Normal,"item_visual",&accepted);
        if(!accepted)return;
        static const QRegularExpression identifier("^[a-z0-9_]+$");
        auto parts=scene_.value("components").toObject();
        if(!identifier.match(id).hasMatch()||parts.contains(id)){showError("Use a new lowercase identifier (a-z, 0-9, underscore).");return;}
        auto m=manifest_,s=scene_;
        const QString alias=ensureBinding(m,"item_channels",itemChannel_->currentText());
        parts[id]=QJsonObject{{"model_offset",QJsonArray{0,0,0}},{"pivot",QJsonArray{0,0,0}},
            {"item",QJsonObject{{"input",alias},{"display_context","none"},{"scale",1.},{"rotation",QJsonArray{0,0,0}}}}};
        s["components"]=parts;if(submit(m,s))emit componentCreated(id);
    });
    connect(addKey,&QPushButton::clicked,this,[this](){
        if(keys_->rowCount()>=32){showError("Runtime limit: 32 keyframes.");return;}
        const double time=progress_->value();int at=0;
        for(;at<keys_->rowCount();++at){bool ok=false;const double t=keys_->item(at,0)->text().toDouble(&ok);
            if(!ok){showError("Fix invalid timestamps before inserting a key.");return;}
            if(std::abs(t-time)<1e-8){showError("There is already a key at this progress value.");return;}
            if(t>time)break;
        }
        keys_->insertRow(at);for(int col=0;col<7;++col)keys_->setItem(at,col,new QTableWidgetItem(QString::number(col==0?time:0.,'g',9)));
        keys_->selectRow(at);
    });
    connect(remove,&QPushButton::clicked,this,[this](){
        if(keys_->rowCount()<=2){showError("At least two endpoint keys are required.");return;}
        const int row=keys_->currentRow();
        if(row<=0||row>=keys_->rowCount()-1){showError("Keep the required 0 and 1 endpoint keys.");return;}
        keys_->removeRow(row);
    });
    connect(demo,&QPushButton::clicked,this,[this](){
        if(machine_!="bronze_forge_hammer"){showError("This reference curve belongs to the Forge Hammer example.");return;}
        setKeys({key(0),key(.5,.18,25),key(1)});
        status_->setText("Reference curve staged: +0.18 blocks / 25 degrees at 50%. Apply keys to save.");
    });
}
void ItemProgressEditor::showError(const QString& error){status_->setText("Not applied: "+error);}
void ItemProgressEditor::resetPreview(const QString& machine){
    items_.clear();for(const auto& name:VisualContract::availableItems(machine))items_[name]=QString();
    if(machine=="bronze_forge_hammer")items_["workpiece"]="magneticraft2:iron_bloom";
    QSignalBlocker a(progress_),b(slider_);progress_->setValue(0);slider_->setValue(0);
}
void ItemProgressEditor::setPreviewMetadata(const QJsonObject& data){
    const auto values=data.value("items").toObject();
    for(auto it=items_.begin();it!=items_.end();++it)if(values.value(it.key()).isString())it.value()=values.value(it.key()).toString();
    refreshRepresentative();
}
QJsonObject ItemProgressEditor::previewMetadata() const{
    QJsonObject items;for(auto it=items_.begin();it!=items_.end();++it)items[it.key()]=it.value();
    return {{"items",items}}; // Not included in either runtime JSON file.
}
void ItemProgressEditor::setDocument(const QString& machine,const QJsonObject& manifest,
                                    const QJsonObject& scene,const QString& component){
    const bool changedMachine=machine_!=machine;
    machine_=machine;manifest_=manifest;scene_=scene;component_=component;
    if(changedMachine)resetPreview(machine);
    updating_=true;
    const auto items=VisualContract::availableItems(machine),scalars=VisualContract::availableScalars(machine);
    capabilities_->setText(items.isEmpty()?"This Java machine exposes no ItemStack or normalized processing channels. Its mechanical tools remain available.":
        "Live bindings: process / workpiece / output. The hammer ram remains in Java. Preview items never create or replace inventory.");
    itemChannel_->clear();itemChannel_->addItems(items);
    scalar_->clear();scalar_->addItems(scalars);
    const auto part=scene.value("components").toObject().value(component).toObject();
    const auto item=part.value("item").toObject();
    const auto physical=manifest.value("item_channels").toObject().value(item.value("input").toString()).toString();
    if(itemChannel_->findText(physical)>=0)itemChannel_->setCurrentText(physical);
    context_->setCurrentText(item.value("display_context").toString("none"));scale_->setValue(item.value("scale").toDouble(1));
    parent_->clear();parent_->addItem("(scene root)",QString());
    for(const auto& id:scene.value("components").toObject().keys())if(id!=component)parent_->addItem(id,id);
    parent_->setCurrentIndex(std::max(0,parent_->findData(part.value("parent").toString())));
    const auto offset=part.value("model_offset").toArray(),rotation=item.value("rotation").toArray();
    for(int i=0;i<3;++i){offset_[i]->setValue(offset.size()==3?offset[i].toDouble():0);rotation_[i]->setValue(rotation.size()==3?rotation[i].toDouble():0);}
    applyItem_->setEnabled(!items.isEmpty()&&!component.isEmpty());applyTrack_->setEnabled(!scalars.isEmpty()&&!component.isEmpty());
    const QString previous=tracks_->currentData().toString();tracks_->clear();tracks_->addItem("New progress track",QString());
    const auto animations=scene.value("animations").toObject();
    for(auto it=animations.begin();it!=animations.end();++it){
        const auto tracks=it.value().toObject().value("tracks").toArray();
        for(int i=0;i<tracks.size();++i){const auto t=tracks[i].toObject();
            if(t.value("target")==component&&t.value("property")=="transform_keyframes")
                tracks_->addItem(it.key()+" / "+t.value("when").toString("always"),it.key()+"#"+QString::number(i));
        }
    }
    const int prior=tracks_->findData(previous);tracks_->setCurrentIndex(prior>0?prior:tracks_->count()>1?1:0);
    when_->clear();when_->addItem("always");when_->addItems(VisualContract::availableStates(machine));
    const QString channel=representativeChannel_->currentText();representativeChannel_->clear();representativeChannel_->addItems(items);
    if(representativeChannel_->findText(channel)>=0)representativeChannel_->setCurrentText(channel);
    else if(representativeChannel_->findText("workpiece")>=0)representativeChannel_->setCurrentText("workpiece");
    slider_->setEnabled(!scalars.isEmpty());progress_->setEnabled(!scalars.isEmpty());rate_->setEnabled(!scalars.isEmpty());
    updating_=false;loadTrack();refreshRepresentative();
}
void ItemProgressEditor::refreshRepresentative(){representative_->setText(items_.value(representativeChannel_->currentText()));}
QString ItemProgressEditor::ensureBinding(QJsonObject& manifest,const QString& name,const QString& physical){
    auto channels=manifest.value(name).toObject();
    for(auto it=channels.begin();it!=channels.end();++it)if(it.value()==physical)return it.key();
    QString alias="studio_"+physical;for(int i=2;channels.contains(alias);++i)alias="studio_"+physical+QString::number(i);
    channels[alias]=physical;manifest[name]=channels;return alias;
}
QString ItemProgressEditor::ensureProgressInput(QJsonObject& manifest,QJsonObject& scene,const QString& physical){
    const auto alias=ensureBinding(manifest,"scalar_channels",physical);auto inputs=scene.value("inputs").toObject();
    for(auto it=inputs.begin();it!=inputs.end();++it){const auto input=it.value().toObject();
        if(input.value("source")=="machine.progress_normalized"&&input.value("module")==alias)return it.key();}
    QString id="studio_progress";for(int i=2;inputs.contains(id);++i)id="studio_progress_"+QString::number(i);
    inputs[id]=QJsonObject{{"source","machine.progress_normalized"},{"module",alias}};scene["inputs"]=inputs;return id;
}
bool ItemProgressEditor::submit(const QJsonObject& m,const QJsonObject& s){
    QString error;QStringList warnings;
    if(!VisualContract::validatePair(machine_,m,s,error,&warnings)){showError(error);return false;}
    status_->setText(warnings.isEmpty()
        ? "Applied to runtime v1 JSON. Java remains authoritative for items, recipe progress and machine operation."
        : "Applied with runtime warning: "+warnings.join(" / "));
    emit documentEdited(m,s);return true;
}
void ItemProgressEditor::applyItem(){
    if(itemChannel_->currentText().isEmpty()||component_.isEmpty())return;
    auto m=manifest_,s=scene_,parts=s.value("components").toObject(),part=parts.value(component_).toObject();
    if(part.contains("model")||part.contains("model_variants")){
        showError("A baked-model component cannot also render an item. Create a new item component and attach it to this parent.");return;}
    auto item=part.value("item").toObject();
    item["input"]=ensureBinding(m,"item_channels",itemChannel_->currentText());
    item["display_context"]=context_->currentText();item["scale"]=scale_->value();item["rotation"]=vec(rotation_);
    part["item"]=item;part["model_offset"]=vec(offset_);
    const QString parent=parent_->currentData().toString();if(parent.isEmpty())part.remove("parent");else part["parent"]=parent;
    parts[component_]=part;s["components"]=parts;submit(m,s);
}
void ItemProgressEditor::loadTrack(){
    const QString ref=tracks_->currentData().toString();QJsonObject track;
    if(!ref.isEmpty()){
        const int split=ref.lastIndexOf('#');const auto list=scene_.value("animations").toObject().value(ref.left(split)).toObject().value("tracks").toArray();
        const int index=ref.mid(split+1).toInt();if(index>=0&&index<list.size())track=list[index].toObject();
    }
    const auto input=scene_.value("inputs").toObject().value(track.value("input").toString()).toObject();
    const QString physical=manifest_.value("scalar_channels").toObject().value(input.value("module").toString()).toString();
    if(scalar_->findText(physical)>=0)scalar_->setCurrentText(physical);
    const auto condition=track.value("when").toString("always");
    if(when_->findText(condition)<0)when_->addItem(condition); // Preserve unsupported imported state visibly, never rewrite silently.
    when_->setCurrentText(condition);
    setKeys(track.isEmpty()?QJsonArray{key(0),key(1)}:track.value("keyframes").toArray());
}
void ItemProgressEditor::setKeys(const QJsonArray& keys){
    keys_->setRowCount(keys.size());
    for(int row=0;row<keys.size();++row){const auto k=keys[row].toObject();const auto p=k.value("position").toArray(),r=k.value("rotation").toArray();
        for(int col=0;col<7;++col){const double value=col==0?k.value("time").toDouble():col<=3?(p.size()==3?p[col-1].toDouble():0):r.size()==3?r[col-4].toDouble():0;
            keys_->setItem(row,col,new QTableWidgetItem(QString::number(value,'g',12)));}
    }
}
void ItemProgressEditor::applyTrack(){
    if(scalar_->currentText().isEmpty()||component_.isEmpty()){showError("This machine does not expose normalized progress.");return;}
    QJsonArray keys;
    for(int row=0;row<keys_->rowCount();++row){double v[7]{};
        for(int col=0;col<7;++col){bool ok=false;const auto* field=keys_->item(row,col);
            v[col]=field?field->text().toDouble(&ok):0;
            if(!ok||!std::isfinite(v[col])){showError(QString("Key %1, column %2 requires a finite number.").arg(row+1).arg(col+1));return;}}
        keys.append(QJsonObject{{"time",v[0]},{"position",QJsonArray{v[1],v[2],v[3]}},{"rotation",QJsonArray{v[4],v[5],v[6]}}});
    }
    auto m=manifest_,s=scene_,animations=s.value("animations").toObject();
    const QString ref=tracks_->currentData().toString();QString name;int index=-1;
    if(!ref.isEmpty()){const int split=ref.lastIndexOf('#');name=ref.left(split);index=ref.mid(split+1).toInt();}
    if(name.isEmpty()){
        for(auto it=animations.begin();it!=animations.end()&&name.isEmpty();++it){const auto list=it.value().toObject().value("tracks").toArray();
            for(int i=0;i<list.size();++i){const auto t=list[i].toObject();if(t.value("target")==component_&&t.value("property")=="transform_keyframes"&&t.value("when").toString("always")==when_->currentText()){name=it.key();index=i;break;}}}
    }
    if(name.isEmpty()){
        name="studio_progress";for(int i=2;animations.contains(name);++i)name="studio_progress_"+QString::number(i);
    }
    auto animation=animations.value(name).toObject();auto list=animation.value("tracks").toArray();
    QJsonObject track=index>=0&&index<list.size()?list[index].toObject():QJsonObject{};
    track["target"]=component_;track["property"]="transform_keyframes";
    track["input"]=ensureProgressInput(m,s,scalar_->currentText());track["when"]=when_->currentText();track["keyframes"]=keys;
    if(index>=0&&index<list.size())list[index]=track;else list.append(track);
    animation["type"]="driven";animation["tracks"]=list;animations[name]=animation;s["animations"]=animations;submit(m,s);
}
QMap<QString,double> ItemProgressEditor::scalars() const{
    QMap<QString,double> out;for(const auto& id:VisualContract::availableScalars(machine_))out[id]=progress_->value();return out;
}
bool ItemProgressEditor::hasProgress() const{return !VisualContract::availableScalars(machine_).isEmpty();}
void ItemProgressEditor::setPreviewProgress(double value){
    if(!std::isfinite(value))return;
    value=std::clamp(value,0.,1.);
    {QSignalBlocker a(progress_),b(slider_);progress_->setValue(value);slider_->setValue(int(std::round(value*10000)));}
    emit previewChanged(false);
}
void ItemProgressEditor::advance(double elapsed,bool running,bool overloaded){
    // Playback is explicit, editor-only. A stall freezes this clock; manual
    // scrub still represents a newly received server progress value.
    if(!running||overloaded||!hasProgress()||!std::isfinite(elapsed)||elapsed<=0)return;
    setPreviewProgress(std::min(1.,progress_->value()+elapsed*rate_->value()));
}
}
