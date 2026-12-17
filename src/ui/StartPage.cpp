#include "StartPage.hpp"

#include <QDir>
#include <QFileInfo>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>

namespace studio {
namespace {
QLabel* label(const QString& text,const char* role,QWidget* parent) {
    auto* item=new QLabel(text,parent);
    item->setObjectName(role);
    item->setTextFormat(Qt::PlainText);
    item->setWordWrap(true);
    return item;
}

QPushButton* action(QWidget* parent,QVBoxLayout* layout,const QString& text,
                    const QString& tooltip,const char* id,bool primary=false) {
    auto* button=new QPushButton(text,parent);
    button->setObjectName(id);
    button->setProperty("primaryStartAction",primary);
    button->setProperty("startAction",true);
    button->setToolTip(tooltip);
    button->setCursor(Qt::PointingHandCursor);
    layout->addWidget(button);
    return button;
}
}

StartPage::StartPage(QWidget* parent):QWidget(parent) {
    setObjectName("StartPage");
    auto* outer=new QVBoxLayout(this);
    outer->setContentsMargins(0,0,0,0);
    auto* scroll=new QScrollArea(this);
    scroll->setObjectName("StartScrollArea");
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    auto* surface=new QWidget(scroll);
    surface->setObjectName("StartSurface");
    auto* center=new QHBoxLayout(surface);
    center->setContentsMargins(32,32,32,32);
    auto* contentWidget=new QWidget(surface);
    contentWidget->setMaximumWidth(1050);
    auto* content=new QVBoxLayout(contentWidget);
    content->setContentsMargins(0,0,0,0);
    content->setSpacing(18);
    center->addStretch();
    center->addWidget(contentWidget,4);
    center->addStretch();

    content->addWidget(label("Magneticraft² Studio","StartHeroTitle",contentWidget));
    content->addWidget(label("Forge 1.20.1  ·  Project workspace","StartHeroSubtitle",contentWidget));

    activeProjectCard_=new QFrame(contentWidget);
    activeProjectCard_->setObjectName("StartCard");
    auto* activeLayout=new QHBoxLayout(activeProjectCard_);
    activeLayout->setContentsMargins(14,12,14,12);
    auto* activeText=new QVBoxLayout;
    activeText->setSpacing(3);
    activeText->addWidget(label("Current project","StartSectionTitle",activeProjectCard_));
    activeProjectName_=label("","StartCardTitle",activeProjectCard_);
    activeText->addWidget(activeProjectName_);
    activeProjectDetail_=label("","StartCardDescription",activeProjectCard_);
    activeText->addWidget(activeProjectDetail_);
    activeLayout->addLayout(activeText,1);
    auto* resume=new QPushButton("Resume project",activeProjectCard_);
    resume->setObjectName("ResumeProjectFromHome");
    resume->setProperty("primaryStartAction",true);
    activeLayout->addWidget(resume);
    content->addWidget(activeProjectCard_);
    activeProjectCard_->hide();
    connect(resume,&QPushButton::clicked,this,&StartPage::resumeProjectRequested);

    auto* columns=new QHBoxLayout;
    columns->setSpacing(24);
    auto* primary=new QWidget(contentWidget);
    primary->setMinimumWidth(280);
    auto* main=new QVBoxLayout(primary);
    main->setContentsMargins(0,0,0,0);
    main->setSpacing(8);
    main->addWidget(label("Start a project","StartSectionTitle",primary));
    auto* multiBtn=action(primary,main,"New multiblock","Create a construction layout and formed machine model","NewMultiblockCard",true);
    auto* javaBtn=action(primary,main,"New Java block model","Create a Minecraft Java block model within the 3 × 3 × 3 envelope","NewJavaBlockCard");
    auto* openBtn=action(primary,main,"Open project…","Open a saved Studio project or supported model","OpenProjectFromHome");
    connect(javaBtn,&QPushButton::clicked,this,&StartPage::createJavaBlockRequested);
    connect(multiBtn,&QPushButton::clicked,this,&StartPage::createMultiblockRequested);
    connect(openBtn,&QPushButton::clicked,this,&StartPage::openProjectRequested);

    main->addSpacing(14);
    main->addWidget(label("Recent projects","StartSectionTitle",primary));
    recentList_=new QListWidget(primary);
    recentList_->setObjectName("RecentProjectsList");
    recentList_->setTextElideMode(Qt::ElideMiddle);
    recentList_->setMinimumHeight(140);
    recentList_->setMaximumHeight(250);
    recentList_->setToolTip("Double-click or press Enter to open a recent project");
    main->addWidget(recentList_);
    connect(recentList_,&QListWidget::itemActivated,this,[this](QListWidgetItem* item){
        if(item&&(item->flags()&Qt::ItemIsEnabled))emit recentProjectRequested(item->data(Qt::UserRole).toString());
    });
    main->addStretch();

    auto* examples=new QWidget(contentWidget);
    examples->setMinimumWidth(230);
    auto* list=new QVBoxLayout(examples);
    list->setContentsMargins(0,0,0,0);
    list->setSpacing(8);
    list->addWidget(label("Examples","StartSectionTitle",examples));
    const struct {const char* title;const char* description;const char* id;const char* key;} entries[]={
        {"Mechanical Ore Washer","Imported construction and editable static model","ExampleOreWasher","washer"},
        {"Mechanical Sifter","Construction layout","ExampleSifter","sifter"},
        {"Workshop demonstration","Sample machine for learning geometry and UVs","ExampleWorkshop","workshop"},
        {"Copper casing","Starter Java block model","ExampleCopperBlock","casing"}
    };
    for(const auto& entry:entries){
        auto* button=action(examples,list,QString::fromUtf8(entry.title),QString::fromUtf8(entry.description),entry.id);
        list->addWidget(label(QString::fromUtf8(entry.description),"StartExampleDescription",examples));
        const QString key=QString::fromLatin1(entry.key);
        connect(button,&QPushButton::clicked,this,[this,key](){emit exampleRequested(key);});
    }
    list->addStretch();
    columns->addWidget(primary,3);
    columns->addWidget(examples,2);
    content->addLayout(columns);
    content->addStretch();
    scroll->setWidget(surface);
    outer->addWidget(scroll);
}

void StartPage::setActiveProject(const QString& name,const QString& detail,bool available){
    activeProjectName_->setText(name);
    activeProjectDetail_->setText(detail);
    activeProjectCard_->setVisible(available);
}

void StartPage::setRecentProjects(const QStringList& paths) {
    recentList_->clear();
    for(const QString& path:paths){
        QFileInfo file(path);
        if(!file.exists()||!file.isFile())continue;
        auto* item=new QListWidgetItem(file.fileName()+"   ·   "+QDir::toNativeSeparators(file.absolutePath()),recentList_);
        item->setData(Qt::UserRole,file.absoluteFilePath());
        item->setToolTip(file.absoluteFilePath());
    }
    if(recentList_->count()==0){
        auto* empty=new QListWidgetItem("No recent projects yet.",recentList_);
        empty->setFlags(Qt::NoItemFlags);
    }
}
} // namespace studio
