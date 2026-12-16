package com.mojang.blaze3d.vertex;
import com.mojang.math.Axis;
import java.util.ArrayDeque;
/** Minimal double matrix recorder for Java/C++ transform-order comparisons.
 * Not OpenGL, JOML normal handling or an emulation of Minecraft rendering. */
public final class PoseStack {
    private double[][] m=identity();
    private final ArrayDeque<double[][]> saved=new ArrayDeque<>();
    private static double[][] identity(){double[][] r=new double[4][4];for(int i=0;i<4;i++)r[i][i]=1;return r;}
    private void multiply(double[][] r){double[][] result=new double[4][4];for(int i=0;i<4;i++)for(int j=0;j<4;j++)for(int k=0;k<4;k++)result[i][j]+=m[i][k]*r[k][j];m=result;}
    public void translate(double x,double y,double z){double[][] t=identity();t[0][3]=x;t[1][3]=y;t[2][3]=z;multiply(t);}
    public void scale(float x,float y,float z){double[][] t=identity();t[0][0]=x;t[1][1]=y;t[2][2]=z;multiply(t);}
    public void mulPose(Axis.Rotation rotation){double[][] t=identity();double a=Math.toRadians(rotation.degrees()),c=Math.cos(a),s=Math.sin(a);
        int i=rotation.axis()==Axis.XP?1:rotation.axis()==Axis.YP?2:0;
        int j=rotation.axis()==Axis.XP?2:rotation.axis()==Axis.YP?0:1;
        t[i][i]=c;t[j][j]=c;t[i][j]=-s;t[j][i]=s;multiply(t);
    }
    public void pushPose(){double[][] copy=new double[4][4];for(int i=0;i<4;i++)copy[i]=m[i].clone();saved.push(copy);}
    public void popPose(){m=saved.pop();}
    public double[] point(double x,double y,double z){double[] v={x,y,z,1},r=new double[3];for(int i=0;i<3;i++)for(int j=0;j<4;j++)r[i]+=m[i][j]*v[j];return r;}
}
