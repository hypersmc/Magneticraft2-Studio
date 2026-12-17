#include "StartPage.hpp"
#include "ProjectThumbnail.hpp"
#include "StudioIcons.hpp"
#include "io/ProjectIO.hpp"
#include "io/BlockModelImport.hpp"

#include <QButtonGroup>
#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QScrollArea>
#include <QToolButton>
#include <QVBoxLayout>

namespace studio {
namespace {
QLabel* label(const QString& text,const char* role,QWidget* parent) {
    auto* item=new QLabel(text,parent);
    item->setObjectName(role);item->setTextFormat(Qt::PlainText);
    item->setWordWrap(true);
    return item;
}
QPushButton* action(QWidget* parent,const QString& text,const char* id,Glyph glyph,bool primary=false){
    auto* button=new QPushButton(studioIcon(glyph,primary?QColor("#241b14"):QColor("#c5d1dc")),text,parent);
    button->setObjectName(id);button->setProperty("primaryStartAction",primary);
    button->setCursor(Qt::PointingHandCursor);
    button->setIconSize(QSize(18,18));
    return button;
}
QString bundled(const QString& relative){
    const QDir binary(QCoreApplication::applicationDirPath());
    for(const auto& root:{QDir::currentPath(),binary.absoluteFilePath(".."),binary.absoluteFilePath("../share/magneticraft2-studio")}){
        const QString path=QDir(root).filePath("samples/"+relative);
        if(QFileInfo(path).isFile())return path;
    }
    return {};
}
QPixmap examplePreview(QString key){
    if(key=="workshop")return projectThumbnail(makeDemo());
    if(key=="casing")return projectThumbnail(makeJavaBlockProject("Copper casing"));
    const QString file=key=="washer"?"mechanical_ore_washer_north.json":"mechanical_sifter_north.json";
    LoadResult loaded;QString error;
    if(!ProjectIO::read(bundled(file),loaded,error))return {};
    if(key=="washer"){
        QFile model(bundled("ore_washer_models/mechanical_ore_washer_north.json"));
        if(model.open(QIODevice::ReadOnly)){
            Vec3 anchor{double(loaded.project.dimensions[0]/2),0,double(loaded.project.dimensions[2]/2)};
            for(const auto& [cell,role]:loaded.project.cells)if(role=="Controller"){
                anchor={double(cell.x),double(cell.y),double(cell.z)};break;
            }
            const auto imported=importBlockModel(model.readAll(),loaded.project,"Static body",anchor);
            if(imported.error.isEmpty())loaded.project.parts=imported.parts;
        }
    }
    return projectThumbnail(loaded.project);
}
}

StartPage::StartPage(QWidget* parent):QWidget(parent) {
    setObjectName("StartPage");
    auto* outer=new QHBoxLayout(this);outer->setContentsMargins(0,0,0,0);outer->setSpacing(0);
    auto* sidebar=new QWidget(this);sidebar->setObjectName("HomeSidebar");sidebar->setFixedWidth(244);
    auto* nav=new QVBoxLayout(sidebar);nav->setContentsMargins(12,20,12,16);nav->setSpacing(8);
    auto* brandRow=new QHBoxLayout;
    auto* logo=new QLabel(sidebar);logo->setPixmap(studioBrand().pixmap(46,46));logo->setFixedSize(46,46);
    brandRow->addWidget(logo);
    auto* brandText=new QVBoxLayout;brandText->setSpacing(0);
    brandText->addWidget(label("Magneticraft²","HomeBrand",sidebar));
    brandText->addWidget(label("Studio","HomeBrandSub",sidebar));
    brandRow->addLayout(brandText,1);nav->addLayout(brandRow);nav->addSpacing(20);
    auto* navGroup=new QButtonGroup(this);navGroup->setExclusive(true);
    const struct {const char* title;const char* id;Glyph glyph;} pages[]={
        {"Overview","HomeOverview",Glyph::Home},{"Recent projects","HomeRecent",Glyph::Recent},{"Examples","HomeExamples",Glyph::Cube}
    };
    for(int i=0;i<3;i++){
        auto* button=new QToolButton(sidebar);
        button->setObjectName(pages[i].id);button->setProperty("homeNav",true);
        button->setText(pages[i].title);button->setIcon(studioIcon(pages[i].glyph));
        button->setIconSize(QSize(20,20));button->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        button->setCheckable(true);button->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Fixed);
        navGroup->addButton(button,i);nav->addWidget(button);
        connect(button,&QToolButton::clicked,this,[this,i](){setSection(i);});
        if(i==0){overviewButton_=button;button->setChecked(true);}
    }
    nav->addStretch();
    nav->addWidget(label("Studio v0.7  ·  Forge 1.20.1","HomeVersion",sidebar));
    outer->addWidget(sidebar);

    auto* scroll=new QScrollArea(this);scroll->setObjectName("StartScrollArea");
    scroll->setWidgetResizable(true);scroll->setFrameShape(QFrame::NoFrame);
    auto* surface=new QWidget(scroll);surface->setObjectName("StartSurface");
    auto* content=new QVBoxLayout(surface);content->setContentsMargins(26,22,26,26);content->setSpacing(16);
    auto* header=new QHBoxLayout;header->setSpacing(8);
    heading_=label("Projects","StartHeroTitle",surface);header->addWidget(heading_,1);
    auto* multiBtn=action(surface,"New multiblock","NewMultiblockCard",Glyph::Plus,true);
    auto* javaBtn=action(surface,"New Java model","NewJavaBlockCard",Glyph::Cube);
    auto* openBtn=action(surface,"Open project…","OpenProjectFromHome",Glyph::Open);
    header->addWidget(multiBtn);header->addWidget(javaBtn);header->addWidget(openBtn);
    content->addLayout(header);
    connect(javaBtn,&QPushButton::clicked,this,&StartPage::createJavaBlockRequested);
    connect(multiBtn,&QPushButton::clicked,this,&StartPage::createMultiblockRequested);
    connect(openBtn,&QPushButton::clicked,this,&StartPage::openProjectRequested);

    activeProjectCard_=new QFrame(surface);activeProjectCard_->setObjectName("StartCard");
    auto* activeLayout=new QHBoxLayout(activeProjectCard_);activeLayout->setContentsMargins(14,8,14,8);activeLayout->setSpacing(16);
    activePreview_=new QLabel(activeProjectCard_);activePreview_->setObjectName("ActiveProjectThumbnail");
    activePreview_->setFixedSize(160,94);activePreview_->setAlignment(Qt::AlignCenter);
    activeLayout->addWidget(activePreview_);
    auto* activeText=new QVBoxLayout;activeText->setSpacing(3);
    activeText->addWidget(label("Current project","StartSectionTitle",activeProjectCard_));
    activeProjectName_=label("","StartCardTitle",activeProjectCard_);activeText->addWidget(activeProjectName_);
    activeProjectDetail_=label("","StartCardDescription",activeProjectCard_);activeText->addWidget(activeProjectDetail_);
    activeLayout->addLayout(activeText,1);
    auto* resume=action(activeProjectCard_,"Resume project","ResumeProjectFromHome",Glyph::Animate,true);
    activeLayout->addWidget(resume);
    content->addWidget(activeProjectCard_);activeProjectCard_->hide();
    connect(resume,&QPushButton::clicked,this,&StartPage::resumeProjectRequested);

    recentSection_=new QWidget(surface);auto* recent=new QVBoxLayout(recentSection_);
    recent->setContentsMargins(0,0,0,0);recent->setSpacing(8);
    recent->addWidget(label("Recent projects","StartSectionTitle",recentSection_));
    recentList_=new QListWidget(recentSection_);recentList_->setObjectName("RecentProjectsList");
    recentList_->setIconSize(QSize(112,64));recentList_->setTextElideMode(Qt::ElideMiddle);
    recentList_->setMinimumHeight(98);recentList_->setMaximumHeight(300);
    recentList_->setToolTip("Double-click or press Enter to open a recent project");
    recent->addWidget(recentList_);content->addWidget(recentSection_);
    connect(recentList_,&QListWidget::itemActivated,this,[this](QListWidgetItem* item){
        if(item&&(item->flags()&Qt::ItemIsEnabled))emit recentProjectRequested(item->data(Qt::UserRole).toString());
    });

    examplesSection_=new QWidget(surface);auto* examples=new QVBoxLayout(examplesSection_);
    examples->setContentsMargins(0,0,0,0);examples->setSpacing(8);
    examples->addWidget(label("Examples","StartSectionTitle",examplesSection_));
    auto* grid=new QGridLayout;grid->setSpacing(10);grid->setColumnStretch(0,1);grid->setColumnStretch(1,1);
    const struct {const char* title;const char* description;const char* id;const char* key;} entries[]={
        {"Mechanical Ore Washer","Imported static machine model","ExampleOreWasher","washer"},
        {"Mechanical Sifter","Construction layout","ExampleSifter","sifter"},
        {"Workshop demonstration","Modeling and UV practice","ExampleWorkshop","workshop"},
        {"Copper casing","Java block starter","ExampleCopperBlock","casing"}
    };
    int index=0;
    for(const auto& entry:entries){
        const QString key=QString::fromLatin1(entry.key);
        auto* button=new QPushButton(QString::fromUtf8(entry.title)+"\n"+QString::fromUtf8(entry.description),examplesSection_);
        button->setObjectName(entry.id);button->setProperty("exampleCard",true);
        button->setIcon(QIcon(examplePreview(key)));button->setIconSize(QSize(138,84));
        button->setMinimumHeight(104);button->setCursor(Qt::PointingHandCursor);
        grid->addWidget(button,index/2,index%2);++index;
        connect(button,&QPushButton::clicked,this,[this,key](){emit exampleRequested(key);});
    }
    examples->addLayout(grid);content->addWidget(examplesSection_);content->addStretch();
    scroll->setWidget(surface);outer->addWidget(scroll,1);
}
void StartPage::setSection(int section){
    section_=section;heading_->setText(section==1?"Recent projects":section==2?"Examples":"Projects");
    activeProjectCard_->setVisible(section==0&&activeAvailable_);
    recentSection_->setVisible(section!=2);
    examplesSection_->setVisible(section!=1);
    recentList_->setFixedHeight(std::min(section==1?600:300,std::max(80,recentList_->count()*72+8)));
}
void StartPage::showOverview(){overviewButton_->setChecked(true);setSection(0);}
void StartPage::setActivePreview(const Project& project){
    activePreview_->setPixmap(projectThumbnail(project,activePreview_->size()));
}
void StartPage::setActiveProject(const QString& name,const QString& detail,bool available){
    activeAvailable_=available;activeProjectName_->setText(name);activeProjectDetail_->setText(detail);
    activeProjectCard_->setVisible(available&&section_==0);
}
void StartPage::setRecentProjects(const QStringList& paths){
    recentList_->clear();
    for(const QString& path:paths){
        QFileInfo file(path);if(!file.exists()||!file.isFile())continue;
        QString name=file.completeBaseName(),type="Studio project";QIcon preview=studioIcon(Glyph::Cube);
        // Keep Home responsive for large imported projects; don't read their
        // geometry solely to generate a thumbnail.
        if(file.size()<=8*1024*1024){
            LoadResult loaded;QString error;
            if(ProjectIO::read(path,loaded,error)){
                name=QString::fromStdString(loaded.project.name);
                type=loaded.project.kind==ProjectKind::JavaBlock?"Java block":"Multiblock";
                preview=QIcon(projectThumbnail(loaded.project,QSize(112,64)));
            }
        }
        auto* item=new QListWidgetItem(preview,name+"   ·   "+type+"\n"+QDir::toNativeSeparators(file.absoluteFilePath())+
           "    ·    "+file.lastModified().toString("yyyy-MM-dd HH:mm"),recentList_);
        item->setData(Qt::UserRole,file.absoluteFilePath());item->setToolTip(file.absoluteFilePath());item->setSizeHint(QSize(0,72));
    }
    if(recentList_->count()==0){
        auto* empty=new QListWidgetItem("No recent projects yet. Open or create a project to get started.",recentList_);
        empty->setFlags(Qt::NoItemFlags);empty->setSizeHint(QSize(0,56));
    }
    recentList_->setFixedHeight(std::min(section_==1?600:300,std::max(80,recentList_->count()*72+8)));
}
} // namespace studio
