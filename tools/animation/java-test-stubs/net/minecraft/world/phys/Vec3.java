package net.minecraft.world.phys;
public final class Vec3 {
    public static final Vec3 ZERO=new Vec3(0,0,0);
    public final double x,y,z;
    public Vec3(double x,double y,double z){this.x=x;this.y=y;this.z=z;}
    public double distanceTo(Vec3 b){return Math.sqrt((x-b.x)*(x-b.x)+(y-b.y)*(y-b.y)+(z-b.z)*(z-b.z));}
}
