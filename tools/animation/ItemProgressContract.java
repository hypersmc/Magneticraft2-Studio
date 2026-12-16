import com.google.gson.*;
import com.magneticraft2.client.animation.*;
import com.mojang.blaze3d.vertex.PoseStack;
import com.mojang.math.Axis;
import net.minecraft.world.item.ItemStack;
import java.nio.file.*;
import java.util.*;

/** Calls the unmodified, pinned mod parsers and transform evaluators. */
public final class ItemProgressContract {
    private static JsonObject read(Path path) throws Exception {return JsonParser.parseString(Files.readString(path)).getAsJsonObject();}
    private static void check(boolean b,String message){if(!b)throw new AssertionError(message);}
    private static void near(double actual,double expected,String message){check(Math.abs(actual-expected)<4e-5,message+": "+actual+" vs "+expected);}
    private static final Set<AnimationDefinition.State> RUNNING=Set.of(AnimationDefinition.State.RUNNING);
    private static void visit(AnimationDefinition scene,String name,PoseStack pose,float progress,JsonObject expected){
        var part=scene.component(name);pose.pushPose();
        DrivenRotation.apply(pose,part,null,0);
        var track=scene.transform(name,RUNNING);
        if(track!=null)DrivenProgress.apply(pose,track,progress);
        JsonObject want=expected.getAsJsonObject(name);
        if(want!=null){
            double[] p=pose.point(.25,.5,.75);JsonArray coordinates=want.getAsJsonArray("world_point");
            for(int i=0;i<3;i++)near(p[i],coordinates.get(i).getAsDouble(),"Hierarchy world "+name);
            var item=part.itemVisual();
            if(item!=null){pose.pushPose();var r=item.rotationDegrees();
                pose.mulPose(Axis.XP.rotationDegrees((float)r.x));pose.mulPose(Axis.YP.rotationDegrees((float)r.y));pose.mulPose(Axis.ZP.rotationDegrees((float)r.z));
                pose.scale(item.scale(),item.scale(),item.scale());p=pose.point(.25,.5,.75);coordinates=want.getAsJsonArray("item_point");
                for(int i=0;i<3;i++)near(p[i],coordinates.get(i).getAsDouble(),"Item-local transform "+name);
                pose.popPose();
            }
        }
        for(String child:scene.children(name))visit(scene,child,pose,progress,expected);
        pose.popPose();
    }
    public static void main(String[] args) throws Exception {
        Path root=Path.of(args[0]);
        for(String variant:List.of("default","moving")){
            Path pack=root.resolve(variant);
            var binding=MachineVisualDefinition.parse(read(pack.resolve("assets/magneticraft2/machine_visuals/bronze_forge_hammer.json")));
            var scene=AnimationDefinition.parse(read(pack.resolve("assets/magneticraft2/animations/bronze_forge_hammer.json")));
            check(binding.scalarChannels().equals(Map.of("work_progress","process")),"scalar bindings changed");
            check(binding.itemChannels().equals(Map.of("workpiece","workpiece","output","output")),"item bindings changed");
            check(scene.componentNames().size()==1 && scene.component("workpiece").itemVisual()!=null,"floating default output or item missing");
            var track=scene.transform("workpiece",RUNNING);
            for(JsonElement sample:read(root.resolve("sampled.json")).getAsJsonArray("samples")){
                var data=sample.getAsJsonObject();float progress=data.get("progress").getAsFloat();
                PoseStack pose=new PoseStack();DrivenProgress.apply(pose,track,progress);
                double[] p=pose.point(0,0,0);JsonArray position=data.getAsJsonArray("position");
                for(int i=0;i<3;i++)near(p[i],variant.equals("default")?0:position.get(i).getAsDouble(),"C++/Java progress translation");
                double[] x=pose.point(1,0,0);double angle=variant.equals("default")?0:Math.toRadians(data.getAsJsonArray("rotation").get(2).getAsDouble());
                near(x[0]-p[0],Math.cos(angle),"C++/Java rotation X");near(x[1]-p[1],Math.sin(angle),"C++/Java rotation Y");
            }
        }
        int count=0;
        for(JsonElement entry:read(root.resolve("invalid-cases.json")).getAsJsonArray("rejects")){
            var test=entry.getAsJsonObject();boolean rejected=false;
            try{AnimationDefinition.parse(read(root.resolve(test.get("file").getAsString())));}catch(JsonParseException e){rejected=true;}
            check(rejected,"Actual Java parser accepted invalid export: "+test.get("name"));count++;
        }
        var composed=AnimationDefinition.parse(read(root.resolve("composed-scene.json")));
        var samples=read(root.resolve("composed-samples.json")).getAsJsonArray("samples");
        for(var sample:samples){var data=sample.getAsJsonObject();PoseStack pose=new PoseStack();
            for(var name:composed.roots())visit(composed,name,pose,data.get("progress").getAsFloat(),data.getAsJsonObject("components"));}
        AnimationFrame empty=new AnimationFrame(Map.of(),RUNNING,Map.of(),Map.of("process",.5F),Map.of("workpiece",ItemStack.EMPTY));
        check(empty.item("workpiece")==ItemStack.EMPTY&&empty.item("absent")==null,"Empty/missing item distinction lost");
        for(float invalid:new float[]{-.1F,1.1F,Float.NaN,Float.POSITIVE_INFINITY}){
            boolean rejected=false;try{new AnimationFrame(Map.of(),RUNNING,Map.of(),Map.of("process",invalid),Map.of());}catch(IllegalArgumentException e){rejected=true;}
            check(rejected,"Actual AnimationFrame accepted invalid scalar");
        }
        System.out.println("Unmodified Java parsers + DrivenProgress/DrivenRotation + AnimationFrame: two exported packs, five progress samples, composed hierarchy and "+count+" invalid cases PASS");
        System.out.println("Test-only Minecraft value/matrix stubs. Not Forge compilation, ItemRenderer, GPU or in-game validation.");
    }
}
