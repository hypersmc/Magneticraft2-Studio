package com.mojang.math;
/** Principal rotation recorder for the test PoseStack. */
public enum Axis {
    XP,YP,ZP;
    public record Rotation(Axis axis,float degrees) {}
    public Rotation rotationDegrees(float degrees){return new Rotation(this,degrees);}
}
