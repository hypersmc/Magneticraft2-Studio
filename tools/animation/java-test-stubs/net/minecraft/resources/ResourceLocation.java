package net.minecraft.resources;
/** Test-only resource name, not Minecraft resource loading. */
public record ResourceLocation(String namespace, String path) {
    public static ResourceLocation tryParse(String id) {
        String[] s=id.split(":",-1);
        String ns=s.length==1?"minecraft":s[0],path=s.length==1?s[0]:s.length==2?s[1]:"";
        return ns.matches("[a-z0-9_.-]+")&&path.matches("[a-z0-9_./-]+")?new ResourceLocation(ns,path):null;
    }
    public String getNamespace(){return namespace;}
    public String getPath(){return path;}
    @Override public String toString(){return namespace+":"+path;}
}
