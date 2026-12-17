#include "io/NativeMesh.hpp"
#include <QCoreApplication>
#include <QDirIterator>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <iostream>
#include <stdexcept>
using namespace studio;
static void check(bool b,const QString& error){if(!b)throw std::runtime_error(error.toStdString());}
static QJsonObject model(){
    return QJsonDocument::fromJson(R"({"loader":"magneticraft2:mesh","mesh_format":1,"units":"blocks","space":"block","lighting":"unlit","textures":{"iron":"minecraft:block/iron_block","face":"#iron"},"vertices":[[0,0,0,0,0,0,0,1],[1,0,0,1,0,0,0,1],[0,1,0,0,1,0,0,1]],"triangles":[["face",0,1,2]],"extension":{"keep":true}})").object();
}
int main(int argc,char** argv){
    QCoreApplication app(argc,argv);
    try{
        NativeMesh mesh;QString error;
        auto good=model();
        check(importNativeMesh(good,mesh,error),error);
        check(mesh.source==good&&mesh.vertices.size()==3&&mesh.triangles.size()==1,"Indexed data or unknown field lost");
        const auto g=mesh.previewGeometry();
        check(g.triangles.size()==3&&g.draws.size()==1&&g.draws[0].unlit&&g.draws[0].clampUv,"GPU draw lost shade flag");
        check(g.triangles[2].v==1&&g.triangles[2].ny==0&&g.triangles[2].nz==1,"UV or normal changed");
        check(mesh.textureIds()==QStringList{"minecraft:block/iron_block"},"Alias chain not resolved");
        auto invalid=[&](QJsonObject j){check(!importNativeMesh(j,mesh,error)&&!error.isEmpty(),"Invalid mesh accepted");check(mesh.source==good,"Failed import replaced good data");};
        auto j=good;j["mesh_format"]=2;invalid(j);
        j=good;j["transform"]=QJsonObject{};invalid(j);
        j=good;j["textures"]=QJsonObject{{"face","#face"}};invalid(j);
        j=good;j["triangles"]=QJsonArray{QJsonArray{"face",0,2,1}};invalid(j);
        j=good;j["triangles"]=QJsonArray{QJsonArray{"face",0,1,3}};invalid(j);
        j=good;j["triangles"]=QJsonArray{QJsonArray{"face",0,1,1}};invalid(j);
        j=good;auto vertices=j["vertices"].toArray();auto v=vertices[1].toArray();v[0]=1.01;vertices[1]=v;j["vertices"]=vertices;invalid(j);
        // Real shipped Steam assets: read untouched source in CI from pinned mod checkout.
        if(argc>1){
            QDirIterator it(QString::fromLocal8Bit(argv[1])+"/src/main/resources/assets/magneticraft2/models/multiblock",
                QStringList{"*.json"},QDir::Files,QDirIterator::Subdirectories);
            int models=0;std::size_t triangles=0;
            while(it.hasNext()){
                const auto p=it.next();if(!p.contains("steam_engine"))continue;
                QFile file(p);check(file.open(QIODevice::ReadOnly),p);
                const auto source=QJsonDocument::fromJson(file.readAll()).object();
                if(source.value("loader")!="magneticraft2:mesh")continue;
                check(importNativeMesh(source,mesh,error),p+": "+error);
                const auto geometry=mesh.previewGeometry();
                check(mesh.source==source&&geometry.triangles.size()==mesh.triangles.size()*3,p+": source/preview mismatch");
                triangles+=mesh.triangles.size();++models;
            }
            check(models==324,"Pinned Steam model count changed; review actual runtime assets");
            std::cout<<models<<" shipped Steam native models / "<<triangles<<" triangles passed\n";
        }
        std::cout<<"Native indexed mesh parse, bounds, normals, winding, materials and UV preservation: PASS\n";
    }catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
}
