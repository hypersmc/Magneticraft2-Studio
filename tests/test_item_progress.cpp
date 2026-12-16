#include "io/VisualContract.hpp"
#include "io/VisualTemplates.hpp"
#include "io/RigTransforms.hpp"
#include "io/RigAssetCache.hpp"
#include "io/ItemPreviewMesh.hpp"
#include <QCoreApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QFile>
#include <QFileInfo>
#include <limits>
#include <QDir>
#include <QImage>
#include <QTemporaryDir>
#include <QVector3D>
#include <cmath>
#include <functional>
#include <iostream>
#include <stdexcept>

using namespace studio;
static void check(bool value,const QString& what){if(!value)throw std::runtime_error(what.toStdString());}
static QByteArray read(const QString& path){QFile f(path);check(f.open(QIODevice::ReadOnly),path);return f.readAll();}
static void write(const QString& path,const QJsonObject& json){QDir().mkpath(QFileInfo(path).absolutePath());QFile f(path);check(f.open(QIODevice::WriteOnly),path);f.write(QJsonDocument(json).toJson());}
static bool near(double a,double b){return std::abs(a-b)<3e-5;}
static QJsonObject track(const QJsonObject& s){return s["animations"].toObject()["workpiece_progress"].toObject()["tracks"].toArray()[0].toObject();}
static QJsonObject withTrack(QJsonObject s,const QJsonObject& t){auto a=s["animations"].toObject(),o=a["workpiece_progress"].toObject();o["tracks"]=QJsonArray{t};a["workpiece_progress"]=o;s["animations"]=a;return s;}
int main(int argc,char** argv){
    QCoreApplication app(argc,argv);
    try {
        const QString machine="bronze_forge_hammer",root=QString(STUDIO_TEST_SOURCE_DIR)+"/tests/fixtures/";
        QString error;QJsonObject m,s,moving;
        check(VisualTemplates::bundled(machine,m,s,error),error);
        check(VisualContract::parseObject(read(root+"animation-v1/forge_hammer_progress.json"),moving,error),error);
        check(VisualContract::validatePair(machine,m,moving,error),error);
        check(VisualContract::availableAngles(machine).isEmpty(),"Hammer must not fabricate a ram channel");
        check(VisualContract::availableScalars(machine)==QStringList{"process"},"wrong Hammer scalar channels");
        const QMap<QString,QString> items{{"workpiece","magneticraft2:iron_bloom"},{"output",QString()}};
        check(s["components"].toObject().size()==1,"default must not create floating output");
        QJsonArray reference;
        for(double progress:{0.,.25,.5,.75,1.}){
            RigPose p;check(RigTransforms::evaluate(machine,m,moving,{},true,false,false,0,p,error,{{"process",progress}},items),error);
            const auto& c=p.components.at("workpiece");const auto center=c.world.map(QVector3D());
            const double lift=.18*(1.-std::abs(2*progress-1));
            check(near(center.x(),.5)&&near(center.y(),1.53125+lift)&&near(center.z(),-.5625),"progress position diverges");
            const auto axis=c.world.mapVector(QVector3D(1,0,0));const double radians=25*(1.-std::abs(2*progress-1))*3.141592653589793/180.;
            check(near(axis.x(),std::cos(radians))&&near(axis.y(),std::sin(radians)),"rotation interpolation diverges");
            auto manifest=m;manifest["_studio_machine"]=machine;
            const auto sampled=VisualContract::sample(manifest,moving,{},true,false,false,0,error,{{"process",progress}},items);
            auto transform=sampled["components"].toObject()["workpiece"].toObject()["progress_transform"].toObject();transform["progress"]=progress;
            reference.append(transform);
            RigPose stalled;check(RigTransforms::evaluate(machine,m,moving,{},false,false,false,0,stalled,error,{{"process",progress}},items),error);
            check(stalled.components.at("workpiece").world==c.world,"always progress pose must persist when stopped");
            RigPose defaultPose;check(RigTransforms::evaluate(machine,m,s,{},true,false,false,0,defaultPose,error,{{"process",progress}},items),error);
            check(near(defaultPose.components.at("workpiece").world.map(QVector3D()).y(),1.53125),"default pose changed");
        }
        RigPose p;
        check(!RigTransforms::evaluate(machine,m,s,{},true,false,false,0,p,error,{{"process",.5}},{{"workpiece","magneticraft2:iron_bloom"}}),"missing unused output must fail preflight");
        check(RigTransforms::evaluate(machine,m,s,{},true,false,false,0,p,error,{{"process",.5}},{{"workpiece",QString()},{"output",QString()}}),error);
        check(p.components.at("workpiece").previewItem.isEmpty(),"empty stack is not a fake model");
        for(double invalid:{-0.001,1.001,std::numeric_limits<double>::infinity()})
            check(!RigTransforms::evaluate(machine,m,s,{},true,false,false,0,p,error,{{"process",invalid}},items),"invalid runtime progress accepted");
        check(!RigTransforms::evaluate(machine,m,s,{},true,false,false,0,p,error,{},items),"missing progress accepted");
        // Child nodes inherit progress+parent joints, not the item's display rotation/scale.
        QJsonObject hierarchy=moving,parts=hierarchy["components"].toObject(),wp=parts["workpiece"].toObject();
        auto item=wp["item"].toObject();item["scale"]=2.;item["rotation"]=QJsonArray{90,90,90};wp["item"]=item;parts["workpiece"]=wp;
        parts["child"]=QJsonObject{{"parent","workpiece"},{"model_offset",QJsonArray{1,0,0}},{"pivot",QJsonArray{0,0,0}}};hierarchy["components"]=parts;
        check(RigTransforms::evaluate(machine,m,hierarchy,{},true,false,false,0,p,error,{{"process",.5}},items),error);
        const auto child=p.components.at("child").world.map(QVector3D());
        check(near((child-p.components.at("workpiece").world.map(QVector3D())).length(),1.),"item scale leaked into child");
        check(near(p.components.at("workpiece").itemLocal.mapVector(QVector3D(1,0,0)).length(),2.),"item uniform scale missing");

        QTemporaryDir scratch;check(scratch.isValid(),"temp");
        const QString exported=argc>1?QString::fromLocal8Bit(argv[1]):scratch.filePath("exported");
        check(VisualContract::exportPair(exported+"/default",machine,m,s,error),error);
        check(VisualContract::exportPair(exported+"/moving",machine,m,moving,error),error);
        write(exported+"/sampled.json",{{"samples",reference}});
        check(QFileInfo::exists(exported+"/moving/pack.mcmeta"),"pack metadata missing");
        check(!read(exported+"/moving/assets/magneticraft2/animations/bronze_forge_hammer.json").contains("iron_bloom"),"preview item ID leaked into runtime scene");
        // Non-commuting parent / progress / item-local transforms compared to actual Java.
        auto composed=hierarchy;
        auto composedParts=composed["components"].toObject();
        auto workpiece=composedParts["workpiece"].toObject();workpiece["parent"]="support";composedParts["workpiece"]=workpiece;
        composedParts["support"]=QJsonObject{{"pivot",QJsonArray{.2,.3,.4}},{"model_offset",QJsonArray{-.3,.2,.7}},
            {"static_rotation",QJsonObject{{"axis","-y"},{"degrees",35}}}};
        composed["components"]=composedParts;
        auto composedTrack=track(composed);auto composedKeys=composedTrack["keyframes"].toArray();
        auto mid=composedKeys[1].toObject();mid["position"]=QJsonArray{.3,.18,-.1};mid["rotation"]=QJsonArray{15,-30,25};
        composedKeys[1]=mid;composedTrack["keyframes"]=composedKeys;composed=withTrack(composed,composedTrack);
        write(exported+"/composed-scene.json",composed);
        QJsonArray composedSamples;
        for(double value:{0.,.25,.5,.75,1.}){
            check(RigTransforms::evaluate(machine,m,composed,{},true,false,false,0,p,error,{{"process",value}},items),error);
            QJsonObject nodes;
            for(const auto& [id,c]:p.components){
                const auto a=c.world.map(QVector3D(.25,.5,.75)),b=(c.world*c.itemLocal).map(QVector3D(.25,.5,.75));
                nodes[QString::fromStdString(id)]=QJsonObject{{"world_point",QJsonArray{a.x(),a.y(),a.z()}},{"item_point",QJsonArray{b.x(),b.y(),b.z()}}};
            }
            composedSamples.append(QJsonObject{{"progress",value},{"components",nodes}});
        }
        write(exported+"/composed-samples.json",{{"samples",composedSamples}});
        QJsonArray rejects;int number=0;
        auto reject=[&](const QString& name,const QJsonObject& bad){
            check(!VisualContract::validateScene(bad,error),"Validator accepted "+name);
            const QString file=QString("invalid/%1.json").arg(++number);
            write(exported+"/"+file,bad);rejects.append(QJsonObject{{"name",name},{"file",file}});
        };
        auto badItem=[&](const QString& field,const QJsonValue& value){auto b=s,c=b["components"].toObject(),v=c["workpiece"].toObject(),i=v["item"].toObject();i[field]=value;v["item"]=i;c["workpiece"]=v;b["components"]=c;return b;};
        reject("scale below 1/16",badItem("scale",.0624));reject("scale above 4",badItem("scale",4.01));reject("scale string",badItem("scale","0.42"));
        reject("unsupported context",badItem("display_context","gui"));reject("rotation out of bounds",badItem("rotation",QJsonArray{0,0,3601}));
        reject("item input wrong type",badItem("input",12));
        {auto bad=s,c=bad["components"].toObject(),v=c["workpiece"].toObject();v["model"]="magneticraft2:block/a";c["workpiece"]=v;bad["components"]=c;reject("item plus baked model",bad);}
        for(const double limit:{.0625,4.})check(VisualContract::validateScene(badItem("scale",limit),error),error);
        auto base=track(moving);const auto goodKeys=base["keyframes"].toArray();
        auto rejectKeys=[&](const QString& name,QJsonArray keys){auto t=base;t["keyframes"]=keys;reject(name,withTrack(moving,t));};
        rejectKeys("one key",{goodKeys[0]});
        {QJsonArray keys;for(int i=0;i<33;++i){auto k=goodKeys[0].toObject();k["time"]=i/32.;keys.append(k);}rejectKeys("33 keys",keys);}
        for(const auto& entry:QList<QPair<QString,QJsonValue>>{{"time",0.},{"time",1.},{"time","0.5"},{"position",QJsonArray{0,16.01,0}},{"rotation",QJsonArray{0,0,-3600.01}},{"position",QJsonArray{0,0}},{"rotation",QJsonArray{0,"5",0}}}){
            auto keys=goodKeys;auto k=keys[1].toObject();k[entry.first]=entry.second;keys[1]=k;rejectKeys("invalid key "+entry.first,keys);
        }
        {auto keys=goodKeys;auto k=keys[0].toObject();k["time"]=.01;keys[0]=k;rejectKeys("first not zero",keys);}
        {auto keys=goodKeys;auto k=keys[2].toObject();k["time"]=.99;keys[2]=k;rejectKeys("last not one",keys);}
        for(const QString& field:{"axis","distance","scale","phase_degrees"}){auto t=base;t[field]=field=="axis"?QJsonValue("y"):QJsonValue(1.);reject("incompatible "+field,withTrack(moving,t));}
        {auto b=moving,inputs=b["inputs"].toObject(),i=inputs["progress"].toObject();i["source"]="mechanical.visual_angle_degrees";inputs["progress"]=i;b["inputs"]=inputs;reject("progress fed angle",b);}
        write(exported+"/invalid-cases.json",{{"rejects",rejects}});
        {auto bad=m;bad["scalar_channels"]=QJsonObject{{"work_progress","made_up"}};check(!VisualContract::validatePair(machine,bad,s,error),"unsupported scalar source accepted");}
        {auto bad=m;bad["item_channels"]=QJsonObject{{"workpiece","input"},{"output","output"}};check(!VisualContract::validatePair(machine,bad,s,error),"unsupported item source accepted");}
        for(const auto& oldMachine:VisualTemplates::machines())if(oldMachine!=machine){
            QJsonObject oldM,oldS;check(VisualTemplates::bundled(oldMachine,oldM,oldS,error),error);
            check(VisualContract::validatePair(oldMachine,oldM,oldS,error),error);
            oldM["scalar_channels"]=QJsonObject{{"work_progress","process"}};
            check(!VisualContract::validatePair(oldMachine,oldM,oldS,error),"invented progress on "+oldMachine);
        }
        // Real mod item PNG+generated silhouette, reusing the existing asset cache.
        const QString source=root+"item-preview";
        auto first=RigAssetCache::shared().get(source,machine,moving,{},error,m,items);
        check(bool(first),error);check(first->itemWarnings.isEmpty(),first->itemWarnings.join("\n"));
        check(first->models.count("__item/workpiece")!=0,"real item mesh not loaded");
        const auto& mesh=first->models.at("__item/workpiece");check(mesh.triangles.size()>36,"PNG silhouette not extruded");
        auto edited=moving,components=edited["components"].toObject(),part=components["workpiece"].toObject();part["model_offset"]=QJsonArray{.5,2,0};components["workpiece"]=part;edited["components"]=components;
        check(RigAssetCache::shared().get(source,machine,edited,{},error,m,items)==first,"offset edit rebuilds item mesh");
        auto outputRepresentative=items;outputRepresentative["workpiece"]="magneticraft2:wrought_iron_ingot";
        const auto outputPreview=RigAssetCache::shared().get(source,machine,moving,{},error,m,outputRepresentative);
        check(outputPreview&&outputPreview->itemWarnings.isEmpty(),"actual Wrought Iron item preview failed");
        check(outputPreview->models.at("__item/workpiece").draws.front().texture=="magneticraft2:item/wrought_iron_ingot","different item was replaced with bloom texture");
        const auto& outputVertices=outputPreview->models.at("__item/workpiece").triangles;
        bool differentSilhouette=outputVertices.size()!=mesh.triangles.size();
        for(std::size_t i=0;i<std::min(outputVertices.size(),mesh.triangles.size())&&!differentSilhouette;++i){
            const auto& a=outputVertices[i];const auto& b=mesh.triangles[i];
            differentSilhouette=a.x!=b.x||a.y!=b.y||a.z!=b.z||a.u!=b.u||a.v!=b.v;
        }
        check(differentSilhouette,"different item did not use its real silhouette");
        auto missingItems=items;missingItems["workpiece"]="magneticraft2:does_not_exist";
        auto missing=RigAssetCache::shared().get(source,machine,moving,{},error,m,missingItems);
        check(missing&&missing!=first&&missing->models.count("__item/workpiece")==0&&!missing->itemWarnings.isEmpty(),"missing item replaced silently");
        auto emptyItems=items;emptyItems["workpiece"].clear();
        auto empty=RigAssetCache::shared().get(source,machine,moving,{},error,m,emptyItems);
        check(empty&&empty->models.count("__item/workpiece")==0,"empty slot acquired geometry");
        // Test per-context centering independently of uniform component scale.
        Geometry displayMesh;QImage pixel(1,1,QImage::Format_RGBA8888);pixel.fill(Qt::white);
        check(ItemPreviewMesh::appendGenerated(displayMesh,pixel,"test:item",error),error);
        QJsonObject display{{"ground",QJsonObject{{"translation",QJsonArray{0,4,0}},{"rotation",QJsonArray{0,0,0}},{"scale",QJsonArray{.5,.5,.5}}}}};
        check(ItemPreviewMesh::applyDisplay(displayMesh,display,"ground",error),error);
        check(near(displayMesh.triangles[0].y,0.),"display context transform ordering incorrect");
        std::cout<<"Forge Hammer item/progress: interpolation, hierarchy, empty channels, bounds, export and actual PNG mesh verified; "<<number<<" invalid Java fixtures\n";
    }catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
}
