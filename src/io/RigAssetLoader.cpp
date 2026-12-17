#include "RigAssetLoader.hpp"
#include "io/BlockModelImport.hpp"
#include "io/RigBeltMesh.hpp"
#include "io/VisualContract.hpp"
#include "io/ItemPreviewMesh.hpp"
#include <QBuffer>
#include <QImageReader>

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QRegularExpression>
#include <QImage>
#include <QSet>
#include <QHash>
#include <algorithm>
#include <utility>

namespace studio {
namespace {

bool resourceId(const QString& id){
    static const QRegularExpression pattern("^[a-z0-9_.-]+:[a-z0-9_./-]+$");
    return id.size()<256 && !id.contains("..") && pattern.match(id).hasMatch();
}
QString resourcePath(const QString& resource){
    const auto ns=resource.section(':',0,0),path=resource.section(':',1);
    return "assets/"+ns+"/models/"+path+".json";
}
class Resolver {
public:
    explicit Resolver(const AssetSource& source):sources_{&source}{}
    explicit Resolver(std::vector<const AssetSource*> sources):sources_(std::move(sources)),items_(true){}
    bool get(const QString& id,QJsonObject& resolved,QString& reason,int depth=0){
        if(items_ && id=="minecraft:builtin/generated"){
            resolved=QJsonObject{{"_studio_generated",true}};return true;
        }
        if(!resourceId(id)){reason="Invalid model resource: "+id;return false;}
        if(depth>32){reason="Model inheritance exceeds 32 levels: "+id;return false;}
        if(cache_.contains(id)){resolved=cache_.value(id);return true;}
        if(visiting_.contains(id)){reason="Cyclic model inheritance at "+id;return false;}
        visiting_.insert(id);
        QByteArray bytes;QString readError;
        bool found=false;
        for(const auto* source:sources_){
            if(source->read(resourcePath(id),bytes,readError,4*1024*1024)){found=true;break;}
            if(!readError.isEmpty())break;
        }
        if(!found){
            reason=readError.isEmpty()?"Missing baked model "+id:
                "Cannot read model "+id+": "+readError;
            visiting_.remove(id);return false;
        }
        QJsonParseError parse;
        const auto doc=QJsonDocument::fromJson(bytes,&parse);
        if(parse.error!=QJsonParseError::NoError || !doc.isObject()){
            reason="Invalid model JSON "+id+": "+parse.errorString();
            visiting_.remove(id);return false;
        }
        const auto child=doc.object();
        if(items_ && child.contains("loader")){
            reason="Custom Forge item loaders need Minecraft runtime preview: "+id;
            visiting_.remove(id);return false;
        }
        // Preserve native documents exactly; importer rejects unsupported parents/root transforms.
        if(child.contains("loader")){
            visiting_.remove(id);cache_[id]=child;resolved=child;return true;
        }
        QJsonObject base;
        if(child.value("parent").isString()){
            QString parent=child.value("parent").toString();
            if(!parent.contains(':'))parent.prepend("minecraft:");
            if(!get(parent,base,reason,depth+1)){
                reason="Model "+id+" inherits unresolved "+parent+": "+reason;
                visiting_.remove(id);return false;
            }
        }
        // Minecraft's model elements inherit from the parent when a child has
        // no elements; a child texture slot overrides a parent texture slot.
        // Preserve inherited aliases so BlockModelImport can resolve all
        // per-face #texture chains using the final material map.
        if(base.contains("loader")){
            reason="Inherited custom loader requires explicit native document: "+id;visiting_.remove(id);return false;
        }
        QJsonObject textures=base.value("textures").toObject();
        const auto overrides=child.value("textures").toObject();
        for(auto it=overrides.begin();it!=overrides.end();++it)textures[it.key()]=it.value();
        if(child.contains("elements"))base["elements"]=child.value("elements");
        base["textures"]=textures;
        if(child.contains("ambientocclusion"))base["ambientocclusion"]=child.value("ambientocclusion");
        auto display=base.value("display").toObject();
        const auto childDisplay=child.value("display").toObject();
        for(auto it=childDisplay.begin();it!=childDisplay.end();++it)display[it.key()]=it.value();
        base["display"]=display;
        if(child.contains("overrides"))base["overrides"]=child.value("overrides");
        visiting_.remove(id);
        cache_[id]=base;
        resolved=base;return true;
    }
private:
    std::vector<const AssetSource*> sources_;
    bool items_=false;
    QHash<QString,QJsonObject> cache_;
    QSet<QString> visiting_;
};

QStringList modelsIn(const QJsonObject& scene){
    QSet<QString> required;
    const auto components=scene.value("components").toObject();
    for(auto it=components.begin();it!=components.end();++it){
        const auto c=it.value().toObject();
        if(c.value("model").isString())required.insert(c.value("model").toString());
        const auto variants=c.value("model_variants").toObject().value("models").toObject();
        for(auto v=variants.begin();v!=variants.end();++v)
            if(v.value().isString())required.insert(v.value().toString());
    }
    auto ids=required.values();ids.sort();return ids;
}
}
bool RigAssetLoader::loadMachineDefinition(const QString& sourcePath,
                                          const QString& machine,
                                          QJsonObject& manifest,QJsonObject& scene,
                                          QString& error){
    AssetSource asset;
    if(!asset.open(sourcePath,error))return false;
    const QString manifestPath="assets/magneticraft2/machine_visuals/"+machine+".json";
    QByteArray manifestBytes;
    if(!asset.read(manifestPath,manifestBytes,error,2*1024*1024)){
        if(error.isEmpty())error="The selected mod JAR has no runtime-v1 machine manifest: "+manifestPath;
        return false;
    }
    QJsonObject binding;
    if(!VisualContract::parseObject(manifestBytes,binding,error))return false;
    if(!VisualContract::validateManifest(binding,machine,error))return false;
    const QString sceneId=binding.value("animation").toString();
    const QString scenePath="assets/"+sceneId.section(':',0,0)+
                            "/animations/"+sceneId.section(':',1)+".json";
    QByteArray sceneBytes;
    if(!asset.read(scenePath,sceneBytes,error,2*1024*1024)){
        if(error.isEmpty())error="The selected mod JAR has no animation scene: "+scenePath;
        return false;
    }
    return VisualContract::importPair(machine,manifestBytes,sceneBytes,
                                      manifest,scene,error);
}
bool RigAssetLoader::load(const QString& selected,const QJsonObject& scene,RigAssets& output,
                          const QString& javaMachine){
    RigAssets assets;
    AssetSource source;QString readError;
    if(!source.open(selected,readError)){
        output.error=readError;return false;
    }
    // Load all models from the distributed mod JAR or an unpacked assets root.
    // The user never needs to download the Forge source checkout.
    Resolver resolver(source);
    assets.textureProject=makeProject("Animated model assets",{5,5,5});
    assets.textureProject.cells.clear();
    assets.textureProject.parts.clear();
    for(const auto& id:modelsIn(scene)){
        QJsonObject source;QString error;
        if(!resolver.get(id,source,error)){
            assets.missingModels.append(id);
            assets.warnings.append(error);continue;
        }
        if(source.contains("loader")){
            NativeMesh mesh;
            if(!importNativeMesh(source,mesh,error)){
                assets.missingModels.append(id);assets.warnings.append(id+": "+error);continue;
            }
            assets.models[id.toStdString()]=mesh.previewGeometry();
            assets.nativeMeshes.emplace(id.toStdString(),std::move(mesh));
            assets.loadedModels.append(id);continue;
        }
        Project isolated=makeProject("Model "+id.toStdString(),{5,5,5});
        isolated.cells.clear();isolated.parts.clear();
        const auto imported=importBlockModel(QJsonDocument(source).toJson(QJsonDocument::Compact),
                                              isolated,id,Vec3{0,0,0});
        if(!imported.error.isEmpty()){
            assets.missingModels.append(id);
            assets.warnings.append(id+": "+imported.error);
            continue;
        }
        isolated.parts=imported.parts;
        for(const auto& p:imported.parts)
            assets.textureProject.parts.push_back(p);
        BuildOptions options;
        options.showGrid=false;options.showConstruction=false;
        options.showFormed=true;options.selectedPart=-1;
        assets.models[id.toStdString()]=buildGeometry(isolated,options);
        assets.loadedModels.append(id);
        for(const auto& warning:imported.warnings)
            assets.warnings.append(id+": "+warning);
    }
    auto textures=addTextures(assets,selected);
    if(!textures.error.isEmpty())assets.warnings<<textures.error;
    assets.missingTextures=textures.missing;
    // Belt PNG is a *full direct file ID*, unlike Minecraft atlas aliases.
    // Only the Stamp Mill Java renderer opts in to generic belt loops today.
    const auto belts=scene.value("belt_loops").toObject();
    for(auto it=belts.begin();it!=belts.end();++it){
        const auto data=it.value().toObject();
        const QString full=data.value("texture").toString();
        if(javaMachine!="bronze_stamp_mill"){
            assets.warnings<<"Java "+javaMachine+" does not draw generic belt loops: "+it.key();
            continue;
        }
        const QString relative="assets/"+full.section(':',0,0)+"/"+full.section(':',1);
        QByteArray png;QString pngError;
        if(!source.read(relative,png,pngError,8*1024*1024)){
            assets.warnings<<"Direct belt PNG unavailable "+full+
                (pngError.isEmpty()?QString():(": "+pngError));
            continue; // Never generate fake textures for missing assets.
        }
        const QImage decoded=QImage::fromData(png,"PNG");
        if(decoded.isNull()||decoded.width()>4096||decoded.height()>4096){
            assets.warnings<<"Invalid direct belt PNG "+full;
            continue;
        }
        Geometry beltMesh;QString beltError;
        if(!RigBeltMesh::build(data,beltMesh,beltError)){
            assets.warnings<<"Unable to build "+it.key()+" belt: "+beltError;
            continue;
        }
        const std::string key="__belt/"+it.key().toStdString();
        assets.models[key]=std::move(beltMesh);
        assets.beltRepeats[it.key().toStdString()]=data.value("texture_repeat").toDouble();
        qsizetype allocated=0;
        for(const auto& [id,bytes]:assets.textureProject.textures){
            Q_UNUSED(id);
            allocated+=qsizetype(bytes.size()*3/4);
        }
        if(assets.textureProject.textures.size()>=256 ||
           allocated+png.size()>36LL*1024*1024){
            assets.models.erase(key);
            assets.beltRepeats.erase(it.key().toStdString());
            assets.warnings<<"Direct belt PNG would exceed the project texture budget: "+full;
            continue;
        }
        assets.textureProject.textures[full.toStdString()]=png.toBase64().toStdString();
    }
    output=std::move(assets);
    output.error.clear();
    return true;
}
bool RigAssetLoader::addItemPreviews(RigAssets& assets,const QString& modPath,
                                     const QString& vanillaPath,const QJsonObject& manifest,
                                     const QJsonObject& scene,const QMap<QString,QString>& items){
    AssetSource mod,vanilla;
    std::vector<const AssetSource*> sources;
    QString error;
    if(!modPath.isEmpty() && mod.open(modPath,error))sources.push_back(&mod);
    if(!vanillaPath.isEmpty() && vanilla.open(vanillaPath,error))sources.push_back(&vanilla);
    const auto channels=manifest.value("item_channels").toObject();
    const auto components=scene.value("components").toObject();
    if(sources.empty()){
        assets.itemWarnings<<"Select local mod and/or Minecraft assets to preview actual item models";
        return false;
    }
    Resolver resolver(sources);
    // One decoding pass per asset change, never during timeline scrubbing.
    auto read=[&](const QString& path,QByteArray& bytes,QString& message,qsizetype limit){
        for(const auto* source:sources){
            if(source->read(path,bytes,message,limit))return true;
            if(!message.isEmpty())return false;
        }
        message="Missing item resource "+path;return false;
    };
    auto textureId=[](QString id,const QJsonObject& aliases){
        QSet<QString> seen;
        while(id.startsWith('#')){
            if(seen.contains(id))return QString();
            seen.insert(id);id=aliases.value(id.mid(1)).toString();
        }
        if(!id.isEmpty()&&!id.contains(':'))id.prepend("minecraft:");
        return resourceId(id)?id:QString();
    };
    auto loadTexture=[&](const QString& id,QImage& image)->bool{
        if(!resourceId(id)){error="Invalid item texture alias";return false;}
        QByteArray bytes;
        const auto embedded=assets.textureProject.textures.find(id.toStdString());
        if(embedded!=assets.textureProject.textures.end())bytes=QByteArray::fromBase64(QByteArray::fromStdString(embedded->second));
        else if(!read("assets/"+id.section(':',0,0)+"/textures/"+id.section(':',1)+".png",bytes,error,8*1024*1024))return false;
        QBuffer buffer(&bytes);buffer.open(QIODevice::ReadOnly);
        QImageReader reader(&buffer,"PNG");
        const auto size=reader.size();
        if(!size.isValid()||size.width()>4096||size.height()>4096){error="Invalid/oversized item PNG "+id;return false;}
        image=reader.read();
        if(image.isNull()){error="Cannot decode item PNG "+id;return false;}
        if(embedded==assets.textureProject.textures.end()){
            qsizetype bytesUsed=0;
            for(const auto& entry:assets.textureProject.textures)bytesUsed+=qsizetype(entry.second.size()*3/4);
            if(assets.textureProject.textures.size()>=256||bytesUsed+bytes.size()>36LL*1024*1024){
                error="Item PNG exceeds preview texture budget";return false;
            }
            assets.textureProject.textures[id.toStdString()]=bytes.toBase64().toStdString();
        }
        QByteArray metadata;QString metadataError;
        if(read("assets/"+id.section(':',0,0)+"/textures/"+id.section(':',1)+".png.mcmeta",metadata,metadataError,1024*1024)){
            error=id+": animated PNG preview is unsupported; no misleading stretched substitute rendered";
            return false;
        }
        return true;
    };
    bool complete=true;
    for(auto it=components.begin();it!=components.end();++it){
        const auto item=it.value().toObject().value("item").toObject();
        if(item.isEmpty())continue;
        const QString physical=channels.value(item.value("input").toString()).toString();
        const QString id=items.value(physical);
        if(id.isEmpty())continue; // A real empty slot renders nothing.
        if(!resourceId(id)){assets.itemWarnings<<it.key()+": invalid representative item ID "+id;complete=false;continue;}
        const QString modelId=id.section(':',0,0)+":item/"+id.section(':',1);
        QJsonObject model;
        if(!resolver.get(modelId,model,error)){
            assets.itemWarnings<<it.key()+": "+error;complete=false;continue;
        }
        if(!model.value("overrides").toArray().isEmpty())
            assets.itemWarnings<<id+": preview uses base item model; Java resolves actual ItemStack/NBT overrides in-game";
        Geometry mesh;
        bool valid=true;
        if(model.value("_studio_generated").toBool()){
            const auto textures=model.value("textures").toObject();
            bool any=false;
            for(int layer=0;layer<5;++layer){
                const QString key="layer"+QString::number(layer);
                if(!textures.contains(key))continue;
                const auto texture=textureId(textures.value(key).toString(),textures);
                QImage image;
                if(!loadTexture(texture,image)||!ItemPreviewMesh::appendGenerated(mesh,image,texture.toStdString(),error)){
                    valid=false;break;
                }
                any=true;
            }
            if(!any){valid=false;error="Generated item has no layer0..4 textures";}
        }else{
            Project project=makeProject("Representative item",{3,3,3});project.cells.clear();
            const auto parsed=importBlockModel(QJsonDocument(model).toJson(QJsonDocument::Compact),project,id,{});
            if(!parsed.error.isEmpty()){error=parsed.error;valid=false;}
            else{
                project.parts=parsed.parts;
                assets.itemWarnings.append(parsed.warnings);
                for(const auto& texture:referencedTextureIds(project)){
                    QImage image;
                    if(!loadTexture(texture,image)){valid=false;break;}
                }
                if(valid){
                    BuildOptions options;options.showGrid=false;options.showConstruction=false;options.showFormed=true;
                    mesh=buildGeometry(project,options);
                }
            }
        }
        if(valid)valid=ItemPreviewMesh::applyDisplay(mesh,model.value("display").toObject(),item.value("display_context").toString("none"),error);
        if(!valid){assets.itemWarnings<<it.key()+": "+error;complete=false;continue;}
        assets.models["__item/"+it.key().toStdString()]=std::move(mesh);
        assets.loadedModels<<modelId;
    }
    return complete;
}
TextureAssetReport RigAssetLoader::addTextures(RigAssets& assets,const QString& source){
    auto ids=referencedTextureIds(assets.textureProject);
    for(const auto& [id,mesh]:assets.nativeMeshes){Q_UNUSED(id);ids.append(mesh.textureIds());}
    auto report=importTextureAssetsForIds(assets.textureProject,source,ids);
    assets.missingTextures=report.missing;
    assets.warnings.append(report.warnings);
    return report;
}
} // namespace studio
